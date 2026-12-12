# DescentMaster-Revival — proposed repository and release layout

This repository exists. Continue using **one repository** with **three
independently versioned release streams**, tied together by a common
compatibility matrix and the same documentation.

## Tracked layout

```text
README.md
LICENSES.md
.github/workflows/
docs/history/
docs/reverse-engineering/
docs/file-formats/
docs/compatibility/
reconstruction/raw/
reconstruction/reviewed/
reconstruction/readable/
tools/
legacy-patch/
modern/
```

## Tag conventions

* `reconstruction-v1.0.0` — documentation and reconstructed BASIC snapshots.
* `legacy-patch-v1.0.0` — optional binary patch against a named, checksummed
  version of the original executable. **Do not package the original EXE.**
* `modern-v1.0.0` — independent modern application.

A single git commit can carry both products; GitHub Releases are created from
independent tagged commits/versions, with cross-links in the release notes:
`Related modern version: ...` and `Related legacy patch: ...`.
Mark modern as "latest" when released; disable latest for archival patch
releases. Use shared compatibility table `docs/compatibility/README.md`.

## Distinguish three versions

1. **Scott Early's original release:** historically known 2.0.
2. **Our reconstruction:** its own `reconstruction-v...` version; not a
   compiler-certified resurrection of the original.
3. **Our modernized program:** its own `modern-v...` version, not confused
   with original 2.0; a historical patch uses `legacy-patch-v...`.

## Publication checkpoint

See [pre-publication audit](PUBLICATION_AUDIT.md). Keep the repository
private until the owner has resolved the recorded rights, history,
hosted-data and settings review. Public visibility and an open-source
license are separate decisions. This checkpoint does not grant rights
to historical editor material or original game assets.

## Release safety and rights

* The available historical `DMSGE.TXT` names the author but contains no grant
  of rights to redistribute/decompile/relicense the EXEs or derived sources.
  Attribution is important but not a substitute for permission. Start with
  a **private repository**, obtain permissions or seek legal review before
  publishing reconstructed BASIC or binary patches publicly.
* Do not commit compiled DMSGE.EXE, DMSGEW.EXE or VBRUN300.DLL (including in
  previous Git history), or private user-provided game saves.
* Do not copy D1/D2 game source into the repository: rely on source references
  and independently written file-format documentation, and review source
  licenses before reusing code.
* A patch should require a matching source SHA-256, produce a **new** patched
  file locally, and offer backup/revert. Never overwrite originals by default.
* Later choose and document an appropriate license for code independently
  authored by the reconstruction project; do not apply it to third-party code.

## Suggested first release

`reconstruction-v0.1.0` as **draft/private milestone** until publication
rights are settled. It can contain methodology, reversible name maps, tests,
and documentation, but do not label the VB3 sources as original or compiled.
