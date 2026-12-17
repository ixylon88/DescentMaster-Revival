# D1 schema-3 original return from the rotation gap (experimental Win32)

Refs #54. Extends the [read-only V3 confirmation](D1_RECOVERY_CONFIRM_V3.md)
using the [V2 single-move mechanism](D1_RECOVERY_RETURN_V2.md). No
production editor connection, archive offer or archive execution.

## Explicit return and held evidence

Only a separately typed V3 gap offer can authorize this experiment.
The move consumes that offer and reacquires the exact receipt (948 bytes),
directory identities, Original and Stage, independent Save intent or
Restore source, and full persistent resource manifest. The fresh scope
metadata and manifest must match the observation shown to the user.
Only Original in backup has DELETE access and exclusive sharing. All
remaining data handles are read-only and deny ordinary concurrent
writes/deletes. Refuse cancelled, unavailable, changed and ambiguous
observations without a move.

![Schema-3 return and observation boundaries](../research/figures/d1-recovery-return-v3.svg)

The handoff freezes data acquisitions. Recheck all bindings and absent
leaves; issue exactly one held-handle no-replace rename from backup to
slot. Do not replace, copy, retry, silently roll back or archive.
The portable completion model requires
(absent, O, S) -> (O, absent, S), unchanged receipt wire and identity,
directory identity and exact object fingerprints. Re-read the held
receipt, Original, Stage and separate Restore source. Recompute the
complete V3 manifest using the original cache keys and mapped actual
slot/backup bindings; verify all other present and absent scope leaves
before and after hashing. Finish checks those bindings again.
Creation-time tunneling is tolerated only for the moved object, as in V2.

COMPLETED (3) means native success and the verified terminal
ORIGINAL_IN_SLOT (2), including the persistent resource comparison.
A native success that cannot be verified is UNVERIFIED (5), not a
reason to move anything again. REFUSED (4) denotes an unsuccessful
native operation with unchanged evidence; a changed layout after refusal
is also UNVERIFIED. STALE (2) occurs before an attempted move.
CANCELLED (0) and UNAVAILABLE (1) do not reacquire evidence.
The pre-move recovery remains INCOMPLETE, pending 3/3. On completion,
the active receipt and Stage remain; terminal archival is a separate
future decision. No historical authentication, complete ancestor
anchoring, arbitrary external writer protection, power-loss durability,
legacy runtime compatibility or production write authorization.

## Reproduction

Use the MSVC/x86 diagnostic in [modern-win32.yml](../../.github/workflows/modern-win32.yml)
and Python 3 on native Windows:

    modern/out/dms-activation-win32-tests.exe --execute-v3-return SAVE_DIR GAME_DIR [BACKUP_SOURCE]
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --schema3 --execute-return

Synthetic fixtures only. The reused confirmation matrix checks Save,
Restore, actual point-6 process terminations, locks, schema isolation,
full-tree bytes and IDs. For each completed return a fresh V3 inspection
must match the terminal layout and manifest. Diagnostic-only
`--pause-return-at 8|9|10` synchronizes after handoff (before last
check), between last check and native rename, or after native success.
For Save and maximum-scope Restore, inject a higher-priority previously
absent resource, a foreign slot/vacated-backup collision, or an unrelated
file at each boundary. A held PIG must refuse ordinary write acquisition.
Verify all foreign bytes/IDs, the single native attempt, and no rollback.
Late changes can suppress COMPLETED even after native success.
Expected: 98 execution/CLI observations plus a fresh verification for
each completed return; results below are distinguished from expectations.

Local GCC 14.2 strict C89/UBSan (workflow compile flags plus
`-fsanitize=undefined -fno-sanitize-recover=all`): sequence 1673/1673,
review/return 4140/4140, archive 22122/22122, V3 codec 17757/17757,
structure 332/332, Linux scope 113/113. Python 3.12 syntax passed.
Native execution pending CI.
