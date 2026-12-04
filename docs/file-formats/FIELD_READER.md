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
