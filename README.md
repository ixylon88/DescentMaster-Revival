# DescentMaster-Revival

## Original author and reconstruction tooling

**Historical original:** **Scott Early / StarPoint Software**, *Descent Master 2.0* (1995–1996).

**Visual Basic 3 decompiler:** **Jamie McPeek — [vb3dec](https://github.com/jrmcpeek/vb3dec)**. His tool was essential to recover the form and P-code structure used in this research. Thank you!

Recovered source is a **reconstruction**, not Scott Early's lost original BASIC source. The new descriptive identifier names are created by this project. Original program defects and decompiler recovery limitations are documented separately.

Historical research and future reimplementation of **Descent Master 2.0**.
Original editor: **Scott Early, StarPoint Software (1995–1996)**.

This repository is a work in progress. It aims to document the legacy editor,
reconstruct its behavior, and eventually ship a modern, independent editor.

* `docs/` — history, reverse-engineering method, game save formats.
* `reconstruction/` — archival decompiler output, technical review, readable
  aliases (**publication subject to rights review**; initially empty).
* `tools/` — independently authored analysis and test tools.
* `legacy-patch/` — proposed patches to the original executable.
* `modern/` — planned independent port.

The new editor's [CI](modern/README.md#continuous-integration) has two checks:
**C89 Conformance** (GCC/Linux: language rules and core tests) and
**Win32 Build & Tests** (MSVC/x86: Windows build, tests and downloadable EXE).
C89 checks help keep the core suitable for DOS, Win16 and Win32; actual
compatibility requires builds and tests on each target.

Neither the game assets, original executable, Visual Basic runtime, nor user
saves are included. Recovered third-party source must not be added to a public
repository until distribution rights have been clarified.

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
