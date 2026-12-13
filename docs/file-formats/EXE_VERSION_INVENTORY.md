# Descent I / II executable version inventory

Read-only observations on the updated private reference collection,
December 13, 2026 (PR #118). 68 executable occurrences, 44 distinct
SHA-256 hashes, 25 occurrences with targeted ASCII banner fragments,
43 without. The smaller special-state archive has no executables.
Installation directory names are supplied labels, not proof of retail
release provenance. Build dates are not necessarily release dates.
Static scanner does not execute binaries; the maintainer's separate XP run
is documented below. No executable is redistributed. A dash means no matching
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
The actual substituted numeric versions and edition strings are now
confirmed by the maintainer's XP console output. Setup versions are
independent of game versions.

## Every EXE occurrence: runtime banner or static fragments

The maintainer ran the supplied XP batch script and returned its
private log inside the archive. The 19 DOS game rows below show
the exact captured console banner and exited with code 0. Other
rows show static scanner fragments, if any. The Win95 executable
returned 13 with no console banner; this does not establish its
version or the cause of the exit code. Internal spacing is
preserved in the Markdown source.

| Archive member | Runtime banner or static matching fragments |
|---|---|
| `Descent-TestFlight/DCNTSHR.EXE` | `DESCENT  SHAREWARE   Version 1.5  (3-LEVEL) 7/5/95` (runtime) |
| `Descent-TestFlight/EREGCARD.EXE` | — |
| `Descent-TestFlight/SETUP.EXE` | — |
| `D1DEMO10/DESCENT.EXE` | `DESCENT  SHAREWARE   Version 1.0  12/15/94` (runtime) |
| `D1DEMO10/SETUP.EXE` | — |
| `D1DEMO11/DESCENT.EXE` | `DESCENT  SHAREWARE   Version 1.1  1/6/95` (runtime) |
| `D1DEMO11/SETUP.EXE` | — |
| `D1DEMO12/DESCENT.EXE` | `DESCENT  SHAREWARE   Version 1.2  Feb 22, 1995` (runtime) |
| `D1DEMO12/SETUP.EXE` | — |
| `D1DEMO13/DESCENT.EXE` | `DESCENT  SHAREWARE   Version 1.3  March 6, 1995` (runtime) |
| `D1DEMO13/SETUP.EXE` | — |
| `D1DEMO14/DCNTSHR.EXE` | `DESCENT  SHAREWARE   Version 1.4  4/11/95` (runtime) |
| `D1DEMO14/SETUP.EXE` | — |
| `D2DEMO10/D2DEMO.EXE` | `DESCENT 2 Interactive Demo v1.0  Dec 14 1995 20:34:30` (runtime) |
| `D2DEMO10/EREGCARD.EXE` | — |
| `D2DEMO10/PCXVIEW.EXE` | — |
| `D2DEMO10/SETUP.EXE` | — |
| `Descent-10/DESCENTR.EXE` | `DESCENT   v1.0   2/14/95` (runtime) |
| `Descent-10/PCXVIEW.EXE` | — |
| `Descent-10/SETUP.EXE` | — |
| `Descent-14/DESCENTR.EXE` | `DESCENT   Registered v1.4 April 14, 1995` (runtime) |
| `Descent-14/Patch/PATCH.EXE` | — |
| `Descent-14/PCXVIEW.EXE` | — |
| `Descent-14/SETUP.EXE` | — |
| `Descent-14a/DESCENTR.EXE` | `DESCENT   Registered v1.4a May 15, 1995` (runtime) |
| `Descent-14a/Patch/PATCH.EXE` | — |
| `Descent-14a/PCXVIEW.EXE` | — |
| `Descent-14a/SETUP.EXE` | — |
| `Descent-15/DESCENTR.EXE` | `DESCENT   Registered v1.5 Jan 5, 1996` (runtime) |
| `Descent-15/PCXVIEW.EXE` | — |
| `Descent-15/SETUP.EXE` | — |
| `Descent-15/VIEW.EXE` | — |
| `Descent-LevelsOfTheWorld/DLOW.EXE` | `Descent Levels of the World 1`; `Descent Levels of the World`; `Descent Levels of the World 1` |
| `Descent-LevelsOfTheWorld/PCX.EXE` | — |
| `Descent-Venture-14a/DESCENTR.EXE` | `DESCENT   Registered v1.4a May 2, 1995` (runtime) |
| `Descent-Venture-14a/EREGCARD.EXE` | — |
| `Descent-Venture-14a/PCXVIEW.EXE` | — |
| `Descent-Venture-14a/SETUP.EXE` | — |
| `Descent2-10/DESCENT2.EXE` | `DESCENT 2 Full Version v1.0  Feb 25 1996 20:40:54` (runtime) |
| `Descent2-10/EREGCARD.EXE` | — |
| `Descent2-10/PCXVIEW.EXE` | — |
| `Descent2-10/SETUP.EXE` | `Descent II Install v1.0`; `Descent II Setup v1.0` |
| `Descent2-11/DESCENT2.EXE` | `DESCENT 2 Full Version v1.1  Jun 14 1996 15:20:14` (runtime) |
| `Descent2-11/EREGCARD.EXE` | — |
| `Descent2-11/PCXVIEW.EXE` | — |
| `Descent2-11/SETUP.EXE` | `Descent II Install v1.1`; `Descent II Setup v1.1` |
| `Descent2-12/DESCENT2.EXE` | `DESCENT 2 Full Version v1.2  Nov 27 1996 13:08:34` (runtime) |
| `Descent2-12/EREGCARD.EXE` | — |
| `Descent2-12/PCXVIEW.EXE` | — |
| `Descent2-12/SETUP.EXE` | `Descent II Install v1.0`; `Descent II Setup v1.0` |
| `Descent2-Abyss-11/DESCENT2.EXE` | `DESCENT 2 Full Version v1.1  Jun 14 1996 15:20:14` (runtime) |
| `Descent2-Abyss-11/EREGCARD.EXE` | — |
| `Descent2-Abyss-11/PCXVIEW.EXE` | — |
| `Descent2-Abyss-11/SETUP.EXE` | `Descent II Install v1.1`; `Descent II Setup v1.1` |
| `Descent2Vertigo-Venture-12/Descent II Win95.exe` | No console banner; exit code 13 |
| `Descent2Vertigo-Venture-12/DESCENT2.EXE` | `DESCENT 2 Full Version v1.2  Vertigo Enhanced  Oct 30 1996 11:46:00` (runtime) |
| `Descent2Vertigo-Venture-12/EREGCARD.EXE` | — |
| `Descent2Vertigo-Venture-12/PCXVIEW.EXE` | — |
| `Descent2Vertigo-Venture-12/SETUP.EXE` | `Descent II Install v1.1`; `Descent II Setup v1.1` |
| `DescentAnniversary-14a/DESCENTR.EXE` | `DESCENT   Registered v1.4a May 2, 1995` (runtime) |
| `DescentAnniversary-14a/EREGCARD.EXE` | — |
| `DescentAnniversary-14a/PCXVIEW.EXE` | — |
| `DescentAnniversary-14a/SETUP.EXE` | — |
| `DescentSaturn-10/DESCENT.EXE` | `DESCENT   Destination Saturn` (runtime) |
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
`1ff1914da1a4927db6e8e3f617d2b97ecd6ddd999c861911d99e8002c5f90af0`.
The preceding archive contained 69 EXEs; the standalone
`Descent2-12/Descent II v1.2.exe` is no longer present. The other
94 static scanner rows match exactly. The restored Venture save has
DGSS v7, 141519 bytes; only its header and size were verified in
the preceding increment. The current log has 20 EXE invocation
blocks, 19 complete DOS banners and one Win95 exit code 13 without
a banner; no overall session-end record. These are user-supplied
runtime observations, not execution in this environment.
See [historical D1 research](D1_HISTORICAL_FORMATS.md) for Test Flight's
resource hashes and partial save section walk. The archive and any
individual pilot/save files remain private.

The maintainer subsequently tested the Win95 version separately
and reports that it does not write a console banner in normal use.
Missing console output is therefore not evidence of failure.
The runtime version and the cause of exit code 13 remain unverified.
