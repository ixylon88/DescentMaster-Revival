# Restore timestamped save backups (experimental)

## Purpose

A normal **Save** stores the original `PILOT.sg0` as
`PILOT.sg0-YYYY-MM-DDTHH-MM-SSZ` (optionally followed by `-1`,
`-2`, etc.). **Restore backup...** below the **Pilots (.PLR)** list on the
**Pilots / savegames** page allows
selection of one of those historical versions for the **currently open**
single-player save. This is also available when a save was opened individually
and no game directory or pilot is selected; only the loaded save determines
which timestamped backup is valid. The selection dialog supports standard Windows 95
common-file-dialog behavior.

The entire selected backup is restored without trying to reconstruct
savegame fields or rewriting unrecognized bytes.

## Conservative operation

1. Require a loaded, recognized D1/D2 save, an existing canonical save
   path, and a selected filename with the exact UTC timestamp convention
   of **that same slot**. Wrong pilot/slot or other names are rejected.
2. Read/validate both saves. A registered-layout D2 backup requires the
   recognized footer. Reject incompatible versions and unknown layouts.
   An exact same-byte selection returns **no changes**.
3. Copy the backup to a uniquely created staging file beside the save,
   flush it, and verify **every byte** against the selected backup.
4. Preserve the current save as a **new**, unique UTC timestamped backup.
   This is a separate generation; the selected historical backup remains
   untouched.
5. Re-verify the staging file, rename it to the canonical slot, re-verify
   the activated file byte-for-byte and confirm it decodes.
6. On a failed rename or validation, attempt automatic rollback with the
   existing shared Save/Restore activation helper. If rollback itself
   fails, leave the previous current save at its newly timestamped path
   and show that exact recovery location. No backup is silently deleted.
7. Reload the canonical slot and pilot list after success.

The previous direct Save implementation and Restore now use the **same**
staging activation/rollback sequence. Their validation differs:
- Save: only the explicit shared-C89 byte patch plan may differ.
- Restore: the final file must equal the chosen backup **in full**.

Neither operation uses `ReplaceFile`, `MoveFileEx`, transactional NTFS
assumptions or an API imported only by newer Windows editions.

## What this does not guarantee

These are still **two individual MoveFileA renames**, not a single atomic
transaction. A crash or sudden power outage between them can leave the
normal slot name absent, with the previous current version preserved
under the newly created UTC backup. As before, keep important independent
backups and close the game while using the editor.

This first iteration handles **existing valid canonical saves only**;
recovery of an already missing/corrupted canonical filename, pilot
migration, deleting generations and editing PLR files remain separate
features.

## Tests and acceptance

Native Win32 tests use synthetic D1 v7 and registered-style D2 v22 saves:
- normal Save then Restore preserves selected original bytes exactly;
- the prior current save survives as an additional timestamped backup;
- selected older backups are unchanged and collision-safe;
- restoring identical bytes is a no-op;
- a backup belonging to another slot is rejected;
- injected second-rename failure restores the previous canonical name
  and data without damaging older backups.

**CI and actual historical-OS functional results must be reviewed
before merging.** For manual testing, use expendable game saves and
VM snapshots. Test a normal edited save, restore its UTC version, confirm
that Descent itself can load the slot, and confirm both historical
backups remain readable. Run an independent test on Win95/98/ME, NT4,
Windows 2000 and later systems before claiming platform certification.

The optional filesystem-aware replacement optimization is tracked in
[issue #20](https://github.com/ixylon88/DescentMaster-Revival/issues/20).
