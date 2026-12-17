# D1 schema-2 receipt-only archive execution (experimental Win32)

Refs #54; PR #213. Continues the [read-only terminal offer and
confirmation](D1_RECOVERY_ARCHIVE_V2.md). Neither receipt schema nor
portable archive model changes. The production editor is not linked
to this diagnostic.

## Contract

`dms_d1_bound_v2_archive_execute` consumes the previously shown opaque
offer on all outcomes. Cancel, absent offer, invalid or incompatible
choice do not acquire files. The separate read-only confirm API from
PR #212 is unchanged: its closed snapshot is not a rename capability.

The matching choice repeats the full schema-2 Save/Restore bound
observation in a fresh strict archive scope. Only the active receipt
is opened with GENERIC_READ | DELETE and sharing zero, from the first
open. Original, Stage, resources and the independently selected Restore
source are opened read-only, with ordinary write/delete sharing denied.
Reparse leaves, multiply linked files and unknown observations are
held; every data acquisition is cached, including known absences.
The scope still has 12/13 bindings. It exports the same evidence as
the read-only scope (access rights are not evidence of identity).

While all streams and the save/game/source-parent directories remain
held, compare the entire fresh receipt, candidate evidence, explicit
terminal disposition, exactly selected number, independently repeated
validation and scope evidence against the shown snapshot. The only
mutation allowed by this adapter is one native no-replace rename of
the receipt itself. The handoff freezes further path acquisitions,
but permits fresh reads of the already held streams. No Stage
creation, game rotation, or scope-based filename reopening is permitted.

The destination is the same selected save directory's
`DMSRnnnn.RCV`, with `nnnn` in 0000–9999. Check directory identity
and target absence immediately before the call. Use the shared
`dms_win32_rename_no_replace` helper (also used by the earlier
capability fixture), with `SetFileInformationByHandle(FileRenameInfo)`,
`ReplaceIfExists=FALSE` and an absolute destination, `RootDirectory=NULL`.
No replacement, retry with a different number, fallback, delete,
copy, rollback or modification of any game file. The separate
[relative capability probe](D1_ACTIVATION_SEQUENCE.md) previously
returned ERROR_INVALID_PARAMETER on the tested host. There is no
relative-then-absolute fallback.

## Observed completion

After native success, read the same receipt stream and the two
candidate streams again (complete 384-byte receipt, exact identities
and SHA-256 digests). Repeat the Restore-source fingerprint if used.
The C89 completion model requires the archived receipt and all three
game names to equal the fresh evidence, and the active name to be absent.
The scope's terminal finish additionally binds the *actual* archive
leaf to the held receipt ID, observes active-name absence, checks
every unchanged path and metadata entry, and only then closes the
streams. The directories are checked again after the attempt; active
absence is rechecked after scope finish with the directory still held.
As for the earlier rotation, a moved receipt can inherit the creation
timestamp of a recently vacated leaf through filesystem tunneling;
only the receipt's controlled rename can use that exception. No
exception for candidate or resource metadata.

| Move result | Meaning |
|---|---|
| CANCELLED (0) | No I/O, declined |
| UNAVAILABLE (1) | No admissible offer or choice, no I/O |
| STALE (2) | Fresh evidence held or mismatched, no native rename |
| COMPLETED (3) | Native success and observed terminal postconditions |
| REFUSED (4) | Native call reported failure, old scope/directory bindings still observed stable |
| UNVERIFIED (5) | Native call attempted; completion or retained old bindings cannot be established |

The report carries separate attempted/renamed flags and native error
code; a successful native call is not necessarily a completed archive.
REFUSED and UNVERIFIED never retry or undo. A new active receipt or
other changed missing binding after the move suppresses completion.
An observed archive does not certify the game-state checks still
pending (3/3), historical authenticity, future edit safety or
power-loss durability. The directory handle and absolute path checks
do not make all ancestors race-free; resource content is parsed, not
fully hashed. All other scope/metadata/identity limitations from
PR #210 remain. No original-game execution or filesystem/version
coverage beyond the test environment is asserted.

## Reproduction

With the MSVC/x86 diagnostic in
[modern-win32.yml](../../.github/workflows/modern-win32.yml):

    modern/out/dms-activation-win32-tests.exe --execute-v2-archive SAVE_DIR GAME_DIR NUMBER [BACKUP_SOURCE]
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --execute-archive

Use disposable synthetic inputs only. The CLI prints the initial
offer, releases all handles and waits for original/stage/cancel. It
then emits the move outcome, attempted/renamed/error and a repeated
no-offer check; exits 3 for COMPLETED, 0 for CANCELLED and 1 for other
outcomes. The shared Python driver repeats the read-only matrix for
actual execution, adds receipt sharing locks, and verifies that the
*only* changed pathname in successful cases is the receipt moved to
the selected archive number, with byte-for-byte identical data and
same file identity. Failed/cancelled cases leave the entire snapshot
unchanged. Both Save and Restore, both terminal states, all eight
Save modes, maximum bound scope and last valid number are tested.
Synthetic one-byte C scope fixtures introduce collisions after
handoff, new active/missing leaves after successful rename, and
attempted new acquisition after handoff. This separately exercises
late events through the same native helper and scope, not a
deterministically injected end-to-end DGSS race.

Local GCC 14.2 strict C89/UBSan, using the workflow's sources and flags
plus `-fsanitize=undefined`: 332/332 structure, 111/111 scope,
22122/22122 archive model, 2332/2332 review. Python syntax checked.
Native tests are delegated to Windows CI, not executed locally.

[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50100463348)
for code commit `c442799101b3297677d2f4f196e43c3871971831`:
GCC/Linux and MSVC/x86 passed. **70/70 native archive execution
observations:** 16 Save, 6 Restore, 2 maximum-scope Restore, 2 upper
archive number COMPLETED; 2 CANCELLED, 16 UNAVAILABLE, 26 STALE.
All 26 moves retained receipt bytes/ID and all other files; the
44 remaining cases attempted no move. Native activation/handle
capability **501/501** (92 more checks than #212), including the
five deterministic scope fixtures; scope MSVC 93/93, Linux 111/111.
Prior V2 preparation 84/84, recovery 89/89, gap confirmation 49/49
and read-only archive confirmation 66/66; archive/model review
22122/22122 and 2332/2332. [Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50100463442)
also passed (without this native diagnostic). The
[first CI attempt](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50100040702)
failed MSVC /WX because a local read-access pointer was potentially
uninitialized; explicitly initializing it resolved the diagnostic.
No private samples or original-game execution.
