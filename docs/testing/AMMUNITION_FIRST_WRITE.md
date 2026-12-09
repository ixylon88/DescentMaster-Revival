# Ammo editing: Vulcan / Gauss and secondary ammunition

## Supported fields

This milestone enables **raw 16-bit ammunition** editing for known single-
player D1 `DGSS` v7 and registered-style D2 `DGSS` v22 save layouts:

| Value | Descent I | Descent II |
| --- | --- | --- |
| `primary_ammo[1]` | Vulcan reserve | Shared Vulcan / Gauss reserve |
| `secondary_ammo[0..4]` | Five missile types | First five missile types |
| `secondary_ammo[5..9]` | Not present | Remaining five missile types |

Each field is a little-endian **unsigned 16-bit integer (0–65535)**.
That is the stored representation, **not a promise of an in-game
capacity**: original game logic may impose smaller or equipment-dependent
pickup caps, scale a displayed HUD quantity or adjust it on load/fire.

The single shared C89 patch planner uses the existing independent
save-field reader and exact physical byte offsets:

- D1 player start `0x13BD`, ammo block at player + 48.
- D2 player start `0x16BD`, ammo block at player + 50.
- Vulcan/Gauss reserve at ammo block + 2 (primary index 1).
- Secondary slot `i` at ammo block + `2*weapon_count + 2*i`,
  where weapon_count is 5 (D1) or 10 (D2).

The plan preserves all unrelated primary-ammo slots, D1/D2 weapon
possession masks, the currently selected weapons and unknown bytes.
An absent secondary weapon can retain a nonzero ammunition count.
Neither enabling/disabling ownership nor changing ammo automatically
changes the other field. **No automatic zeroing** occurs without
original-game behavioral evidence.

## How Save works

The Vulcan/Gauss textbox now shows **Raw** ammunition (0–65,535)
and a read-only **In game** shot-count preview directly underneath.
Secondary quantity and the stored possession **Flag** remain
independently editable. The game may
report a missile as unavailable when its ammo is zero, even if its
possession flag is set: both conditions matter. Neither setting is
implicitly changed when the other is edited.

Source-defined Vulcan/Gauss raw and displayed maxima:

| Game | Raw saved maximum | Game HUD shots maximum |
| --- | ---: | ---: |
| Descent I | 784 | 10,000 |
| Descent II | 1,568 | 20,000 |

The HUD uses `f2i(raw * VULCAN_AMMO_SCALE)`. D1 defines the scale as
`0x198300/2`; D2 defines it as `0xCC163`. **The raw textbox now
always contains only decimal digits** (for example, `784`); the
read-only in-game preview shows `10000` below it. A raw value of
`10000` is also a permitted u16 input and reproduces the original
game's overflowed HUD result: **−3514** for signed D1, **62018**
for unsigned D2. The preview marks values above the normal game
capacity as **over max**, without modifying or refusing the u16
value. Avoid extreme values except for testing with throwaway saves.

**Follow-up correction from actual gameplay:** An apparent unlimited-ammo
effect was disproved by tracking the raw count during firing. In D1,
**raw 65,535 → 65,530** corresponds to **HUD −16,013 → −16,077**.
The underlying ammunition decreases normally; only the signed 32-bit
fixed-point HUD display is misleading after overflow. Large negative
numbers can stretch the HUD layout. Do **not** describe this as an
unlimited-ammunition exploit or introduce an unnecessary cheat switch.
D1 and D2 game load/edit behavior was tested manually; historical-OS
compatibility and extreme-value behavior still require separate checks.

- Secondary ammo input is a strict 0–65,535 decimal integer.
- Flags are stored separately; the currently selected secondary weapon
  cannot be removed, and unknown bits are preserved.
- Invalid input makes the file dirty but cannot begin file replacement.
- A byte-identical Save is a no-op and creates no new backup.
- Only changed bytes enter the common C89 patch plan. At most **35**
  bytes differ: 9 stats, 2 primary ownership, 2 secondary ownership,
  2 Vulcan ammo and 20 D2 secondary ammo.
- The same Win32 `CREATE_NEW` writer creates and flushes a stage file;
  rereading checks *every byte* against the planned modifications.
- Existing Save activation preserves the original as a UTC timestamped
  backup and independently checks the activated canonical file. The
  Restore feature remains available to return to that prior state.

### Unchanged safety boundaries

Only recognized registered-style D2 v22 footer saves are writable; other
D2 editions and unknown layouts are read-only. The two-rename activation
remains **not transactionally atomic**, including on NTFS. Keep the game
closed and use expendable copies when testing.

No third-party game files, actual private saves, original executables or
decompiled source are committed.

## PR #25 startup regression and fix

The first PR #25 builds linked and passed data tests but **none of the
three Win32 GUI executables opened** (reported on December 9, 2026).
Root cause: `DMS_PAGE_CONTROLS_MAX` in `win32/main.c` was still **80**,
while the new ammunition-enabled Weapons page registers **83**
child controls. The last controls failed to register, causing
`WM_CREATE` to return failure and the whole application window
to disappear before being shown.

The registry capacity is now **128**. To prevent another false-green
build, both PowerShell build scripts invoke
`tests/Test-GuiStartup.ps1` on the actual linked EXEs when tests are
enabled. The `--ui-smoke` command line constructs the real main window
and all its controls, destroys it without displaying the interface,
and returns success **only if WM_CREATE completes**. These tests run
for Win9x/NT4, W2K, XP and modern MSVC builds.

The original issue does not involve save-file writing. Nevertheless,
**do not use the earlier PR #25 artifacts**; use a later successful
build with this GUI-startup check, and verify it visually before
editing expendable saves.

## Regression and tomorrow's manual checks

Automated tests exercise both D1 and D2 using synthetic fixtures, including
C89 byte offsets, plan ordering, raw 65535 limit, 65536 rejection,
`CREATE_NEW` collisions, exact whole-file comparison, original immutability,
UTC backup collision, no-op, deliberately injected second-rename failure and
Restoring a previous value.

For real-save tests in a VM or a disposable game directory:

1. Open one D1 and one D2 registered save. Record the original Vulcan and
   missile values as well as whether the owning weapon is checked.
2. Change only Vulcan ammunition. Save and reload in the **editor**, then
   load the slot in the **game**. For D2 check the shared Gauss reserve.
3. Change just the first and last valid secondary ammo entries and then
   several entries at once. Ensure D1 has exactly 5 enabled ammo edits
   and D2 has 10.
4. Try 0, 1, a typical legitimate game value, 65535 and an invalid 65536
   (plus blank/non-digit input). The writer must reject invalid values,
   not truncate, and keep the original file untouched.
5. Confirm changing ammo did not toggle weapon ownership or a selected
   weapon, and toggling an optional weapon did not erase its ammo.
6. Inspect the UTC backup, restore it, reopen the original and verify that
   both the former and restored versions are still accessible.
7. Repeat on whichever Windows guest is convenient. Runtime success
   alone is not evidence that the game accepts unusual ammo counts.

Report only field values and observed behavior; do not upload actual
private saves. Merge PR #25 only after the CI and user tests are reviewed.
