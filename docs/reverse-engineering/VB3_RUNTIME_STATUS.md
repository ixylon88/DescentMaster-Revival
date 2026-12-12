# VB3 compiler and runtime observations (November 2026)

The project has progressed beyond purely static reverse engineering:
**the project tester has compiled and executed an experimental reconstruction
using an actual Visual Basic 3 installation**. This is the tester's runtime
report, not a build run by GitHub CI or by the analysis environment.

## Confirmed milestones reported by the tester

- After replacing two incorrectly recovered form-object parameters with
  `As Form`, the experimental project compiled to an executable.
- Project startup must be configured to `Sub Main` under **Options > Project
  > Start Up From**. Starting directly in a form leaves arrays uninitialized.
- The original `DMLASERS.TXT` must be in the executable's working directory.
- Several errors were traced to startup selection, property assignments and
  a laser-definitions array passed between initialization and form loading.
- The tester reached game selection and opened Descent I save games.
- The tester reports Descent II save games can be read and saved successfully.
- The tester confirmed that the Descent I laser-level increment is also
  present when using the historical original program.

These findings **do not constitute complete write-path validation** across
all versions, game variants, offsets or boundary values. Do not use irreplaceable
save files for experimental writes.

## Important distinction: project file and startup option

The `DMSGEW.MAK` file saved by the tester lists source modules and form files,
followed by options such as `IconForm`, `Title` and `ExeName`, but contains no
explicit `Sub Main` startup entry in the copy provided. The tester observed
that selecting the startup routine in VB3 did not reliably make it persist
in a newly received/reopened project. Earlier assumptions that a literal
`Main` first line was proven necessary were premature.

Until a reproducible VB3-generated startup directive is available, treat
**manual selection of `Sub Main` as a required validation step** and avoid
silently inserting a guessed `.MAK` directive.

## Version boundaries

- Private research **v13**: experimental form-project assembly, 124 local
  Python tests; this predates user-side runtime compilation.
- Experimental diagnostic **v16 through v24**: sequential compiler/runtime
  troubleshooting and UI corrections. These snapshots have different degrees
  of user verification; they are not all fully validated releases.
- The separate note on [laser-level conversion](LASER_LEVEL_ROUNDTRIP.md)
  records the suspected historical off-by-one bug without applying a patch.
- [Form property notes](FORM_PROPERTIES_AND_TITLES.md) distinguish preserved
  original semantics, decompiler correction and optional cosmetic changes.

Original program: Scott Early / StarPoint Software.
Decompiler: Jamie McPeek's `vb3dec`.
Reconstruction research assisted by OpenAI ChatGPT.
