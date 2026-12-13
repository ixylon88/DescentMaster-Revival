# Historical Descent I reference formats

Research only, refs #61 and #54. No production reader/writer changes and no claim of game compatibility. Private archive inventory verified 2026-12-11. Edition names are the supplied installation labels (including info.txt), not independently authenticated retail releases. EXE hashes identify the specific supplied binaries, not every build of an edition. No executables, personal saves, configuration or game assets are included.

## Release and patch history

Shareware and Registered were separate release tracks. The apparent gap in the Registered version numbers is intentional: the [Official Descent and Descent 2 FAQ v3.1 (May 25, 1996)](https://groups.google.com/g/alt.games.descent/c/wLgRL1dKgwY), citing the game's README, explains that Registered advanced directly from 1.0 to 1.4 to align with Shareware numbering. Registered versions 1.1, 1.2 and 1.3 were not released. They are therefore not missing reference samples.

| Version | Shareware | Registered |
|---|---|---|
| 1.0 | Released | Released |
| 1.1 | Released | Not released |
| 1.2 | Released | Not released |
| 1.3 | Released | Not released |
| 1.4 | Released | Released |
| 1.4a | No release documented | Released |
| 1.5 | Test Flight (3-Level), maintainer report; binary not yet verified | Released |

Shareware 1.0 appeared in December 1994; the 1.1–1.4 updates followed in 1995. Full in-level save/restore was introduced to Shareware in 1.4. Earlier versions require separate investigation of the embedded pilot slots. The supplied Registered 1.5 executable identifies itself as a January 5, 1996 build; executable build dates are not necessarily public release dates.

The following standalone upgrade paths are documented in the historical patch archives:

| Edition | From | To |
|---|---|---|
| Shareware | 1.0 | 1.1 |
| Shareware | 1.1 | 1.2 |
| Registered | 1.0 | 1.4 |
| Registered | 1.0 | 1.4a |
| Registered | 1.0 | 1.5 |
| Registered | 1.4a | 1.5 |

Sources: [RGB Classic Games — Descent](https://www.classicdosgames.com/game/Descent.html) (Shareware releases and patches), [DOS Days — Descent](https://www.dosdays.co.uk/topics/Games/game_descent.php) (release and patch inventory), and the contemporary FAQ linked above. The list records documented upgrade packages, not patches executed or independently tested by this project. Separate incremental Shareware patches to 1.3 and 1.4 have not been established here; this does not mean the full releases are missing.

Destination Saturn is a distinct OEM edition rather than a missing intermediate Registered release. Anniversary Edition is represented separately in the inventory because the supplied executable differs from the other 1.4a build. Levels of the World is a mission collection, not an additional executable version. Release numbering, executable identity and on-disk format version must remain separate concepts; the release history alone does not establish parser compatibility or permission to write.

## Original resource filenames

The current combined private reference archive contains `D1DEMO10` through `D1DEMO14`, each with its original `DESCENT.HOG` and `DESCENT.PIG`. Version suffixes on previously renamed reference copies are not original game filenames. The D2 Demo 1.0 installation instead contains `D2DEMO.HOG`. The D1 reference HOG/PIG hashes in [WEAPONS.md](../../modern/WEAPONS.md) agree with the archive inventory; no format or weapon values changed. Reproduce the read-only name and hash check using `python modern/tools/audit_d1_assets.py /private/INSTALLATIONS.7z` (existing libarchive-backed tool; do not publish private output).

## Pilot and save inventory

| Edition | RLPD version | Pilot bytes | In-level save signature/version |
|---|---:|---:|---|
| Shareware 1.0 | 4 | 2212 | No separate sample |
| Shareware 1.1 | 4 | 2212 | No separate sample |
| Shareware 1.2 | 4 | 2212 | No separate sample |
| Shareware 1.3 | 4 | 2212 | No separate sample |
| Shareware 1.4 | 5 | 472 | DSSS 5 |
| Registered 1.0 | 7 | 522 | DGSS 6 |
| Registered 1.4 | 7 | 522 | DGSS 7 |
| Registered 1.4a | 7 | 522 | DGSS 7 |
| Anniversary Edition (1.4a) | 7 | 552 | DGSS 7 (four samples) |
| Destination Saturn 1.0 | 7 | 532 | DGSS 6 |
| Registered 1.5 (earlier installation) | 7 | 522 | DGSS 7 |

All ten new pilot headers contain player-struct version 16. Shareware 1.1–1.3 pilots are byte-identical; 1.0 differs. [PLAYSAVE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/PLAYSAVE.C) describes embedded legacy slots and the old highest-level field. The four RLPD v4 files have zero name-leading bytes at all ten candidate slot offsets (20 + 174 * i, derived from the later packed declarations); no occupied legacy slot demonstrated. The v5 sample is substantially shorter and does not contain that full candidate slot array. Do not assume the later reader describes every early writer. An occupied legacy slot would be useful eventually, but is not a prerequisite for #54.

## Independently resolved level counts and observed section boundaries

Read the supplied HOG directory (DHF, 13-byte names and 32-bit sizes) and LVLP compiled mine headers. RDL count is a 16-bit value at mine+3; the early Shareware SDL stores a 32-bit count at mine+5 (preceded by a 32-bit vertex count). For the custom missions, read the named MSN and its level entry from the supplied HOG. These are independent counts, not fitted from the save length.

| Sample | Level | Segments | Objects | Walls | Doors | Triggers | Robot centers | Fuel centers | Bytes | AI start | Remaining |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Shareware 1.4 | level01.sdl | 285 | 74 | 30 | 0 | 1 | 0 | 4 | 121982 | 35994 | 85988 |
| Registered 1.0 | level01.rdl | 285 | 74 | 30 | 0 | 1 | 0 | 4 | 141495 | 36007 | 105488 |
| Registered 1.4 | level01.rdl | 285 | 74 | 30 | 0 | 1 | 0 | 4 | 141519 | 36007 | 105512 |
| Registered 1.4a | level01.rdl | 285 | 74 | 30 | 0 | 1 | 0 | 4 | 141519 | 36007 | 105512 |
| Anniversary | level01.rdl | 285 | 74 | 30 | 0 | 1 | 0 | 4 | 141519 | 36007 | 105512 |
| Anniversary | sechrist.rdl | 387 | 74 | 88 | 0 | 5 | 1 | 8 | 146975 | 41463 | 105512 |
| Anniversary | obsrv13.rdl | 175 | 82 | 96 | 0 | 10 | 2 | 15 | 142213 | 36701 | 105512 |
| Anniversary | serenity.rdl | 734 | 113 | 86 | 0 | 3 | 0 | 6 | 169511 | 63999 | 105512 |
| Saturn | level01.rdl (DESTSAT) | 285 | 74 | 30 | 0 | 1 | 0 | 4 | 141273 | 35785 | 105488 |

Registered v6 fits the v7 record widths with no 24-byte footer; Saturn v6 fits only the 261-byte object width among the two examined candidates. The 222-byte difference equals 74 * 3. The later [STATE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C) explicitly retries Saturn objects with sizeof(object)-3 and resets alt_textures. Both samples fail the opposite profile's bounded count walk. Do not implement the original loader's heuristic retry as a write gate. Resolve game identity and verify the complete chosen layout independently.

Shareware v5: object count is at 5170 (13 bytes earlier than Registered); bytes are consistent with no nine-byte mission field and no four-byte turbo field. The common candidate widths reach the AI boundary at 35994, but the remaining 85988 bytes have not been decoded. The difference from the later candidate 104588-byte AI plus 800-byte map is 19400 bytes. This is a research observation, not proof of the map or AI size. Keep it unsupported for editing.

## Executable fingerprints (SHA-256)

| Edition | File | SHA-256 |
|---|---|---|
| Shareware 1.0 | DESCENT.EXE | e9e00294bf49e3a34430999cd1c4a9a385753e32a2e6a8d2bd7c7ee6fefebd58 |
| Shareware 1.1 | DESCENT.EXE | 13b9b53b2e478183faceaf95666844f1e2fb80aa500330cc94ab4aee257ef6c9 |
| Shareware 1.2 | DESCENT.EXE | 142499cab5bed1217f7e49573ef4d4e57fe20e235592b4bf2787d12df0683ef4 |
| Shareware 1.3 | DESCENT.EXE | e9fc6e966ca85c248223eacb7bdc496ab10ef60bba7c332e8049c29d1bc3f3a9 |
| Shareware 1.4 | DCNTSHR.EXE | e0d19438c3cff4449ff0a4bfd5636553281c4239accf194063e35619d8736262 |
| Registered 1.0 | DESCENTR.EXE | be65143a69d954ea17c2a61644560f12e3ea316d1acc60cb919fb40e26999840 |
| Registered 1.4 | DESCENTR.EXE | 10dac50745a2f131b925f5598f4158c403b0686a108d514ca0339293860c7ce4 |
| Registered 1.4a | DESCENTR.EXE | 8a07e46a47a077e7e08128e510787a2c338fc7682f3d6f5a8ea210f054a04e97 |
| Anniversary | DESCENTR.EXE | 2c9acbeab9bcb2fe9dbba2525d91d7a51b434bfd171b187c06e701925c01a31a |
| Saturn | DESCENT.EXE | d528d594fd6962d43956a0c565f19150b1554314da2f83898a97fb4a5669be25 |
| Registered 1.5 | DESCENTR.EXE | 7940375a9e5ed4d097842290523b14edff984235d43f1f71a6db6e223bcf940e |

## Reproduction

Research-only Python probe (explicit profile and independently obtained segment count, no automatic fallback):

```text
python modern/tools/inspect_d1_historical.py --self-test
python modern/tools/inspect_d1_historical.py --profile saturn-v6 --segments 285 path/to/SAVE.SG0
python modern/tools/inspect_d1_historical.py --profile shareware-v5 --segments 285 path/to/SAVE.SG0
```

Exit 0 means the candidate section lengths reach exact EOF, 1 means rejection/read failure, 2 means partial Shareware observation (not a success). The probe is not an object or semantic validator. 26 synthetic checks and Python compilation passed locally. The identical tested script was used on all nine new saves: eight exact-length matches, one partial Shareware result, both v6 cross-profile attempts rejected. Original archive SHA-256 unchanged. No game execution, C89 reference checks, or edited-save tests were performed in this increment. Keep #54's v7 work separate; revisit legacy slots, full DSSS layout, and profile-specific validation before enabling any historical write support.

## Executable banner inventory (PR #118)

Read-only scan of the existing two private archives: 66 EXE
occurrences, 42 distinct SHA-256 hashes, 24 occurrences with
matching targeted banner fragments, 42 without. The smaller
special-state archive contains no EXEs. Neither archive changed.
Strings below are exact matched fragments; edition/version labels
in the left column are installation labels. Dates in banners are
not necessarily release dates.

| D1 installation label | Matching version/date or edition fragment | File offset |
|---|---|---|
| Shareware 1.0 | Version 1.0  12/15/94 | e371c |
| Shareware 1.1 | Version 1.1  1/6/95 | e5fb8 |
| Shareware 1.2 | Version 1.2  Feb 22, 1995 | e89b8 |
| Shareware 1.3 | Version 1.3  March 6, 1995 | e8bb8 |
| Shareware 1.4 | Version 1.4  4/11/95 | eb1b8 |
| Registered 1.0 | v1.0   2/14/95 | f95ac |
| Registered 1.4 | Registered v1.4 April 14, 1995 | f8620 |
| Registered 1.4a (Venture and Anniversary) | Registered v1.4a May 2, 1995 | f6620 |
| Registered 1.4a | Registered v1.4a May 15, 1995 | f7620 |
| Registered 1.5 | Registered v1.5 Jan 5, 1996 | fda20 |
| Destination Saturn | Destination Saturn | f4fb0 |

Venture and Anniversary have identical executable SHA-256, distinct
from the May 15 build. The supplied new Test Flight report reads
`Descent  Shareware   Version 1.5   (3-Level)  7/5/95`. It is
not present in the scanned archives; identity, actual byte string,
resources and pilot/save format remain unverified. The older
absence-of-documentation statement is superseded by this report,
not by proof of release history or format compatibility.

D2 executable banners contain the format string
`DESCENT 2 %s v%d.%d` and separate edition/date/time fragments.
The numeric version below is the installation label, not a parsed
integer argument to the format string.

| D2 installation label | Edition fragment(s) | Date fragment | Time fragment |
|---|---|---|---|
| Demo 1.0 | Interactive Demo | Dec 14 1995 | 20:34:30 |
| Registered 1.0 | Full Version | Feb 25 1996 | 20:40:54 |
| Registered 1.1 and Abyss 1.1 | Full Version | Jun 14 1996 | 15:20:14 |
| Registered 1.2 | Full Version | Nov 27 1996 | 13:08:34 |
| Vertigo Venture 1.2 | Full Version; Vertigo Enhanced | Oct 30 1996 | 11:46:00 |

The two 1.1 game EXEs have identical SHA-256; the two 1.2 builds
differ. The Win95 executable has no matching banner from this
targeted scan. DLOW has launcher title fragments, not a game
engine version. Utility setup banners are separate and may not
match the engine version. No binary execution, unpacking or
exhaustive PE version-resource analysis. See
[reproducible inventory tool](../../modern/tools/README.md).
