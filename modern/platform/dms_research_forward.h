#ifndef DMS_RESEARCH_FORWARD_H
#define DMS_RESEARCH_FORWARD_H
#include "dms_research_confirm.h"

/* One expressly selected, forward-only native step. Retains the receipt,
   basis, optional history and both payload identities. Never retries,
   rolls back, replaces, archives, creates or deletes a file. */
typedef enum DmsResearchForwardStatus {
    DMS_FORWARD_ARGUMENT=0,DMS_FORWARD_UNSUPPORTED,DMS_FORWARD_STATE_HELD,
    DMS_FORWARD_OBSERVATION_HELD,DMS_FORWARD_DIFFERENT,DMS_FORWARD_MEMORY_HELD,
    DMS_FORWARD_RECOVERY_REQUIRED,DMS_FORWARD_MOVED_ONLY
} DmsResearchForwardStatus;
typedef struct DmsResearchForwardReport {
    DmsResearchForwardStatus status;
    DmsResearchReopenReport before,after;
    DmsReadScopeReport scope;
    unsigned long native_error;
    int attempted,native_succeeded;
} DmsResearchForwardReport;

/* Consume the process-local offer before validation. Only ORIGINAL_IN_SLOT
   (slot -> backup) or ORIGINAL_IN_BACKUP (temp -> slot) may be selected.
   Reacquire with DELETE exclusively on the single intended operand.
   Compare the complete fresh held observation with the displayed one.
   On successful no-replace rename re-examine the remapped held streams
   and all bindings before closing. MOVED_ONLY describes the one observed
   step, NOT a durable commit or authority for the next step. Any uncertain
   attempted move requires a NEW observation; never retry implicitly. */
DmsResearchForwardStatus dms_research_recovery_forward(const char *directory,
    const DmsResearchReceiptNames *names,const DmsResearchReviewRequest *request,
    DmsRecoveryState selected,DmsResearchRecoveryOffer **offer,DmsResearchForwardReport *report);
#endif
