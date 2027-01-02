#include "../platform/dms_research_receipt.h"
#include <stdio.h>
#include <string.h>

/* Framed binary input from the independent Python oracle: uint16 length
   followed by bytes. No file writes or native observations. */
int main(void)
{
    unsigned char data[1024],out[DMS_RESEARCH_RECEIPT_SIZE],before[sizeof(DmsResearchReceipt)];
    DmsResearchReceipt r;
    DmsActivationReceipt legacy;
    DmsActivationReceiptV2 v2;
    DmsActivationReceiptV3 v3;
    DmsReceiptObject changed;
    DmsReceiptId dir;
    size_t n;
    int a,b,i,j,k,ok;
    for (;;) {
        a=getchar();
        if (a==EOF) return ferror(stdin)?1:0;
        b=getchar(); if (b==EOF) return 2;
        n=(size_t)a+256U*(size_t)b;
        if (n>sizeof(data)||fread(data,1,n,stdin)!=n) return 3;
        memset(&r,0xa5,sizeof(r)); memcpy(before,&r,sizeof(r));
        ok=dms_research_receipt_decode(data,n,&r);
        if (!ok) {
            if (memcmp(&r,before,sizeof(r))) return 4;
            puts("REJECT"); continue;
        }
        if (!dms_research_receipt_encode(&r,out,sizeof(out))||memcmp(out,data,sizeof(out))||
            dms_receipt_decode(data,n,&legacy)||dms_receipt_v2_decode(data,n,&v2)||
            dms_receipt_v3_decode(data,n,&v3)) return 5;
        /* All observation triples, with a matching basis/restore and
           with missing proof, changed basis, directory, restore or alias. */
        for (i=0;i<5;++i) for(j=0;j<5;++j) for(k=0;k<5;++k) {
            const DmsReceiptObject *restore=r.pair.operation==2U?&r.restore:NULL;
            DmsRecoveryObservation s=(DmsRecoveryObservation)i,
                bobs=(DmsRecoveryObservation)j,t=(DmsRecoveryObservation)k;
            printf("%d", (int)dms_research_receipt_classify(&r,&r.pair.directory,
                &r.basis,restore,1,s,bobs,t));
            changed=r.basis; changed.sha256[0]^=1U;
            dir=r.pair.directory; dir.low^=1UL;
            if (dms_research_receipt_classify(&r,&r.pair.directory,&r.basis,restore,0,s,bobs,t)!=DMS_REC_UNVERIFIED||
                dms_research_receipt_classify(&r,&r.pair.directory,&changed,restore,1,s,bobs,t)!=DMS_REC_UNVERIFIED||
                dms_research_receipt_classify(&r,&dir,&r.basis,restore,1,s,bobs,t)!=DMS_REC_UNVERIFIED||
                dms_research_receipt_classify(&r,&r.pair.directory,&r.basis,&changed,1,s,bobs,t)!=DMS_REC_UNVERIFIED||
                dms_research_receipt_classify(&r,&r.pair.directory,NULL,restore,1,s,bobs,t)!=DMS_REC_UNVERIFIED) return 6;
        }
        /* Encode refusal must not touch the destination. */
        r.mask=4U; memset(out,0xa5,sizeof(out));
        if (dms_research_receipt_encode(&r,out,sizeof(out))) return 7;
        for (i=0;i<(int)sizeof(out);++i) if (out[i]!=0xa5U) return 8;
        putchar('\n');
    }
}
