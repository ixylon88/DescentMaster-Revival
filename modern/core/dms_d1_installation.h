#ifndef DMS_D1_INSTALLATION_H
#define DMS_D1_INSTALLATION_H

#include "dms_mission.h"
#include "dms_d1_validation.h"

typedef struct DmsD1InstallationReport {
    DmsD1ResolvedResources resources;
    int candidate_checked;
    DmsD1ValidationReport candidate;
} DmsD1InstallationReport;

/* Read-only diagnostic. Resolves from the saved mission/level and the
   caller's selected directory, then runs the integrated candidate.
   No alternate installation is consulted. Caller must ensure stable
   paths and contents for the entire operation. A successful association
   does not prove historical resource identity; pending remains ALL. */
DmsD1CandidateStatus dms_d1_validate_installation_candidate(const char *save_path,
    const char *game_dir, DmsD1InstallationReport *report);

typedef enum DmsD1ReviewContextMatch {
    DMS_D1_REVIEW_CONTEXT_UNCHECKED = 0,
    DMS_D1_REVIEW_CONTEXT_MATCH,
    DMS_D1_REVIEW_CONTEXT_MISMATCH
} DmsD1ReviewContextMatch;

typedef struct DmsD1InstallationReviewReport {
    DmsD1ReviewReport review;
    DmsD1ResolvedResources source_resources, staged_resources;
    int source_candidate_checked, staged_candidate_checked;
    DmsD1ReviewContextMatch context_match;
} DmsD1InstallationReviewReport;

/* Same four read-only phases as explicit-path review, but resolve the
   source and staged candidate independently within one directory.
   A changed selected path, mission target or level count is held.
   Matching paths/counts are NOT a proof of unchanged file bytes,
   historical provenance or distinct physical source/staged files.
   The caller must keep paths and contents stable and distinct.
   Both pending bits remain on every visited candidate; no write gate. */
DmsD1ReviewStatus dms_d1_review_installation_plan(const char *source,
    const char *game_dir, const DmsD1EditIntent *intent,
    const DmsBytePatch *bytes, unsigned int count,
    DmsD1InstallationReviewReport *report);
DmsD1ReviewStatus dms_d1_review_installation_staged(const char *source,
    const char *staged, const char *game_dir, const DmsD1EditIntent *intent,
    const DmsBytePatch *bytes, unsigned int count,
    DmsD1InstallationReviewReport *report);

/* Recovery-file research: validate both already selected, distinct
   candidates independently through the same read adapter. Save must
   preserve the resolved mission/level context; Restore may replace it
   with a different valid snapshot in the same selected installation.
   The operation below is a diagnostic input, not receipt evidence. */
typedef enum DmsD1PairOperation {
    DMS_D1_PAIR_SAVE = 1,
    DMS_D1_PAIR_RESTORE
} DmsD1PairOperation;

typedef enum DmsD1PairStatus {
    DMS_D1_PAIR_UNCHECKED = 0,
    DMS_D1_PAIR_INCOMPLETE,
    DMS_D1_PAIR_ARGUMENT,
    DMS_D1_PAIR_CANDIDATE_HELD,
    DMS_D1_PAIR_CONTEXT_HELD
} DmsD1PairStatus;

typedef struct DmsD1InstallationPairReport {
    DmsD1InstallationReport original, staged;
    DmsD1ReviewContextMatch context_match;
} DmsD1InstallationPairReport;

/* INCOMPLETE is never a full recovery validation or edit-integrity
   proof. No receipt identity or historical context is established.
   The adapter owns the physical distinctness and stability guarantees. */
DmsD1PairStatus dms_d1_validate_installation_pair_access(const char *original,
    const char *staged, const char *game_dir, DmsD1PairOperation operation,
    DmsD1InstallationPairReport *report, DmsReadAccess *access);

/* Adapter entry: the reader owns identity/stability guarantees. */
DmsD1ReviewStatus dms_d1_review_installation_access(const char *source,
    const char *staged, int with_output, const char *game_dir,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes,
    unsigned int count, DmsD1InstallationReviewReport *out, DmsReadAccess *access);

#endif
