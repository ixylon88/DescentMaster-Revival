# Read-only fields from Descent I/II DGSS saves

The independent ANSI C89 field reader reports only a small set of confirmed
fields for the **known SG header versions** (D1 v7 and D2 v22). No save file is
modified. These offsets were checked against the archived historical file
layout research and six private SG samples (never committed).

| Field | Size / representation | D1 (v7) | D2 (v22) |
| --- | --- | ---: | ---: |
| Description | 20 bytes, display-safe text | `0x0008` | `0x0008` |
| Mission | 9 bytes, display-safe text | `0x13A8` | `0x16A8` |
| Current level | signed little-endian 32-bit | `0x13B1` | `0x16B1` |
| Energy | signed 16.16 fixed point | `0x13DD` | `0x16DD` |
| Shields | signed 16.16 fixed point | `0x13E1` | `0x16E1` |
| Lives | unsigned 8-bit | `0x13E5` | `0x16E5` |

The display stops at the first NUL in the description/mission fields;
unprintable bytes are represented by periods. A leading NUL is a valid empty
mission *filename*, not necessarily an absent mission. The original Descent I
v1.5 sources define the built-in mission with an **empty filename**, but name
it **"Descent: First Strike"**. The original save routine writes exactly the
first nine bytes of `Mission_list[Current_mission_num]`, i.e. the filename
field. The original loader resolves this field against the mission list.

- [Descent I `MAIN/MISSION.C` — built-in mission definition](https://github.com/videogamepreservation/descent/blob/master/MAIN/MISSION.C#L203-L214)
- [Descent I `MAIN/STATE.C` — save mission identifier](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C#L657-L665)
- [Descent I `MAIN/STATE.C` — load by mission identifier](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C#L851-L864)

The reader **preserves the empty nine-byte mission filename**. For recognized
Descent I v7 saves only, the Win32 UI displays
`Descent: First Strike (built-in, inferred)`; this is a label inferred from
the game sources and **not literal text read from the save file**. For other
recognized formats, a zero-length filename is displayed as `(empty in save file)`.
No automatic changes are made to the original save bytes. *No* assumed game limits
are imposed on edited save-game energy, shields, or lives. Signed level
numbers allow secret levels.

The reader checks the header, verifies minimum file length before accessing
known offsets, re-checks header bytes on reopening, and uses only small
stack buffers. An otherwise correct header with truncated fields returns an
explicit error. This is **not** a full save-format validator, does not
differentiate D2 demo and registered variants, and does not yet read PLR
player-file contents.

Real saves remain private; synthetic fixtures are tested in CI,
including maximum-length text, control-character sanitization, signed 32-bit
boundaries, truncation and read-only behavior. **The field values displayed
from real D1/D2 saves have not yet been cross-checked in the modern editor.**
Use [the private save-value comparison checklist](../testing/LEGACY_WIN32_VM_TESTS.md)
before implementing write support. Windows 95, Win16 and DOS compatibility
requires additional builds and runtime tests. G DATA reportedly whitelisted
the previously submitted binary; new executable hashes are separate.

## Read-only single-player player block

The released sources provide two different `player` layouts. The independent
parser reads a small fixed byte range at **D1 `0x13BD` (116 bytes)** and
**D2 `0x16BD` (142 bytes)**, using explicit little-endian reads. It does not
cast the file into a compiler-specific C struct.

| Player-relative offset | Descent I v7 | Descent II v22 |
| --- | --- | --- |
| `+0` | Callsign (9 bytes) | Callsign (9 bytes) |
| `+28` | Player flags (`u32`) | Player flags (`u32`) |
| `+32`, `+36`, `+40` | Energy/shields (`i32` signed 16.16), lives (`u8`) | Same |
| `+41`, `+42` | Player level (`i8`), laser level (`u8`) | Same |
| `+46` | Primary/secondary possession flags (`u8` each at `+46`, `+47`) | Primary possession flags (`u16` at `+46`) |
| `+48` | Primary ammunition (`5 × u16`) | Secondary possession flags (`u16` at `+48`) |
| `+50` | — | Primary ammunition (`10 × u16`) |
| `+58` | Secondary ammunition (`5 × u16`) | — |
| `+70` | — | Secondary ammunition (`10 × u16`) |
| `+68` / `+92` | D1: last_score/score (`i32`) | D2: last_score/score (`i32`) |
| `+76` / `+100` | D1: time in level (`i32` 16.16) | D2: time in level (`i32` 16.16) |
| `+80` / `+104` | D1: time in game (`i32` 16.16) | D2: time in game (`i32` 16.16) |
| `+114` / `+140` | D1: hours in level/total (`u8` display) | D2: hours in level/total (`u8` display) |

Weapon ownership and ammunition are distinct; special values must **not**
be limited to ordinary game maxima. In particular `player.laser_level` is
an unsigned byte and is displayed as **stored raw value**, without mapping
it to the ordinal shown by a historical VB3 combo-box. This avoids losing
the nonstandard values used to select missile types as the primary weapon.

The Win32 interface has two read-only pages: **Game & ship** (description,
mission, game type, callsign, level, player-level byte, score, time,
shields/energy/lives/cloak/invulnerability) and **Weapons & items**
(5+5 D1 or 10+10 D2 weapon slots, possession flags, ammo and inventory).
Inventory bits have **version-specific meanings**: for example D1 bit
`0x80` is *radar enemies* while D2 bit `0x80` is *ammo rack*. Only source-
verified supported items are shown for each game.

The time-in-level and time-in-game display currently shows the **16.16
seconds plus separate saved hour counters**. This keeps both pieces of
stored information visible without assuming they have the same presentation
as the historical VB3 application.

**Limits:** These offsets cover the published single-player layout only.
Descent II multiplayer/coop saves may contain additional structures before
the player and must **not** be considered validated by this reader.
Version labels (`DGSS` v7 / v22) do not by themselves prove a full file is
valid. No editing or writing exists.

References:
- [Descent I `MAIN/PLAYER.H`](https://github.com/videogamepreservation/descent/blob/master/MAIN/PLAYER.H)
- [Descent I `MAIN/STATE.C`](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C)
- [Descent II `SOURCE/MAIN/PLAYER.H`](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/PLAYER.H)
- [Descent II `SOURCE/MAIN/STATE.C`](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/STATE.C)
- [Descent II `SOURCE/MAIN/WEAPON.H`](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.H)

## Selected weapons, difficulty and cheat status

The original save writers append several game settings **immediately after
the complete player structure**, which is 116 bytes (packed D1) or 144
bytes (D2). The D1 width was corrected against real Registered v1.5 saves;
see [the layout research](D1_REGISTERED_VALIDATION.md). The reader uses these offsets and reads the
values without clamping or altering the score:

| Field | Descent I DGSS v7 | Descent II DGSS v22 | Stored type |
| --- | --- | --- | --- |
| Selected primary weapon slot | `0x1431` | `0x174D` | unsigned 8-bit |
| Selected secondary weapon slot | `0x1432` | `0x174E` | unsigned 8-bit |
| Difficulty | `0x1433` | `0x174F` | signed 32-bit |
| Cheat flag | `0x1437` | `0x1753` | signed 32-bit |
| Turbo mode | `0x143B` | not stored | signed 32-bit |

These are game settings, *not* extra player bytes. The reader now requires
the complete settings record before reporting success: end offset
`0x143F` (D1) or `0x1757` (D2), exclusive. Truncated files return an error.

The selected weapon **slot** is not the same thing as the player's laser
level or the weapon ownership bitmask. The GUI shows a recognized slot name
when the raw index is in range, and preserves unknown raw slot numbers
without rewriting them. Difficulty and cheat status are presented exactly
as stored. Descent I turbo is presented as stored; Descent II does not
serialize the corresponding D1 field.

**Cheat flag versus score:** D1 `MAIN/GAME.C` zeroes the player score when
the cheat-enable sequence completes (`Cheats_enabled = 1` followed by
`Players[Player_num].score = 0`). That is an *in-game activation side
effect*, not a validation rule for all files with a nonzero cheat flag.
Read-only inspection must never force the displayed score to zero. Once
overwritten, the pre-cheat score cannot be reconstructed from that zero
without another source such as an earlier save copy. No score restoration
or editing is implemented in this PR.

**D2 headlight:** `SOURCE/MAIN/PLAYER.H` defines both ownership bit
`PLAYER_FLAGS_HEADLIGHT` (`0x2000`) and active bit
`PLAYER_FLAGS_HEADLIGHT_ON` (`0x4000`). The UI presents `No`,
`Yes (off)` or `Yes (on)` by reading both bits, without changing either.

Source references:
- [D1 game save writer](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C)
- [D1 cheat activation and score zeroing](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAME.C)
- [D2 game save writer](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/STATE.C)
- [D2 headlight flags](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/PLAYER.H)
## Optional Descent II registered charge footer

The original D2 v22 `SOURCE/MAIN/STATE.C` serializes the charge values
**after the variable-length object, wall, trigger and AI sections**, not in
the `player` structure. The fixed registered-format suffix is ordered as:

| Component | Bytes |
| --- | ---: |
| Afterburner charge (`fix` signed 16.16) | 4 |
| Primary/secondary `last_was_super` arrays (`10 × u8` each) | 20 |
| Flash time/effect and RGB palette increments (`5 × i32`) | 20 |
| `Light_subtracted[MAX_SEGMENTS]` (`900 × u8`, registered) | 900 |
| `First_secret_visit` (`i32`) | 4 |
| Omega charge (`fix` signed 16.16) | 4 |
| **Total registered trailer** | **952** |

For a complete, registered D2 v22 save, the parser uses offsets relative
to the **end of file**: afterburner at `EOF − 952`, Omega at `EOF − 4`.
Both charge fields use 16.16 fixed point with a nominal maximum of
`F1_0` (100%). Values are displayed as percentages **without clamping**.

To avoid showing unrelated bytes from unsupported or damaged saves, the
optional trailer is only recognized when it follows the main player/settings
block, all twenty `last_was_super` flags are `0` or `1`, and the saved
`First_secret_visit` value is `0` or `1`. If validation fails, charge
fields show `(unverified footer)` but the other single-player fields remain
readable. This is a conservative layout check, **not a full-file validator**.

Original D2 `SEGMENT.H` selects `MAX_SEGMENTS = 900` in registered builds
and `800` when compiled with `SHAREWARE`; this parser deliberately does not
decode the 800-segment variant as if it were registered. No alternative
layout is silently guessed. The user's registered D2 saves still require
real-file comparison to confirm this interpretation.

References:
- [D2 original save footer](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/STATE.C#L835-L866)
- [D2 original restore footer](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/STATE.C#L1340-L1404)
- [D2 segment count and light array](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/SEGMENT.H)
- [D2 prior-super weapon arrays](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.C)

### D2 cheat status: boolean interpretation, original raw value

`Cheats_enabled` is a 32-bit integer read after difficulty by the original
D2 restore routine. The game tests it as an on/off condition (zero means
off, nonzero means on). If the saved value is neither `0` nor `1`, the
interface now displays **On** and its complete hexadecimal raw value,
rather than an unexplained large decimal number. It does **not** change
the stored integer or the player's score. An unusually large value may
reflect an unusual save or a format discrepancy; without the original
file bytes we cannot assert its cause.
## Historical laser-level reference labels and editable raw value

The user supplied the original 1990s `DMLASERS.TXT` for validation.
Rather than ship or parse that external file, the independently written
lookup module `modern/core/dms_laser_labels.[ch]` embeds a small **static,
English-only, sparse numeric mapping** for four descriptive reference lists:

| Historical reference list | Entries | Notes |
| --- | ---: | --- |
| Descent I shareware | 25 | List number 8 is deliberately missing |
| Descent I registered | 30 | Extended list up to number 30 |
| Descent II demo | 19 | Several list numbers are not described |
| Descent II registered | 36 | Number 32 is `Enemy smart missiles` |

The game save contains a **zero-based unsigned laser byte** for its
ordinary laser levels. At the maintainer's request, the modern editor
now uses **direct numeric lookup in the historic descriptive reference**:
`list_number = stored_laser_byte`, with no additional +1. Thus typing
raw **17** displays list number **17** and saves raw **17**; D2 registered
raw **32** displays **`32 - Enemy smart missiles`**. Raw 0 is valid
but displayed as `0 - (not listed)`, because the historical text begins
at 1. This is a UI mapping convention, not a claim that original-game
projectile IDs or normal-laser semantics are one-based.

The raw choice is limited to **0..255** in one numbered
dropdown and patches one byte at D1
`0x13E7` or D2 `0x16E7`. It never changes the selected primary weapon
slot (separate from the laser level), clamps unusual projectile
values, or rewrites descriptive labels into stored bytes. The original
full descriptive list is not independently verified as a specification
of every game's projectile mechanism.

The `DGSS` header version cannot reliably distinguish D1 shareware from
registered, nor D2 demo from registered. Consequently the Win32 UI exposes
an explicit **reference list selector** for the loaded game's two editions;
`Registered` is selected initially and users can switch the names without
changing any saved byte. Unlisted numbers display as `#N - (not listed)`.

The historical file is **not committed, included in downloads, or required**
at runtime. No translation is applied to the English descriptors, including
original spelling/capitalization oddities. Source and rights review of the
historical program remains separate from independently developed code.

## Validation checkpoint

All parser tests use synthetic DGSS buffers (not original game saves).
The fixture suite checks both games, all weapon-mask sizes, first and last
ammunition slots, `u16` ammo 65535, raw nonstandard laser levels (including
17/32/255), score, times, hours, invalid/truncated files and preservation
of input bytes. Raw laser editing uses the existing shared C89 byte planner
and verified backup/Restore writer, documented in
[the XP laser acceptance guide](../testing/LASER_LEVEL_FIRST_WRITE.md).
**Real saves still need a value-by-value comparison** against the original
editor, particularly the D2 time displays and unusual laser dropdown.
