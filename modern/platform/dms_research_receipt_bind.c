#include "dms_research_receipt_bind.h"
#include "dms_receipt_wire_internal.h"
#include <string.h>

static int copy_leaf(char out[DMS_RECEIPT_LEAF],const char *name)
{
    size_t n;
    if (!name||(n=strlen(name))>=DMS_RECEIPT_LEAF) return 0;
    memset(out,0,DMS_RECEIPT_LEAF);
    memcpy(out,name,n);
    if (!dms_receipt_wire_valid_leaf(out)) return 0;
    /* The stricter Research namespace also rejects COM0/LPT0. */
    if (out[3]=='0'&&(!out[4]||out[4]=='.')&&
        (((out[0]=='C'||out[0]=='c')&&(out[1]=='O'||out[1]=='o')&&(out[2]=='M'||out[2]=='m'))||
         ((out[0]=='L'||out[0]=='l')&&(out[1]=='P'||out[1]=='p')&&(out[2]=='T'||out[2]=='t')))) return 0;
    return 1;
}
static int suffix(const char *s,const char *end)
{
    size_t n=strlen(s),m=strlen(end);
    return n>m&&!strcmp(s+n-m,end);
}
int dms_research_receipt_targets(const DmsResearchReceiptNames *n)
{
    char leaf[6][DMS_RECEIPT_LEAF];
    const char *names[6];
    unsigned i,j;
    if (!n) return 0;
    names[0]=n->original; names[1]=n->basis; names[2]=n->stage;
    names[3]=n->backup; names[4]=n->receipt; names[5]=n->restore;
    for (i=0;i<(n->restore?6U:5U);++i) {
        if (!copy_leaf(leaf[i],names[i])) return 0;
        for (j=0;j<i;++j) if (dms_receipt_wire_name_equal(leaf[i],leaf[j])) return 0;
    }
    return suffix(n->stage,".tmp")&&suffix(n->backup,".bak")&&suffix(n->receipt,".d1rx");
}
/* The archived suffix is reserved from active recording and offers,
   even under the conservative ASCII fold rule. Read-only reconstruction
   still accepts a valid archived leaf via the structural target check. */
int dms_research_active_receipt_targets(const DmsResearchReceiptNames *n)
{
    size_t len,ending=strlen(".archived.d1rx");
    if (!dms_research_receipt_targets(n)) return 0;
    len=strlen(n->receipt);
    return len<ending||!dms_receipt_wire_name_equal(n->receipt+len-ending,".archived.d1rx");
}
int dms_research_archive_targets(const DmsResearchReceiptNames *n,const char *archive)
{
    DmsResearchReceiptNames other;
    if (!dms_research_active_receipt_targets(n)||!archive||!suffix(archive,".archived.d1rx")||
        dms_receipt_wire_name_equal(n->receipt,archive)) return 0;
    other=*n; other.receipt=archive;
    return dms_research_receipt_targets(&other);
}
static int nibble(char ch)
{
    if (ch>='0'&&ch<='9') return ch-'0';
    if (ch>='a'&&ch<='f') return ch-'a'+10;
    return -1;
}
int dms_research_receipt_object(const DmsReceiptObject *meta,const DmsResearchFingerprint *fp,
                  unsigned long limit,DmsReceiptObject *out)
{
    DmsReceiptObject result;
    unsigned i;
    int a,b;
    if (!meta||!fp||!out||fp->size>limit||meta->size_high||meta->size_low!=fp->size||
        fp->sha256[64]) return 0;
    result=*meta;
    for (i=0;i<32U;++i) {
        a=nibble(fp->sha256[i*2U]); b=nibble(fp->sha256[i*2U+1U]);
        if (a<0||b<0) return 0;
        result.sha256[i]=(unsigned char)(a*16+b);
    }
    *out=result;
    return 1;
}
/* Canonical decimal signed i32 => wire word; no signed overflow or
   platform-dependent strtol behavior at INT32_MIN. */
static int word(const char *s,int allow_negative,unsigned long *out)
{
    unsigned long v=0,limit;
    unsigned digit;
    int neg=0;
    if (!s||!*s) return 0;
    if (*s=='-') { neg=1; ++s; }
    if (!*s||(neg&&!allow_negative)||(*s=='0'&&(s[1]||neg))) return 0;
    limit=neg?2147483648UL:2147483647UL;
    while (*s) {
        if (*s<'0'||*s>'9') return 0;
        digit=(unsigned)(*s++-'0');
        if (v>(limit-digit)/10UL) return 0;
        v=v*10UL+digit;
    }
    *out=neg?((0UL-v)&0xffffffffUL):v;
    return 1;
}
int dms_research_receipt_build(const DmsResearchReceiptNames *n,
    const DmsResearchReviewRequest *req,const DmsResearchReviewSnapshot *s,
    const DmsResearchReceiptBindings *b,DmsResearchReceipt *out)
{
    DmsResearchReceipt r;
    unsigned char wire[DMS_RESEARCH_RECEIPT_SIZE];
    unsigned i,index,mask;
    const DmsResearchEditRequest *e;
    if (!req||!s||!b||!out||!dms_research_receipt_targets(n)||!s->matched||
        !dms_research_fingerprint_equal(&req->original,&s->original)||
        !dms_research_fingerprint_equal(&req->basis,&s->basis)) return 0;
    memset(&r,0,sizeof(r));
    r.pair.operation=req->operation;
    r.pair.directory=b->directory;
    if (!copy_leaf(r.pair.leaf[0],n->original)||!copy_leaf(r.pair.leaf[1],n->backup)||
        !copy_leaf(r.pair.leaf[2],n->stage)||!copy_leaf(r.basis_leaf,n->basis)||
        !dms_research_receipt_object(&b->original,&s->original,524288UL,&r.pair.original)||
        !dms_research_receipt_object(&b->basis,&s->basis,262144UL,&r.basis)||
        !dms_research_receipt_object(&b->stage,&s->stage,524288UL,&r.pair.stage)) return 0;
    if (req->operation==DMS_RESEARCH_REVIEW_SAVE) {
        if (n->restore||!req->count||req->count>2U) return 0;
        for (i=0;i<req->count;++i) {
            e=&req->edit[i];
            if (!e->key||!e->type||strcmp(e->type,"i32")) return 0;
            if (!strcmp(e->key,"flight.pilot.energy")) index=0U;
            else if (!strcmp(e->key,"flight.pilot.shields")) index=1U;
            else return 0;
            mask=1U<<index;
            if ((r.mask&mask)||!word(e->expected_old,1,&r.old_value[index])||
                !word(e->new_value,0,&r.new_value[index])) return 0;
            r.mask|=mask;
        }
    } else if (req->operation==DMS_RESEARCH_REVIEW_RESTORE) {
        if (!n->restore||req->count||
            !dms_research_fingerprint_equal(&req->restore,&s->restore)||
            !dms_research_fingerprint_equal(&s->restore,&s->stage)||
            !copy_leaf(r.restore_leaf,n->restore)||
            !dms_research_receipt_object(&b->restore,&s->restore,524288UL,&r.restore)) return 0;
    } else return 0;
    if (!dms_research_receipt_encode(&r,wire,sizeof(wire))) return 0;
    *out=r;
    return 1;
}
