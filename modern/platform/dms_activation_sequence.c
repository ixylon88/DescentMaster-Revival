#include "dms_activation_sequence.h"

static int pair(const DmsActivationOps *ops,
                DmsActivationName old_name, DmsActivationName stage_name)
{
    return ops->matches(ops->context, DMS_ACT_OLD, old_name) &&
           ops->matches(ops->context, DMS_ACT_STAGE, stage_name);
}

DmsActivationResult dms_activation_rotate(const DmsActivationOps *ops)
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
