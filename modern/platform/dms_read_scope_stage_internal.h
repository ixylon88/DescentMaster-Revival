#ifndef DMS_READ_SCOPE_STAGE_INTERNAL_H
#define DMS_READ_SCOPE_STAGE_INTERNAL_H

#include "dms_read_scope.h"

#ifdef _WIN32
/* Bounded metadata evidence for a second, separate read-only recovery
   observation. No FILE or native handle escapes the scope. Exact path,
   observed absence or held identity/size/timestamps/link count/attributes.
   Resource bytes are independently parsed again, not fully hashed. */
#define DMS_RECOVERY_SCOPE_MAX 13U
#define DMS_RECOVERY_SCOPE_PATH 260U
typedef struct DmsRecoveryScopeEntry {
    char path[DMS_RECOVERY_SCOPE_PATH];
    int present;
    unsigned long metadata[11];
} DmsRecoveryScopeEntry;
typedef struct DmsRecoveryScopeEvidence {
    unsigned int count;
    DmsRecoveryScopeEntry entry[DMS_RECOVERY_SCOPE_MAX];
} DmsRecoveryScopeEvidence;
int dms_read_scope_recovery_evidence(DmsReadScope *scope,
    DmsRecoveryScopeEvidence *evidence);
int dms_read_scope_same_recovery_evidence(const DmsRecoveryScopeEvidence *a,
    const DmsRecoveryScopeEvidence *b);
#endif

/* Native diagnostic staging internals; not a write/activation gate.
   Begin exclusively creates a new .tmp and reserves it in the scope.
   The returned writer is borrowed only for filling the new file.
   Call seal to flush/commit it and enable normal read borrows of that
   very same stream. Never fclose or release the writer via access.close.
   On failure finish still owns/closes any acquired stream, and leaves
   an existing/created path untouched (quarantine). */
FILE *dms_read_scope_stage_begin(DmsReadScope *scope, const char *path,
    int *created);
int dms_read_scope_stage_seal(DmsReadScope *scope, FILE *writer);

/* Experimental Win32 rotation acquisition only; never used by the DGSS
   diagnostic or editor. POSIX returns NULL: it cannot enforce the
   equivalent sharing contract. The designated original and the sole
   new stage acquire DELETE from their first native open, with sharing
   zero. Other resources retain ordinary read-only access.

   Handoff is terminal for parser borrows. It requires a stable scope,
   an idle designated original and a sealed stage; the returned streams
   remain owned by the scope. No validation or authorization is implied.
   The caller's directory/namespace contract is separate. Finish with
   the actually observed final names (or NULL on an uncertain outcome);
   never silently rebind the parser cache or delete an artifact. */
DmsReadScope *dms_read_scope_create_rotation(const char *original);

/* Windows-only experimental read-only receipt scope. Twelve bindings
   include the active receipt and the third save leaf, thirteen if
   with_restore_source is true (one independently selected source). All opened
   objects must be ordinary, single-link and not reparse leaves.
   Only FILE_NOT_FOUND is a miss. No stage creation, DELETE request or
   handoff. The caller separately pins and verifies the directory. */
DmsReadScope *dms_read_scope_create_recovery(int with_restore_source);
int dms_read_scope_rotation_handoff(DmsReadScope *scope, const char *stage,
    FILE **original_stream, FILE **stage_stream);
DmsReadScopeStatus dms_read_scope_rotation_finish(DmsReadScope *scope,
    const char *original_name, const char *stage_name, DmsReadScopeReport *report);

/* Receipt-only strict recovery scope, with DELETE and sharing zero on
   exactly the designated active receipt. No stage creation or game
   rotation. Handoff requires stable bindings; subsequent borrows may
   only use existing cache keys. After successful rename, finish
   verifies the new receipt name AND absence of the old active name
   while still holding every stream. On failed/no rename use ordinary
   finish. No rename or authorization is performed by the scope. */
DmsReadScope *dms_read_scope_create_archive(const char *receipt, int with_restore_source);
int dms_read_scope_archive_handoff(DmsReadScope *scope, FILE **receipt);
DmsReadScopeStatus dms_read_scope_archive_finish(DmsReadScope *scope,
    const char *archive_name, DmsReadScopeReport *report);

#endif
