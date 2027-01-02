#include "dms_research_receipt.h"
#include "dms_receipt_wire_internal.h"
#include <string.h>

#define CRC_OFFSET 580U
#define MAX_WORD 0xffffffffUL
#define RESOURCE_MAX 6553600UL

static int zero_bytes(const unsigned char *p, size_t n)
{
    while (n--) if (*p++) return 0;
    return 1;
}

static int zero_object(const DmsReceiptObject *o)
{
    return !o->id.volume && !o->id.high && !o->id.low &&
        !o->size_high && !o->size_low && zero_bytes(o->sha256, 32U);
}

static int leaf(const char *s)
{
    /* Match the stricter Research staging rule, including COM0/LPT0. */
    if (!dms_receipt_wire_valid_leaf(s)) return 0;
    if ((s[0]=='C'||s[0]=='c') && (s[1]=='O'||s[1]=='o') &&
        (s[2]=='M'||s[2]=='m') && s[3]=='0' && (!s[4]||s[4]=='.')) return 0;
    if ((s[0]=='L'||s[0]=='l') && (s[1]=='P'||s[1]=='p') &&
        (s[2]=='T'||s[2]=='t') && s[3]=='0' && (!s[4]||s[4]=='.')) return 0;
    return 1;
}

static int suffix(const char *s, const char *ext)
{
    size_t n = strlen(s);
    return n>4U && !strcmp(s+n-4U,ext);
}

static int distinct(const DmsResearchReceipt *r, const char *name,
                    const DmsReceiptObject *obj)
{
    unsigned i;
    const DmsActivationReceipt *p=&r->pair;
    if (!leaf(name)||!dms_receipt_wire_valid_object(obj)||
        !(obj->size_high||obj->size_low)||obj->id.volume!=p->directory.volume||
        dms_receipt_id_equal(&obj->id,&p->directory)||
        dms_receipt_id_equal(&obj->id,&p->original.id)||
        dms_receipt_id_equal(&obj->id,&p->stage.id)) return 0;
    for (i=0;i<3U;++i)
        if (dms_receipt_wire_name_equal(name,p->leaf[i])) return 0;
    return 1;
}

static int same_content(const DmsReceiptObject *a,const DmsReceiptObject *b)
{
    return a->size_high==b->size_high && a->size_low==b->size_low &&
        !memcmp(a->sha256,b->sha256,32U);
}

static int valid(const DmsResearchReceipt *r)
{
    unsigned i;
    const DmsActivationReceipt *p=&r->pair;
    if (!leaf(p->leaf[0])||!leaf(p->leaf[1])||!leaf(p->leaf[2])||
        !suffix(p->leaf[1],".bak")||!suffix(p->leaf[2],".tmp")||
        !(p->original.size_high||p->original.size_low)||
        !(p->stage.size_high||p->stage.size_low)||
        !distinct(r,r->basis_leaf,&r->basis)) return 0;
    if (p->operation==1U) {
        if (!r->mask||r->mask>3U||same_content(&p->original,&p->stage)||
            !zero_bytes((const unsigned char *)r->restore_leaf,DMS_RECEIPT_LEAF)||
            !zero_object(&r->restore)) return 0;
        for (i=0;i<2U;++i) {
            if (r->mask&(1U<<i)) {
                if (r->old_value[i]>MAX_WORD||r->new_value[i]>RESOURCE_MAX||
                    r->old_value[i]==r->new_value[i]) return 0;
            } else if (r->old_value[i]||r->new_value[i]) return 0;
        }
        return 1;
    }
    return p->operation==2U && !r->mask &&
        !r->old_value[0]&&!r->new_value[0]&&!r->old_value[1]&&!r->new_value[1]&&
        distinct(r,r->restore_leaf,&r->restore)&&
        !dms_receipt_wire_name_equal(r->basis_leaf,r->restore_leaf)&&
        !dms_receipt_id_equal(&r->basis.id,&r->restore.id)&&
        same_content(&r->restore,&p->stage);
}

int dms_research_receipt_encode(const DmsResearchReceipt *r,
                               unsigned char *out,size_t size)
{
    unsigned char wire[DMS_RESEARCH_RECEIPT_SIZE];
    if (!r||!out||size!=sizeof(wire)) return 0;
    memset(wire,0,sizeof(wire));
    if (!dms_receipt_encode(&r->pair,wire+8,DMS_RECEIPT_SIZE)||!valid(r)) return 0;
    memcpy(wire,"D1RX",4); wire[4]=1;
    memcpy(wire+328,r->basis_leaf,64U);
    dms_receipt_wire_put_object(wire+392,&r->basis);
    memcpy(wire+444,r->restore_leaf,64U);
    dms_receipt_wire_put_object(wire+508,&r->restore);
    dms_receipt_wire_put32(wire+560,r->mask);
    dms_receipt_wire_put32(wire+564,r->old_value[0]);
    dms_receipt_wire_put32(wire+568,r->new_value[0]);
    dms_receipt_wire_put32(wire+572,r->old_value[1]);
    dms_receipt_wire_put32(wire+576,r->new_value[1]);
    dms_receipt_wire_put32(wire+CRC_OFFSET,dms_receipt_wire_crc32(wire,CRC_OFFSET));
    memcpy(out,wire,sizeof(wire));
    return 1;
}

int dms_research_receipt_decode(const unsigned char *data,size_t size,
                               DmsResearchReceipt *r)
{
    DmsResearchReceipt d;
    unsigned long mask;
    if (!data||!r||size!=DMS_RESEARCH_RECEIPT_SIZE||memcmp(data,"D1RX",4)||
        data[4]!=1||data[5]||data[6]||data[7]||
        dms_receipt_wire_get32(data+CRC_OFFSET)!=dms_receipt_wire_crc32(data,CRC_OFFSET)) return 0;
    memset(&d,0,sizeof(d));
    if (!dms_receipt_decode(data+8,DMS_RECEIPT_SIZE,&d.pair)) return 0;
    memcpy(d.basis_leaf,data+328,64U);
    dms_receipt_wire_get_object(data+392,&d.basis);
    memcpy(d.restore_leaf,data+444,64U);
    dms_receipt_wire_get_object(data+508,&d.restore);
    mask=dms_receipt_wire_get32(data+560);
    if (mask>3UL) return 0;
    d.mask=(unsigned int)mask;
    d.old_value[0]=dms_receipt_wire_get32(data+564);
    d.new_value[0]=dms_receipt_wire_get32(data+568);
    d.old_value[1]=dms_receipt_wire_get32(data+572);
    d.new_value[1]=dms_receipt_wire_get32(data+576);
    if (!valid(&d)) return 0;
    *r=d;
    return 1;
}

DmsRecoveryState dms_research_receipt_classify(const DmsResearchReceipt *r,
    const DmsReceiptId *directory,const DmsReceiptObject *basis,
    const DmsReceiptObject *restore,int verified_semantics,
    DmsRecoveryObservation slot,DmsRecoveryObservation backup,
    DmsRecoveryObservation temporary)
{
    unsigned char wire[DMS_RESEARCH_RECEIPT_SIZE];
    int verified=verified_semantics==1 &&
        dms_research_receipt_encode(r,wire,sizeof(wire)) &&
        dms_receipt_id_equal(directory,&r->pair.directory) &&
        dms_receipt_object_equal(basis,&r->basis) &&
        (r->pair.operation==1U ? restore==NULL :
            dms_receipt_object_equal(restore,&r->restore));
    return dms_activation_recovery_classify(verified,slot,backup,temporary);
}
