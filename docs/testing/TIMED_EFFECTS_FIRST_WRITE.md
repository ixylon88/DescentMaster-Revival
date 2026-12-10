# Timed Cloak / Invulnerability – safe 30-second presets (Issue #30)

## Source evidence and byte layout

Original Descent I and Descent II `PLAYER.H` define
`PLAYER_FLAGS_INVULNERABLE = 1`, `PLAYER_FLAGS_CLOAKED = 2048`,
and two signed `fix` (16.16) timestamps
`cloak_time` and `invulnerable_time`. Both durations are
`F1_0 * 30`. In `POWERUP.C`, normal pickups set the respective
timestamp to `GameTime` and enable the flag. In `GAME.C`, expiry
is evaluated as `GameTime - effect_start > 30 * 65536`.

D1/D2 `STATE.C` serializes `GameTime` just before the player record
and restores it when loading a normal game. D2 secret-level
restore has distinct special-effect handling and is **not** equivalent
to a normal manual SG-slot restore.

| DGSS format | Player block | Saved GameTime | Cloak start | Invulnerability start |
| --- | --- | --- | --- | --- |
| D1 v7 | `0x13BD` | player - 4 | player + 84 | player + 88 |
| D2 v22 | `0x16BD` | player - 4 | player + 108 | player + 112 |

All offsets above are *zero based* and read as **signed little-endian
32-bit** values (fixed point, 65536 ticks per second). The `GameTime`
value is **not** interchangeable with the player's total time played.

Sources:
- [D1 PLAYER.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/PLAYER.H);
  [D1 POWERUP.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/POWERUP.C);
  [D1 GAME.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAME.C);
  [D1 STATE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C).
- [D2 PLAYER.H](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/PLAYER.H);
  [D2 POWERUP.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/POWERUP.C);
  [D2 GAME.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/GAME.C);
  [D2 STATE.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/STATE.C).

## User controls (Game / ship settings page)

Both timed fields offer three **explicit** options, distinct from
persistent inventory ownership checkboxes:

- **Keep**: the initial default, with an approximate remaining-time
  preview when the original timestamp is consistent. All existing
  effect flags and original timestamps remain **byte-for-byte unchanged**.
  Nonstandard/future/expired timestamps have an unknown-time preview.
- **Turn off**: clear just the corresponding effect flag; deliberately
  preserve its historical timestamp, even if unusual.
- **Renew 30 s**: set the corresponding flag and **set that effect's
  start timestamp equal to saved GameTime**. Do not alter the other
  effect, the global GameTime, or any unrelated bytes.

At saved GameTime close to the conservative 32-bit/Descent II wrap
boundary (D2 GAME.C resets its clock above 0x7fff - 600 s), a renewal
is rejected rather than promise 30 seconds that cannot be guaranteed.
Disabling or keeping an effect still works.

A selection merely edits the UI. A separate **Save** action builds
the ordinary C89 patch plan, performs the existing Win32
CREATE_NEW/stage/verify/UTC backup/rollback logic, and rechecks
decoded timestamps and flags before accepting the final file.
Restore reinstates the exact original game save from the backup.

## Developer / automated tests

- C89 synthetic D1/D2 fixtures: raw GameTime and both timestamps,
  positive/expired/future previews, Keep/Turn off/Renew, shared flag
  byte and patch sort order, exact source immutability, invalid action.
- Win32 synthetic D1/D2 fixtures: exact allowed byte differences in
  Save-copy, invalid-action rejection before output, direct Save with
  original UTC backup, complete Restore byte equality.
- Build both modern MSVC/x86 and GCC/C89, and legacy Open Watcom
  Windows 9x/NT4, Windows 2000 and XP profiles. Run actual GUI
  startup and label-fit smoke checks.

## Manual original-game acceptance (still required)

Use **disposable saves and a virtual machine**. Exit the game before
editing or restoring, and retain at least one untouched backup.

1. In D1 and registered D2, save while cloaked and invulnerable if possible.
   Observe whether the Keep option preserves the previous state and
   approximate remaining seconds on load.
2. Set **Renew 30 s** for only Cloak, save, load the game, verify
   cloak works and expires in approximately 30 seconds. Verify
   invulnerability and all unrelated inventory remain unchanged.
3. Set **Renew 30 s** for Invulnerability, save, load, verify it
   expires normally. In a separate expendable save test **Turn off**
   for one or both flags; confirm they no longer apply.
4. Confirm an untouched timer (including unusual raw timestamps) never
   changes when editing ammunition or another persistent item.
5. Compare the UTC backup against the unmodified save and test Restore.
   Check 96 DPI and scaled DPI: both dropdowns are readable and no
   labels or controls overlap.
6. Do not claim original-game compatibility until real D1/D2 tests pass.
   Review secret-level transitions independently.

This feature never patches original Descent binaries and does not
claim to address historical timing bugs in all executable builds.
