#ifndef DMS_ACTIVATION_SEQUENCE_H
#define DMS_ACTIVATION_SEQUENCE_H

/* Experimental namespace choreography only. Not an authorization API.
   Callers must already hold distinct, validated original and stage
   objects, pin the target directory, and deny competing data writes
   and object renames. Keep all those handles held until return.
   Moves must be handle-based, same-directory and NO REPLACE,
   including rollback. No pathname-based destructive cleanup. */
typedef enum DmsActivationObject {
    DMS_ACT_OLD = 0, DMS_ACT_STAGE = 1
} DmsActivationObject;

typedef enum DmsActivationName {
    DMS_ACT_SLOT = 0, DMS_ACT_BACKUP = 1, DMS_ACT_TEMP = 2
} DmsActivationName;

typedef struct DmsActivationOps {
    void *context;
    int (*matches)(void *, DmsActivationObject, DmsActivationName);
    int (*move_no_replace)(void *, DmsActivationObject, DmsActivationName);
} DmsActivationOps;

typedef enum DmsActivationResult {
    DMS_ACT_PRECHECK_HELD = 0,
    DMS_ACT_BACKUP_HELD,
    DMS_ACT_COMPLETE,
    DMS_ACT_ROLLED_BACK,
    DMS_ACT_RECOVERY_REQUIRED
} DmsActivationResult;

/* Shared candidate sequence for Save and Restore (Restore stages a
   separately validated copy; the historical backup is not a move
   operand). No claim of atomic replacement or crash durability.
   PRECHECK_HELD/BACKUP_HELD do not authorize deletion of any artifact.
   RECOVERY_REQUIRED means inspect names and identities, never retry
   automatically. COMPLETE describes only the observed rotation. */
DmsActivationResult dms_activation_rotate(const DmsActivationOps *ops);

/* Schema-2 policy: at most the two forward moves. Any failed second
   call leaves recovery to a separately confirmed, fresh observation.
   Never attempt even a no-replace rollback in this variant. */
DmsActivationResult dms_activation_rotate_hold_gap(const DmsActivationOps *ops);

/* Read-only recovery interpretation, NOT an instruction to perform a
   move. A future durable intent/receipt must be validated before this
   function is called; observations must compare distinct recorded
   identities and contents through fresh pinned handles. UNKNOWN
   includes an inaccessible name, ambiguous identity or failed read.
   Do not derive these observations from a name or metadata alone. */
typedef enum DmsRecoveryObservation {
    DMS_REC_ABSENT = 0,
    DMS_REC_ORIGINAL,
    DMS_REC_STAGE,
    DMS_REC_OTHER,
    DMS_REC_UNKNOWN
} DmsRecoveryObservation;

typedef enum DmsRecoveryState {
    DMS_REC_UNVERIFIED = 0,
    DMS_REC_UNRESOLVED,
    DMS_REC_ORIGINAL_IN_SLOT,
    DMS_REC_ORIGINAL_IN_BACKUP,
    DMS_REC_STAGE_IN_SLOT,
    DMS_REC_FOREIGN_SLOT,
    DMS_REC_INCONSISTENT
} DmsRecoveryState;

DmsRecoveryState dms_activation_recovery_classify(int verified_receipt,
    DmsRecoveryObservation slot, DmsRecoveryObservation backup,
    DmsRecoveryObservation temporary);

#endif
