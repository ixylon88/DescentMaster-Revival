#include "dms_research_encode.h"
#include "dms_research_delta_internal.h"

#include <string.h>

#define ROW_LIMIT 4096U
#define MEMBER_LIMIT 262144UL

/* One bit per prospective row selects non-owner scalar emission.
   Owner changes are atomic; an omitted basis leaf, extra candidate
   leaf, or different typed value selects the ENTIRE ordered owner. */
typedef struct Selection {
    const DmsResearchEditPlan *plan;
    unsigned char scalar[ROW_LIMIT/8U];
    unsigned owners,rows;
    int valid;
} Selection;
typedef struct Compare {
    Selection *selection;
    DmsResearchBasisNext next;
    void *cursor;
    const char *key,*type,*value;
    int state;
} Compare;
static int advance(Compare *c)
{
    c->state=c->next(c->cursor,&c->key,&c->type,&c->value);
    return c->state>=0;
}
static int changed_owner(Compare *c,const char *key)
{
    int i=dms_research_owner_index(key);
    if (i<0) return 0;
    c->selection->owners|=1U<<(unsigned)i;
    return 1;
}
static int compare_row(void *context,const char *key,const char *type,const char *value)
{
    Compare *c=(Compare *)context;
    Selection *s=c->selection;
    DmsResearchKeyRole role=dms_research_key_role(key);
    int equal=0,changed;
    unsigned idx=s->rows;
    if (idx>=ROW_LIMIT||role==DMS_KEY_EXCLUDED) return 0;
    while (c->state==1&&strcmp(c->key,key)<0) {
        if (!changed_owner(c,c->key)||!advance(c)) return 0;
    }
    if (c->state==1&&!strcmp(c->key,key)) {
        if (strcmp(c->type,type)) return 0;
        equal=1;
        changed=strcmp(c->value,value)!=0;
        if (!advance(c)) return 0;
    } else changed=1;
    if (role==DMS_KEY_COLLECTION) {
        if (changed&&!changed_owner(c,key)) return 0;
    } else {
        if (!equal||(role==DMS_KEY_ENTRY&&changed)) return 0;
        if (changed||role==DMS_KEY_ENTRY||role==DMS_KEY_ANCHOR)
            s->scalar[idx/8U]|=(unsigned char)(1U<<(idx%8U));
    }
    ++s->rows;
    return 1;
}
static int walk(void *context,DmsResearchBasisNext next,void *cursor)
{
    Selection *s=(Selection *)context;
    Compare c;
    memset(&c,0,sizeof c);
    c.selection=s; c.next=next; c.cursor=cursor;
    if (!advance(&c)||!dms_research_edit_plan_rows(s->plan,compare_row,&c)) return 0;
    while (c.state==1)
        if (!changed_owner(&c,c.key)||!advance(&c)) return 0;
    return c.state==0;
}
static void select_rows(void *context,DmsResearchStream *delta,DmsResearchStream *basis)
{
    Selection *s=(Selection *)context;
    (void)delta; /* The envelope still drains and hashes original delta. */
    s->valid=dms_research_walk_basis(basis,walk,s);
}
static int same_source(const DmsResearchEnvelope *a,const DmsResearchEnvelope *b)
{
    return a->profile==b->profile&&a->delta_size==b->delta_size&&
        !strcmp(a->anchor,b->anchor)&&!strcmp(a->basis_sha256,b->basis_sha256)&&
        !strcmp(a->delta_sha256,b->delta_sha256);
}

typedef struct Output {
    const Selection *selection;
    DmsResearchEncodeSink sink;
    void *context;
    DmsResearchEncodeInfo result;
    unsigned row;
    int collections,owner,comma;
    DmsResearchEncodeStatus error;
} Output;
static int put(Output *o,const char *text)
{
    unsigned n=(unsigned)strlen(text);
    if ((unsigned long)n>MEMBER_LIMIT-o->result.delta_size) {
        o->error=DMS_ENCODE_EXTENT; return 0;
    }
    if (o->sink&&!o->sink(o->context,text,n)) {
        o->error=DMS_ENCODE_SINK; return 0;
    }
    o->result.delta_size+=n;
    return 1;
}
static int quoted(Output *o,const char *text)
{ return put(o,"\"")&&put(o,text)&&put(o,"\""); }
static int pair(Output *o,const char *key,const char *type,const char *value)
{
    int symbol=!strcmp(type,"enum")||!strcmp(type,"robot-ref")||!strcmp(type,"owner");
    /* All input tokens have already passed canonical typed validation.
       No native integer/float conversion or JSON escaping is involved. */
    return (!o->comma||put(o,","))&&quoted(o,key)&&put(o,":[")&&
        quoted(o,type)&&put(o,",")&&(symbol?quoted(o,value):put(o,value))&&put(o,"]");
}
static int encode_row(void *context,const char *key,const char *type,const char *value)
{
    Output *o=(Output *)context;
    int owner=dms_research_owner_index(key);
    unsigned idx=o->row++;
    const char *name;
    if (idx>=o->selection->rows) return 0;
    if (o->collections) {
        if (owner<0||!(o->selection->owners&(1U<<(unsigned)owner))) return 1;
        name=dms_research_owner_name((unsigned)owner);
        if (owner!=o->owner) {
            if (o->owner>=0&&!put(o,"},")) return 0;
            if (!quoted(o,name)||!put(o,":{")) return 0;
            o->owner=owner; o->comma=0; ++o->result.collection_count;
        }
        if (!pair(o,key+strlen(name)+1,type,value)) return 0;
        ++o->result.collection_leaf_count;
    } else {
        if (!(o->selection->scalar[idx/8U]&(1U<<(idx%8U)))) return 1;
        if (!pair(o,key,type,value)) return 0;
        ++o->result.scalar_count;
    }
    o->comma=1;
    return 1;
}
static DmsResearchEncodeStatus emit(const Selection *s,DmsResearchEncodeSink sink,
                                   void *context,DmsResearchEncodeInfo *out)
{
    Output o;
    memset(&o,0,sizeof o);
    o.selection=s; o.sink=sink; o.context=context; o.collections=1; o.owner=-1;
    if (!put(&o,"{\"replace\":{")||
        !dms_research_edit_plan_rows(s->plan,encode_row,&o)||o.row!=s->rows||
        (o.owner>=0&&!put(&o,"}"))||!put(&o,"},\"set\":{"))
        return o.error?o.error:DMS_ENCODE_RELATION;
    o.collections=0; o.comma=0; o.row=0;
    if (!dms_research_edit_plan_rows(s->plan,encode_row,&o)||o.row!=s->rows||!put(&o,"}}"))
        return o.error?o.error:DMS_ENCODE_RELATION;
    *out=o.result;
    return DMS_ENCODE_DELTA_ONLY;
}
DmsResearchEncodeStatus dms_research_encode_plan(const DmsResearchEditPlan *plan,
    FILE *source_archive,FILE *basis,DmsResearchEncodeSink sink,void *context,
    DmsResearchEncodeInfo *out)
{
    const DmsResearchDeltaInfo *source=dms_research_edit_plan_source_info(plan);
    DmsResearchEnvelope verified;
    Selection s;
    DmsResearchEncodeInfo measured,result;
    DmsResearchEncodeStatus status;
    if (!source||!source_archive||!basis||source_archive==basis||!sink||!out)
        return DMS_ENCODE_ARGUMENT;
    memset(&s,0,sizeof s);
    s.plan=plan;
    if (dms_research_visit_envelope(source_archive,basis,&verified,select_rows,&s)!=DMS_RESEARCH_ENVELOPE_ONLY||
        !same_source(&verified,&source->envelope)) return DMS_ENCODE_SOURCE;
    if (!s.valid||!s.rows) return DMS_ENCODE_RELATION;
    /* Preflight without a sink: enforce whole member length before
       publishing even one byte. Reuse identical immutable selection. */
    status=emit(&s,NULL,NULL,&measured);
    if (status) return status;
    status=emit(&s,sink,context,&result);
    if (status) return status;
    if (result.delta_size!=measured.delta_size||result.scalar_count!=measured.scalar_count||
        result.collection_count!=measured.collection_count||
        result.collection_leaf_count!=measured.collection_leaf_count) return DMS_ENCODE_RELATION;
    *out=result;
    return DMS_ENCODE_DELTA_ONLY;
}
const char *dms_research_encode_status(DmsResearchEncodeStatus status)
{
    switch (status) {
    case DMS_ENCODE_DELTA_ONLY: return "DELTA_ONLY";
    case DMS_ENCODE_ARGUMENT: return "ARGUMENT";
    case DMS_ENCODE_SOURCE: return "SOURCE";
    case DMS_ENCODE_RELATION: return "RELATION";
    case DMS_ENCODE_EXTENT: return "EXTENT";
    case DMS_ENCODE_SINK: return "SINK";
    }
    return "UNKNOWN";
}
