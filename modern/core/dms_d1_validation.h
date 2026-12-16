#ifndef DMS_D1_VALIDATION_H
#define DMS_D1_VALIDATION_H

#include "dms_d1_position_policy.h"
#include "dms_d1_edit_integrity.h"
#include "dms_d1_effect_timing.h"

/* No caller-supplied boolean can waive these unfinished prerequisites. */
#define DMS_D1_PENDING_IDENTITY 1U
#define DMS_D1_PENDING_SEMANTICS 2U
#define DMS_D1_PENDING_ALL (DMS_D1_PENDING_IDENTITY | DMS_D1_PENDING_SEMANTICS)

typedef struct DmsD1ResourcePaths {
    const char *pig_path, *level_path, *level_entry;
} DmsD1ResourcePaths;

typedef enum DmsD1CandidateStatus {
    DMS_D1_CANDIDATE_UNCHECKED = 0,
    DMS_D1_CANDIDATE_INCOMPLETE,
    DMS_D1_CANDIDATE_FAILED,
    DMS_D1_CANDIDATE_SPATIAL_HOLD,
    DMS_D1_CANDIDATE_TIMING_HOLD
} DmsD1CandidateStatus;

typedef struct DmsD1ValidationReport {
    DmsD1CandidateStatus status;
    unsigned int pending;
    DmsD1StructureStatus structure_status;
    DmsD1StructureReport structure;
    DmsD1PositionReport positions;
    DmsD1LocationReport locations;
    DmsD1PositionDecision spatial;
    int timing_checked; /* successful prefix read, not a write permission */
    DmsD1TimingReport timing;
} DmsD1ValidationReport;

/* Read-only common candidate check for originals, staged files and
   Restore candidates. INCOMPLETE means existing checks passed, NOT
   authorization. Identity and remaining semantics are unresolved.
   Caller supplies independently matched resources and must keep all
   paths bound to stable, unchanged contents throughout each review. */
DmsD1CandidateStatus dms_d1_validate_candidate(const char *path,
    const DmsD1ResourcePaths *resources, DmsD1ValidationReport *report);

/* Opt-in research candidate with the combined resource pass and the
   same spatial/timing holds. Both pending identity/semantics bits
   remain set; existing edit review continues to use the prior pass
   until the stronger candidate has been validated in the game. */
DmsD1CandidateStatus dms_d1_validate_integrated_candidate(const char *path,
    const DmsD1ResourcePaths *resources, DmsD1ValidationReport *report);

typedef enum DmsD1ReviewStatus {
    DMS_D1_REVIEW_UNCHECKED = 0,
    DMS_D1_REVIEW_INCOMPLETE,
    DMS_D1_REVIEW_ARGUMENT,
    DMS_D1_REVIEW_SOURCE,
    DMS_D1_REVIEW_PLAN,
    DMS_D1_REVIEW_OUTPUT,
    DMS_D1_REVIEW_STAGED
} DmsD1ReviewStatus;

typedef struct DmsD1ReviewReport {
    DmsD1ValidationReport source, staged;
    int plan_checked, output_checked;
    DmsD1IntegrityStatus plan_status, output_status;
} DmsD1ReviewReport;

/* Run candidate validation before planning; after planning, review the
   actual plan against independent intent. The staged review repeats the
   source and plan checks, compares actual output bytes, then applies the
   very same candidate check to the staged path. Both are read-only.
   A staged path must be a distinct file (including aliases/hardlinks).
   Caller must guarantee stable path identity and contents, including
   resources, across all phases and eventual activation. No write gate. */
DmsD1ReviewStatus dms_d1_review_plan(const char *source,
    const DmsD1ResourcePaths *resources, const DmsD1EditIntent *intent,
    const DmsBytePatch *bytes, unsigned int count, DmsD1ReviewReport *report);
DmsD1ReviewStatus dms_d1_review_staged(const char *source, const char *staged,
    const DmsD1ResourcePaths *resources, const DmsD1EditIntent *intent,
    const DmsBytePatch *bytes, unsigned int count, DmsD1ReviewReport *report);

#endif
