# Persistent inventory editing — D1/D2

This experimental PR extends the **same C89 byte planner** and verified
Win32 Save/backup/Restore code used for the earlier weapons and ammunition
milestones. The file on disk contains a 32-bit `player.flags` word at
**D1 0x13BD + 28 = 0x13D9**, or **D2 0x16BD + 28 = 0x16D9**.
Only the following source-confirmed persistent flags are editable.

| Inventory | Raw flag | D1 | D2 |
| --- | ---: | :---: | :---: |
| Blue key | 0x0002 | Yes | Yes |
| Red key | 0x0004 | Yes | Yes |
| Yellow/gold key | 0x0008 | Yes | Yes |
| Full map | 0x0040 | Yes | Yes |
| Quad lasers | 0x0400 | Yes | Yes |
| Ammo rack | 0x0080 | **No** | Yes |
| Energy converter | 0x0100 | **No** | Yes |
| Afterburner equipment | 0x1000 | **No** | Yes |
| Headlight ownership | 0x2000 | **No** | Yes |

**Important edition difference:** bit `0x80` means *radar enemies* in
D1, **not** ammo rack. D1's converter-looking bit also has a distinct
historical meaning. These D2-only checkboxes are disabled and unselected
in D1, and the shared C89 writer rejects attempts to modify their bits.

## Intentionally read-only

- `PLAYER_FLAGS_CLOAKED (0x0800)` and
  `PLAYER_FLAGS_INVULNERABLE (0x0001)` are transient effects with
  separate in-game expiration timestamps. Display their stored flag
  but do not toggle it independently of those timestamps.
- `PLAYER_FLAGS_HEADLIGHT_ON (0x4000)` is a separate D2 on/off state.
  Show whether it was set, but edit **headlight possession** only.
  The original ON bit remains byte-exact even when ownership changes.
- Every other unknown or unrelated player-flag bit is also preserved.

We deliberately do not synthesize gameplay side effects. E.g. obtaining
afterburner equipment in D2 normally also fills its separate charge
field in `POWERUP.C`; this first pass **only edits ownership** and
leaves the existing charge as-is. Likewise, changing keys does not
alter already-open doors or the map. Those depend on game state.

## Manual game observations — 9 December 2026

Reported by the tester during hands-on Descent I/II testing:

- **Full map (D1): confirmed.** Previously unvisited rooms appear as
  **blue outlines** on the in-game map when the flag is set.
- **Full map (D2): confirmed.** Previously unvisited rooms likewise
  appear as **blue outlines** on the in-game map.
- **Headlight on (D2): recognized.** The tester confirmed the
  **lamp-on state** was recognized. Keep this distinct from ownership:
  the editor permits changing the headlight **possession** flag while
  the separate saved `HEADLIGHT_ON` bit remains read-only.
- **Keys (D1/D2): confirmed working** in the tester's original-game
  checks. No per-color door/level matrix was recorded separately.
- **Quad lasers (D1/D2): confirmed working** in the original games.
- **Afterburner (D2): confirmed working** during gameplay.
- **Energy converter (D2): confirmed working** during gameplay.
- **Ammo Rack (D2): editor warning confirmed.** The tester reports
  that the updated equipment-dependent `over max` indication works
  as expected. Original source confirms the doubled ammo capacity.
  A separate practical ammo-pickup threshold test was not explicitly
  reported, so do not mark the pickup limit as game-tested.

These observations confirm the tested gameplay paths but not effect
timers, the Ammo Rack pickup behavior or the entire historical-Windows
compatibility matrix.

## D2 Ammo Rack: original gameplay rules

The Descent II Ammo Rack **doubles the maximum carrying capacity** of
both the shared Vulcan/Gauss reserve and all ten secondary missile types.
The original `POWERUP.H` defines the standard maximum Vulcan raw count
as `392 * 4 = 1568`; `WEAPON.C` doubles the normal ammunition
maximum when `PLAYER_FLAGS_AMMO_RACK` is present. The HUD scales
the stored raw count independently.

| D2 ammunition | Without rack | With rack |
| --- | ---: | ---: |
| Vulcan/Gauss raw | 1568 | 3136 |
| Vulcan/Gauss displayed shots | 20000 | 40000 |
| Concussion | 20 | 40 |
| Homing | 10 | 20 |
| Mega | 5 | 10 |

The rack **does not itself add ammunition**; it raises the game's
ordinary limit for subsequent pickups. Other secondary limits are
doubled from the values in the original `Secondary_ammo_max` array.

The editor does not clamp or normalize high stored counts. Its Vulcan
`over max` **warning now respects the current D2 Ammo Rack
checkbox**, even before the checkbox is saved: raw 1569 through 3136
is within the rack capacity, while raw 3137 and above remains
`over max`. In D1, the same 0x80 player flag means radar enemies
and **must never** be interpreted as an Ammo Rack. The numeric
HUD preview remains source-derived, with no other change in scaling.

Recommended remaining manual test: in D2, enable Ammo Rack, save,
load in the game, consume/pick up Vulcan or missiles beyond their
normal limits; compare this with the same save without the rack.
Observe that simply checking the flag does not fill the ammo.

Original source:
- [D2 WEAPON.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.C)
- [D2 POWERUP.H](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/POWERUP.H)

## Functional acceptance — 9 December 2026

The tester accepts the persistent inventory editing milestone in PR #29
as **functionally complete** after checking keys, quad lasers, map,
headlight state, afterburner, energy converter, and the updated
Ammo Rack-aware `over max` indicator. No further functional changes
are requested for this PR. Keep the future UI layout, per-missile
warnings and Game max / Type max actions in **issue #31**; timed-effect
editing is deferred to **issue #30**.

The CI smoke tests verify actual linked Win32 startup, C89 field patches
and native Save/copy/backup/Restore behavior. They are **not** proof
of every historical Windows version or all untested in-game interactions.

## Verification and test protocol

The editor uses the same UI Save button, strict source-byte validation,
exclusive `CREATE_NEW` staging, whole-file byte comparison, UTC backup,
rollback and Restore. A maximum of **39 changed bytes** may be planned,
including the four inventory bytes. Only changed individual bytes are
patched; unknown bits must remain identical.

1. Open **copies** of a registered D1 and D2 single-player save. Record
   keys, full map, quad lasers and the D2 equipment/charge state.
2. Toggle one key and Save. Reload in the editor and in the original
   game; check the correct colored door access.
3. Toggle full map and quad lasers separately, then together.
4. With D2, toggle ammo rack, converter, afterburner and headlight
   ownership. Pay special attention to afterburner charge versus
   ownership and the independent headlight **(on/off)** indicator.
5. In D1, check that D2-only inventory rows are unavailable. Never
   change radar-related D1 bits by toggling D2 equipment.
6. Confirm that cloak and invulnerability are **display-only**, and
   that timers, headlight-on state, unusual bits, ammo, weapons and
   scores remain unchanged when saving inventory.
7. Test no-op, a valid Save with UTC backup and Restore back to the
   original, plus one invalid request through native regression tests.
8. Finally run representative Win95/98/NT4/2000/XP compatibility
   smoke tests separately; CI verifies build/Win32 startup but not
   real gameplay on each historical OS.

No copyrighted executables, save files, private VB3 reconstructions or
third-party original source are included.

Source references:
- [Descent I PLAYER.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/PLAYER.H)
- [Descent II PLAYER.H](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/PLAYER.H)
- [Descent II POWERUP.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/POWERUP.C)
