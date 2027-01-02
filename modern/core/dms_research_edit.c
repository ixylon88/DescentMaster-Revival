#include "dms_research_edit.h"
#include "dms_research_candidate_internal.h"
#include "dms_research_delta_internal.h"

#include <stdlib.h>
#include <string.h>

#define EDIT_MAX DMS_RESEARCH_OVERRIDE_LIMIT
#define RESOURCE_MAX "6553600"

static int allowed_resource(const char *key)
{
    return !strcmp(key,"flight.pilot.energy")||!strcmp(key,"flight.pilot.shields");
}
static void classify(const char *key,const char *type,const char *value,DmsResearchFieldInfo *out)
{
    out->key=key; out->type=type; out->value=value;
    out->min_value=out->max_value=out->unit=NULL;
    switch (dms_research_key_role(key)) {
    case DMS_KEY_ENTRY: out->role=DMS_FIELD_ENTRY; break;
    case DMS_KEY_ANCHOR: out->role=DMS_FIELD_ANCHOR; break;
    case DMS_KEY_COLLECTION: out->role=DMS_FIELD_ORDERED_OWNER; break;
    default:
        out->role=DMS_FIELD_LOCKED_SCALAR;
        /* No wildcard that could admit flags, inventory or clocks. */
        if (allowed_resource(key)&&!strcmp(type,"i32")) {
            out->role=DMS_FIELD_PLAN_RESOURCE;
            out->min_value="0"; out->max_value=RESOURCE_MAX; out->unit="fix16.16";
        }
        break;
    }
}
DmsResearchEditStatus dms_research_inspect_field(const DmsResearchCandidate *source,
    const char *name,DmsResearchFieldInfo *out)
{
    const char *key,*type,*value;
    unsigned n=0;
    if (!source||!name||!out) return DMS_EDIT_ARGUMENT;
    while (n<=128U&&name[n]) ++n;
    if (!n||n>128U) return DMS_EDIT_NOT_FIELD;
    if (!dms_research_candidate_lookup(source,name,&key,&type,&value))
        return dms_research_key_role(name)==DMS_KEY_EXCLUDED?DMS_EDIT_NON_AUTHORITY:DMS_EDIT_NOT_FIELD;
    classify(key,type,value,out);
    return DMS_EDIT_INSPECTED;
}
typedef struct Inspect {
    DmsResearchFieldVisit visit;
    void *context;
} Inspect;
static int inspect_row(void *context,const char *key,const char *type,const char *value)
{
    Inspect *i=(Inspect *)context;
    DmsResearchFieldInfo field;
    classify(key,type,value,&field);
    return i->visit(i->context,&field);
}
int dms_research_inspect_rows(const DmsResearchCandidate *source,DmsResearchFieldVisit visit,void *context)
{
    Inspect i;
    if (!visit) return 0;
    i.visit=visit; i.context=context;
    return dms_research_candidate_rows(source,inspect_row,&i);
}
const char *dms_research_field_role(DmsResearchFieldRole role)
{
    switch (role) {
    case DMS_FIELD_ENTRY: return "ENTRY";
    case DMS_FIELD_ANCHOR: return "ANCHOR";
    case DMS_FIELD_ORDERED_OWNER: return "ORDERED_OWNER";
    case DMS_FIELD_LOCKED_SCALAR: return "LOCKED_SCALAR";
    case DMS_FIELD_PLAN_RESOURCE: return "PLAN_RESOURCE";
    }
    return "UNKNOWN";
}

/* Canonical decimal signed i32 syntax; actual resource range is
   nonnegative 0..100*65536. Bound scanned token before comparing:
   no overflow, native float, rounding or accidental prefix parsing. */
static DmsResearchEditStatus resource_value(const char *s)
{
    const char *p=s;
    unsigned digits=0;
    int negative=0;
    if (*p=='-') { negative=1; ++p; }
    if (*p<'0'||*p>'9') return DMS_EDIT_SYNTAX;
    if (*p=='0'&&(negative||p[1])) return DMS_EDIT_SYNTAX;
    while (*p>='0'&&*p<='9') {
        if (++digits>10U) return DMS_EDIT_VALUE;
        ++p;
    }
    if (*p) return DMS_EDIT_SYNTAX;
    if (negative||digits>7U||(digits==7U&&strcmp(s,RESOURCE_MAX)>0)) return DMS_EDIT_VALUE;
    return DMS_EDIT_INSPECTED;
}
struct DmsResearchEditPlan {
    DmsResearchCandidate *source;
    unsigned count;
    DmsResearchEditChange changes[EDIT_MAX];
    DmsResearchOverride overrides[EDIT_MAX];
    char values[EDIT_MAX][8];
};

DmsResearchEditStatus dms_research_make_edit_plan(DmsResearchCandidate *source,
    const DmsResearchEditRequest *requests,unsigned count,DmsResearchEditPlan **out)
{
    DmsResearchFieldInfo fields[EDIT_MAX],tmp;
    unsigned order[EDIT_MAX]={0,1},i,j,idx;
    DmsResearchEditStatus s;
    DmsResearchEditPlan *p;
    if (!source||!requests||!out) return DMS_EDIT_ARGUMENT;
    if (!count||count>EDIT_MAX) return DMS_EDIT_EXTENT;
    for (i=0;i<count;++i) {
        if (!requests[i].key||!requests[i].type||!requests[i].expected_old||
            !requests[i].new_value) return DMS_EDIT_ARGUMENT;
        s=dms_research_inspect_field(source,requests[i].key,&fields[i]);
        if (s) return s;
        if (fields[i].role!=DMS_FIELD_PLAN_RESOURCE) return DMS_EDIT_LOCKED;
        if (strcmp(requests[i].type,fields[i].type)) return DMS_EDIT_TYPE;
        if (strcmp(requests[i].expected_old,fields[i].value)) return DMS_EDIT_STALE;
        s=resource_value(requests[i].new_value); if (s) return s;
        if (!strcmp(requests[i].new_value,fields[i].value)) return DMS_EDIT_REDUNDANT;
        for (j=0;j<i;++j)
            if (!strcmp(fields[j].key,fields[i].key)) return DMS_EDIT_DUPLICATE;
    }
    if (count==2U&&strcmp(fields[0].key,fields[1].key)>0) {
        tmp=fields[0]; fields[0]=fields[1]; fields[1]=tmp; order[0]=1; order[1]=0;
    }
    p=(DmsResearchEditPlan *)malloc(sizeof *p);
    if (!p) return DMS_EDIT_MEMORY;
    memset(p,0,sizeof *p); p->count=count;
    for (i=0;i<count;++i) {
        idx=order[i];
        strcpy(p->values[i],requests[idx].new_value);
        p->changes[i].key=fields[i].key; p->changes[i].type=fields[i].type;
        p->changes[i].old_value=fields[i].value; p->changes[i].new_value=p->values[i];
        p->overrides[i].key=fields[i].key; p->overrides[i].value=p->values[i];
    }
    if (dms_research_candidate_validate_overlay(source,p->overrides,count)!=DMS_DELTA_CANDIDATE_ONLY) {
        free(p); return DMS_EDIT_INVALID_CANDIDATE;
    }
    if (!dms_research_candidate_retain(source)) { free(p); return DMS_EDIT_MEMORY; }
    p->source=source;
    *out=p;
    return DMS_EDIT_PLAN_ONLY;
}
void dms_research_free_edit_plan(DmsResearchEditPlan *p)
{
    if (!p) return;
    dms_research_free_candidate(p->source);
    free(p);
}
unsigned dms_research_edit_plan_count(const DmsResearchEditPlan *p)
{ return p?p->count:0; }
unsigned long dms_research_edit_plan_allocated(const DmsResearchEditPlan *p)
{ return p?(unsigned long)sizeof *p:0; }
const DmsResearchEditChange *dms_research_edit_plan_change(const DmsResearchEditPlan *p,unsigned index)
{ return p&&index<p->count?&p->changes[index]:NULL; }
const DmsResearchDeltaInfo *dms_research_edit_plan_source_info(const DmsResearchEditPlan *p)
{ return p?dms_research_candidate_info(p->source):NULL; }
int dms_research_edit_plan_rows(const DmsResearchEditPlan *p,DmsResearchCandidateRow row,void *context)
{ return p?dms_research_candidate_overlay_rows(p->source,p->overrides,p->count,row,context):0; }

const char *dms_research_edit_status(DmsResearchEditStatus s)
{
    switch (s) {
    case DMS_EDIT_INSPECTED: return "INSPECTED";
    case DMS_EDIT_PLAN_ONLY: return "PLAN_ONLY";
    case DMS_EDIT_ARGUMENT: return "ARGUMENT";
    case DMS_EDIT_NOT_FIELD: return "NOT_FIELD";
    case DMS_EDIT_NON_AUTHORITY: return "NON_AUTHORITY";
    case DMS_EDIT_LOCKED: return "LOCKED";
    case DMS_EDIT_TYPE: return "TYPE";
    case DMS_EDIT_STALE: return "STALE";
    case DMS_EDIT_SYNTAX: return "SYNTAX";
    case DMS_EDIT_VALUE: return "VALUE";
    case DMS_EDIT_REDUNDANT: return "REDUNDANT";
    case DMS_EDIT_DUPLICATE: return "DUPLICATE";
    case DMS_EDIT_EXTENT: return "EXTENT";
    case DMS_EDIT_MEMORY: return "MEMORY";
    case DMS_EDIT_INVALID_CANDIDATE: return "INVALID_CANDIDATE";
    }
    return "UNKNOWN";
}
