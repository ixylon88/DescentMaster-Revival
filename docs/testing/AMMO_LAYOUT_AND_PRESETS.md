# Ammunition UI layout, per-row limits and max-value presets

## Behavior

This draft feature changes the **presentation and edit assistance only**.
Save format, ownership flags, selected weapons, original save bytes,
C89 source verification, Win32 CREATE_NEW staging and UTC
backup/rollback/Restore are untouched.

The three weapon/inventory sections share the existing 780 × 490
logical client area:
- Primary: wider labels, raw Vulcan/Gauss field and its separate
  in-game HUD preview / invalid / over-max warning.
- Secondary: all five D1 or ten D2 ammunition fields, individual
  **over max** / **invalid** indicators and a separate ownership checkbox.
- Inventory: moved right with **single-line labels**; the D2 headlight
  ON/OFF information remains visible and read-only.

Actual Win32 control creation and inventory text fitting are checked by
the GUI smoke test on all four linked executables. Human visual checks
at both 96 DPI and scaled DPI still matter.

## Source-derived maximum ammunition

| Slot | Descent I | Descent II | Descent II with Ammo Rack |
| --- | ---: | ---: | ---: |
| Vulcan / shared Gauss raw | 784 | 1568 | 3136 |
| Concussion | 20 | 20 | 40 |
| Homing | 10 | 10 | 20 |
| Proximity | 10 | 10 | 20 |
| Smart missiles | 5 | 5 | 10 |
| Mega | 5 | 5 | 10 |
| Flash | – | 20 | 40 |
| Guided | – | 20 | 40 |
| Smart mines | – | 15 | 30 |
| Mercury | – | 10 | 20 |
| Earthshaker | – | 10 | 20 |

The underlying game-supported values come from D1/D2 `WEAPON.C`.
The **D2 Ammo Rack doubles carrying capacity**, not stored ammo.
D1 bit 0x80 is not Ammo Rack; it means radar enemies, so capacities
remain unchanged in D1 even when that bit is present.

### Preset buttons

Two **Game max** / **Type max** pairs appear at the bottom of the
primary (Vulcan/Gauss) and secondary groups.

- **Game max** sets the source-defined current maximum, calculated
  from the live *unsaved* D2 Ammo Rack checkbox. On the secondary side,
  this fills **all valid rows**, not just the selected missile. D1's
  unavailable sixth through tenth rows remain blank and disabled.
- **Type max** sets decimal **65535**, the full `unsigned short`
  on-disk range, **except D2 Proximity (slot 2) and Smart Mines (slot 7),
  which are capped at 99 for original-game HUD memory safety**.
  Other Type max values may exceed their normal pickup limits and
  display `over max`, and the Vulcan HUD may wrap. The UI shows
  the D2 bomb exception as a short footnote below the secondary rows.
  The cap also applies to manually entered D2 bomb values, not just
  the preset action. Treat the other high raw values as experimental.
- Neither button changes ownership flags or saves files automatically.
  The user must press **Save** to persist the changes.

### Practical result and original HUD limitation (9 December 2026)

The tester reports that the revised editor **runs**, secondary ammo
values are available and functional in the original games when populated
with **Type max**, and ordinary secondary weapons show their ammunition
as expected. The exceptions are bomb/mine counters: with five-digit
stored ammunition the original game displays only part of the count.
This is an **in-game HUD limitation**, not evidence that the saved u16
ammo was truncated.

The original D1 and D2 `GAUGES.C` code prints secondary ammunition
with `%03d` into a narrow hard-coded HUD area. **This format specifies a
minimum of three digits, not a maximum**; the surrounding display
coordinates/region cannot reliably accommodate five.

**Protective editor change (issue #33):** D2 bomb counts are now limited
to **99** to fit the five-byte `"B:99"\0` HUD string. This applies
to **both** D2 Proximity Mines and Smart Mines. `Game max` continues
to use the original game pickup capacities (including Ammo Rack), while
`Type max` fills **99** for these two slots and **65535** for
other secondary ammunition. The shared C89 patch planner rejects
manual bomb counts of 100 or more, even if the save writer is invoked
without the GUI. No previous save is silently modified: an old save
holding an unsafe count remains readable and the editor shows
`unsafe`, but Save requires correcting the count first.

**Additional D2 safety concern:** The separate `show_bomb_count`
function declares `char txt[5]` but calls
`sprintf(txt, "B:%02d", count)`. A bomb count of `65535`
would require **eight bytes including the NUL terminator**, which
exceeds the five-byte array. Non-release builds cap this value
to 99; the conditional means release builds may execute this
formatting without that cap. This is a possible original-game buffer
overwrite, not merely visual truncation. The editor now avoids this condition in newly written saves:
the D2 bomb footnote and the status line explain the 99-count
exception to **secondary Type max**. No file is automatically saved.

Type max remains an **experimental raw-value facility** for
other weapons, not a safe gameplay maximum. D2 bomb counts are
preventively capped at 99 in our editor; no modification of original-game
code or save-file format is part of PR #32.

Original references:
- [D1 GAUGES.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAUGES.C)
- [D2 GAUGES.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/GAUGES.C)

### Manual acceptance

Use expendable D1/D2 registered saves:

1. Open D1. Verify the five valid missile rows, their independent flags,
   each warning and the five disabled D2-only rows.
2. Set one D1 missile to its maximum and one above maximum. Confirm only
   the latter displays `over max`. Type/paste `65536` and verify
   `invalid`, with Save still rejecting it.
3. Press **Game max** under secondary weapons. Check the five values
   `20,10,10,5,5`. Verify no ownership checkbox changed and **no save
   happened** until Save is pressed.
4. Press **Type max** under secondary weapons. Confirm that every
   valid **D1** slot shows `65535` and `over max`, and invalid D1
   rows remain untouched. In **D2**, Proximity and Smart Mines must
   show **99** (`over max` relative to normal pickup capacity), while
   the other eight slots show `65535`. Confirm that the in-page
   note about original-game HUD safety is visible in D2 only.
5. Use both Vulcan buttons: Game max should enter `784`; Type max
   `65535`. The read-only HUD value and warning must remain accurate.
6. Repeat with D2 without rack and with **Ammo Rack** checked. Confirm
   the live missile/Vulcan limits double *before* saving and that
   Game max fills the correct ten missile counts and Vulcan raw cap.
7. Verify each inventory label is on a single line with no text clipped
   or controls overlapping at 96 DPI, higher DPI/scaling and a classic
   Windows VM. The selected-primary suffix must remain meaningful.
8. With expendable D2 saves, manually enter Proximity and
   Smart Mine values **0, 99, 100, 65535**. The first two must be
   accepted; the last two must show `unsafe` and refuse saving.
   Also check that an existing save with a large bomb count loads
   without silent clamping, but cannot be saved until corrected.
9. Save and re-open only expendable files **in the editor**;
   verify both presets' raw bytes, backups and Restore. For ordinary
   gameplay, **Game max** remains the recommended setting; very high
   raw counts for other weapons are still experimental.

The automated C89 tests verify the pure cap/preset decisions. The
existing Win32 tests cover safe writer and restoration behavior. The
UI's real linked EXEs are smoke-tested by both build scripts.

References:
- [D1 WEAPON.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.C)
- [D2 WEAPON.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.C)
- [D2 POWERUP.H](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/POWERUP.H)

Related: issue #31, cosmetic issue #28, and inventory PR #29.
