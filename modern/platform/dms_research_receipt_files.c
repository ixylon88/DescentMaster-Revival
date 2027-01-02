#include "dms_research_receipt_files.h"
#include <string.h>
#ifdef _WIN32
#include "dms_research_record_win32_internal.h"
#include "dms_fingerprint_win32.h"

/* One retained scope, fresh complete review, then metadata of these exact
   borrowed streams. Never re-open a payload by name to obtain identity. */
static DmsResearchReviewStatus bound(DmsResearchFiles *f,const char *dir,
    const DmsResearchReviewRequest *req,unsigned count,DmsResearchReviewSnapshot *s,
    DmsResearchReceiptBindings *b)
{
    FILE *streams[4]={NULL,NULL,NULL,NULL};
    DmsReceiptObject *objects[4];
    DmsResearchReviewStatus status=DMS_REVIEW_BINDING_HELD;
    unsigned i;
    memset(s,0,sizeof(*s)); memset(b,0,sizeof(*b));
    objects[0]=&b->original; objects[1]=&b->basis;
    objects[2]=&b->stage; objects[3]=&b->restore;
    for (i=0;i<count;++i) {
        streams[i]=dms_research_files_borrow(f,(DmsResearchFileRole)i);
        if (!streams[i]) goto done;
    }
    status=dms_research_review_streams(req,streams[0],streams[1],streams[2],streams[3],s);
    if (status==DMS_REVIEW_STREAMS_ONLY)
        for (i=0;i<count;++i)
            if (!dms_win32_stream_info(streams[i],objects[i])) status=DMS_REVIEW_BINDING_HELD;
done:
    for (i=0;i<count;++i)
        if (streams[i]&&!dms_research_files_release(f,streams[i])) status=DMS_REVIEW_BINDING_HELD;
    if (!dms_research_files_check(f)||!dms_research_files_directory_id(f,dir,&b->directory))
        status=DMS_REVIEW_BINDING_HELD;
    return status;
}
static DmsResearchRecordStatus record(const char *dir,const DmsResearchReceiptNames *names,
    const DmsResearchReviewRequest *req,DmsResearchRecordReport *report)
{
    DmsResearchPrepareReport scope;
    DmsResearchFiles *f;
    DmsResearchRecordWriter *writer=NULL;
    DmsResearchReviewSnapshot s;
    DmsResearchReceiptBindings b;
    DmsResearchReceipt r;
    unsigned char before[DMS_RESEARCH_RECEIPT_SIZE],after[DMS_RESEARCH_RECEIPT_SIZE];
    unsigned count=names->restore?4U:3U;
    DmsResearchRecordStatus status=DMS_RECORD_BINDING_HELD;
    memset(&scope,0,sizeof(scope));
    memset(&r,0,sizeof(r));
    f=dms_research_files_open_review(dir,names->original,names->basis,names->stage,names->restore,&scope);
    if (!f) { report->scope=scope.scope; return status; }
    if (!dms_research_record_absent(f,dir,names)) goto done;
    status=DMS_RECORD_REVIEW_HELD;
    report->review_status=bound(f,dir,req,count,&s,&b);
    if (report->review_status!=DMS_REVIEW_STREAMS_ONLY) goto done;
    status=DMS_RECORD_BUILD_HELD;
    if (!dms_research_receipt_build(names,req,&s,&b,&r)||
        !dms_research_receipt_encode(&r,before,sizeof(before))) goto done;
    writer=dms_research_record_begin(f,dir,names,&r,report);
    if (!writer) {
        status=report->receipt_created?DMS_RECORD_READBACK_HELD:DMS_RECORD_CREATE_HELD;
        goto done;
    }
    status=DMS_RECORD_CHANGED;
    report->review_status=bound(f,dir,req,count,&s,&b);
    if (report->review_status!=DMS_REVIEW_STREAMS_ONLY||
        !dms_research_receipt_build(names,req,&s,&b,&r)||
        !dms_research_receipt_encode(&r,after,sizeof(after))||
        memcmp(before,after,sizeof(before))||!dms_research_record_check(writer)) goto done;
    report->rechecked=1;
    status=DMS_RECORD_RECORDED_ONLY;
done:
    if (writer&&!dms_research_record_close(writer)) status=DMS_RECORD_CHANGED;
    if (!dms_research_files_finish(f)) status=DMS_RECORD_CHANGED;
    report->scope=scope.scope;
    return status;
}
#endif
DmsResearchRecordStatus dms_research_record_receipt(const char *directory,
    const DmsResearchReceiptNames *names,const DmsResearchReviewRequest *req,
    DmsResearchRecordReport *report)
{
    if (!report) return DMS_RECORD_ARGUMENT;
    memset(report,0,sizeof(*report));
    if (!directory||!req||!dms_research_active_receipt_targets(names)||
        (req->operation==DMS_RESEARCH_REVIEW_SAVE&&(names->restore||!req->count||req->count>2U))||
        (req->operation==DMS_RESEARCH_REVIEW_RESTORE&&(!names->restore||req->count))||
        (req->operation!=DMS_RESEARCH_REVIEW_SAVE&&req->operation!=DMS_RESEARCH_REVIEW_RESTORE))
        return DMS_RECORD_ARGUMENT;
#ifdef _WIN32
    report->status=record(directory,names,req,report);
#else
    report->status=DMS_RECORD_UNSUPPORTED;
#endif
    return report->status;
}
