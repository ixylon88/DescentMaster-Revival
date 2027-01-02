#ifndef DMS_RESEARCH_REOPEN_H
#define DMS_RESEARCH_REOPEN_H
#include "dms_research_receipt_bind.h"
#include "dms_read_scope.h"

/* Closed diagnostic only. The caller retains independent names and the
   pre-preparation request; never reconstruct either from the receipt. */
typedef enum DmsResearchReopenStatus {
    DMS_REOPEN_ARGUMENT=0,DMS_REOPEN_UNSUPPORTED,DMS_REOPEN_BINDING_HELD,
    DMS_REOPEN_RECEIPT_HELD,DMS_REOPEN_AUTHORITY_HELD,DMS_REOPEN_ROUTE_HELD,
    DMS_REOPEN_SEMANTICS_HELD,DMS_REOPEN_CHANGED,DMS_REOPEN_OBSERVED_ONLY
} DmsResearchReopenStatus;
typedef enum DmsResearchRecoveryRole {
    DMS_REOPEN_SLOT=0,DMS_REOPEN_BACKUP,DMS_REOPEN_TEMP,DMS_REOPEN_BASIS,
    DMS_REOPEN_RECEIPT,DMS_REOPEN_HISTORY,DMS_REOPEN_COUNT
} DmsResearchRecoveryRole;
typedef struct DmsResearchReopenReport {
    DmsResearchReopenStatus status;
    DmsRecoveryState state; /* UNVERIFIED on ANY refusal */
    DmsResearchReviewStatus review_status;
    DmsRecoveryObservation observation[3]; /* diagnostic, not authorization */
    int original_index,stage_index; /* -1 until unique routing */
    unsigned matched;
    DmsReceiptId receipt_identity;
    DmsReadScopeReport scope;
} DmsResearchReopenReport;

/* For portable examination of already-held exact streams. Null slot/
   backup/temp represents independently observed absence (never I/O error).
   Other streams are mandatory except history for Save. Native metadata
   is supplied by the holder; its SHA fields are ignored. Synthetic test
   IDs are NOT evidence of a native filesystem. */
typedef struct DmsResearchRecoveryStreams {
    FILE *stream[DMS_REOPEN_COUNT];
    DmsReceiptObject metadata[DMS_REOPEN_COUNT];
    DmsReceiptId directory;
} DmsResearchRecoveryStreams;

/* Route only if exactly one ORIGINAL and one STAGE are observed, all
   three observations are known. A route is NOT proof of semantics.
   Outputs remain -1 on refusal. */
int dms_research_recovery_route(const DmsRecoveryObservation observation[3],
    int *original_index,int *stage_index);

/* Portable full examination: exact receipt length/decode, bound native
   metadata, full fingerprints, identity-based role selection, independent
   semantic review and byte-identical receipt reconstruction, all present
   bytes rechecked. Only the holder can attest native binding stability. */
DmsResearchReopenStatus dms_research_reopen_streams(const DmsResearchReceiptNames *names,
    const DmsResearchReviewRequest *request,const DmsResearchRecoveryStreams *streams,
    DmsResearchReopenReport *report);

/* Win32 only: hold ancestry and all five/six leaves or observed absences
   in a strict read-only scope, then close after final checks. No DELETE,
   create, rename, recovery handoff or activation. Other OS: UNSUPPORTED. */
DmsResearchReopenStatus dms_research_reopen_receipt(const char *directory,
    const DmsResearchReceiptNames *names,const DmsResearchReviewRequest *request,
    DmsResearchReopenReport *report);
#endif
