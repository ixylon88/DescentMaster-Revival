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
2. **Correct and preserve the historical editor.** Maintain an
   experimental, corrected Visual Basic 3 reconstruction with identified
   original-program defects addressed. Investigate a verified, reversible
   patch for owners of the original executable if technically feasible
   and legally permitted. This is **not an official or authorized patch**
   release; publication of either derived build or patch requires a
   separate rights review.
3. **Build an independent successor.** Develop an original, lightweight
   Descent I/II save-game editor with a shared **ANSI C89 core** and
   platform-specific frontends. The long-term goal spans **16-bit DOS,
   Windows 3.x and the Windows 9x/NT family through Windows XP**, with
   contemporary Windows builds also useful for development and testing.

## Independent Win32 editor: supported save formats

**Before trying the editor, check the pilot and savegame formats.**
The current independent x86 builds recognize these exact file headers;
this compatibility table does **not** describe the separate historical
Descent Master 2.0a reconstruction.

| Game edition (reference) | Pilot `.PLR` | Save slot `.SG0`-`.SG9` | Support |
|---|---|---|---|
| Descent I Registered (v1.5) | `RLPD` v7 | `DGSS` v7 | Supported, subject to file validation |
| Descent II Registered (v1.2, Vertigo Enhanced) | `RLPD` v24 | `DGSS` v22 | Supported; writes require validated Registered single-player save data |
| Descent I Shareware / demos 1.0 and 1.4 | Not established | Not verified | **Not supported** |
| Descent II Demo 1.0 | `RLPD` v17 | `DGSS` v19 | **Not supported yet** ([research #52](https://github.com/ixylon88/DescentMaster-Revival/issues/52)) |

The v7/v19/v22/v24 numbers are **file-format versions**, not game
release numbers. The pilot file lets the editor discover corresponding
save slots; its contents are not editable. A matching header alone does
**not** prove that a save is safe to edit. See the
[full compatibility and slot-numbering notes](modern/README.md#supported-pilot-files-and-save-slots)
before using the editor.

## Where the project stands

- **Historical reconstruction and bug fixes:** We have compiled and run
  experimental Visual Basic 3 reconstructions, using
  **[vb3dec](https://github.com/jrmcpeek/vb3dec)** by **Jamie McPeek**
  to investigate the original forms and P-code. A separate, privately
  maintained **corrected variant** includes researched fixes and usability
  corrections rather than merely reproducing every historical defect.
  The documented D1 fixes include the original laser-level increment on
  saving and incorrect level/lives byte offsets; these corrections are
  **proposed and not yet fully regression-tested in the original games**.
  This is functioning experimental work, **not an official release** or
  a fully validated replacement. The
  [private corrected-version research notes](docs/reverse-engineering/V26_PRIVATE_FIX_PLAN.md)
  explain which changes have supporting evidence and which still need tests.
- **Independent Win32 editor:** Native x86 builds exist for historical
  Windows target profiles (**9x/NT4**, **Windows 2000**, **XP**) as well
  as modern Windows. The shared C89 engine can read recognized D1/D2
  saves and safely write a growing set of verified fields, retaining
  timestamped backups and supporting restoration. Compatibility and
  game-load behavior remain subject to real-system testing.
- **DOS and Win16:** The DOS and Windows 3.x frontends are **planned,
  not yet released**. The shared core is deliberately designed with
  legacy compiler and memory constraints in mind.
- **Original-executable patch:** A potential way to apply researched
  corrections to a user's own copy of the original program, with exact
  version/hash verification, backup and rollback. **No binary patch is
  currently released or authorized.** Publishing modified historical
  executables, derived VB3 source, or a patch remains subject to rights
  review even if the original executable is not bundled.

Explore the work:

- [Modern independent editor, build profiles and tests](modern/README.md)
- [Descent I/II weapon and projectile reference (five editions)](modern/WEAPONS.md) - [DOS/Windows 9x plain text](modern/WEAPONS.txt)
  ([read-only generator](modern/tools/generate_weapons.py), requires privately supplied game data)
- [Historical reverse-engineering progress](docs/reverse-engineering/PROGRESS.md)
- [Game-save format research](docs/file-formats/FIELD_READER.md)
- [Release streams and publication safeguards](docs/RELEASE_POLICY.md)

**Preservation and rights:** This is an independent, unofficial project,
not a release by Scott Early or StarPoint Software. The repository does
**not** distribute the original Descent Master executables, VBRUN300.DLL,
Descent game assets, private save files or recovered third-party source.
The corrected historical reconstruction is retained privately pending
publication permission and validation. Publication of reconstructed
material, modified executable versions **or a stand-alone patch** requires
appropriate rights review; merely distributing changed bytes instead of
the original EXE does not by itself establish permission. Original and
independent code must not be treated as having the same license.

## Releases

See [release policy](docs/RELEASE_POLICY.md). The historical program was
named *Descent Master 2.0*; versions of this new project are separate.

## Research progress

The project has reconstructed four VB3 forms (86 controls), extracted 44
procedures from the original Windows executable, and cross-checked historic
Descent I/II save layouts. The early private research archive reached **version 13**;
later experimental VB3 builds **compiled and ran in the tester's VB3
installation**. The project retains a historical-behavior baseline and
a separate private **v26 corrected candidate**, with isolated proposed
D1 laser-level and level/lives offset corrections. Reading Descent I
saves and reading/writing Descent II saves have been reported; comprehensive
validation of the corrected D1 behavior and the full write path is
**still outstanding**. Only expendable save copies should be used.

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
