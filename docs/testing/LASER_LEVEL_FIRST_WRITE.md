# Raw laser level and numbered reference list (Issue #36)

## Why the offset matters

The modern Descent I/II save editor previously displayed the descriptive
`DMLASERS.TXT` reference number as `stored_laser_level + 1`. The
maintainer requested **direct numeric correspondence**: entering **17**
must select the historical reference **17**, *not 18*, and must write the
raw byte **17** on Save and read the same value on reopening.

This is a user-interface convention for the **historical descriptive
reference**. The original game uses zero-based laser-level data for
ordinary lasers (e.g. raw 0 is normal Laser 1); a matching reference-list
number does **not** establish what projectile an unusual raw value will
actually produce in each executable. Raw 0 therefore displays
`0 - (not listed)` because historical text entries begin at 1.

The feature does not change the selected/equipped primary-weapon slot.
The separate historic VB3 2.0a off-by-one problem remains Issue #27.
The old D1 `ListIndex + 1` write defect is documented separately in
`docs/reverse-engineering/LASER_LEVEL_ROUNDTRIP.md`.

## Implementation

- Raw `player.laser_level` is one unsigned byte: **D1** player
  `0x13BD + 42 = 0x13E7`; **D2** player `0x16BD + 42 = 0x16E7`.
- Enter a raw decimal value **0..255** under **Weapons & items**,
  or choose the directly numbered item from the adjacent laser dropdown.
  Both controls remain synchronized; no separate descriptor is shown below.
  Empty, negative, nonnumeric and values greater than 255 are rejected.
- The historical reference-edition selector is now on the first tab
  **Pilots / savegames**. The **Open individual save...** button sits
  in the middle, with the edition selector on its right. This selector
  changes reference descriptions only, never the saved laser byte.
- The redundant base-**Laser** row and its locked ownership checkbox
  were omitted. The underlying possession bit is still preserved.
- The shared header on **every** tab shows the validated save format
  beside the file name: `SAVE.sg0 | DGSS v7 (Descent I)` or
  `SAVE.sg0 | DGSS v22 (Descent II)`. Unsupported and incomplete
  files never display an asserted validated version.
- The description is an independent sparse numeric table. Missing
  numbers remain `(not listed)`. In particular, **17 always displays
  numbered reference 17** and Save writes exactly `0x11` (17).
- No selected-primary value, ownership bit, weapon-ammo value, clock,
  or unknown field is changed as a side effect.
- The existing C89 patch plan extends by at most **one byte** at
  `player+42`, rechecks the source byte and retains ordered, bounded
  original/new values. The same Win32 stage/verify/UTC backup/rollback
  and Restore machinery handles this feature alongside the separate
  timed Cloak/Invulnerability edits from PR #34.
- Do not ship the third-party historical `DMLASERS.TXT` file.

## Automated checks

- C89 tests for direct sparse lookup: D1 shareware and registered,
  D2 demo and registered, missing entries, raw **0, 1, 17, 31, 32, 255**.
- C89 patch plan tests for D1/D2 offsets, unchanged raw values, exact
  requested value, invalid **256**, no unrelated byte entries.
- Win32 integrated Save-copy and Save-with-backup/Restore tests:
  raw **0, 17, 32, 255**, read-after-write, exact one-byte difference,
  unchanged selected weapon/inventory, failed **256** without an output
  or backup. The original save is preserved.
- CI must pass GCC/C89, MSVC/x86 and all Open Watcom Win9x/NT4, W2K
  and XP profiles; linked GUI smoke must still pass.

## Manual XP VM test

Use disposable D1 and D2 game saves, with Descent closed during editing.

1. Open an original save. Note the current raw laser level and
   selected primary weapon. **Save without editing must not change
   the laser byte or any other values.**
2. Type **17** or choose the dropdown item numbered **17**. The
   selected item must begin `17 -`, *not `18 -`*. In D1 registered,
   reference 17 is `Smart missiles`; in D2 registered it is
   `Fire balls`. Switch the edition selector on the **first tab**,
   and verify that only the descriptions change, not the saved value.
3. Save, reopen and check the raw value is **17**. Inspect the game
   behavior, noting which actual effect/projectile appears.
4. Repeat with **32** in D2 registered; label should read
   `32 - Enemy smart missiles`. Also check unusual unlisted values,
   e.g. **255**, can be saved/restored without normalization.
5. Verify **0** remains representable; it appears as
   `0 - (not listed)` due to the one-based historical text.
6. Enter invalid values including **256** and pasted letters. The
   editor must report a validation error and create **no backup**.
7. Confirm selected primary weapon, possession flags, ammunition,
   Cloak/Invulnerable and exact original UTC backup are unchanged
   unless explicitly modified. Test **Restore**.
8. Review the field/label fit at 96 DPI and scaled DPI on the XP
   test machine.

Keep this feature separate from the historical VB3 issue #27.
Do not merge the stacked laser PR before PR #34 is accepted, CI is
green and basic original-game laser tests are confirmed.
