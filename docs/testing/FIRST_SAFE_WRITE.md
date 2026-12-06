# First safe write experiment: change lives in a NEW save copy

> **Historical test plan (PR #16–18):** The earlier **Save edited copy...** button
> is no longer shown in the current UI. These steps document the original
> milestone. For current builds, use **Save** with expendable copies and
> verify the automatically generated UTC backup; the exclusive new-copy
> writer remains covered by automated regression tests.


**Scope:** PR #16 only. No in-place Save feature, no backup-overwrite
workflow, no other field editing. This is a deliberately narrow prototype.

## Technical design

1. Use the established read-only field parser to validate the source and
   calculate a one-byte patch for the original lives field:
   **Descent I DGSS v7 `0x13E5`**, **Descent II DGSS v22 `0x16E5`**.
2. Accepted input range: **0 to 255**, exactly the game player's `ubyte`
   storage. The parser never opens the source for writing.
3. For Descent II, **only registered single-player v22** with a recognized
   952-byte registered footer is accepted. Other D2 variants remain
   readable but are intentionally not writable.
4. Acquire a Windows read-only source handle with write-sharing denied,
   and open the destination using `CreateFileA(..., CREATE_NEW)`.
   No overwrite path exists, even if the user selects the original path.
5. Stream source bytes to the new output, changing **only the lives byte**.
   Re-read source and destination byte-for-byte, allowing no differences
   outside this byte; re-run the normal field reader against the new copy
   to confirm its lives value. Flush before verification.
6. If any step after destination creation fails, delete **only the newly
   created output**, not the source or any pre-existing destination.

Native Windows file operations are isolated in `modern/win32/dms_save_copy.c`.
The common `modern/core/dms_fields.c` prepares but never performs a write,
so the future DOS and Win16 projects can reuse the pure C89 validation.

## UI walkthrough

- Launch the correct PR #16 EXE and open **a disposable copy** of a real
  Descent I save. In `Game & ship`, enter `4` in **New lives** and click
  **Save edited copy...**.
- In the file dialog, choose a path that **does not exist yet**. The proposed
  name inherits the original single-player save slot extension: for example
  `PLAYER.SG4` suggests `TEST.SG4`. If only a bare name is entered, the
  correct `.SG4` suffix is appended (including on old Windows). Rename
  the suggested base name if that destination already exists.
- The successful result is a new, verified copy. The original save should
  still read exactly the same as before.
- Open the new copy in this editor. Only `Lives` should be changed. The
  game may require the filename to follow its normal callsign/slot naming
  convention before it offers the copy in its load menu.
- Try the same output path again: it must refuse to overwrite the existing
  file. Try selecting the source path: it must refuse it as well.
- If the D1 test works, repeat with a **registered D2 v22** save that
  previously displayed valid Omega/afterburner charge values.

**Do not overwrite, delete, or move original game saves.** Test inside
a disposable VM and keep a separate backup of any save used to confirm
that the modified file loads in the actual game.

## CI acceptance

All three GitHub Actions jobs (strict GCC C89, MSVC Win32, Open Watcom
legacy) must pass. On each Windows compiler,
`modern/tests/test_save_copy_win32.c` checks byte-exact copies for D1/D2,
no changes to source, no overwrite of existing or source path,
out-of-range values, unknown save versions and unverified D2 variants.
Only after a real-game comparison should this code be merged into `dev`.
