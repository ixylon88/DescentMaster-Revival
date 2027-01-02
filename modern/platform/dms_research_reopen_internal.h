#ifndef DMS_RESEARCH_REOPEN_INTERNAL_H
#define DMS_RESEARCH_REOPEN_INTERNAL_H
#include "dms_research_reopen.h"

/* In-memory witness, NEVER an authority or persistent wire format.
   An exact leaf observation is independent of its current role. Every
   present object (including the receipt itself) has a complete digest.
   No borrowed stream or path pointer escapes. */
typedef struct DmsResearchObservationEvidence {
    int valid;
    DmsReceiptId directory;
    char leaf[DMS_REOPEN_COUNT][DMS_RECEIPT_LEAF];
    unsigned present_mask;
    DmsReceiptObject object[DMS_REOPEN_COUNT];
    unsigned char wire[DMS_RESEARCH_RECEIPT_SIZE];
    DmsRecoveryState state;
    DmsRecoveryObservation observation[3];
    int original_index,stage_index;
    unsigned matched;
} DmsResearchObservationEvidence;

/* Same full examination as the public diagnostic. Evidence is cleared
   on refusal; on success it describes the held bytes only. The caller
   must independently establish native metadata, absence and closure. */
DmsResearchReopenStatus dms_research_capture_streams(const DmsResearchReceiptNames *names,
    const DmsResearchReviewRequest *request,const DmsResearchRecoveryStreams *streams,
    DmsResearchReopenReport *report,DmsResearchObservationEvidence *evidence);

/* Comparison of previously validated independent witnesses, not a way
   to validate fabricated observations or obtain a move authorization. */
int dms_research_confirmable_state(DmsRecoveryState state);
int dms_research_observation_eligible(const DmsResearchObservationEvidence *evidence);
int dms_research_same_observation(const DmsResearchObservationEvidence *a,
    const DmsResearchObservationEvidence *b);

#ifdef _WIN32
#include "dms_directory_chain_win32.h"
#include "dms_read_scope_stage_internal.h"
typedef struct DmsResearchNativeObservation {
    DmsResearchObservationEvidence contents;
    DmsDirectoryChainEvidence chain;
    DmsRecoveryScopeEvidence scope;
} DmsResearchNativeObservation;
/* Closes all native handles; only successful complete capture is exported. */
DmsResearchReopenStatus dms_research_capture_receipt(const char *directory,
    const DmsResearchReceiptNames *names,const DmsResearchReviewRequest *request,
    DmsResearchReopenReport *report,DmsResearchNativeObservation *evidence);
#endif
#endif
