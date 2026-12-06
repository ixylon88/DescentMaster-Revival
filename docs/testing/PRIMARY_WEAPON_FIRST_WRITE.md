# PR #18: compact editor and first primary-weapon edits

> **Historical test plan (PR #16–18):** The earlier **Save edited copy...** button
> is no longer shown in the current UI. These steps document the original
> milestone. For current builds, use **Save** with expendable copies and
> verify the automatically generated UTC backup; the exclusive new-copy
> writer remains covered by automated regression tests.


## Layout

The Game & ship page no longer duplicates editable Lives, Energy and Shields
at the bottom. The existing **Shields**, **Energy** and **Lives** value cells
are now their own native Win32 edit fields; the original 780 x 490 logical
client size is restored. On loading a save, Energy and Shields are rendered
from their original signed 16.16 integers at five fractional digits, so
saving without edits is byte-identical.

On **Weapons & items**, the Primary weapons rows now contain checkboxes
instead of static Yes/No strings. The checkbox controls represent *ownership
only*. The Vulcan ammunition count is still displayed read-only.
Secondary weapon flags, counts, equipment flags, laser level/labels, current
weapon selection, cheats, score, and all other fields remain read-only.

**Safety:** The standard Laser ownership slot (0) and the currently
selected primary weapon slot are locked. D1 has 5 editable primary slots,
D2 has 10. These locks are also independently enforced by the shared C89
core; a disabled UI control is not the only safety check.

## File format and write boundaries

The shared save-copy writer remains the one from the tested PRs #16/#17:
- **Only create a NEW destination** using Win32 CREATE_NEW.
- Never write to the original or overwrite an existing target.
- For D2, require the recognized Registered-style v22 footer.
- Copy and compare every output byte with the source; reopen the result
  to verify Lives, Energy, Shields and the primary ownership mask.
- If creation or verification fails, remove only the newly created output.

The primary possession mask is at player +46:
- D1 DGSS v7: 1-byte mask, offset `0x13EB`, slots 0–4.
- D2 DGSS v22: 2-byte little-endian mask, offset `0x16EB`,
  slots 0–9.

The exact original mask is read, and **all bits outside these known slots
must be preserved**. No changes to unrecognized/reserved mask bits are
accepted. Each byte written is derived from the original and the selected
checkboxes; unchanged bytes are omitted from the patch plan. The maximum
patch size rises to **11 bytes** (4+4+1+2), but no buffer or file length is
expanded, and no duplicate writing pathway has been introduced.

Original sources:
- [D1 player structure](https://github.com/videogamepreservation/descent/blob/master/MAIN/PLAYER.H)
- [D2 player structure](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/PLAYER.H)

## VM test checklist

1. Open a **disposable copy** of a Descent I game save. On Game & ship,
   confirm Shields, Energy, Lives are editable **in their original rows**
   and that the lower duplicate input row is gone.
2. Open Weapons & items. Confirm Laser is checked/locked when present,
   and the selected primary weapon is locked. Confirm the Vulcan ammo
   count is still visible and not editable.
3. Change **one unequipped primary weapon ownership checkbox**, e.g.
   Spreadfire, without altering any other field. Click Save edited copy...
   on Game & ship, choose a new filename, reopen that copy in the editor.
   Only the selected weapon possession indicator should change.
4. Verify the game can load the edited save in the VM. Weapon acquisition
   should match the new indicator; test only with expendable saves.
5. Make another NEW copy without changing any values. It must be
   byte-for-byte identical to its source (automated test covers this).
6. Repeat with a Registered-style Descent II save with a recognized D2
   footer. Check a primary weapon that is **not currently equipped**.
7. Try an existing filename and the original source name: both must be
   rejected without overwrite.

The PR deliberately does not enable editing ammunition, secondary weapon
ownership, active weapon selection or the special laser-level byte. These
need separate source-verified write steps.

**CI gate:** strict C89/GCC, MSVC/x86 and Open Watcom/x86 build and test,
including byte-diff regression suites for both games. Do not merge PR #18
before a real-save VM validation.
