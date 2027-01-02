#ifndef DMS_RESEARCH_CONFIRM_H
#define DMS_RESEARCH_CONFIRM_H
#include "dms_research_reopen.h"

/* Closed read-only observations, never a lease, permission or handoff. */
typedef enum DmsResearchConfirmStatus {
    DMS_CONFIRM_ARGUMENT=0,DMS_CONFIRM_UNSUPPORTED,DMS_CONFIRM_OBSERVATION_HELD,
    DMS_CONFIRM_STATE_HELD,DMS_CONFIRM_DIFFERENT,DMS_CONFIRM_MEMORY_HELD,
    DMS_CONFIRM_OFFERED_ONLY,DMS_CONFIRM_CONFIRMED_ONLY
} DmsResearchConfirmStatus;

/* Opaque, uniquely owned, process-local offer. Do not copy, serialize or
   keep aliases. No FILE/native handle is retained. */
typedef struct DmsResearchRecoveryOffer DmsResearchRecoveryOffer;
typedef struct DmsResearchConfirmReport {
    DmsResearchConfirmStatus status;
    DmsResearchReopenReport observation; /* diagnostic, not authority */
} DmsResearchConfirmReport;

/* Caller initializes *offer to NULL. Only three normal verified layouts
   yield an offer; foreign/inconsistent states remain held. Win32 only. */
DmsResearchConfirmStatus dms_research_recovery_offer(const char *directory,
    const DmsResearchReceiptNames *names,const DmsResearchReviewRequest *request,
    DmsResearchRecoveryOffer **offer,DmsResearchConfirmReport *report);

/* Caller explicitly selects the previously displayed state and supplies
   the same independent authority. Take a completely new observation.
   Any attempt consumes the uniquely owned offer (including refusal).
   CONFIRMED_ONLY is a closed diagnostic, never permission to move. */
DmsResearchConfirmStatus dms_research_recovery_confirm(const char *directory,
    const DmsResearchReceiptNames *names,const DmsResearchReviewRequest *request,
    DmsRecoveryState selected,DmsResearchRecoveryOffer **offer,DmsResearchConfirmReport *report);

/* Explicit cancellation; idempotent on a NULL slot. */
void dms_research_recovery_discard(DmsResearchRecoveryOffer **offer);
#endif
