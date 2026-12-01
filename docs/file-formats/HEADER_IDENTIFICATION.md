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

The C89 core uses a maximum eight-byte read buffer and no dynamic
allocation. A modern compiler and CI are not sufficient to guarantee
Windows 95, Win16 or DOS compatibility; each platform must be built and
tested independently.
