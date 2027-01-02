#include "dms_research_archive_internal.h"
#include <stdlib.h>
#include <string.h>

int dms_research_archive_choice(int active,int archive)
{
    if (active==1&&archive==0) return 1;
    if (active==0&&archive==1) return 2;
    return 0;
}
int dms_research_archive_expected(const DmsResearchObservationEvidence *before,
    const DmsResearchReceiptNames *n,const char *archive,DmsResearchObservationEvidence *after)
{
    const char *names[DMS_REOPEN_COUNT];
    unsigned i;
    if (!after||after==before) return 0;
    memset(after,0,sizeof(*after));
    if (!dms_research_archive_targets(n,archive)||!dms_research_observation_eligible(before)||
        before->state!=DMS_REC_STAGE_IN_SLOT) return 0;
    names[0]=n->original; names[1]=n->backup; names[2]=n->stage;
    names[3]=n->basis; names[4]=n->receipt; names[5]=n->restore?n->restore:"";
    for (i=0;i<DMS_REOPEN_COUNT;++i) if (strcmp(before->leaf[i],names[i])) return 0;
    *after=*before;
    memset(after->leaf[DMS_REOPEN_RECEIPT],0,sizeof(after->leaf[0]));
    strcpy(after->leaf[DMS_REOPEN_RECEIPT],archive);
    return 1;
}
struct DmsResearchArchiveOffer {
#ifdef _WIN32
    DmsResearchNativeObservation observation;
#else
    int unsupported;
#endif
};
static void init_report(DmsResearchArchiveReport *r)
{
    unsigned i;
    memset(r,0,sizeof(*r));
    r->observation.original_index=r->observation.stage_index=-1;
    for (i=0;i<3U;++i) r->observation.observation[i]=DMS_REC_UNKNOWN;
}
static int arguments(const char *dir,const DmsResearchReceiptNames *n,const char *archive,
    const DmsResearchReviewRequest *q)
{
    return dir&&q&&dms_research_archive_targets(n,archive)&&
        ((q->operation==DMS_RESEARCH_REVIEW_SAVE&&!n->restore&&q->count&&q->count<=2U)||
        (q->operation==DMS_RESEARCH_REVIEW_RESTORE&&n->restore&&!q->count));
}
DmsResearchArchiveStatus dms_research_archive_inspect(const char *dir,
    const DmsResearchReceiptNames *n,const char *archive,const DmsResearchReviewRequest *q,
    DmsResearchArchiveReport *r)
{
    if (!r) return DMS_ARCHIVE_ARGUMENT;
    init_report(r);
    if (!arguments(dir,n,archive,q)) return DMS_ARCHIVE_ARGUMENT;
#ifdef _WIN32
    r->status=dms_research_archive_capture_native(dir,n,archive,q,r,NULL);
#else
    r->status=DMS_ARCHIVE_UNSUPPORTED;
    r->observation.status=DMS_REOPEN_UNSUPPORTED;
#endif
    return r->status;
}
void dms_research_archive_discard(DmsResearchArchiveOffer **slot)
{
    if (!slot||!*slot) return;
    free(*slot);
    *slot=NULL;
}
DmsResearchArchiveStatus dms_research_archive_offer(const char *dir,
    const DmsResearchReceiptNames *n,const char *archive,const DmsResearchReviewRequest *q,
    DmsResearchArchiveOffer **slot,DmsResearchArchiveReport *r)
{
#ifdef _WIN32
    DmsResearchArchiveOffer *off;
#endif
    if (!r) return DMS_ARCHIVE_ARGUMENT;
    init_report(r);
    if (!arguments(dir,n,archive,q)||!slot||*slot) return DMS_ARCHIVE_ARGUMENT;
#ifdef _WIN32
    off=(DmsResearchArchiveOffer *)calloc(1,sizeof(*off));
    if (!off) return r->status=DMS_ARCHIVE_MEMORY_HELD;
    r->status=dms_research_archive_capture_native(dir,n,archive,q,r,&off->observation);
    if (r->status==DMS_ARCHIVE_ACTIVE_COMPLETE) {
        *slot=off;
        return r->status=DMS_ARCHIVE_OFFERED_ONLY;
    }
    free(off);
#else
    r->status=DMS_ARCHIVE_UNSUPPORTED;
    r->observation.status=DMS_REOPEN_UNSUPPORTED;
#endif
    return r->status;
}
DmsResearchArchiveStatus dms_research_archive_move(const char *dir,
    const DmsResearchReceiptNames *n,const char *archive,const DmsResearchReviewRequest *q,
    DmsResearchArchiveOffer **slot,DmsResearchArchiveReport *r)
{
    DmsResearchArchiveOffer *off;
    DmsResearchArchiveStatus status=DMS_ARCHIVE_ARGUMENT;
    if (r) init_report(r);
    if (!slot||!*slot) return status;
    off=*slot; *slot=NULL;
    if (!r||!arguments(dir,n,archive,q)) goto done;
#ifdef _WIN32
    status=dms_research_archive_move_native(dir,n,archive,q,&off->observation,r);
#else
    status=DMS_ARCHIVE_UNSUPPORTED;
    r->observation.status=DMS_REOPEN_UNSUPPORTED;
#endif
done:
    free(off);
    if (r) r->status=status;
    return status;
}
