# Descent I / II executable version inventory

Read-only observations on the updated private reference collection,
December 13, 2026 (PR #118). 69 executable occurrences, 45 distinct
SHA-256 hashes, 25 occurrences with targeted ASCII banner fragments,
44 without. The smaller special-state archive has no executables.
Installation directory names are supplied labels, not proof of retail
release provenance. Build dates are not necessarily release dates.
No executable has been run or redistributed. A dash means no matching
fragment under the current scanner patterns, not absence of all
version information. No unpacking or PE version-resource parsing.
The tool's exact offsets, sizes and SHA-256 are available in its private
TSV output; see [reproduction](../../modern/tools/README.md).

## Identified game editions versus observed file formats

| Edition / build | Pilot header (bytes where sampled) | Separate save header |
|---|---|---|
| D1 Shareware 1.0, 1.1, 1.2, 1.3 | RLPD 4 (2212 each) | No sample |
| D1 Shareware 1.4 | RLPD 5 (472) | DSSS 5 |
| D1 Shareware 1.5 Test Flight (3-Level) | RLPD 5 (472) | DSSS 5 |
| D1 Registered 1.0 | RLPD 7 (522) | DGSS 6 |
| D1 Registered 1.4 | RLPD 7 (522) | DGSS 7 |
| D1 Registered 1.4a, May 15 | RLPD 7 (522) | DGSS 7 |
| D1 Registered 1.4a, May 2 (Venture) | RLPD 7 (522) | DGSS 7 (141519 bytes) |
| D1 Anniversary 1.4a, May 2 | RLPD 7 (552) | DGSS 7 |
| D1 Registered 1.5 | RLPD 7 (522, 582) | DGSS 7 |
| Destination Saturn 1.0 | RLPD 7 (532) | DGSS 6 |
| D2 Interactive Demo 1.0 | RLPD 17 (632) | DGSS 19 |
| D2 Registered 1.0 | RLPD 21 (704) | DGSS 22 |
| D2 Registered 1.1 / Infinite Abyss 1.1 | RLPD 23 (716) | DGSS 22 |
| D2 Registered 1.2 | RLPD 24 (729) | DGSS 22 |
| D2 Vertigo/Venture 1.2 | RLPD 24 (737) | DGSS 22 |

These are observed headers, **not supported editor formats**. See
[editor compatibility](../../modern/README.md#supported-pilot-files-and-save-slots).
Venture and Anniversary D1 game EXEs match byte-for-byte; the May 15
1.4a build differs. D2 1.1 and Abyss game EXEs also match; the two 1.2
builds differ. The D2 EXEs contain the format template `DESCENT 2 %s v%d.%d`.
The game substitutes the edition string and numeric version at runtime.
The table below uses the installation version labels in parentheses,
not independently decoded runtime arguments. The template is not repeated
in each row; the raw scanner output retains it. Setup
versions are independent of the game version. Test Flight's game
EXE has the exact matched version/date substring shown below.

## Every EXE occurrence and matching string fragments

Fragments are separately quoted, including repeated matches except for
the common D2 template explained above. D2 game versions in parentheses
are installation labels; actual rendered banners are awaiting confirmation.
Spaces inside original strings are preserved in the Markdown source and
private TSV. No version inferred for no-match executables.

| Archive member | Exact matching fragments |
|---|---|
| `Descent-TestFlight/DCNTSHR.EXE` | `Version 1.5  (3-LEVEL) 7/5/95` |
| `Descent-TestFlight/EREGCARD.EXE` | — |
| `Descent-TestFlight/SETUP.EXE` | — |
| `D1DEMO10/DESCENT.EXE` | `Version 1.0  12/15/94` |
| `D1DEMO10/SETUP.EXE` | — |
| `D1DEMO11/DESCENT.EXE` | `Version 1.1  1/6/95` |
| `D1DEMO11/SETUP.EXE` | — |
| `D1DEMO12/DESCENT.EXE` | `Version 1.2  Feb 22, 1995` |
| `D1DEMO12/SETUP.EXE` | — |
| `D1DEMO13/DESCENT.EXE` | `Version 1.3  March 6, 1995` |
| `D1DEMO13/SETUP.EXE` | — |
| `D1DEMO14/DCNTSHR.EXE` | `Version 1.4  4/11/95` |
| `D1DEMO14/SETUP.EXE` | — |
| `D2DEMO10/D2DEMO.EXE` | `Interactive Demo` (v1.0, installation label); `20:34:30`; `Dec 14 1995` |
| `D2DEMO10/EREGCARD.EXE` | — |
| `D2DEMO10/PCXVIEW.EXE` | — |
| `D2DEMO10/SETUP.EXE` | — |
| `Descent-10/DESCENTR.EXE` | `v1.0   2/14/95` |
| `Descent-10/PCXVIEW.EXE` | — |
| `Descent-10/SETUP.EXE` | — |
| `Descent-14/DESCENTR.EXE` | `Registered v1.4 April 14, 1995` |
| `Descent-14/Patch/PATCH.EXE` | — |
| `Descent-14/PCXVIEW.EXE` | — |
| `Descent-14/SETUP.EXE` | — |
| `Descent-14a/DESCENTR.EXE` | `Registered v1.4a May 15, 1995` |
| `Descent-14a/Patch/PATCH.EXE` | — |
| `Descent-14a/PCXVIEW.EXE` | — |
| `Descent-14a/SETUP.EXE` | — |
| `Descent-15/DESCENTR.EXE` | `Registered v1.5 Jan 5, 1996` |
| `Descent-15/PCXVIEW.EXE` | — |
| `Descent-15/SETUP.EXE` | — |
| `Descent-15/VIEW.EXE` | — |
| `Descent-LevelsOfTheWorld/DLOW.EXE` | `Descent Levels of the World 1`; `Descent Levels of the World`; `Descent Levels of the World 1` |
| `Descent-LevelsOfTheWorld/PCX.EXE` | — |
| `Descent-Venture-14a/DESCENTR.EXE` | `Registered v1.4a May 2, 1995` |
| `Descent-Venture-14a/EREGCARD.EXE` | — |
| `Descent-Venture-14a/PCXVIEW.EXE` | — |
| `Descent-Venture-14a/SETUP.EXE` | — |
| `Descent2-10/DESCENT2.EXE` | `Full Version` (v1.0, installation label); `20:40:54`; `Feb 25 1996` |
| `Descent2-10/EREGCARD.EXE` | — |
| `Descent2-10/PCXVIEW.EXE` | — |
| `Descent2-10/SETUP.EXE` | `Descent II Install v1.0`; `Descent II Setup v1.0` |
| `Descent2-11/DESCENT2.EXE` | `Full Version` (v1.1, installation label); `15:20:14`; `Jun 14 1996` |
| `Descent2-11/EREGCARD.EXE` | — |
| `Descent2-11/PCXVIEW.EXE` | — |
| `Descent2-11/SETUP.EXE` | `Descent II Install v1.1`; `Descent II Setup v1.1` |
| `Descent2-12/Descent II v1.2.exe` | — |
| `Descent2-12/DESCENT2.EXE` | `Full Version` (v1.2, installation label); `13:08:34`; `Nov 27 1996` |
| `Descent2-12/EREGCARD.EXE` | — |
| `Descent2-12/PCXVIEW.EXE` | — |
| `Descent2-12/SETUP.EXE` | `Descent II Install v1.0`; `Descent II Setup v1.0` |
| `Descent2-Abyss-11/DESCENT2.EXE` | `Full Version` (v1.1, installation label); `15:20:14`; `Jun 14 1996` |
| `Descent2-Abyss-11/EREGCARD.EXE` | — |
| `Descent2-Abyss-11/PCXVIEW.EXE` | — |
| `Descent2-Abyss-11/SETUP.EXE` | `Descent II Install v1.1`; `Descent II Setup v1.1` |
| `Descent2Vertigo-Venture-12/Descent II Win95.exe` | — |
| `Descent2Vertigo-Venture-12/DESCENT2.EXE` | `Full Version` (v1.2, installation label); `Vertigo Enhanced`; `11:46:00`; `Oct 30 1996` |
| `Descent2Vertigo-Venture-12/EREGCARD.EXE` | — |
| `Descent2Vertigo-Venture-12/PCXVIEW.EXE` | — |
| `Descent2Vertigo-Venture-12/SETUP.EXE` | `Descent II Install v1.1`; `Descent II Setup v1.1` |
| `DescentAnniversary-14a/DESCENTR.EXE` | `Registered v1.4a May 2, 1995` |
| `DescentAnniversary-14a/EREGCARD.EXE` | — |
| `DescentAnniversary-14a/PCXVIEW.EXE` | — |
| `DescentAnniversary-14a/SETUP.EXE` | — |
| `DescentSaturn-10/DESCENT.EXE` | `Destination Saturn` |
| `DescentSaturn-10/INSTALL.EXE` | — |
| `DescentSaturn-10/MANUAL.EXE` | — |
| `DescentSaturn-10/PCXVIEW.EXE` | — |
| `DescentSaturn-10/SETUP.EXE` | — |

## Scope

The maintainer replaced the previously downloaded Registered 1.0 game
files with files from their original CD (excluding the non-original
extra file and retaining personal pilot/save/configuration files).
The previous CD comparison was maintainer-reported. A subsequent
read-only comparison of the two supplied archives confirms identical
SHA-256 values for the Registered 1.0 EXEs, HOGs and PIG. Filesystem
dates do not establish executable build identity; no independent
physical-CD inspection was performed.

The latest input archive SHA-256 is
`d2a35fe4578fde3f97cc15607286330d17da7d7fb5e4b379badc9e922250dc6d`.
The sorted 95 scanner data rows are identical to those of the preceding
archive. The restored Venture save has DGSS v7, 141519 bytes; only its
header and size are confirmed in this increment.
See [historical D1 research](D1_HISTORICAL_FORMATS.md) for Test Flight's
resource hashes and partial save section walk. The archive and any
individual pilot/save files remain private.
