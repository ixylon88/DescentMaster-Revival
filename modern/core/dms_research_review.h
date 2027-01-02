#ifndef DMS_RESEARCH_REVIEW_H
#define DMS_RESEARCH_REVIEW_H

#include "dms_research_edit.h"

#define DMS_RESEARCH_REVIEW_SAVE 1U
#define DMS_RESEARCH_REVIEW_RESTORE 2U

typedef struct DmsResearchFingerprint {
    unsigned long size;
    char sha256[65];
} DmsResearchFingerprint;

typedef struct DmsResearchReviewRequest {
    unsigned operation;
    unsigned count;
    DmsResearchEditRequest edit[2];
    /* Independently retained expectations from BEFORE preparation,
       never derived from the files being reviewed in this call. */
    DmsResearchFingerprint original, basis, restore;
} DmsResearchReviewRequest;

typedef struct DmsResearchReviewSnapshot {
    DmsResearchFingerprint original, basis, stage, restore;
    unsigned matched;
} DmsResearchReviewSnapshot;

typedef enum DmsResearchReviewStatus {
    DMS_REVIEW_ARGUMENT=0, DMS_REVIEW_BINDING_HELD,
    DMS_REVIEW_FINGERPRINT_HELD, DMS_REVIEW_ORIGINAL_HELD,
    DMS_REVIEW_INTENT_HELD, DMS_REVIEW_STAGE_HELD,
    DMS_REVIEW_RESTORE_HELD, DMS_REVIEW_MISMATCH,
    DMS_REVIEW_CHANGED, DMS_REVIEW_STREAMS_ONLY
} DmsResearchReviewStatus;

/* Full bounded stream digest (archive limit, or basis member limit).
   Does not validate format or supply an identity. Output unchanged on
   failure; start at zero and positions afterwards unspecified. */
int dms_research_fingerprint(FILE *file,int basis,DmsResearchFingerprint *out);
int dms_research_fingerprint_equal(const DmsResearchFingerprint *a,
    const DmsResearchFingerprint *b);

/* All streams distinct, binary, seekable, stable and held by the caller.
   Save compares all actual staged rows to a newly built independent plan.
   Restore independently validates both candidates and the distinct
   historical source, then compares full copy bytes. No file writes.
   Two full fingerprint passes bracket semantic review. Output unchanged
   on refusal; neither STREAMS_ONLY nor snapshot confers authorization. */
DmsResearchReviewStatus dms_research_review_streams(const DmsResearchReviewRequest *request,
    FILE *original,FILE *basis,FILE *stage,FILE *restore,DmsResearchReviewSnapshot *out);

#endif
