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

#endif
