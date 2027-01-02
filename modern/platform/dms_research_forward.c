#include "dms_research_forward_internal.h"
#include <string.h>

int dms_research_forward_route(DmsRecoveryState state,int *from,int *to,DmsRecoveryState *next)
{
    if (!from||!to||from==to||!next) return 0;
    *from=*to=-1; *next=DMS_REC_UNVERIFIED;
    switch (state) {
    case DMS_REC_ORIGINAL_IN_SLOT:
        *from=DMS_REOPEN_SLOT; *to=DMS_REOPEN_BACKUP;
        *next=DMS_REC_ORIGINAL_IN_BACKUP; return 1;
    case DMS_REC_ORIGINAL_IN_BACKUP:
        *from=DMS_REOPEN_TEMP; *to=DMS_REOPEN_SLOT;
        *next=DMS_REC_STAGE_IN_SLOT; return 1;
    default: return 0;
    }
}

int dms_research_forward_expected(const DmsResearchObservationEvidence *before,
    DmsResearchObservationEvidence *after)
{
    int from,to;
    DmsRecoveryState next;
    if (!after||before==after) return 0;
    memset(after,0,sizeof(*after));
    if (!dms_research_observation_eligible(before)||
        !dms_research_forward_route(before->state,&from,&to,&next)||
        !(before->present_mask&(1U<<from))||(before->present_mask&(1U<<to))||
        before->observation[to]!=DMS_REC_ABSENT||
        before->observation[from]!=(before->state==DMS_REC_ORIGINAL_IN_SLOT?DMS_REC_ORIGINAL:DMS_REC_STAGE))
        return 0;
    /* This is a prediction, NOT a fresh observation. */
    *after=*before;
    after->object[to]=before->object[from];
    memset(&after->object[from],0,sizeof(after->object[from]));
    after->present_mask=(before->present_mask&~(1U<<from))|(1U<<to);
    after->observation[to]=before->observation[from];
    after->observation[from]=DMS_REC_ABSENT;
    if (before->original_index==from) after->original_index=to;
    if (before->stage_index==from) after->stage_index=to;
    after->state=next;
    return 1;
}
