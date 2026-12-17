# D1 schema-2 terminal archive confirmation (read-only)

Refs #54; PR #212. Extends the schema-1 [archive model](D1_RECOVERY_ARCHIVE.md)
and shares the native [schema-2 bound confirmation](D1_RECOVERY_CONFIRM_V2.md)
read machinery. The actual schema-2 rename is deliberately not implemented
in this increment.

## Terminal states

| Slot | Rotation backup | Stage | Explicit offer |
|---|---|---|---|
| O | absent | S | KEEP_ORIGINAL |
| S | O | absent | KEEP_STAGE |
| absent | O | S | none (gap recovery is separate) |
| anything else | | | none |

O and S mean the exact recorded object identities, sizes and SHA-256
fingerprints, not merely matching names. No offer if the receipt is
missing, foreign, unreadable or invalid, either object fails independent
DGSS/installation validation, or the persisted Save edit / Restore copy
contract fails. INCOMPLETE with pending 3/3 is still not full game validation.
The adapter's VALIDATED flag means only the currently implemented
independent contract passed.

Use the explicitly selected number 0–9999 (8.3-compatible
`DMSR0000.RCV` through `DMSR9999.RCV`) in the same save directory. The
portable archive model rejects case-insensitive recorded leaf aliases,
occupied or unknown destinations, and cross-schema interpretation. The
new V2 entry points share the V1 predicate, exact evidence comparison
and completion model, but call the explicit V2 decoder and comparator.
The completion predicate is a model only; no native archive is created.

## Native observation and confirmation

`dms_d1_bound_v2_archive_offer` returns a distinct opaque owned snapshot
and the explicit disposition. It reuses the complete existing V2 bound
diagnostic, including exact read-scope bindings, resource parsing, fresh
receipt and candidate fingerprints, and Restore source proof where
applicable. The target is probed by metadata only, inside the selected
pinned save directory; only ERROR_FILE_NOT_FOUND counts as absent.
An existing file, directory, or reparse point is occupied. No archive
data stream is opened; the existing 12/13-entry scope remains bounded.
Check the target again after scope finish while the directory is pinned.
Neither observation reserves the destination. No offer if binding or
destination changes during the check. ARCHIVE_HELD (9) denotes a
successfully observed pair without an admissible archive offer.

The caller owns the offer, displays its kind and selected number, and
passes it once to `dms_d1_bound_v2_archive_confirm`. The function consumes
it on all outcomes. Cancel, no offer, unknown choice and a choice that
does not match the displayed disposition perform no fresh I/O.
The matching choice repeats the full bound observation and target probe
using exactly the displayed number. The complete receipt (384 bytes),
receipt/slot/stage/backup identities, digests, game directory, scope
paths and metadata must still match. Restore must pass the same source
proof. Mismatch, obstruction or lost evidence returns STALE, never
selects another number. MATCHED reports the fresh read-only observation
only, not a rename authorization; all handles have been released.
No mutation, deletion, automatic retry or UI change.

A subsequent increment must hold fresh receipt and candidate handles
through the actual no-replace rename and verify the selected archive
object, absence of the active receipt and unchanged candidates and
bindings. The same limitations as PR #210 apply, including resources
not being fully content-hashed, ancestor substitution, file ID reuse,
mapped writers, power-loss behavior and pending game checks.

## Reproduction

Using the MSVC/x86 diagnostic built by
[modern-win32.yml](../../.github/workflows/modern-win32.yml):

    modern/out/dms-activation-win32-tests.exe --confirm-v2-archive SAVE_DIR GAME_DIR NUMBER [BACKUP_SOURCE]
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --archive

The synthetic CLI emits the offer (0 none, 1 original, 2 stage) and waits
for `original`, `stage` or `cancel` on stdin. Exit codes and consumed-offer
check match the gap confirmation diagnostic. The shared Python driver
creates disposable fixtures, verifies the prepared receipt, simulates
terminal states and observes all file bytes and IDs/directory presence
before and after each call. Between the two calls it can introduce
receipt, candidate, resource, Restore source or destination changes.
It covers both terminal states, all eight Save edit modes, Restore
including the maximum scope, gap exclusion, legacy receipt exclusion,
bounds, wrong/unknown/cancelled choice, collisions with files and
directories, and stale evidence. No private game/save data used.

Local Linux strict C89/GCC with UBSan: **22122/22122 archive checks**
(including the unchanged V1 checks), 2332/2332 recovery review.
Python syntax checked.

[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50092276191)
for code commit `f3821434a359cdf831a04d39549af758f2ff11b5`: GCC/Linux
and MSVC/x86 passed. The new native archive driver passed **66/66**
observations (16 Save, 6 Restore, 2 maximum-scope Restore, 2 upper
archive number MATCHED; 2 CANCELLED, 16 UNAVAILABLE, 22 STALE).
All assertions for unchanged files/directories and consumed offers
passed. Native activation capability 409/409, prior V2 gap confirmation
49/49, V2 recovery 89/89 and receipt preparation 84/84. MSVC also
passed 22122/22122 archive and 2332/2332 review checks.
[Experimental legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50092276455)
passed without executing the native V2 archive diagnostic.

**Later increment (PR #222):** [Complete held resource-content evidence](D1_RECOVERY_RESOURCE_EVIDENCE.md) closes the metadata-only gap between offer and fresh confirmation/execution; historical identity and persistent resource evidence remain separate.
