#include "dms_research_generation.h"
#include "dms_receipt_wire_internal.h"
#include "../core/dms_research_hash_internal.h"
#include <string.h>

#define ARCHIVE_OFFSET 264U
#define PRIOR_OFFSET 316U
#define NEXT_OFFSET 900U
#define CRC_OFFSET 1484U

static int read_exact(FILE *f,unsigned char *out,size_t n)
{
    if (!f||fseek(f,0L,SEEK_SET)||fread(out,1,n,f)!=n||fgetc(f)!=EOF||ferror(f)) return 0;
    return 1;
}
static int canonical_receipt(const unsigned char *wire,DmsResearchReceipt *r)
{
    unsigned char b[DMS_RESEARCH_RECEIPT_SIZE];
    return dms_research_receipt_decode(wire,sizeof(b),r)&&
        dms_research_receipt_encode(r,b,sizeof(b))&&!memcmp(wire,b,sizeof(b));
}
static void names(const DmsResearchReceipt *r,const char *active,DmsResearchReceiptNames *n)
{
    n->original=r->pair.leaf[0]; n->backup=r->pair.leaf[1]; n->stage=r->pair.leaf[2];
    n->basis=r->basis_leaf; n->receipt=active; n->restore=r->pair.operation==2U?r->restore_leaf:NULL;
}
static int link_leaf(const DmsResearchGeneration *g,const DmsResearchReceiptNames *p,
    const DmsResearchReceiptNames *n)
{
    const char *role[11];
    size_t len;
    unsigned i;
    if (!dms_receipt_wire_valid_leaf(g->leaf)) return 0;
    len=strlen(g->leaf);
    if (len<=5U||strcmp(g->leaf+len-5U,".d1gl")) return 0;
    /* COM0 and LPT0 are also forbidden in the research namespace. */
    if (g->leaf[3]=='0'&&g->leaf[4]=='.'&&
        (((g->leaf[0]=='C'||g->leaf[0]=='c')&&(g->leaf[1]=='O'||g->leaf[1]=='o')&&(g->leaf[2]=='M'||g->leaf[2]=='m'))||
         ((g->leaf[0]=='L'||g->leaf[0]=='l')&&(g->leaf[1]=='P'||g->leaf[1]=='p')&&(g->leaf[2]=='T'||g->leaf[2]=='t')))) return 0;
    role[0]=p->original; role[1]=p->basis; role[2]=p->backup; role[3]=p->stage;
    role[4]=p->receipt; role[5]=p->restore; role[6]=g->archive;
    role[7]=n->backup; role[8]=n->stage; role[9]=n->receipt; role[10]=n->restore;
    for (i=0;i<11U;++i)
        if (role[i]&&dms_receipt_wire_name_equal(g->leaf,role[i])) return 0;
    return 1;
}
static int valid(const DmsResearchGeneration *g)
{
    DmsResearchReceipt p,n;
    DmsResearchReceiptNames pn,nn;
    DmsResearchHash hash;
    DmsResearchFingerprint fp;
    DmsReceiptObject archive;
    const DmsReceiptId *ids[5];
    unsigned long crc;
    unsigned i,k;
    if (!g||!dms_receipt_wire_valid_leaf(g->prior_active)||!dms_receipt_wire_valid_leaf(g->archive)||
        !dms_receipt_wire_valid_leaf(g->next_active)||
        !canonical_receipt(g->prior,&p)||!canonical_receipt(g->next,&n)) return 0;
    names(&p,g->prior_active,&pn); names(&n,g->next_active,&nn);
    if (!dms_research_successor_targets(&pn,g->archive,&nn)||!link_leaf(g,&pn,&nn)||
        !dms_receipt_id_equal(&p.pair.directory,&n.pair.directory)||
        !dms_receipt_object_equal(&p.pair.stage,&n.pair.original)||
        !dms_receipt_object_equal(&p.basis,&n.basis)||
        !dms_receipt_wire_valid_object(&g->prior_archive)||
        g->prior_archive.id.volume!=p.pair.directory.volume) return 0;
    ids[0]=&p.pair.directory; ids[1]=&p.pair.original.id; ids[2]=&p.pair.stage.id;
    ids[3]=&p.basis.id; ids[4]=&p.restore.id;
    k=p.pair.operation==2U?5U:4U;
    for (i=0;i<k;++i)
        if (dms_receipt_id_equal(ids[i],&g->prior_archive.id)||
            dms_receipt_id_equal(ids[i],&n.pair.stage.id)||
            (n.pair.operation==2U&&dms_receipt_id_equal(ids[i],&n.restore.id))) return 0;
    if (dms_receipt_id_equal(&g->prior_archive.id,&n.pair.stage.id)||
        (n.pair.operation==2U&&dms_receipt_id_equal(&g->prior_archive.id,&n.restore.id))) return 0;
    dms_research_hash_init(&hash);
    if (!dms_research_hash_add(&hash,g->prior,DMS_RESEARCH_RECEIPT_SIZE)) return 0;
    fp.size=DMS_RESEARCH_RECEIPT_SIZE;
    dms_research_hash_finish(&hash,fp.sha256,&crc);
    return dms_research_receipt_object(&g->prior_archive,&fp,DMS_RESEARCH_RECEIPT_SIZE,&archive)&&
        dms_receipt_object_equal(&archive,&g->prior_archive);
}
int dms_research_generation_encode(const DmsResearchGeneration *g,unsigned char *out,size_t size)
{
    unsigned char b[DMS_RESEARCH_GENERATION_SIZE];
    if (!out||size!=sizeof(b)||!valid(g)) return 0;
    memset(b,0,sizeof(b)); memcpy(b,"D1GL",4); b[4]=1;
    memcpy(b+8,g->prior_active,64); memcpy(b+72,g->archive,64);
    memcpy(b+136,g->next_active,64); memcpy(b+200,g->leaf,64);
    dms_receipt_wire_put_object(b+ARCHIVE_OFFSET,&g->prior_archive);
    memcpy(b+PRIOR_OFFSET,g->prior,DMS_RESEARCH_RECEIPT_SIZE);
    memcpy(b+NEXT_OFFSET,g->next,DMS_RESEARCH_RECEIPT_SIZE);
    dms_receipt_wire_put32(b+CRC_OFFSET,dms_receipt_wire_crc32(b,CRC_OFFSET));
    memcpy(out,b,sizeof(b)); return 1;
}
int dms_research_generation_decode(const unsigned char *wire,size_t size,DmsResearchGeneration *out)
{
    DmsResearchGeneration g;
    if (!wire||!out||size!=DMS_RESEARCH_GENERATION_SIZE||memcmp(wire,"D1GL",4)||
        wire[4]!=1||wire[5]||wire[6]||wire[7]||
        dms_receipt_wire_get32(wire+CRC_OFFSET)!=dms_receipt_wire_crc32(wire,CRC_OFFSET)) return 0;
    memset(&g,0,sizeof(g));
    memcpy(g.prior_active,wire+8,64); memcpy(g.archive,wire+72,64);
    memcpy(g.next_active,wire+136,64); memcpy(g.leaf,wire+200,64);
    dms_receipt_wire_get_object(wire+ARCHIVE_OFFSET,&g.prior_archive);
    memcpy(g.prior,wire+PRIOR_OFFSET,DMS_RESEARCH_RECEIPT_SIZE);
    memcpy(g.next,wire+NEXT_OFFSET,DMS_RESEARCH_RECEIPT_SIZE);
    if (!valid(&g)) return 0;
    *out=g; return 1;
}
int dms_research_generation_prepare(const DmsResearchSuccessorReport *r,const char *leaf,DmsResearchGeneration *out)
{
    DmsResearchGeneration g;
    size_t n;
    if (!r||!out||!leaf||(n=strlen(leaf))>=DMS_RECEIPT_LEAF||
        r->status!=DMS_SUCCESSOR_REVIEWED_ONLY||!r->matched||
        r->predecessor.status!=DMS_REOPEN_OBSERVED_ONLY||r->predecessor.state!=DMS_REC_STAGE_IN_SLOT||
        r->next_review!=DMS_REVIEW_STREAMS_ONLY) return 0;
    memset(&g,0,sizeof(g)); memcpy(g.leaf,leaf,n);
    memcpy(g.prior_active,r->prior_active,64); memcpy(g.archive,r->archive,64);
    memcpy(g.next_active,r->next_active,64); g.prior_archive=r->prior_archive;
    memcpy(g.prior,r->prior_wire,sizeof(g.prior)); memcpy(g.next,r->prospective,sizeof(g.next));
    if (!valid(&g)) return 0;
    *out=g; return 1;
}
int dms_research_generation_read(FILE *f,const char *leaf,DmsResearchGeneration *out)
{
    unsigned char b[DMS_RESEARCH_GENERATION_SIZE];
    DmsResearchGeneration g;
    if (!leaf||!out||!read_exact(f,b,sizeof(b))||!dms_research_generation_decode(b,sizeof(b),&g)||
        strcmp(leaf,g.leaf)) return 0;
    *out=g; return 1;
}
int dms_research_generation_equal(const DmsResearchGeneration *a,const DmsResearchGeneration *b)
{
    unsigned char x[DMS_RESEARCH_GENERATION_SIZE],y[DMS_RESEARCH_GENERATION_SIZE];
    return dms_research_generation_encode(a,x,sizeof(x))&&dms_research_generation_encode(b,y,sizeof(y))&&
        !memcmp(x,y,sizeof(x));
}
int dms_research_generation_archive(const DmsResearchGeneration *g,FILE *f,const char *leaf,
    const DmsReceiptObject *meta)
{
    unsigned char b[DMS_RESEARCH_RECEIPT_SIZE];
    /* The read bytes are exactly the embedded, hash-validated bytes.
       Do not treat caller-supplied SHA metadata as the measured digest. */
    return valid(g)&&leaf&&meta&&!strcmp(leaf,g->archive)&&
        dms_receipt_id_equal(&meta->id,&g->prior_archive.id)&&
        meta->size_high==g->prior_archive.size_high&&meta->size_low==g->prior_archive.size_low&&
        read_exact(f,b,sizeof(b))&&!memcmp(b,g->prior,sizeof(b));
}
int dms_research_generation_next(const DmsResearchGeneration *g,FILE *f,const char *leaf)
{
    unsigned char b[DMS_RESEARCH_RECEIPT_SIZE];
    return valid(g)&&leaf&&!strcmp(leaf,g->next_active)&&read_exact(f,b,sizeof(b))&&!memcmp(b,g->next,sizeof(b));
}
