#ifndef DMS_ACTIVATION_PREPARE_WIN32_H
#define DMS_ACTIVATION_PREPARE_WIN32_H

#include "dms_read_scope.h"
#include "dms_activation_receipt.h"

typedef enum DmsReceiptPrepareStatus {
    DMS_RECEIPT_PREPARE_ARGUMENT = 0,
    DMS_RECEIPT_PREPARE_SCOPE_HELD,
    DMS_RECEIPT_PREPARE_NAMESPACE_HELD,
    DMS_RECEIPT_PREPARE_PAIR_HELD,
    DMS_RECEIPT_PREPARE_INTENT_HELD,
    DMS_RECEIPT_PREPARE_EVIDENCE_HELD,
    DMS_RECEIPT_PREPARE_PERSIST_HELD,
    DMS_RECEIPT_PREPARE_INCOMPLETE,
    DMS_RECEIPT_PREPARE_PREFLIGHT_HELD,
    DMS_RECEIPT_PREPARE_STAGE_HELD,
    DMS_RECEIPT_ACTIVATION_HELD,
    DMS_RECEIPT_ACTIVATION_OBSERVED
} DmsReceiptPrepareStatus;

typedef struct DmsReceiptPrepareReport {
    DmsReceiptPrepareStatus status;
    DmsReadScopeReport scope;
    DmsD1PairStatus pair_status;
    DmsD1InstallationPairReport pair;
    DmsD1IntegrityStatus intent_status;
    int intent_checked, evidence_matched;
    int receipt_created, receipt_readback;
    DmsD1ReviewStatus preflight_save;
    DmsD1PairStatus preflight_restore;
    int stage_created, stage_retained;
    unsigned int resources_bound; /* V3 canonical set encoded, not authorization */
    unsigned int resource_rechecks; /* matching full V3 manifest passes during rotation */
    /* Experimental rotation diagnostics; OBSERVED is not a write gate. */
    int activation_handoff;
    DmsActivationResult rotation;
    unsigned int moves_attempted, moves_succeeded;
    unsigned long win32_error;
    DmsRecoveryState final_state; /* only after observed end and closes */
} DmsReceiptPrepareReport;

/* Experimental, not linked into the editor. An existing staged file is
   explicitly supplied, along with the independent original request.
   Verify O/S/resources and intent in one strict read scope; only
   exclusively create DMSRCV.BIN, never rename/edit/remove any object.
   Any created receipt stays in place, even if a later check fails.
   INCOMPLETE still has pending validation and no activation permission.
   All handles are closed on return; no capability survives the report.
   The caller must supply the request originally captured BEFORE preparing
   the Stage; this adapter cannot retrospectively prove that timing. */
DmsReceiptPrepareStatus dms_d1_prepare_save_receipt_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const DmsD1EditIntent *intent, DmsReceiptPrepareReport *report);

DmsReceiptPrepareStatus dms_d1_prepare_restore_receipt_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const char *backup_source, DmsReceiptPrepareReport *report);

#define DMS_RECEIPT_PREPARE_MAX_PATCHES 64U

/* Continuous preparation: freeze independently supplied intent and plan
   before acquiring files. Validate inputs and plan/Restore source first,
   exclusively create the chosen .tmp, retain its writer through sealing,
   then repeat candidate/byte/evidence checks and create the receipt in
   the SAME scope. No DELETE, rename, cleanup or activation permission.
   On failure any created outputs remain quarantined. */
DmsReceiptPrepareStatus dms_d1_create_save_stage_receipt_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count,
    DmsReceiptPrepareReport *report);
DmsReceiptPrepareStatus dms_d1_create_restore_stage_receipt_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const char *backup_source, DmsReceiptPrepareReport *report);

/* Schema 3 continuous preparation only. Capture the exact consulted
   resources (including absence) from the same sealed preparation scope,
   canonicalize and persist their complete fingerprints. No rotation. */
DmsReceiptPrepareStatus dms_d1_create_save_stage_receipt_v3(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count,
    DmsReceiptPrepareReport *report);
DmsReceiptPrepareStatus dms_d1_create_restore_stage_receipt_v3(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const char *backup_source, DmsReceiptPrepareReport *report);

/* Explicit opt-in for the disposable-file diagnostic only. Same continuous
   validation and receipt creation, but O/S acquire DELETE from first open.
   At most two forward no-replace renames, no automatic rollback or
   archival. All currently implemented checks pass before any move;
   pending full validation is NOT waived or linked to the editor. */
DmsReceiptPrepareStatus dms_d1_activate_save_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count,
    DmsReceiptPrepareReport *report);
DmsReceiptPrepareStatus dms_d1_activate_restore_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const char *backup_source, DmsReceiptPrepareReport *report);

/* V3 explicit forward rotation: same held operands, plus exclusive
   persistent V3 receipt and full manifest compare before each rename
   and at the end. No V2 fallback, no adoption of existing receipts. */
DmsReceiptPrepareStatus dms_d1_activate_save_v3(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count,
    DmsReceiptPrepareReport *report);
DmsReceiptPrepareStatus dms_d1_activate_restore_v3(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const char *backup_source, DmsReceiptPrepareReport *report);

#endif
