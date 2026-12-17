#ifndef DMS_READ_SCOPE_H
#define DMS_READ_SCOPE_H

#include "../core/dms_d1_installation.h"

/* Native adapter for Linux (POSIX.1-2008) and modern Win32/MSVC.
   The portable format core does not depend on this adapter. */
typedef enum DmsReadScopeStatus {
    DMS_SCOPE_UNCHECKED = 0,
    DMS_SCOPE_STABLE_OBSERVED,
    DMS_SCOPE_ARGUMENT,
    DMS_SCOPE_IO,
    DMS_SCOPE_ALIAS,
    DMS_SCOPE_CHANGED,
    DMS_SCOPE_CAPACITY,
    DMS_SCOPE_BUSY
} DmsReadScopeStatus;

typedef struct DmsReadScopeReport {
    DmsReadScopeStatus status;
    unsigned int opened, missing, reused;
    /* Experimental terminal rotation: bit 0 original, bit 1 stage.
       Creation-time change observed only on a verified moved object. */
    unsigned int rotation_creation_changed;
} DmsReadScopeReport;

typedef struct DmsReadScope DmsReadScope;

/* One scope per operation, never a global. Each exact path is opened
   once for reading; misses are cached. Each acquired stream must be
   released before reuse. Distinct spellings of the same file are held.
   Finish rechecks every observed binding and metadata before closing.
   Stable-observed is NOT a proof of historical identity or a lease
   extending past finish. POSIX does not exclude other writers. */
DmsReadScope *dms_read_scope_create(void);
DmsReadAccess *dms_read_scope_access(DmsReadScope *scope);
/* Recheck without closing; a failed checkpoint is sticky. */
DmsReadScopeStatus dms_read_scope_check(DmsReadScope *scope);
DmsReadScopeStatus dms_read_scope_finish(DmsReadScope *scope, DmsReadScopeReport *report);

typedef struct DmsD1GuardedReviewReport {
    DmsReadScopeReport scope;
    DmsD1ReviewStatus review_status;
    DmsD1InstallationReviewReport review;
} DmsD1GuardedReviewReport;

/* A successful scope is required independently of review_status.
   This diagnostic neither writes nor activates a staged file. */
DmsReadScopeStatus dms_d1_guarded_review(const char *source,
    const char *staged, int with_output, const char *game_dir,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes,
    unsigned int count, DmsD1GuardedReviewReport *report);

typedef struct DmsD1GuardedPairReport {
    DmsReadScopeReport scope;
    DmsD1PairStatus pair_status;
    DmsD1InstallationPairReport pair;
} DmsD1GuardedPairReport;

/* Read-only recovery-candidate diagnostic. Acquire both files before
   interpreting either and reuse one scope for both and their resources.
   Finish closes all streams; no receipt or move authorization. An
   unstable scope invalidates the pair status, not the raw diagnostics. */
DmsReadScopeStatus dms_d1_guarded_recovery_pair(const char *original,
    const char *staged, const char *game_dir, DmsD1PairOperation operation,
    DmsD1GuardedPairReport *report);

/* Diagnostic-only preparation. A new .tmp file is created exclusively
   after the plan and a scope checkpoint pass. It is never activated.
   On failure an already created stage is quarantined in place; callers
   must not use it as a save. The stage writer is retained through
   review, and reused for read-only parsing after sealing. No permission
   persists after scope finish. */
typedef enum DmsD1PrepareStatus {
    DMS_D1_PREPARE_ARGUMENT = 0,
    DMS_D1_PREPARE_PLAN_HELD,
    DMS_D1_PREPARE_STAGE_IO,
    DMS_D1_PREPARE_STAGE_HELD,
    DMS_D1_PREPARE_SCOPE_HELD,
    DMS_D1_PREPARE_INCOMPLETE
} DmsD1PrepareStatus;

typedef struct DmsD1PrepareReport {
    DmsD1PrepareStatus status;
    DmsReadScopeReport scope;
    DmsD1ReviewStatus plan_status, staged_status;
    DmsD1InstallationReviewReport plan, staged;
    int stage_created;
    int stage_retained; /* flushed/sealed on the original open stream */
} DmsD1PrepareReport;

DmsD1PrepareStatus dms_d1_prepare_guarded_stage(const char *source,
    const char *stage, const char *game_dir, const DmsD1EditIntent *intent,
    const DmsBytePatch *bytes, unsigned int count, DmsD1PrepareReport *report);

#endif
