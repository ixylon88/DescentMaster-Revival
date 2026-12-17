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

#endif
