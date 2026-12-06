# Direct Save: verified stage, UTC backup, controlled rollback (PR #19)

## Expected behavior

The game recognizes a single-player slot only under its canonical filename,
e.g. `PILOT.sg0`. Our older **Save edited copy...** action creates a
separately named file, which is useful for testing but not immediately
visible as a slot unless copied/replaced appropriately.

The new **Save** toolbar button therefore updates the currently opened
canonical game save **only when the in-memory editable values differ from
the last loaded file**. It appears **third from the left**. The main folder
picker replaces the original top-left Open-save button; a separate
**Open individual save...** action remains on the Pilot & saves page.

Dirty means changed *raw values*, not changed textbox spelling:
- Lives: compare unsigned 0–255 integer.
- Energy/Shields: compare exact signed 16.16 integers, not rounded display.
- Primary ownership: compare selected known bits with the original full
  mask, preserving reserved and unknown bits.
- Invalid numeric input counts as modified until corrected; Save will
  explain the input error without changing any file.
- Loading an unchanged save disables Save. After a successful direct save
  the editor reloads the canonical slot and Save becomes disabled again.

## File write sequence

**The source file is not renamed until the new file has passed a full
byte-by-byte validation against the original.**

1. Build the same bounded C89 patch plan used by **Save edited copy...**
   for Lives, Energy, Shields and primary weapon ownership. Reject
   unsupported or unrecognized source layouts (D2 requires validated
   registered-style footer).
2. Create a **new staging file alongside the original** using Win32
   `CREATE_NEW`. The original is read-only through this phase.
3. Write only the planned changed bytes, flush, reopen, and compare
   **every byte** with the original and the precise intended patch plan.
   If anything fails, delete only the newly created staging file; keep
   the canonical original name and contents untouched.
4. Determine a unique **UTC timestamp backup** name, e.g.
   `PILOT.sg0-2026-12-06T09-44-22Z`. For a same-second collision,
   select `-1`, `-2`, and so on; never overwrite an existing backup.
5. Rename the original canonical slot to that timestamped backup using
   `MoveFileA`, then re-verify the stage against the preserved original.
6. Rename the fully verified stage into the **canonical filename**.
   Recheck every byte against the backup, then decode the resulting
   game save and confirm the edited fields.
7. If the replacement or verification fails, move the old backup back
   to its canonical name and remove the faulty staging file **only
   after the old name has been safely restored**.
8. If automatic rollback itself fails, do **not** delete the preserved
   backup; report its full path in a prominent error so the user can
   recover manually.

These are two filesystem renames, **not one atomic transaction**.
A sudden power outage or crash between them may leave the canonical
slot absent but the timestamped backup available. The game must be
closed while saving and users should keep a separate backup of any
important pilot data. New code must not claim Windows 95/2000 transactional
replacement guarantees.

## Automated tests

Synthetic native Win32 tests cover both D1 and registered D2:
- a normal direct save preserves the exact original in the timestamped
  backup, and the canonical filename contains only the requested edit;
- two successive writes preserve both backup generations, including
  timestamp-name collisions;
- a no-op edit does not generate a backup;
- invalid input creates no destination or backup;
- a **test-only injected failure after the first rename** proves that
  rollback restores the original canonical path and deletes the
  incomplete temporary output.

The test-only injection flag is enabled for the MSVC and Open Watcom
native test executables, **not** for production EXEs.

## Future Restore backup feature

A separate milestone will show the chronological backups associated with
the selected pilot and slot. Restore should:
- validate the selected backup and its game type;
- preserve the current slot as another timestamped backup;
- write and verify a new canonical file before making it active;
- support a preview and explicit confirmation;
- offer deletion only after independent coverage of corrupt, duplicate
  and orphaned backups.

**PR #19 remains Draft until real Windows 95C and Windows 2000 VM tests
confirm the folder UI, backup naming and source restoration.**
