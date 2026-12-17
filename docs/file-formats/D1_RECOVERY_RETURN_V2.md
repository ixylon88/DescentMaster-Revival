# D1 schema-2 original return from the rotation gap (experimental Win32)

Refs #54, PR #214. Extends [read-only gap confirmation](D1_RECOVERY_CONFIRM_V2.md)
using the [single-move archive mechanism](D1_RECOVERY_ARCHIVE_MOVE_V2.md).
The production editor is not connected to this adapter.

## Contract

Only the observed state ORIGINAL_IN_BACKUP permits a return:
(slot absent, backup Original, stage Stage). The persisted schema-2
intent, independently repeated Save comparison or Restore-source identity
and complete copy comparison, and held resource evidence must agree
with the previously shown opaque offer. Cancel, unavailable or invalid
choice consumes the offer without I/O. A matching explicit Return
Original consumes it and re-acquires evidence; the read-only
confirmation API remains unchanged.

Only the designated backup is opened with GENERIC_READ | DELETE and
sharing zero. The active receipt, Stage, resources and optional Restore
source are acquired read-only, denying ordinary writes/deletes.
The path of the sole DELETE operand is derived from the proven earlier
receipt; fresh receipt bytes, identity and directory are checked before
opening recorded game leaves. There is no recovery from an unverified
or occupied slot. The same 12/13-entry scope checks metadata and path
bindings, including missing leaves.

After exact evidence comparison, the single-move handoff freezes new
data acquisitions. Check the directories and slot absence again; call
the shared Win32 no-replace rename helper once with the held backup
handle, an absolute slot destination and RootDirectory=NULL. The separate
relative capability probe in #198 was refused; no retry, fallback,
overwrite, copying, deletion or automatic archival is allowed.

## Observed completion

Before: (absent, O, S). After: (O, absent, S). The C89 completion model
requires exact original/stage objects, unchanged active receipt bytes
and ID, and unchanged directory ID. Re-read the complete receipt,
Original, Stage and any separate Restore-source fingerprint from the
held data streams after native success; cache keys are intentionally
unchanged. The final scope check binds the actual slot to the moved
Original and transfers the cached absence check to the vacated backup.
All other bindings, including missing resource paths, are checked
unchanged. Only the controlled moved object may use the existing
creation-time tunneling exception. A new backup leaf or other changed
dependency suppresses completion. The old backup name is checked again
with the directory still held after scope finish.

The six move outcomes are shared with the archive API. COMPLETED (3)
has native success and the observed end state ORIGINAL_IN_SLOT (2);
the report retains pre-move state, attempted/renamed flags and native
error separately. CANCELLED (0), UNAVAILABLE (1), STALE (2) do not
rename; REFUSED (4) and UNVERIFIED (5) do not retry or undo. A native
success alone is not completion. After a completed return, the active
receipt and Stage remain for separate terminal review/archival.

The previously implemented validation remains incomplete (3/3 pending).
No production write gate, historical authenticity, ancestor-wide race
freedom, resource whole-file hashing, power-loss durability, or
legacy-platform compatibility is claimed.

## Reproduction

With the MSVC/x86 diagnostic built by
[modern-win32.yml](../../.github/workflows/modern-win32.yml):

    modern/out/dms-activation-win32-tests.exe --execute-v2-return SAVE_DIR GAME_DIR [BACKUP_SOURCE]
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --execute-return

Use disposable synthetic inputs only. The CLI prints the released offer,
waits for return/cancel, then emits confirmation, attempted/renamed/error,
final_state and the consumed-offer check. It exits 3 for COMPLETED, 0 for
CANCELLED, 1 otherwise. The shared driver repeats the confirmation matrix
with actual moves, checks complete directory snapshots and Windows file
identities, tests a read-sharing lock on the original plus compatible
readers of receipt/Stage, and tests occupied slots. Separate synthetic
scope tests inject late collisions and newly occupied vacated/previously
missing leaves after handoff, and new acquisition attempts. These are
deterministic scope/helper tests, not injected end-to-end DGSS races.

Local GCC 14.2 strict C89/UBSan using workflow sources and flags plus
`-fsanitize=undefined`: structure 332/332, scope 111/111, archive model
22122/22122, review/return model 2842/2842. Python syntax checked.
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50103992848)
for code commit `b7bfdb18af5e94a606586760648e3b7faae42e95`:
GCC/Linux and MSVC/x86 passed. **53/53 native return execution cases**:
8 Save, 3 Restore, 1 maximum-scope Restore, 1 compatible receipt
reader and 1 compatible Stage reader COMPLETED (14 actual moves).
2 CANCELLED, 10 UNAVAILABLE and 27 STALE (39 without move).
All directory snapshot and byte/ID comparisons passed. Native handle
capability 613/613 (112 more checks than #213), MSVC scope 93/93,
review/return 2842/2842 and archive 22122/22122. V2 preparation 84/84,
recovery 89/89, read-only gap confirmation 49/49, read-only archive 66/66
and archive execution 70/70 passed again.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50103992757)
passed (without native V2 execution). No private samples or original-game
execution.
