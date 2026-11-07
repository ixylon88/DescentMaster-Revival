# Research progress and evidence levels

**Historical original:** Scott Early / StarPoint Software, 1995–1996.
**Current repository:** revival research and future independent implementation;
not an official release of the original program.

| Result | Evidence | Status |
|---|---|---|
| Four VB3 forms / 86 controls | Parsed original Windows NE resources | Extracted |
| 44 local VB3 procedures | Procedure descriptors and exact byte comparison | Extracted; not source-equivalent |
| GameSettings I/O | Decompiled Visual Basic plus original P-code | Static reconstruction |
| Descent I and II saved-game structure | Original C definitions and eight user-provided files | Key headers verified; format-dependent |
| GameSettings Select Case groups | Ten adjacent groups in decompiler output | Repaired in private v11 reviewed snapshot |
| Startup application-directory expression | Three raw P-code property reads `0xC002` | Unresolved; candidate `App.Path`, see [v12 trace](STARTUP_PCODE_V12.md) |
| VB3 compiler candidate | Rebind four reviewed form modules into project; normalize filenames and references | **Staged in private v13; no compiler run** |
| Recompiled VB3 executable | Requires an actual compiler/build and runtime test | **Not accomplished** |
| Patched original executable | Will require licensed distribution strategy and binary verification | **Not accomplished** |
| Modern standalone editor | Planned, independent implementation | **Not started** |

The private **v13** archive has passed 124 Python regression tests as well as
byte-for-byte consistency checks for the extracted P-code. These tests are
run against the private research archive and are **not currently CI tests
of this GitHub repository**.

The research uses independently authored tools and the publicly available
Descent I/II source code for comparison. Do not add the original executables,
runtime DLL, third-party game resources, reconstructed derivative source,
or personal save files here until publication rights and privacy have been
considered.

References:
- [vb3dec, by Jamie McPeek](https://github.com/jrmcpeek/vb3dec)
- [Descent I source](https://github.com/OpenSourcedGames/Descent)
- [Descent II source](https://github.com/OpenSourcedGames/Descent-2)
