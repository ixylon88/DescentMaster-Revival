#ifndef DMS_READ_SCOPE_STAGE_INTERNAL_H
#define DMS_READ_SCOPE_STAGE_INTERNAL_H

#include "dms_read_scope.h"
#include "dms_activation_sequence.h"

#ifdef _WIN32
/* Bounded metadata evidence for a second, separate read-only recovery
   observation. No FILE or native handle escapes the scope. Exact path,
   observed absence or held identity/size/timestamps/link count/attributes.
   This scope exports metadata only; the native offer adapter may
   separately fingerprint the exact cached resource streams. */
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
/* Same bounded metadata, but only for strict non-rotation preparation
   after exactly one designated Stage is sealed. No offer/handoff. */
int dms_read_scope_preparation_evidence(DmsReadScope *scope,
    DmsRecoveryScopeEvidence *evidence);
/* Strict activation only: one retained DELETE original and one sealed
   DELETE Stage. Before handoff only ORIGINAL_IN_SLOT is allowed; after
   handoff verify the actual mapped layout. Metadata keys/presence remain
   the original cache bindings, not current names. No handle exported. */
int dms_read_scope_activation_evidence(DmsReadScope *scope, DmsRecoveryState state,
    DmsRecoveryScopeEvidence *evidence);
/* Frozen single-operand return/archive after native rename only.
   Check actual occupied destination and vacated source; retain original
   cache keys and presence for resource enumeration. Same destination
   mode as move_check (1 cached absence, 0 uncached archive). No new opens. */
int dms_read_scope_recovery_move_evidence(DmsReadScope *scope,
    const char *moved_to, int into_cached_missing, DmsRecoveryScopeEvidence *evidence);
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

/* Copy a previously independently reviewed plan, or a validated Restore
   source with count=0, using the original held source and sealed writer.
   The caller must checkpoint and validate BEFORE calling this helper. */
int dms_read_scope_copy_stage(DmsReadScope *scope, const char *source, const char *stage,
    const DmsBytePatch *bytes, unsigned int count, int *created, int *retained);

/* Strict, non-rotating research scope; exactly three bindings, one
   designated .tmp. POSIX uses a borrowed retained directory descriptor and
   single-component keys (not AT_FDCWD); Win32 accepts the prepared full
   paths and -1, with the caller holding the checked directory chain.
   No recovery/rotation/DELETE capability. Caller owns the directory. */
DmsReadScope *dms_read_scope_create_research(const char *stage, int directory_fd);
/* Strict ordinary read-only review of three or four already existing
   files; no designated creation target and no write/DELETE capability. */
DmsReadScope *dms_read_scope_create_research_review(int directory_fd,int with_restore);

/* Strict Win32 preparation scope: same recovery capacity and ordinary
   read acquisition rules, plus one explicitly designated .tmp creation.
   No DELETE, rotation, recovery handoff or exported offer evidence.
   Sealed preparation metadata has its own explicit entry point. */
DmsReadScope *dms_read_scope_create_preparation(const char *stage, int with_restore_source);

/* Strict activation preparation: ONLY original and new Stage acquire
   DELETE from their first open/create. Handoff requires the cached
   missing backup. After handoff only cached borrows are allowed. The
   checkpoint accepts only the three exact layouts and preserves all
   other bindings. No move is performed by the scope. */
DmsReadScope *dms_read_scope_create_activation(const char *original, const char *stage,
    int with_restore_source);
int dms_read_scope_activation_handoff(DmsReadScope *scope, const char *backup,
    FILE **original_stream, FILE **stage_stream);
DmsReadScopeStatus dms_read_scope_activation_check(DmsReadScope *scope,
    DmsRecoveryState state);
DmsReadScopeStatus dms_read_scope_activation_finish(DmsReadScope *scope,
    DmsRecoveryState state, DmsReadScopeReport *report);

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

/* Single-operand strict recovery scope, with DELETE and sharing zero
   on the designated object (active receipt for archive, original in
   backup for gap return). No stage creation or game rotation.
   Handoff requires stable bindings; subsequent borrows may only use
   existing cache keys. After successful rename, finish binds the new
   leaf and checks absence of the vacated leaf while all streams remain
   held. into_cached_missing=1 requires a recorded missing destination
   (gap return), whose absence observation moves to the vacated name;
   0 requires an uncached destination (archive). On failed/no move use
   ordinary finish. No rename or authorization is performed here. */
DmsReadScope *dms_read_scope_create_recovery_move(const char *operand, int with_restore_source);
int dms_read_scope_recovery_move_handoff(DmsReadScope *scope, FILE **operand);
/* Nonclosing counterpart to Finish for repeated held observations. */
DmsReadScopeStatus dms_read_scope_recovery_move_check(DmsReadScope *scope,
    const char *destination, int into_cached_missing);
DmsReadScopeStatus dms_read_scope_recovery_move_finish(DmsReadScope *scope,
    const char *destination, int into_cached_missing, DmsReadScopeReport *report);

#endif
