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
unprintable bytes are represented by periods. *No* assumed game limits
are imposed on edited save-game energy, shields, or lives. Signed level
numbers allow secret levels.

The reader checks the header, verifies minimum file length before accessing
known offsets, re-checks header bytes on reopening, and uses only small
stack buffers. An otherwise correct header with truncated fields returns an
explicit error. This is **not** a full save-format validator, does not
differentiate D2 demo and registered variants, and does not yet read PLR
player-file contents.

Real saves remain private; synthetic fixtures are tested in CI. Windows 95,
Win16 and DOS compatibility require additional builds and tests. The
separate G DATA heuristic report on the generated x86 EXE is unresolved.
