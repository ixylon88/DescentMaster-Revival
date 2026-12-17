#include "../platform/dms_activation_sequence.h"
#include <stdio.h>
#include <string.h>

/* Independent model of a three-name namespace. 0=absent, 1=old,
   2=stage, 3=foreign. A false return can represent a move that
   happened despite a reported failure. Observations may also fail. */
typedef struct Fixture {
    int name[3];
    int moves, checks, inserted;
    int refuse_move, ambiguous_move, insert_move, fail_check;
} Fixture;

static int observe(void *ctx, DmsActivationObject object, DmsActivationName name)
{
    Fixture *f = (Fixture *)ctx;
    ++f->checks;
    return f->checks != f->fail_check && f->name[name] == (int)object + 1;
}

static int move(void *ctx, DmsActivationObject object, DmsActivationName name)
{
    Fixture *f = (Fixture *)ctx;
    int i, value = (int)object + 1;
    ++f->moves;
    if (f->moves == f->insert_move && !f->name[name]) {
        f->name[name] = 3;
        f->inserted = 1;
    }
    if (f->moves == f->refuse_move || f->name[name])
        return 0;
    for (i = 0; i < 3; ++i) {
        if (f->name[i] != value) continue;
        f->name[i] = 0;
        f->name[name] = value;
        return f->moves != f->ambiguous_move;
    }
    return 0;
}

static int checks, failures;
static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static void init(Fixture *f)
{
    memset(f, 0, sizeof(*f));
    f->name[DMS_ACT_SLOT] = 1;
    f->name[DMS_ACT_TEMP] = 2;
}

static DmsActivationResult rotate_policy(Fixture *f, int hold_gap)
{
    DmsActivationOps ops;
    ops.context = f;
    ops.matches = observe;
    ops.move_no_replace = move;
    return hold_gap ? dms_activation_rotate_hold_gap(&ops) : dms_activation_rotate(&ops);
}

static DmsActivationResult rotate(Fixture *f)
{
    return rotate_policy(f, 0);
}

static int names(Fixture *f, int slot, int backup, int temp)
{
    return f->name[DMS_ACT_SLOT] == slot &&
        f->name[DMS_ACT_BACKUP] == backup && f->name[DMS_ACT_TEMP] == temp;
}

static void recovery_checks(void)
{
    int receipt, slot, backup, temp;
    DmsRecoveryState r, expected;
    int code;
    /* Independently enumerate the four recognized namespace shapes.
       All 250 combinations include non-verified receipts, unknown
       names, duplicate identity observations and foreign objects. */
    for (receipt = 0; receipt < 2; ++receipt)
        for (slot = 0; slot < 5; ++slot)
            for (backup = 0; backup < 5; ++backup)
                for (temp = 0; temp < 5; ++temp) {
                    r = dms_activation_recovery_classify(receipt,
                        (DmsRecoveryObservation)slot, (DmsRecoveryObservation)backup,
                        (DmsRecoveryObservation)temp);
                    code = 100 * slot + 10 * backup + temp;
                    expected = DMS_REC_INCONSISTENT;
                    if (!receipt) expected = DMS_REC_UNVERIFIED;
                    else if (slot == 4 || backup == 4 || temp == 4)
                        expected = DMS_REC_UNRESOLVED;
                    else switch (code) {
                        case 102: expected = DMS_REC_ORIGINAL_IN_SLOT; break;
                        case 12: expected = DMS_REC_ORIGINAL_IN_BACKUP; break;
                        case 210: expected = DMS_REC_STAGE_IN_SLOT; break;
                        case 312: expected = DMS_REC_FOREIGN_SLOT; break;
                        default: break;
                    }
                    check(r == expected, "read-only recovery classification");
                }
    check(dms_activation_recovery_classify(1, (DmsRecoveryObservation)99,
          DMS_REC_ORIGINAL, DMS_REC_STAGE) == DMS_REC_UNRESOLVED,
          "unsupported observation is not assumed to be absent");
}

int main(void)
{
    Fixture f;
    int i, j, k, l, old, stage, foreign;
    DmsActivationResult r;
    check(dms_activation_rotate(NULL) == DMS_ACT_PRECHECK_HELD,
          "no operations provided");
    init(&f);
    check(rotate(&f) == DMS_ACT_COMPLETE && names(&f, 2, 1, 0) &&
          f.moves == 2, "successful two-move rotation");
    init(&f); f.fail_check = 2;
    check(rotate(&f) == DMS_ACT_PRECHECK_HELD && names(&f, 1, 0, 2) &&
          !f.moves, "preflight fails without namespace change");
    init(&f); f.name[1] = 3;
    check(rotate(&f) == DMS_ACT_BACKUP_HELD && names(&f, 1, 3, 2) &&
          f.moves == 1, "occupied backup never overwritten");
    init(&f); f.insert_move = 2;
    check(rotate(&f) == DMS_ACT_RECOVERY_REQUIRED && names(&f, 3, 1, 2) &&
          f.moves == 3, "concurrent slot creation defeats activation AND rollback");
    init(&f); f.refuse_move = 2;
    check(rotate(&f) == DMS_ACT_ROLLED_BACK && names(&f, 1, 0, 2) &&
          f.moves == 3, "failed activation safely rolls back to empty slot");
    init(&f); f.ambiguous_move = 1;
    check(rotate(&f) == DMS_ACT_RECOVERY_REQUIRED && names(&f, 0, 1, 2) &&
          f.moves == 1, "ambiguous backup move not retried");
    init(&f); f.ambiguous_move = 2;
    check(rotate(&f) == DMS_ACT_RECOVERY_REQUIRED && names(&f, 2, 1, 0) &&
          f.moves == 2, "ambiguous activation not blindly rolled back");
    init(&f); f.refuse_move = 2; f.insert_move = 3;
    check(rotate(&f) == DMS_ACT_RECOVERY_REQUIRED && names(&f, 3, 1, 2),
          "late slot creation during rollback not overwritten");
    init(&f); f.fail_check = 3;
    check(rotate(&f) == DMS_ACT_RECOVERY_REQUIRED && names(&f, 0, 1, 2) &&
          f.moves == 1, "failed post-backup identity observation");
    init(&f); f.fail_check = 6;
    check(rotate(&f) == DMS_ACT_RECOVERY_REQUIRED && names(&f, 2, 1, 0) &&
          f.moves == 2, "failed post-activation identity observation");

    /* Exhaust all single injected faults for each callback category,
       including combinations; no original, stage or foreign object
       can be lost by the sequence under this no-replace model. */
    for (i = 0; i <= 3; ++i)
        for (j = 0; j <= 3; ++j)
            for (k = 0; k <= 3; ++k)
                for (l = 0; l <= 10; ++l) {
                    init(&f); f.refuse_move = i; f.ambiguous_move = j;
                    f.insert_move = k; f.fail_check = l;
                    r = rotate(&f);
                    old = (f.name[0] == 1) + (f.name[1] == 1) + (f.name[2] == 1);
                    stage = (f.name[0] == 2) + (f.name[1] == 2) + (f.name[2] == 2);
                    foreign = (f.name[0] == 3) + (f.name[1] == 3) + (f.name[2] == 3);
                    check(old == 1 && stage == 1 && foreign == f.inserted &&
                          f.moves <= 3 &&
                          (r != DMS_ACT_COMPLETE || names(&f, 2, 1, 0)) &&
                          (r != DMS_ACT_ROLLED_BACK || names(&f, 1, 0, 2)) &&
                          (r != DMS_ACT_BACKUP_HELD ||
                              (f.name[0] == 1 && f.name[2] == 2)),
                          "exhaustive no-clobber model invariant");
                }
    check(dms_activation_rotate_hold_gap(NULL) == DMS_ACT_PRECHECK_HELD,
          "hold-gap policy requires operations");
    init(&f); f.refuse_move = 2;
    check(rotate_policy(&f, 1) == DMS_ACT_RECOVERY_REQUIRED && names(&f, 0, 1, 2) &&
          f.moves == 2, "failed Stage move leaves recoverable gap without rollback");
    init(&f); f.insert_move = 2;
    check(rotate_policy(&f, 1) == DMS_ACT_RECOVERY_REQUIRED && names(&f, 3, 1, 2) &&
          f.moves == 2, "late foreign slot left untouched without rollback");
    for (i = 0; i <= 3; ++i)
        for (j = 0; j <= 3; ++j)
            for (k = 0; k <= 3; ++k)
                for (l = 0; l <= 10; ++l) {
                    init(&f); f.refuse_move = i; f.ambiguous_move = j;
                    f.insert_move = k; f.fail_check = l;
                    r = rotate_policy(&f, 1);
                    old = (f.name[0] == 1) + (f.name[1] == 1) + (f.name[2] == 1);
                    stage = (f.name[0] == 2) + (f.name[1] == 2) + (f.name[2] == 2);
                    foreign = (f.name[0] == 3) + (f.name[1] == 3) + (f.name[2] == 3);
                    check(old == 1 && stage == 1 && foreign == f.inserted &&
                          f.moves <= 2 && r != DMS_ACT_ROLLED_BACK &&
                          (r != DMS_ACT_COMPLETE || names(&f, 2, 1, 0)),
                          "exhaustive hold-gap no-clobber model invariant");
                }
    recovery_checks();
    printf("Experimental activation sequence and recovery classification: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
