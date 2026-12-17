#include "dms_activation_sequence.h"

static int pair(const DmsActivationOps *ops,
                DmsActivationName old_name, DmsActivationName stage_name)
{
    return ops->matches(ops->context, DMS_ACT_OLD, old_name) &&
           ops->matches(ops->context, DMS_ACT_STAGE, stage_name);
}

static DmsActivationResult rotate(const DmsActivationOps *ops, int rollback)
{
    if (!ops || !ops->matches || !ops->move_no_replace ||
        !pair(ops, DMS_ACT_SLOT, DMS_ACT_TEMP))
        return DMS_ACT_PRECHECK_HELD;

    if (!ops->move_no_replace(ops->context, DMS_ACT_OLD, DMS_ACT_BACKUP))
        return pair(ops, DMS_ACT_SLOT, DMS_ACT_TEMP) ?
            DMS_ACT_BACKUP_HELD : DMS_ACT_RECOVERY_REQUIRED;

    if (!pair(ops, DMS_ACT_BACKUP, DMS_ACT_TEMP))
        return DMS_ACT_RECOVERY_REQUIRED;

    if (ops->move_no_replace(ops->context, DMS_ACT_STAGE, DMS_ACT_SLOT))
        return pair(ops, DMS_ACT_BACKUP, DMS_ACT_SLOT) ?
            DMS_ACT_COMPLETE : DMS_ACT_RECOVERY_REQUIRED;

    if (!rollback) return DMS_ACT_RECOVERY_REQUIRED;

    /* A failed API call is not proof nothing changed. Roll back only
       with both known objects at their expected names. No replace
       makes a newly occupied canonical slot an unconditional hold. */
    if (!pair(ops, DMS_ACT_BACKUP, DMS_ACT_TEMP))
        return DMS_ACT_RECOVERY_REQUIRED;
    if (!ops->move_no_replace(ops->context, DMS_ACT_OLD, DMS_ACT_SLOT))
        return DMS_ACT_RECOVERY_REQUIRED;
    return pair(ops, DMS_ACT_SLOT, DMS_ACT_TEMP) ?
        DMS_ACT_ROLLED_BACK : DMS_ACT_RECOVERY_REQUIRED;
}

DmsActivationResult dms_activation_rotate(const DmsActivationOps *ops)
{
    return rotate(ops, 1);
}

DmsActivationResult dms_activation_rotate_hold_gap(const DmsActivationOps *ops)
{
    return rotate(ops, 0);
}

static int known(DmsRecoveryObservation o)
{
    return o == DMS_REC_ABSENT || o == DMS_REC_ORIGINAL ||
           o == DMS_REC_STAGE || o == DMS_REC_OTHER;
}

DmsRecoveryState dms_activation_recovery_classify(int verified_receipt,
    DmsRecoveryObservation slot, DmsRecoveryObservation backup,
    DmsRecoveryObservation temporary)
{
    if (!verified_receipt) return DMS_REC_UNVERIFIED;
    if (!known(slot) || !known(backup) || !known(temporary))
        return DMS_REC_UNRESOLVED;
    if (backup == DMS_REC_ABSENT && slot == DMS_REC_ORIGINAL &&
        temporary == DMS_REC_STAGE)
        return DMS_REC_ORIGINAL_IN_SLOT;
    if (backup == DMS_REC_ORIGINAL) {
        if (slot == DMS_REC_STAGE && temporary == DMS_REC_ABSENT)
            return DMS_REC_STAGE_IN_SLOT;
        if (temporary == DMS_REC_STAGE) {
            if (slot == DMS_REC_ABSENT) return DMS_REC_ORIGINAL_IN_BACKUP;
            if (slot == DMS_REC_OTHER) return DMS_REC_FOREIGN_SLOT;
        }
    }
    return DMS_REC_INCONSISTENT;
}
