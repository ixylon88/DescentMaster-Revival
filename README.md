# Descent Master Revival

**Preserving a classic Descent save-game editor — and building a future for it.**

[Descent Master 2.0](docs/reverse-engineering/PROGRESS.md), originally created
by **Scott Early / StarPoint Software** in **1995–1996**, helped players
explore and edit save games for *Descent* and *Descent II*. This project
investigates the original DOS and Windows-era editor, records how it worked,
and develops ways to keep its capabilities available on classic PCs.

The work has three complementary goals:

1. **Preserve and document the original.** Research Descent Master's history,
   Visual Basic 3 implementation, game-save formats, original behavior and
   known defects. The recovered code is a *reconstruction*, not the author's
   lost original source.
2. **Investigate a patch for the historical editor.** Where technically
   feasible and legally permitted, aim to provide a verified, reversible
   patch for owners of an original executable — ideally with appropriate
   authorization. No official endorsement or redistribution permission is
   implied.
3. **Build an independent successor.** Develop an original, lightweight
   Descent I/II save-game editor with a shared **ANSI C89 core** and
   platform-specific frontends. The long-term goal spans **16-bit DOS,
   Windows 3.x and the Windows 9x/NT family through Windows XP**, with
   contemporary Windows builds also useful for development and testing.

## Where the project stands

- **Original-editor research:** Historical behavior, P-code and forms have
  been investigated with the help of **[vb3dec](https://github.com/jrmcpeek/vb3dec)**
  by **Jamie McPeek**. Experimental VB3 reconstructions have compiled and
  run, but are not certified replacements for the historical release.
- **Independent Win32 editor:** Native x86 builds exist for historical
  Windows target profiles (**9x/NT4**, **Windows 2000**, **XP**) as well
  as modern Windows. The shared C89 engine can read recognized D1/D2
  saves and safely write a growing set of verified fields, retaining
  timestamped backups and supporting restoration. Compatibility and
  game-load behavior remain subject to real-system testing.
- **DOS and Win16:** The DOS and Windows 3.x frontends are **planned,
  not yet released**. The shared core is deliberately designed with
  legacy compiler and memory constraints in mind.
- **Original-executable patch:** A possible future release stream, **not
  yet available** and subject to technical validation and rights review.

Explore the work:

- [Modern independent editor, build profiles and tests](modern/README.md)
- [Historical reverse-engineering progress](docs/reverse-engineering/PROGRESS.md)
- [Game-save format research](docs/file-formats/FIELD_READER.md)
- [Release streams and publication safeguards](docs/RELEASE_POLICY.md)

**Preservation and rights:** This is an independent, unofficial project,
not a release by Scott Early or StarPoint Software. The repository does
**not** distribute the original Descent Master executables, VBRUN300.DLL,
Descent game assets, private save files or recovered third-party source.
Publication of reconstructed material or an original-executable patch
requires appropriate rights review. Original and independent code must
not be treated as having the same license.

## Releases

See [release policy](docs/RELEASE_POLICY.md). The historical program was
named *Descent Master 2.0*; versions of this new project are separate.

## Research progress

The project has reconstructed four VB3 forms (86 controls), extracted 44
procedures from the original Windows executable, and cross-checked historic
Descent I/II save layouts. The private research archive reached **version 13**;
subsequent experimental VB3 builds have now **compiled and executed in the
tester's VB3 installation**. Reading Descent I saves and reading/writing
Descent II saves have been reported, but the complete save-writing path is
**not yet independently validated**. Only expendable save copies should be used.

- [Research status](docs/reverse-engineering/PROGRESS.md)
- [Why the `Case` groups matter](docs/reverse-engineering/V11_CASE_GROUPS.md)
- [Startup P-code evidence (v12)](docs/reverse-engineering/STARTUP_PCODE_V12.md)
- [Outstanding startup analysis](docs/reverse-engineering/STARTUP_AUDIT.md)
- [VB3 experimental project assembly (v13)](docs/reverse-engineering/V13_COMPILER_STAGING.md)
- [Runtime and VB3 compiler findings](docs/reverse-engineering/VB3_RUNTIME_STATUS.md)
- [Historical laser-level round-trip anomaly](docs/reverse-engineering/LASER_LEVEL_ROUNDTRIP.md)
- [Form properties, window titles, icons](docs/reverse-engineering/FORM_PROPERTIES_AND_TITLES.md)
- [Private v26 corrected/readable experiment (research plan)](docs/reverse-engineering/V26_PRIVATE_FIX_PLAN.md)
- [Upstream vb3dec findings and contribution plan](docs/reverse-engineering/VB3DEC_UPSTREAM.md)
- [Branch workflow](docs/BRANCHING.md)

Our private research archives and sample save files are intentionally **not
committed** here. Descriptions of the historical logic do not constitute
redistribution permission for any executable or decompiled source.

## Acknowledgements

Descent Master 2.0 was created by **Scott Early / StarPoint Software**
(1995–1996). The modern [vb3dec](https://github.com/jrmcpeek/vb3dec) project
by Jamie McPeek enabled substantial recovery of its Visual Basic 3 P-code.
Analysis notes and independent tooling for this revival project have been
prepared with assistance from **OpenAI ChatGPT**, subject to maintainer review.
