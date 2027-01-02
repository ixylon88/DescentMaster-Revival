#include "dms_research_confirm.h"
#include "dms_research_forward_internal.h"
#include "dms_research_reopen_internal.h"
#include <stdlib.h>
#include <string.h>

int dms_research_confirmable_state(DmsRecoveryState s)
{
    return s==DMS_REC_ORIGINAL_IN_SLOT||s==DMS_REC_ORIGINAL_IN_BACKUP||s==DMS_REC_STAGE_IN_SLOT;
}

int dms_research_observation_eligible(const DmsResearchObservationEvidence *e)
{
    unsigned i,mask= (1U<<DMS_REOPEN_BASIS)|(1U<<DMS_REOPEN_RECEIPT);
    int old=-1,stage=-1;
    /* Internal evidence only. Do not accept a missing capture or an
       impossible state even if caller-provided structures compare equal. */
    if (!e||e->valid!=1||!e->matched||!dms_research_confirmable_state(e->state)||
        !dms_research_recovery_route(e->observation,&old,&stage)||
        old!=e->original_index||stage!=e->stage_index||
        dms_activation_recovery_classify(1,e->observation[0],e->observation[1],e->observation[2])!=e->state)
        return 0;
    for (i=0;i<DMS_REOPEN_COUNT;++i) if (!memchr(e->leaf[i],0,sizeof(e->leaf[i]))) return 0;
    for (i=0;i<3U;++i) if (e->observation[i]!=DMS_REC_ABSENT) mask|=1U<<i;
    if (e->leaf[DMS_REOPEN_HISTORY][0]) mask|=1U<<DMS_REOPEN_HISTORY;
    return mask==e->present_mask;
}

int dms_research_same_observation(const DmsResearchObservationEvidence *a,
    const DmsResearchObservationEvidence *b)
{
    unsigned i;
    if (a==b||!dms_research_observation_eligible(a)||!dms_research_observation_eligible(b)||a->state!=b->state||a->matched!=b->matched||
        a->present_mask!=b->present_mask||a->original_index!=b->original_index||
        a->stage_index!=b->stage_index||!dms_receipt_id_equal(&a->directory,&b->directory)||
        memcmp(a->wire,b->wire,sizeof(a->wire))) return 0;
    for (i=0;i<3U;++i) if (a->observation[i]!=b->observation[i]) return 0;
    for (i=0;i<DMS_REOPEN_COUNT;++i) {
        if (strcmp(a->leaf[i],b->leaf[i])) return 0;
        if ((a->present_mask&(1U<<i))&&!dms_receipt_object_equal(&a->object[i],&b->object[i])) return 0;
    }
    return 1;
}

struct DmsResearchRecoveryOffer {
#ifdef _WIN32
    DmsResearchNativeObservation observation;
#else
    int unsupported;
#endif
};

static void init_report(DmsResearchConfirmReport *r)
{
    unsigned i;
    memset(r,0,sizeof(*r));
    r->observation.original_index=r->observation.stage_index=-1;
    for (i=0;i<3U;++i) r->observation.observation[i]=DMS_REC_UNKNOWN;
}

void dms_research_recovery_discard(DmsResearchRecoveryOffer **slot)
{
    if (!slot||!*slot) return;
    free(*slot);
    *slot=NULL;
}

DmsResearchConfirmStatus dms_research_recovery_offer(const char *directory,
    const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q,
    DmsResearchRecoveryOffer **slot,DmsResearchConfirmReport *r)
{
#ifdef _WIN32
    DmsResearchRecoveryOffer *off;
#endif
    if (!r) return DMS_CONFIRM_ARGUMENT;
    init_report(r);
    if (!directory||!dms_research_active_receipt_targets(n)||!q||!slot||*slot) return DMS_CONFIRM_ARGUMENT;
#ifdef _WIN32
    off=(DmsResearchRecoveryOffer *)calloc(1,sizeof(*off));
    if (!off) return r->status=DMS_CONFIRM_MEMORY_HELD;
    if (dms_research_capture_receipt(directory,n,q,&r->observation,&off->observation)!=DMS_REOPEN_OBSERVED_ONLY)
        r->status=DMS_CONFIRM_OBSERVATION_HELD;
    else if (!dms_research_observation_eligible(&off->observation.contents))
        r->status=DMS_CONFIRM_STATE_HELD;
    else {
        *slot=off;
        return r->status=DMS_CONFIRM_OFFERED_ONLY;
    }
    free(off);
#else
    r->status=DMS_CONFIRM_UNSUPPORTED;
    r->observation.status=DMS_REOPEN_UNSUPPORTED;
#endif
    return r->status;
}

DmsResearchConfirmStatus dms_research_recovery_confirm(const char *directory,
    const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q,
    DmsRecoveryState selected,DmsResearchRecoveryOffer **slot,DmsResearchConfirmReport *r)
{
    DmsResearchRecoveryOffer *off;
    DmsResearchConfirmStatus result=DMS_CONFIRM_ARGUMENT;
#ifdef _WIN32
    DmsResearchNativeObservation *now=NULL;
#endif
    if (!slot||!*slot) { if (r) init_report(r); return result; }
    off=*slot;
    *slot=NULL; /* consume before checking ANY proposed confirmation */
    if (r) init_report(r);
    if (!r||!directory||!dms_research_active_receipt_targets(n)||!q) goto done;
#ifdef _WIN32
    if (!dms_research_confirmable_state(selected)||selected!=off->observation.contents.state) {
        result=DMS_CONFIRM_STATE_HELD;
        goto done;
    }
    now=(DmsResearchNativeObservation *)calloc(1,sizeof(*now));
    if (!now) { result=DMS_CONFIRM_MEMORY_HELD; goto done; }
    if (dms_research_capture_receipt(directory,n,q,&r->observation,now)!=DMS_REOPEN_OBSERVED_ONLY)
        result=DMS_CONFIRM_OBSERVATION_HELD;
    else if (!dms_research_same_observation(&off->observation.contents,&now->contents)||
        !dms_read_scope_same_recovery_evidence(&off->observation.scope,&now->scope)||
        !dms_directory_chain_same_evidence(&off->observation.chain,&now->chain))
        result=DMS_CONFIRM_DIFFERENT;
    else result=DMS_CONFIRM_CONFIRMED_ONLY;
#else
    (void)selected;
    result=DMS_CONFIRM_UNSUPPORTED;
    r->observation.status=DMS_REOPEN_UNSUPPORTED;
#endif
done:
#ifdef _WIN32
    free(now);
#endif
    free(off);
    if (r) r->status=result;
    return result;
}

DmsResearchForwardStatus dms_research_recovery_forward(const char *directory,
    const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q,
    DmsRecoveryState selected,DmsResearchRecoveryOffer **slot,DmsResearchForwardReport *r)
{
    DmsResearchRecoveryOffer *off;
    DmsResearchForwardStatus result=DMS_FORWARD_ARGUMENT;
    unsigned i;
#ifdef _WIN32
    int from,to;
    DmsRecoveryState next;
#endif
    if (r) {
        memset(r,0,sizeof(*r));
        r->before.original_index=r->before.stage_index=-1;
        r->after.original_index=r->after.stage_index=-1;
        for (i=0;i<3U;++i)
            r->before.observation[i]=r->after.observation[i]=DMS_REC_UNKNOWN;
    }
    if (!slot||!*slot) return result;
    off=*slot; *slot=NULL;
    if (!r||!directory||!dms_research_active_receipt_targets(n)||!q) goto done;
#ifdef _WIN32
    if (selected!=off->observation.contents.state||
        !dms_research_forward_route(selected,&from,&to,&next)) result=DMS_FORWARD_STATE_HELD;
    else result=dms_research_forward_native(directory,n,q,&off->observation,r);
#else
    (void)selected;
    result=DMS_FORWARD_UNSUPPORTED;
#endif
done:
    free(off);
    if (r) r->status=result;
    return result;
}
