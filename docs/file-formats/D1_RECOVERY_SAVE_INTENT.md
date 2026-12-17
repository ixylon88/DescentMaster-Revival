# Independent Save intent within a receipt-bound recovery review

Extends [PR #204's receipt-bound diagnostic](D1_RECOVERY_BINDING.md)
without changing the 320-byte receipt, the original pair review, the
editor, or the existing [independent edit contract](D1_REGISTERED_VALIDATION.md).
The new entry point requires a separately supplied DmsD1EditIntent.
It is a read-only, modern Windows research diagnostic.

## What the receipt cannot prove

A well-formed receipt can record the correct file identity, length and
SHA-256 of a stage containing an *unwanted* change. Even when both
DGSS v7 candidates and their currently selected resources pass all
existing checks, those results do not establish the intended byte
relationship between Original O and Stage S.

For independently supplied requested values I, the existing
dms_d1_verify_edit_output constructs the expected raw player window
from O and I; every other byte must be preserved. The output length
must also equal that of O. If W is the editable window and E(O,I)
the independently specified expected contents, the relation is

\[
|S| = |O|\quad\land\quad
\forall i:\ S_i = \begin{cases}
E(O,I)_i & i\in W,\\
O_i & i\notin W.
\end{cases}
\]

The existing verifier also rejects unsupported format and invalid
intent groups or raw values. Do not derive I from the stage, a
receipt digest or a patch plan. The caller must have gathered it
independently, e.g. when the user originally requested an edit.

![Receipt-bound Save intent comparison](../research/figures/d1-recovery-save-intent.svg)

## Bound observation and statuses

- Explicit Save-only API dms_d1_bound_save_recovery requires a non-null
  intent; a missing argument fails before acquisition. It snapshots
  the supplied values for the duration of the call.
- The original receipt discovery, three-state role selection, scope
  checkpoint and independently resolved candidate checks are unchanged.
- Only if the pair is INCOMPLETE and the receipt's operation is Save
  are Original and Stage borrowed from the same already held streams.
  Run dms_d1_verify_edit_output with the independent intent. Neither a
  new path data acquisition nor independent patch construction occurs.
  Two additional cached-stream borrows; capacity remains 12.
- Restore has a different contract (selected backup source and exact
  staged-copy relationship). It cannot pass the Save-only entry point.
- Reobserve the receipt, both full file hashes and all scope/path
  bindings after the new comparison, even if it held. Repeated
  fingerprint and scope holds override the intermediate edit result.
  The best possible final outcome is still INCOMPLETE (6).
  New final status 7 (DMS_BOUND_EDIT_HELD) means the pair and evidence
  passed existing checks, but the required Save comparison was not
  carried out or failed. Earlier discovery/namespace/scope/evidence/
  pair holds retain their previous meanings.
- The report includes edit=required/checked/status. The status is the
  existing DmsD1IntegrityStatus (0 OK, 1 argument, 2 format, 3 IO,
  4 intent, 5 plan, 6 output). Status is raw diagnostic information:
  1/0/0 means requested but not reached, NOT that edit integrity passed.
  1/1/0 is a successful comparison only when final status is 6;
  0/0/0 is the original pair-only diagnostic, without edit evidence.

Independent historical intent persistence, a receipt version binding
the intent itself, Restore-source evidence, full semantics, historical
resource identity, final confirmation and recovery execution remain open.
A matching independently supplied intent is not proof it was the
historical one. Do not automatically rederive the intent by comparing
the files. No archival/rollback/move authority, no write gate,
no permission after handles close. Pending remains 3/3.

## Reproduction

Build the native MSVC test executable as in
[modern-win32.yml](../../.github/workflows/modern-win32.yml). The
existing test-only CLI raw intent parser is shared with the installation
review diagnostic. The new command takes exactly 16 decimal raw fields:

    modern/out/dms-activation-win32-tests.exe --bound-save-recovery SAVE_DIR GAME_DIR GROUPS LIVES ENERGY SHIELDS PRIMARY SECONDARY INVENTORY VULCAN AMMO0 AMMO1 AMMO2 AMMO3 AMMO4 CLOAK INVULNERABLE LASER
    python modern/tools/verify_d1_bound_recovery.py modern/out/dms-activation-win32-tests.exe

Field order and units are the existing DmsD1EditIntent contract. Do
not interpret CLI numbers as authenticated history. The CLI returns 3
for INCOMPLETE, 1 for holds, 2 for argument syntax/count errors. The
original --bound-recovery command retains its pair-only behavior
and adds edit=0/0/0 to its report.

The existing synthetic driver constructs independent receipt IDs and
digests for the actual bytes with ctypes, hashlib and zlib; it reuses
the separately implemented Python edit fixture generator and all eight
edit modes from installation review (including a no-op). It compares
both diagnostics on the same immutable fixture and checks that no new
streams were acquired. It exercises all three role states; wrong
requested lives; unexpected thumbnail/other raw player byte changes
despite a matching receipt; invalid intent groups/values; Restore
operation; earlier receipt/scope/candidate/context/resource failures;
and invalid command syntax. Compare directory contents before and after.
All fixture writes/moves are performed only by the Python driver in
disposable directories.

Locally executed on Linux GCC 14.2, strict C89 with UBSan for edit
integrity: 38/38 independent edit checks; 332/332 structure, 106/106
scope and 27/27 pair cases with 46/46 component comparisons.
Guarded review and stage preparation passed. Python syntax checked.
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50047081728)
on code commit a6361104958747f70ee26ea48c7365fed7b4b9f7 passed
all 43 new Windows test observations (24 INCOMPLETE, 16 expected
holds, 3 CLI argument rejects); 402/402 native activation checks
(including missing intent), 40/40 prior receipt-bound observations,
89/89 Windows scope checks, and 38/38 edit integrity checks.
Both Linux and Windows passed 332/332 structure, 1558/1558
recovery model, 16034/16034 archive model and 27/27 pair cases
with 46/46 component comparisons. Linux passed 106/106 scope checks.
The [legacy build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50047081740)
passed without executing the new Windows diagnostic. No new
private reference data or original game execution in this increment.

The subsequent [Restore-source diagnostic](D1_RECOVERY_RESTORE_SOURCE.md)
implements the separate staged-copy comparison, not historical selection.
