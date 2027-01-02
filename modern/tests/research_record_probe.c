#include "../platform/dms_research_receipt_files.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include "../platform/dms_research_record_win32_internal.h"
#include "../platform/dms_fingerprint_win32.h"
#endif

static void metadata(DmsReceiptObject *o,unsigned long id,unsigned long size)
{
    o->id.volume=9; o->id.low=id; o->size_low=size;
}
static void fp(DmsResearchFingerprint *f,unsigned long size,char ch)
{
    f->size=size; memset(f->sha256,ch,64U); f->sha256[64]='\0';
}
static void print_report(DmsResearchRecordReport *r)
{
    printf("%d %d %d %d %d %d\n",(int)r->status,(int)r->review_status,
        r->receipt_created,r->receipt_flushed,r->receipt_readback,r->rechecked);
}
static void init(DmsResearchReceiptNames *n,DmsResearchReviewRequest *q,int restore)
{
    memset(q,0,sizeof(*q));
    n->original="slot.zip"; n->basis="basis.tsv"; n->stage="next.tmp";
    n->backup="slot.bak"; n->receipt="record.d1rx"; n->restore=restore?"history.zip":NULL;
    q->operation=restore?2U:1U; q->count=restore?0U:2U;
    q->edit[0].key="flight.pilot.energy"; q->edit[0].type="i32";
    q->edit[0].expected_old="-2147483648"; q->edit[0].new_value="6553600";
    q->edit[1].key="flight.pilot.shields"; q->edit[1].type="i32";
    q->edit[1].expected_old="2147483647"; q->edit[1].new_value="0";
}
static int model(const char *test)
{
    DmsResearchReceiptNames n;
    DmsResearchReviewRequest q;
    DmsResearchReviewSnapshot s;
    DmsResearchReceiptBindings b;
    DmsResearchReceipt r;
    DmsResearchEditRequest e;
    unsigned char before[sizeof(r)],wire[DMS_RESEARCH_RECEIPT_SIZE];
    unsigned i;
    int restore=!strncmp(test,"restore",7U);
    init(&n,&q,restore);
    memset(&s,0,sizeof(s)); memset(&b,0,sizeof(b));
    fp(&s.original,11,'a'); fp(&s.basis,12,'b'); fp(&s.stage,13,'c');
    q.original=s.original; q.basis=s.basis;
    b.directory.volume=9; b.directory.low=1;
    metadata(&b.original,2,11); metadata(&b.stage,3,13); metadata(&b.basis,4,12);
    s.matched=1;
    if (restore) { s.restore=s.stage; q.restore=s.restore; metadata(&b.restore,5,13); }
    if (!strcmp(test,"reverse")) { e=q.edit[0]; q.edit[0]=q.edit[1]; q.edit[1]=e; }
    else if (!strcmp(test,"one")) q.count=1;
    else if (!strcmp(test,"duplicate")) q.edit[1]=q.edit[0];
    else if (!strcmp(test,"key")) q.edit[0].key="other";
    else if (!strcmp(test,"type")) q.edit[0].type="u32";
    else if (!strcmp(test,"too-large")) q.edit[0].new_value="6553601";
    else if (!strcmp(test,"negative-new")) q.edit[0].new_value="-1";
    else if (!strcmp(test,"negative-overflow")) q.edit[0].expected_old="-2147483649";
    else if (!strcmp(test,"positive-overflow")) q.edit[0].expected_old="2147483648";
    else if (!strcmp(test,"leading-zero")) q.edit[0].new_value="01";
    else if (!strcmp(test,"negative-zero")) q.edit[0].expected_old="-0";
    else if (!strcmp(test,"noop")) q.edit[0].expected_old="6553600";
    else if (!strcmp(test,"stale")) q.original.sha256[0]='d';
    else if (!strcmp(test,"stale-basis")) q.basis.size++;
    else if (!strcmp(test,"hex")) q.original.sha256[0]=s.original.sha256[0]='Z';
    else if (!strcmp(test,"extent")) b.stage.size_low++;
    else if (!strcmp(test,"high")) b.stage.size_high++;
    else if (!strcmp(test,"zero")) s.matched=0;
    else if (!strcmp(test,"alias-id")) b.stage.id=b.original.id;
    else if (!strcmp(test,"alias-dir")) b.basis.id=b.directory;
    else if (!strcmp(test,"volume")) b.stage.id.volume++;
    else if (!strcmp(test,"stage-nochange")) { s.stage=s.original; b.stage.size_low=11; }
    else if (!strcmp(test,"receipt-alias")) n.original="RECORD.D1RX";
    else if (!strcmp(test,"backup-alias")) n.basis="SLOT.BAK";
    else if (!strcmp(test,"device")) n.receipt="COM0.d1rx";
    else if (!strcmp(test,"traversal")) n.receipt="../record.d1rx";
    else if (!strcmp(test,"suffix")) n.receipt="record.zip";
    else if (!strcmp(test,"backup-suffix")) n.backup="slot.zip2";
    else if (!strcmp(test,"restore-stale")) q.restore.sha256[0]='d';
    else if (!strcmp(test,"restore-wrong")) { s.restore.sha256[0]='d'; q.restore=s.restore; }
    else if (!strcmp(test,"restore-alias")) b.restore.id=b.stage.id;
    else if (!strcmp(test,"restore-intent")) q.count=1;
    else if (!strcmp(test,"restore-name")) n.restore="SLOT.ZIP";
    else if (!strcmp(test,"restore-missing")) n.restore=NULL;
    else if (!strcmp(test,"empty-intent")) q.count=0;
    else if (!strcmp(test,"not-reviewed")) s.matched=0;
    else if (!strcmp(test,"save-history")) n.restore="history.zip";
    memset(&r,0xa5,sizeof(r)); memcpy(before,&r,sizeof(r));
    if (!dms_research_receipt_build(&n,&q,&s,&b,&r)) {
        if (memcmp(before,&r,sizeof(r))) return 2;
        puts("REFUSED"); return 0;
    }
    if (!dms_research_receipt_encode(&r,wire,sizeof(wire))) return 3;
    for (i=0;i<sizeof(wire);++i) printf("%02x",(unsigned)wire[i]);
    putchar('\n'); return 0;
}
static int parse_fp(DmsResearchFingerprint *p,const char *size,const char *sha)
{
    char *end;
    p->size=strtoul(size,&end,10);
    if (*end||strlen(sha)!=64U) return 0;
    memcpy(p->sha256,sha,65U); return 1;
}
#ifdef _WIN32
/* Deliberately artificial low-level diagnostic, not semantic admission. */
static int writer(const char *dir,int restore)
{
    DmsResearchReceiptNames n;
    DmsResearchReviewRequest q;
    DmsResearchReviewSnapshot s;
    DmsResearchReceiptBindings b;
    DmsResearchReceipt r;
    DmsResearchPrepareReport scope;
    DmsResearchRecordReport report;
    DmsResearchFiles *f;
    DmsResearchRecordWriter *w=NULL;
    DmsResearchFingerprint *fps[4];
    DmsReceiptObject *objects[4];
    FILE *stream;
    unsigned i,count=restore?4U:3U;
    int ok=1;
    init(&n,&q,restore);
    memset(&s,0,sizeof(s)); memset(&b,0,sizeof(b)); memset(&r,0,sizeof(r));
    memset(&scope,0,sizeof(scope)); memset(&report,0,sizeof(report));
    fps[0]=&s.original; fps[1]=&s.basis; fps[2]=&s.stage; fps[3]=&s.restore;
    objects[0]=&b.original; objects[1]=&b.basis; objects[2]=&b.stage; objects[3]=&b.restore;
    f=dms_research_files_open_review(dir,n.original,n.basis,n.stage,n.restore,&scope);
    if (!f) { puts("0 0 0 0 0 0"); return 0; }
    for (i=0;i<count;++i) {
        stream=dms_research_files_borrow(f,(DmsResearchFileRole)i);
        if (!stream) { ok=0; break; }
        if (!dms_research_fingerprint(stream,i==1U,fps[i])||
            !dms_win32_stream_info(stream,objects[i])) ok=0;
        if (!dms_research_files_release(f,stream)) ok=0;
        if (!ok) break;
    }
    q.original=s.original; q.basis=s.basis; q.restore=s.restore; s.matched=1;
    if (ok&&dms_research_files_directory_id(f,dir,&b.directory)&&
        dms_research_receipt_build(&n,&q,&s,&b,&r))
        w=dms_research_record_begin(f,dir,&n,&r,&report);
    if (w) {
        report.rechecked=dms_research_record_check(w);
        if (!dms_research_record_close(w)) report.rechecked=0;
    }
    if (!dms_research_files_finish(f)) report.rechecked=0;
    report.status=report.rechecked?DMS_RECORD_RECORDED_ONLY:DMS_RECORD_BINDING_HELD;
    print_report(&report); return 0;
}
#endif
int main(int argc,char **argv)
{
    DmsResearchReceiptNames n;
    DmsResearchReviewRequest q;
    DmsResearchRecordReport report;
    unsigned i;
    if (argc==3&&!strcmp(argv[1],"model")) return model(argv[2]);
#ifdef _WIN32
    if (argc==4&&!strcmp(argv[1],"writer")) return writer(argv[2],atoi(argv[3]));
#endif
    if (argc<11||strcmp(argv[1],"record")) return 1;
    init(&n,&q,atoi(argv[3]));
    q.count=(unsigned)atoi(argv[4]);
    if (q.count>2U||argc!=11+(int)q.count*4||
        !parse_fp(&q.original,argv[5],argv[6])||!parse_fp(&q.basis,argv[7],argv[8])||
        !parse_fp(&q.restore,argv[9],argv[10])) return 2;
    for (i=0;i<q.count;++i) {
        q.edit[i].key=argv[11+4U*i]; q.edit[i].type=argv[12+4U*i];
        q.edit[i].expected_old=argv[13+4U*i]; q.edit[i].new_value=argv[14+4U*i];
    }
    dms_research_record_receipt(argv[2],&n,&q,&report);
    print_report(&report); return 0;
}
