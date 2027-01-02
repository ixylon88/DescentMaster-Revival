#include "dms_research_review_files.h"
#include "dms_research_files_internal.h"
#include <string.h>

DmsResearchReviewStatus dms_research_review_files(const char *directory,
    const char *original,const char *basis,const char *stage,const char *restore,
    const DmsResearchReviewRequest *req,DmsResearchReviewSnapshot *out,DmsReadScopeReport *scope)
{
    DmsResearchPrepareReport report;
    DmsResearchReviewSnapshot result;
    DmsResearchFiles *f;
    FILE *stream[4]={NULL,NULL,NULL,NULL};
    unsigned i,count=restore?4U:3U;
    DmsResearchReviewStatus status=DMS_REVIEW_BINDING_HELD;
    if (!scope) return DMS_REVIEW_ARGUMENT;
    memset(scope,0,sizeof(*scope));
    if (!req||!out||!directory||!original||!basis||!stage||
        (req->operation==DMS_RESEARCH_REVIEW_SAVE&&(restore||!req->count||req->count>2U))||
        (req->operation==DMS_RESEARCH_REVIEW_RESTORE&&(!restore||req->count))||
        (req->operation!=DMS_RESEARCH_REVIEW_SAVE&&req->operation!=DMS_RESEARCH_REVIEW_RESTORE))
        return DMS_REVIEW_ARGUMENT;
    memset(&report,0,sizeof(report));
    memset(&result,0,sizeof(result));
    f=dms_research_files_open_review(directory,original,basis,stage,restore,&report);
    if (!f) { *scope=report.scope; return status; }
    for (i=0;i<count;++i) {
        stream[i]=dms_research_files_borrow(f,(DmsResearchFileRole)i);
        if (!stream[i]) goto done;
    }
    status=dms_research_review_streams(req,stream[0],stream[1],stream[2],stream[3],&result);
done:
    for (i=0;i<count;++i)
        if (stream[i]&&!dms_research_files_release(f,stream[i])) status=DMS_REVIEW_BINDING_HELD;
    if (!dms_research_files_finish(f)) status=DMS_REVIEW_BINDING_HELD;
    *scope=report.scope;
    if (status==DMS_REVIEW_STREAMS_ONLY) *out=result;
    return status;
}
