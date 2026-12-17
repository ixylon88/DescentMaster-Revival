# Continuous schema-2 activation (experimental Win32)

Refs #54; PR #220. Extends [continuous Stage and receipt preparation](D1_CONTINUOUS_PREPARE_V2.md)
with a forward-only two-move execution. It is a separate diagnostic,
not a production editor write gate. Both non-activating preparation
entry points and the existing rotation model remain available.

## Held operands and sequence

The explicit activation entry points accept the same independently
selected directories, three distinct leaves and Save intent plus
bounded patch plan, or Restore source, as continuous preparation.

1. Use the same preflight, bounded copy, sealed Stage, independently
   checked actual bytes/intent and integrated DGSS/resource validation.
   Only in the explicit activation scope, acquire the designated
   original and create the designated Stage with DELETE access and
   exclusive sharing from the outset. All other streams retain the
   strict read-only policy. The 12/13-binding bound is unchanged.
2. Require the same exclusive CREATE_NEW, flush, canonical 384-byte
   receipt readback and named-object binding. Its bytes do not change
   during rotation. Check the selected directories and the cached
   absence of the rotation backup. Only then freeze new acquisitions
   and hand off the exact retained original and sealed Stage streams.
3. Recheck all held bindings, directory identities, receipt identity
   and exact canonical bytes; rehash the original, Stage and (Restore)
   independent source before each move. The original cache keys
   continue to identify the held objects, not newly opened files.
   Check the actual current layout and vacant destination. Use the
   retained native handle with SetFileInformationByHandle
   (FileRenameInfo, ReplaceIfExists=FALSE, RootDirectory=NULL;
   absolute destination as in the earlier Win32 capability tests).
   Move the original to the absent backup; only after checking the
   gap move the Stage to the absent slot. Target absence is advisory;
   native no-replace, not the previous lookup, prevents clobbering.
4. Check the resulting mapped bindings, fingerprints, receipt and
   directories, finish/close the held streams, recheck the vacant
   leaf, directories and receipt while the latter is still held.
   A successful result observes the Stage in the slot, original in
   the backup and vacant temporary leaf. No archive, deletion, second
   attempt, automatic return or continuing activation lease follows.

![Three layouts of the held rotation](../research/figures/d1-activation-rotate-v2.svg)

The new forward-only model reuses the existing rotation predicates
without its automatic rollback branch. There can be at most two
native rename attempts, both without replacement. If the second move
is refused after the first succeeded, leave the original in the
backup and Stage at the temporary path (provided fresh observations
actually establish that layout). Unexpected objects, failed checks
and uncertain outcomes remain held, not inferred from move counters.
Separate [read-only discovery](D1_RECOVERY_RECEIPT_V2.md),
[explicit gap return](D1_RECOVERY_RETURN_V2.md) and
[terminal receipt archive](D1_RECOVERY_ARCHIVE_MOVE_V2.md) remain the
only investigated paths for determining or explicitly acting on later
states. No automatic recovery is launched.

Stage and receipt creation and the two renames are separate native
operations, not a transaction. A failure after creation preserves
created objects; interruption can leave incomplete preparations or a
rotation gap. Neither flush nor observed namespace coherence proves
power-loss durability. The final observations are during/just after
the held interval, not a promise of stability after releasing handles.
No claim of complete ancestor binding, complete resource fingerprints,
historical origin, arbitrary hostile writers, remaining semantic
validation, or equivalent DOS/Win16/filesystem behavior. Pending
validation stays 3/3; no editor Save/Restore release.

## Diagnostic and reproducibility

Existing statuses 0–9 retain their meanings. New status 10 is an
activation hold after receipt verification; status 11 is observed
forward completion. Sticky scope or close failures can override these
statuses. The additional fields report handoff (0/1), rotation model
result, attempted/succeeded native moves, native rename error and
observed final state (0 when not established). Successful status 11
requires handoff, COMPLETE, 2/2 moves and STAGE_IN_SLOT (4);
it exits 3 (experimental observation, not production permission).

Use only disposable fixtures:

    modern/out/dms-activation-win32-tests.exe --activate-v2-save SAVE_DIR GAME_DIR SLOT BACKUP STAGE GROUPS LIVES ENERGY SHIELDS PRIMARY SECONDARY INVENTORY VULCAN AMMO0 AMMO1 AMMO2 AMMO3 AMMO4 CLOAK INVULNERABLE LASER [OFFSET OLD NEW ...]
    modern/out/dms-activation-win32-tests.exe --activate-v2-restore SAVE_DIR GAME_DIR SLOT BACKUP STAGE BACKUP_SOURCE
    python modern/tools/verify_d1_prepare_receipt_v2.py modern/out/dms-activation-win32-tests.exe --activate

The synthetic Python matrix extends the continuous preparation cases:
all Save modes, Restore contexts, concurrent callers, refused
preflight/namespace/sharing cases, including a reader denying DELETE
sharing on the original and a compatible read-only Restore source.
It compares the complete actual Stage with the independent expected
bytes, the receipt with an independent Python encoder using the
rotated object identities, and the backup with the original bytes
and file identity. It requires the Stage leaf to be absent and other
paths unchanged. Repeat activation is refused; fresh V2 recovery
must observe the terminal layout without changing files.

Separate one-byte native scope fixtures check mapped bindings in the
three layouts, collision at the second move, post-move unexpected
leaf, dependency change, simulated move refusal and prohibition of
new acquisitions after handoff. These are scope-level injected
observations, not end-to-end activation crash/device-failure tests.
The portable model exhaustively checks forward-only outcomes and
preservation of the previous rollback policy.

Local strict GCC C89/UBSan: 1673/1673 activation model, 332/332
structure, 113/113 Linux scope, 2842/2842 recovery review,
22122/22122 archive model. Prior Stage preparation matrix, 33
differential reviews and 27 pair observations passed. Native Win32
execution verified on [modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50122997709)
for code commit `7b952dc8819084f2d14a12b3f94350ea8c504d15`:
GCC/Linux and MSVC/x86 passed. **78/78 native activation observations**:
9 Save and 5 Restore rotations, 14 repeat refusals, 14 fresh V2
terminal recovery observations, 1 competing-process hold, 32 holds
before creation, 1 quarantined Stage and 2 CLI argument rejects.
All 14 rotations matched the independent receipt/byte/identity oracle.
The native handle capability suite passed 735/735 (120 additional
checks), Windows scope 111/111, and the 1673 model, 332 structure,
2842 review and 22122 archive checks passed on both hosts.
Earlier native matrices also passed: receipt preparation 84/84,
continuous preparation 74/74, recovery 89/89, gap confirmation 49/49,
archive confirmation 66/66, archive execution 70/70 and return 53/53.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50122997621)
passed (without executing the new native activation path).
No private game data or new game-load tests.

**Continuation:** [actual process interruption on the full adapter](D1_ACTIVATION_INTERRUPT_V2.md).
