# Read-only save and player-file header identification

Milestone 1 of the independent ANSI C89 editor.

This module classifies only **known, observed header signatures and versions**.
It never modifies a user-selected file. It does not guarantee that the
remaining contents are well-formed or that a file can safely be edited.

| Signature | Version field | Observed version | Classification |
| --- | --- | ---: | --- |
| `DGSS` | little-endian unsigned 32-bit at offset 4 | 7 | Descent I save |
| `DGSS` | little-endian unsigned 32-bit at offset 4 | 22 | Descent II save |
| `RLPD` | little-endian unsigned 16-bit at offset 4 | 7 | Descent I player |
| `RLPD` | little-endian unsigned 16-bit at offset 4 | 24 | Descent II player |

These versions were independently cross-checked against eight **private**
Descent I/II sample files that are *not* distributed or committed. The four
header patterns are also exercised with independently authored synthetic
fixtures in `modern/tests/test_formats.c`.

If a known signature is present but its version bytes are incomplete, the
classifier returns *incomplete header*. If the version is not recognized,
it returns *unsupported version* instead of guessing.

The class of a file is based on header bytes, **not its extension**; `.SG?`
and `.PLR` are common extensions but are not required or sufficient for
identification. The known signatures alone cannot establish whether a save
is shareware, demo or registered.


## Edition hints versus confirmed game identification

The `DGSS` signature is shared by both games; its 32-bit version identifies
**D1 v7** versus **D2 v22**, not shareware/demo/registered.

The original D1 v1.5 `MAIN/STATE.C` implementation for saving DGSS v7
is inside `#ifndef SHAREWARE`. That makes **D1 Registered-style** a
reasonable expectation for the published save layout, but does not prove
what every third-party or other historical build might have produced.

For D2, `SOURCE/MAIN/MISSION.C` under `#ifdef SHAREWARE` uses the fixed
mission filename `d2demo`, a **demo hint**. Moreover, the original
`SOURCE/MAIN/SEGMENT.H` configures `MAX_SEGMENTS=800` for shareware
and `900` otherwise. The D2 registered v22 save trailer uses 900
`Light_subtracted` bytes; a successful conservative 952-byte footer
recognition therefore provides a **Registered-layout hint**. An edited
or custom mission may reuse the `d2demo` name, and a malformed or
otherwise different save might fail footer validation. Neither hint
is an explicit edition field, so the UI labels the evidence and leaves
the historical reference-list selector available to the user.

The selector's default is Demo for a D2 `d2demo` mission hint,
Registered for a recognized D2 900-segment footer, and Registered
as the normal fallback when evidence is insufficient. The saved bytes
are never modified by the edition selection.

Original-source references:
- [Descent I 1.5 `MAIN/STATE.C`](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C)
- [Descent II `SOURCE/MAIN/MISSION.C`](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/MISSION.C)
- [Descent II `SOURCE/MAIN/SEGMENT.H`](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/SEGMENT.H)
- [Descent II `SOURCE/MAIN/STATE.C`](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/STATE.C)

The C89 core uses a maximum eight-byte read buffer and no dynamic
allocation. A modern compiler and CI are not sufficient to guarantee
Windows 95, Win16 or DOS compatibility; each platform must be built and
tested independently.

## Historical reference inventory (PR #118)

D1 Shareware 1.4 and 1.5 Test Flight are observed with DSSS v5;
D1 Registered 1.0 and Destination Saturn with DGSS v6 (different
object widths). These signatures are not added to the accepted
production save headers by this research. D2 Registered 1.0/1.1
already use DGSS v22 in the supplied samples despite older
RLPD pilot versions. See the [version and header inventory](EXE_VERSION_INVENTORY.md)
and [historical layout notes](D1_HISTORICAL_FORMATS.md).
