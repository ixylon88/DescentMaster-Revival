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
  on-disk range, regardless of practical game rules. The editor
  immediately flags these values as `over max`, and the Vulcan HUD
  may wrap. Treat this as an experimental value on disposable saves.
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

**Additional D2 safety concern:** The separate `show_bomb_count`
function declares `char txt[5]` but calls
`sprintf(txt, "B:%02d", count)`. A bomb count of `65535`
would require **eight bytes including the NUL terminator**, which
exceeds the five-byte array. Non-release builds cap this value
to 99; the conditional means release builds may execute this
formatting without that cap. This is a possible original-game buffer
overwrite, not merely visual truncation. The editor now warns in its
status line after applying **secondary Type max** to D2. The preset
still only edits UI fields and never automatically saves.

Treat Type max as an **experimental raw-value facility**, not a safe
gameplay maximum. Especially for D2 bombs, prefer **Game max** when
actually playing. No modification of original-game code or file
format is part of PR #32.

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
4. Press **Type max** under secondary weapons. Verify each valid slot
   displays `65535` and `over max`, and that invalid D1 rows are
   untouched. **Do not load a D2 bomb count of 65535 into the original
   game as a routine regression test**: the historical bomb HUD may
   overwrite a five-byte formatting buffer. Field-only/Save/Restore
   tests on expendable files remain valid.
5. Use both Vulcan buttons: Game max should enter `784`; Type max
   `65535`. The read-only HUD value and warning must remain accurate.
6. Repeat with D2 without rack and with **Ammo Rack** checked. Confirm
   the live missile/Vulcan limits double *before* saving and that
   Game max fills the correct ten missile counts and Vulcan raw cap.
7. Verify each inventory label is on a single line with no text clipped
   or controls overlapping at 96 DPI, higher DPI/scaling and a classic
   Windows VM. The selected-primary suffix must remain meaningful.
8. Save and re-open only expendable files **in the editor**;
   verify both `Game max` and `Type max` raw bytes round-trip,
   backups are present and Restore brings the original bytes back.
   For in-game tests, favor **Game max**. Avoid unbounded D2 mine/bomb
   HUD values such as `65535` because of the original buffer risk;
   `Type max` is not a safe gameplay capacity.

The automated C89 tests verify the pure cap/preset decisions. The
existing Win32 tests cover safe writer and restoration behavior. The
UI's real linked EXEs are smoke-tested by both build scripts.

References:
- [D1 WEAPON.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.C)
- [D2 WEAPON.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.C)
- [D2 POWERUP.H](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/POWERUP.H)

Related: issue #31, cosmetic issue #28, and inventory PR #29.
