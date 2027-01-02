#include "../platform/dms_research_reopen.h"
#include "../platform/dms_research_receipt_files.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fp(DmsResearchFingerprint *p,const char *size,const char *sha)
{
    char *end;
    p->size=strtoul(size,&end,10);
    if (*end||strlen(sha)!=64U) return 0;
    memcpy(p->sha256,sha,65U); return 1;
}
static void print_report(const DmsResearchReopenReport *r)
{
    printf("%d %d %d %d %d %d %d %d %u %d %u %u\n",(int)r->status,(int)r->state,
        (int)r->review_status,(int)r->observation[0],(int)r->observation[1],
        (int)r->observation[2],r->original_index,r->stage_index,r->matched,
        (int)r->scope.status,r->scope.opened,r->scope.missing);
}
static int route(void)
{
    DmsRecoveryObservation o[3];
    int i,j,k,old,stage,ok;
    for (i=0;i<5;++i) for (j=0;j<5;++j) for (k=0;k<5;++k) {
        o[0]=(DmsRecoveryObservation)i; o[1]=(DmsRecoveryObservation)j; o[2]=(DmsRecoveryObservation)k;
        old=stage=99;
        ok=dms_research_recovery_route(o,&old,&stage);
        printf("%d %d %d %d\n",ok,old,stage,(int)dms_activation_recovery_classify(ok,o[0],o[1],o[2]));
    }
    return 0;
}
static int streams(const char *dir,const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q,
    char **ids,DmsResearchReopenReport *report)
{
    DmsResearchRecoveryStreams f;
    const char *names[DMS_REOPEN_COUNT];
    char path[520];
    unsigned i,count=n->restore?6U:5U;
    long size;
    int ok=1;
    memset(&f,0,sizeof(f));
    f.directory.volume=9; f.directory.low=1;
    names[0]=n->original; names[1]=n->backup; names[2]=n->stage;
    names[3]=n->basis; names[4]=n->receipt; names[5]=n->restore;
    for (i=0;i<count;++i) {
        if (!strcmp(ids[i],"0")) continue;
        if (strlen(dir)+strlen(names[i])+2U>sizeof(path)) { ok=0; break; }
        strcpy(path,dir); strcat(path,"/"); strcat(path,names[i]);
        f.stream[i]=fopen(path,"rb");
        if (!f.stream[i]||fseek(f.stream[i],0L,SEEK_END)||(size=ftell(f.stream[i]))<0||
            fseek(f.stream[i],0L,SEEK_SET)) { ok=0; break; }
        f.metadata[i].id.volume=9;
        f.metadata[i].id.low=strtoul(ids[i],NULL,10);
        f.metadata[i].size_low=(unsigned long)size;
    }
    if (ok) dms_research_reopen_streams(n,q,&f,report);
    for (i=0;i<count;++i) if (f.stream[i]&&fclose(f.stream[i])) ok=0;
    return ok;
}
int main(int argc,char **argv)
{
    DmsResearchReceiptNames n;
    DmsResearchReviewRequest q;
    DmsResearchReopenReport report;
    DmsResearchRecordReport record;
    unsigned i;
    if (argc==2&&!strcmp(argv[1],"route")) return route();
    if (argc<17) return 1;
    memset(&q,0,sizeof(q)); memset(&report,0,sizeof(report));
    n.original="slot.zip"; n.basis="basis.tsv"; n.stage="next.tmp";
    n.backup="slot.bak"; n.receipt="record.d1rx"; n.restore=atoi(argv[3])?"history.zip":NULL;
    q.operation=n.restore?2U:1U; q.count=(unsigned)atoi(argv[4]);
    if (q.count>2U||argc!=17+(int)q.count*4||
        !fp(&q.original,argv[11],argv[12])||!fp(&q.basis,argv[13],argv[14])||
        !fp(&q.restore,argv[15],argv[16])) return 2;
    for (i=0;i<q.count;++i) {
        q.edit[i].key=argv[17+4U*i]; q.edit[i].type=argv[18+4U*i];
        q.edit[i].expected_old=argv[19+4U*i]; q.edit[i].new_value=argv[20+4U*i];
    }
    if (!strcmp(argv[1],"native")) dms_research_reopen_receipt(argv[2],&n,&q,&report);
    else if (!strcmp(argv[1],"record")) {
        dms_research_record_receipt(argv[2],&n,&q,&record);
        printf("%d %d %d %d %d %d\n",(int)record.status,(int)record.review_status,
            record.receipt_created,record.receipt_flushed,record.receipt_readback,record.rechecked);
        return 0;
    } else if (strcmp(argv[1],"streams")||!streams(argv[2],&n,&q,argv+5,&report)) return 3;
    print_report(&report); return 0;
}
