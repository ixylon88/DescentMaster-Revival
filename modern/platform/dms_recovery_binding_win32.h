#ifndef DMS_RECOVERY_BINDING_WIN32_H
#define DMS_RECOVERY_BINDING_WIN32_H

#include "dms_read_scope.h"
#include "dms_recovery_archive.h"

/* Modern Win32 diagnostic only. The bound read statuses do not grant
   permission to edit, rotate or archive. Dedicated execution APIs
   below perform narrowly scoped moves after fresh validation. */
typedef enum DmsBoundRecoveryStatus {
    DMS_BOUND_ARGUMENT = 0,
    DMS_BOUND_DISCOVERY_HELD,
    DMS_BOUND_NAMESPACE_HELD,
    DMS_BOUND_SCOPE_HELD,
    DMS_BOUND_EVIDENCE_HELD,
    DMS_BOUND_PAIR_HELD,
    DMS_BOUND_INCOMPLETE,
    DMS_BOUND_EDIT_HELD,
    DMS_BOUND_RESTORE_HELD,
    DMS_BOUND_ARCHIVE_HELD, /* eligible pair but no terminal archive offer */
    DMS_BOUND_RESOURCE_HELD /* V3 persistent resource evidence did not match */
} DmsBoundRecoveryStatus;

typedef struct DmsBoundRecoveryReport {
    DmsBoundRecoveryStatus status;
    DmsRecoveryDiscovery discovery;
    DmsRecoveryState state;
    DmsRecoveryPairSelection selection;
    DmsD1PairStatus pair_status;
    DmsD1InstallationPairReport pair;
    DmsReadScopeReport scope;
    int evidence_matched; /* exact reobservation during the same scope */
    int edit_required, edit_checked;
    DmsD1IntegrityStatus edit_status; /* raw result; only final status is authoritative */
    int restore_required, restore_checked, restore_reobserved;
    DmsD1IntegrityStatus restore_status;
    int restore_record_matched; /* schema 2/3: parent and full source fingerprint */
    int resources_checked, resources_matched; /* V3 current manifest comparison */
    unsigned int resource_count; /* fresh canonical set, including absent probes */
} DmsBoundRecoveryReport;

/* Explicit local save and game directories. Derive operation and roles
   from the active receipt; independently validate both recorded files
   using the very FILE streams used for their SHA-256 fingerprints.
   Reobserve receipt and hashes after parsing; finish checks bindings
   and closes all streams. No lease after return or UI confirmation. */
DmsBoundRecoveryStatus dms_d1_bound_recovery(const char *save_dir,
    const char *game_dir, DmsBoundRecoveryReport *report);

/* Save-only stronger observation. An externally supplied independent,
   stable edit intent is mandatory; never derive it from the receipt,
   staged bytes or a patch plan. Verify the complete actual output on
   the same held streams. A matching intent does not establish that it
   was the historical intent, nor waive the pending bits. Restore has
   a different source-copy contract and is held by this entry point. */
DmsBoundRecoveryStatus dms_d1_bound_save_recovery(const char *save_dir,
    const char *game_dir, const DmsD1EditIntent *intent,
    DmsBoundRecoveryReport *report);

/* Restore-only stronger observation. Source must be a separately selected
   ordinary single-link object, distinct from O/S and active receipt.
   Compare full bytes with held Stage, reobserve source fingerprint and
   parent directory binding before release. No historical selection proof,
   UI confirmation, write gate, or new receipt format. */
DmsBoundRecoveryStatus dms_d1_bound_restore_recovery(const char *save_dir,
    const char *game_dir, const char *backup_source,
    DmsBoundRecoveryReport *report);


/* Explicit schema 2 only. Save uses the persisted edit intent and rejects
   a source locator; Restore requires an explicit locator matching the
   recorded parent and source fingerprint, then exact byte comparison.
   No rename, archive, confirmation or write authorization. */
DmsBoundRecoveryStatus dms_d1_bound_v2_recovery(const char *save_dir,
    const char *game_dir, const char *backup_source,
    DmsBoundRecoveryReport *report);


/* Explicit schema 3 read-only recovery, including fresh independent
   resource resolution and full persistent manifest comparison. No offer,
   no move and no fallback. INCOMPLETE still has both pending bits. */
DmsBoundRecoveryStatus dms_d1_bound_v3_recovery(const char *save_dir,
    const char *game_dir, const char *backup_source,
    DmsBoundRecoveryReport *report);

/* Opaque ephemeral evidence, not a capability. Only an independently
   validated V2 gap (O in backup, empty slot, S at stage) yields an offer.
   No file handle remains held after return. The caller owns the snapshot. */
typedef struct DmsBoundV2Offer DmsBoundV2Offer;
DmsBoundV2Offer *dms_d1_bound_v2_offer(const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundRecoveryReport *report);
void dms_d1_bound_v2_discard(DmsBoundV2Offer *offer);

/* Consumes *shown and clears it, even on Cancel, invalid choice or hold.
   Cancel / unavailable never acquire files. A Return Original choice
   triggers independent fresh acquisition and validation against shown
   evidence. MATCHED remains INCOMPLETE; no move, lease, or write gate. */
DmsRecoveryConfirmation dms_d1_bound_v2_confirm(DmsBoundV2Offer **shown,
    DmsRecoveryChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundRecoveryReport *report);

/* Separate V3 opaque gap offer, only after full independent receipt,
   intent and persistent resource-manifest validation. The held scope
   is released before returning; no lease or archive. The separate
   explicit V3 return API below reacquires fresh held evidence. */
typedef struct DmsBoundV3Offer DmsBoundV3Offer;
DmsBoundV3Offer *dms_d1_bound_v3_offer(const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundRecoveryReport *report);
void dms_d1_bound_v3_discard(DmsBoundV3Offer *offer);

/* Same consuming choice contract as V2. Fresh V3 manifest comparison
   and exact shown receipt, roles and volatile scope metadata must all
   match. MATCHED remains INCOMPLETE (pending 3/3), not a write gate. */
DmsRecoveryConfirmation dms_d1_bound_v3_confirm(DmsBoundV3Offer **shown,
    DmsRecoveryChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundRecoveryReport *report);

/* Separate read-only terminal-state offer. The caller chooses one archive
   number, never a directory scan or an automatic retry. A non-NULL offer
   is owned by the caller and its exact disposition is returned in kind. */
typedef struct DmsBoundV2ArchiveOffer DmsBoundV2ArchiveOffer;
DmsBoundV2ArchiveOffer *dms_d1_bound_v2_archive_offer(const char *save_dir,
    const char *game_dir, const char *backup_source, unsigned int number,
    DmsArchiveOffer *kind, DmsBoundRecoveryReport *report);
void dms_d1_bound_v2_archive_discard(DmsBoundV2ArchiveOffer *offer);

/* Consumes the offer; Cancel and an incompatible choice perform no I/O.
   MATCHED means the exact selected archive destination is still absent
   and the full independent bound evidence matched. No rename or lease. */
DmsRecoveryConfirmation dms_d1_bound_v2_archive_confirm(DmsBoundV2ArchiveOffer **shown,
    DmsArchiveChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundRecoveryReport *report);

/* Separate schema-3 terminal offer. Both observations must independently
   match the persistent resource manifest and the exact selected archive
   destination; all handles are released. No rename or lease. */
typedef struct DmsBoundV3ArchiveOffer DmsBoundV3ArchiveOffer;
DmsBoundV3ArchiveOffer *dms_d1_bound_v3_archive_offer(const char *save_dir,
    const char *game_dir, const char *backup_source, unsigned int number,
    DmsArchiveOffer *kind, DmsBoundRecoveryReport *report);
void dms_d1_bound_v3_archive_discard(DmsBoundV3ArchiveOffer *offer);
DmsRecoveryConfirmation dms_d1_bound_v3_archive_confirm(DmsBoundV3ArchiveOffer **shown,
    DmsArchiveChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundRecoveryReport *report);

/* Distinguish a declined/obsolete proposal from an attempted mutation
   and an observed completion. UNVERIFIED means do not retry or roll
   back: the observed namespace no longer establishes the outcome. */
typedef enum DmsBoundMoveStatus {
    DMS_BOUND_MOVE_CANCELLED = 0,
    DMS_BOUND_MOVE_UNAVAILABLE,
    DMS_BOUND_MOVE_STALE,
    DMS_BOUND_MOVE_COMPLETED,
    DMS_BOUND_MOVE_REFUSED,
    DMS_BOUND_MOVE_UNVERIFIED
} DmsBoundMoveStatus;

typedef struct DmsBoundMoveReport {
    DmsBoundRecoveryReport recovery; /* pre-move state and validation */
    DmsBoundMoveStatus status;
    int attempted, renamed; /* native API called / reported success */
    unsigned long win32_error;
    DmsRecoveryState final_state; /* established only on COMPLETED */
    int resources_after_checked, resources_after_matched; /* V3 single moves */
    unsigned int resources_after_count;
} DmsBoundMoveReport;

/* Preserve the archive API's previous names; both single-move paths
   have identical result semantics. */
typedef DmsBoundMoveStatus DmsBoundArchiveMoveStatus;
typedef DmsBoundMoveReport DmsBoundArchiveMoveReport;
#define DMS_ARCHIVE_MOVE_CANCELLED DMS_BOUND_MOVE_CANCELLED
#define DMS_ARCHIVE_MOVE_UNAVAILABLE DMS_BOUND_MOVE_UNAVAILABLE
#define DMS_ARCHIVE_MOVE_STALE DMS_BOUND_MOVE_STALE
#define DMS_ARCHIVE_MOVE_COMPLETED DMS_BOUND_MOVE_COMPLETED
#define DMS_ARCHIVE_MOVE_REFUSED DMS_BOUND_MOVE_REFUSED
#define DMS_ARCHIVE_MOVE_UNVERIFIED DMS_BOUND_MOVE_UNVERIFIED

/* The choice consumes the offer. Only a fresh matching terminal
   observation may trigger a single no-replace rename of DMSRCV.BIN.
   Hold all validated objects and dependencies through the operation
   and final binding checks; no game-file mutation, retry or fallback.
   COMPLETED is an observed archive, not a fully validated save or a
   lease/durability guarantee. */
DmsBoundArchiveMoveStatus dms_d1_bound_v2_archive_execute(DmsBoundV2ArchiveOffer **shown,
    DmsArchiveChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundArchiveMoveReport *report);

/* V3-only archive move: the active receipt is the sole DELETE operand.
   Same explicit no-replace move with full persistent manifest checks
   before and after native success. All save roles remain untouched. */
DmsBoundArchiveMoveStatus dms_d1_bound_v3_archive_execute(DmsBoundV3ArchiveOffer **shown,
    DmsArchiveChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundArchiveMoveReport *report);

/* Consumes a previously issued gap offer. Matching Return Original
   triggers fresh independent validation while holding the original
   in backup with DELETE. Exactly one no-replace backup-to-slot move
   may be attempted. Receipt and Stage remain untouched; archival
   requires its own later terminal offer. No activation or edit gate. */
DmsBoundMoveStatus dms_d1_bound_v2_return_original(DmsBoundV2Offer **shown,
    DmsRecoveryChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundMoveReport *report);

/* V3-only gap return: same consuming, explicit single-move contract,
   plus full persistent resource manifest checks before and after
   native success, using the still-held mapped scope. No archival. */
DmsBoundMoveStatus dms_d1_bound_v3_return_original(DmsBoundV3Offer **shown,
    DmsRecoveryChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundMoveReport *report);

#endif
