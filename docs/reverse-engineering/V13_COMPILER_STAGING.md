# Private v13: VB3 compiler project staging

## New structural discovery

The output from [vb3dec](https://github.com/jrmcpeek/vb3dec) contains
**two distinct representations of form procedures**:

- The `.FRM`-family files contain form layouts **and embedded event code**.
- Standalone `.bas` event-procedure mirrors were also produced.

The generated `DMSGEW.MAK` project **references the form files**, but not
those standalone event mirrors. Consequently, fixing
`Reviewed_VB3/SelectFile.bas` and `Reviewed_VB3/GameSettings.bas` in
the v7–v12 research archives did **not** automatically fix the project
loaded by a Visual Basic 3 compiler.

The generated form filenames also included `DMSGEW.FR1`,
`DMSGEW.FR0` and `DMSGEW.FRA`. One form's decompiled identifier was
`dmsgew.fr0`, although the original form-resource inventory names that
form `SelectGame`.

## Independent v13 experiment

An independently written, **read-only-input** Python assembly tool in
the private research archive now produces an experimental project:

1. Retain each original form layout and substitute the technically
   reviewed event-procedure body directly into that form file.
2. Use unique `.FRM` filenames and the known form identifiers
   `SelectFile`, `GameSettings`, `About` and `SelectGame`.
3. Copy related binary resource files unchanged and update their
   local filename references.
4. Include the reviewed regular modules and the existing global
   declarations in a coherent candidate `.MAK`.
5. Record input and output SHA-256 hashes plus every deliberate change.

**Only inside this disposable candidate**, the original `sub00B9`
is renamed to `Sub Main`, and the unresolved object/property access
in that procedure is tentatively replaced by `App.Path`.
These are **unverified compiler experiments**, not original source names
or established VB3 semantics. The reviewed historical reconstruction
remains unchanged, and these changes must not be silently merged into it.

## Validation and limits

The private v13 archive has **124 passing Python regression tests**
(including 15 new structural tests), and the 44 extracted P-code
procedures still match the historical executable byte-for-byte.
The tests verify project member existence, embedded procedure lists,
resource references, binary resource integrity, assumptions and hashes.

**No authentic VB3 compiler, runtime, or patched executable has been
tested.** The candidate is neither a functional release nor suitable
for editing real save files. Tests were run on the private research
archive and are **not** GitHub CI results.

The private candidate includes historically derived project source
and resources. It is intentionally **not checked into this repository**
pending rights review. These descriptive notes contain no reconstructed
program source and do not replace source provenance checks.

## Next checkpoint

Open the candidate project in a controlled Visual Basic 3 installation,
capture the compiler diagnostics, verify the startup selection, and fix
specific compiler failures one at a time. Never use original save files
for runtime smoke tests.
