# Independent Restore source within a receipt-bound recovery review

Extends the [receipt-bound pair review](D1_RECOVERY_BINDING.md) and
complements the [Save-only intent review](D1_RECOVERY_SAVE_INTENT.md).
The receipt format is still 320 bytes; neither the editor nor the
original pair-only or Save-only diagnostic grants write permission.
Restore means a staged copy of a separately selected historical save.

## Three objects, not two

Name roles are derived from the active receipt:

- O: the pre-transaction slot object, possibly at the rotation backup leaf.
- S: the staged object, possibly already at the slot leaf.
- B: the independently selected Restore source, not the rotation backup
  created to preserve O. B's pathname is an explicit separate argument.

The pair diagnostic establishes the current identity, size, hash and
candidate validity of O and S. It cannot establish that S is a copy of B.
Even an exact match to the receipt can describe the wrong historical save.
For ordinary, independently selected, physically distinct B and S:

\[
\operatorname{copy}(B,S) \iff |B|=|S|
  \land \forall\,0\le i<|B|:\ B_i=S_i.
\]

The new C89 dms_d1_verify_restore_copy compares both held binary streams
from offset zero in 256-byte blocks, rejects any length/content mismatch
or I/O error, and requires simultaneous exact EOF. No file-sized memory,
no hash-only equality, no patch construction and no writes. It accepts
matching arbitrary byte sequences (even empty); it is not a DGSS
validator. The caller must require the integrated candidate checks.
Once S passes those checks, exact byte equality gives B the same
content-based result for the same selected installation: there is no
third redundant DGSS parse. The historical provenance caveat remains.

![Independently selected Restore source and exact held-stream copy comparison](../research/figures/d1-recovery-restore-source.svg)

## Native binding and results

The separate dms_d1_bound_restore_recovery API requires an explicit
source path. Missing/empty/malformed path is an argument hold before
acquisition. The path is normalized via the same bounded local ANSI
Win32 path API as the directory arguments, and its parent directory
leaf is separately pinned and observed. UNC/device paths, alternate
data streams, ordinary directory leaves as source files, source-parent
reparse leaves, reparse file leaves and multiple hard links are not
supported. No complete guarantee for every ancestor or mapped writer.

The Save-only and pair-only recovery scopes allow 12 bindings, the
Restore scope allows 13: the original 12 plus B. The source is borrowed
from the strict read-only scope only after the receipt-bound pair
passes the existing candidate checks and the operation is Restore.
Holds in earlier phases do not consult B. Normal 10-entry and rotation
scopes are unchanged.

Fingerprint B from its held stream with the existing CNG helper
(volume/file index, 64-bit size, SHA-256). Reject original, stage or
active receipt identities even if the exact same pathname was already
cached. Other spellings of the same object are refused by the scope.
The three objects may have identical bytes, but never identical IDs.
A missing or unreadable independent source does not fall back to either
receipt object. Check bindings before borrowing B and S for the exact
copy comparison. Reobserve receipt, O and S, then B's full fingerprint,
even if the exact comparison did not match. Check all observed names,
cached absences, metadata, save/game/source-directory bindings and close
results before returning. A successful distinct source adds one data
acquisition and three reuses (borrow B, borrow S, rehash B).
Metadata-only checks are not counted as data acquisitions.

The best overall status remains INCOMPLETE (6). New status 8
(DMS_BOUND_RESTORE_HELD) means that the existing pair/evidence checks
passed but the additional required Restore copy relationship was
unavailable or failed. Earlier holds supersede it. A changed repeated
source fingerprint is EVIDENCE_HELD (4); unstable scope is SCOPE_HELD (3).
The report adds restore=required/checked/status/reobserved; status uses
the existing DmsD1IntegrityStatus. For example:

| Field | Meaning |
|---|---|
| 0/0/0/0 | no Restore requirement (pair-only or Save-only path) |
| 1/0/0/0 | requested, earlier hold prevented comparison |
| 1/0/1/0 | wrong operation or reused receipt object, no copy comparison |
| 1/0/3/0 | unavailable source, no copy comparison |
| 1/1/6/1 | bytes/length mismatch, stable source reobserved |
| 1/1/0/1 | bytes match, source reobserved; only overall status 6 is INCOMPLETE |

Intermediate fields alone are not final results. If the source parent
cannot be pinned the scope holds even when its raw status is stable for
the already acquired pair. The evidence field remains the receipt
evidence flag, separate from Restore reobservation.

Historical selection is **not** proven: a caller could supply a
different currently identical copy of B. Do not infer the originally
selected backup from S or its digest. A future persistent independent
selection witness must bind that source identity/content at preparation.
Neither the old nor new receipt diagnostic implements confirmation,
recovery execution, archiving, activation, full semantics, historical
resource identity or a write gate. Both pending bits (3/3) remain.
No lease survives the diagnostic.

## Reproduction

Use the exact MSVC build in [modern-win32.yml](../../.github/workflows/modern-win32.yml).
The CLI is a read-only research command (exit 3 INCOMPLETE, 1 hold,
2 argument syntax/count error):

    modern/out/dms-activation-win32-tests.exe --bound-restore-recovery SAVE_DIR GAME_DIR BACKUP_SOURCE
    python modern/tools/verify_d1_bound_recovery.py modern/out/dms-activation-win32-tests.exe

The portable copy-verifier unit tests (also existing C89 save intent suite):

    gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all modern/core/dms_d1_edit_integrity.c modern/tests/test_d1_edit_integrity.c -o dms-intent-tests
    ./dms-intent-tests

Synthetic tests use a byte oracle independent of the native copy
comparison, test each receipt namespace state and matching or differing
mission/level contexts, three equal but physically distinct files,
same-directory source, source variants differing by one byte or length,
missing, locked or aliased files, hard links, an ordinary directory
instead of a file and a parent directory junction. They also exercise
wrong operation, earlier receipt/candidate/resource holds, invalid
arguments and all 13 bindings. The original pair-only diagnostic is
cross-checked for selected tests on the very same receipt and files,
including the expected acquisition and reuse deltas. Source and game
directory file contents are compared before/after; synthetic fixture
creation, moves and junction creation happen in disposable directories.

Locally (Linux GCC 14.2, strict C89, UBSan for portable contract/models):
53/53 edit/copy checks (15 additional), 2922/2922 receipt codec,
1558/1558 recovery model and 16034/16034 archive model checks.
332/332 structure, 106/106 scope checks, 27/27 pair observations
with 46/46 component comparisons; guarded review and stage preparation
passed. Python syntax checked.

CI for code commit `70632f0ecac03e0728e2751affdbab2d8fc82757`:
[modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50065823145)
passed on both GCC/Linux and MSVC/x86. Both reported 53/53 edit/copy,
332/332 structure, 1558/1558 recovery and 16034/16034 archive checks;
Linux reported 2922/2922 receipt codec and 106/106 read scope, Windows
89/89 read scope and 403/403 native activation capability checks.
The native integration matrix passed 40/40 pair observations,
43/43 Save-intent cases and 34/34 Restore-source cases (8 incomplete,
23 held, 2 argument holds, 1 CLI argument rejection).
[Experimental Open Watcom/x86 build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50065823010) passed.
No new private reference data or original-game execution in this increment.
