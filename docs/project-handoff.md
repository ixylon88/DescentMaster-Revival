# Project handoff — DescentMaster-Revival

Read this together with [AGENTS.md](../AGENTS.md). This is a navigation
and continuity document, not a compatibility guarantee. Last review:
2026-12-11; check current GitHub state before resuming.

## Project boundaries

- [Root README](../README.md): historical Descent Master preservation,
  VB3 reconstruction and independent successor are distinct tracks.
- [Independent editor](../modern/README.md): portable ANSI C89 core,
  Win32 frontend and build/test instructions. DOS and Win16 frontends
  are planned; do not infer tested support from portable code alone.
- [Research tools](../modern/tools/README.md): maintained diagnostics,
  private reference tests and reproducibility limitations.
- [Historical D1 formats](file-formats/D1_HISTORICAL_FORMATS.md):
  separate release, pilot and save variants, executable fingerprints.
- [D1 validation](file-formats/D1_REGISTERED_VALIDATION.md),
  [PIG metadata](file-formats/D1_PIG_METADATA.md),
  [segment geometry](file-formats/D1_SEGMENT_GEOMETRY.md):
  authoritative scope of the individual research/implementation steps.

## Current work

Issue [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54)
is the D1 Registered DGSS v7 full-validation effort. PR #60 (structure,
selected references, AI and object control) and #65 (PIG metadata and
selected resource references) are merged; #64 was closed as superseded.
PR #66 (bounded compiled-mine geometry, side textures, asset inventory
and reproducibility tools) and #67 (reciprocal links and matching reversed
cyclic face indices) are merged. The current AI-path increment checks
active path steps against the retained verified topology. Check the open
PR's latest head and CI before merging. The production write gate
has not yet been connected to these complete-in-progress checks.

The integrated private batch now passes 15/17 originals and rejects ten
AI path mutations in the intended section. The two earlier fuel-center
failures (Sechrist and Observatory) are tracked in #69. #68 tracks
allocation-error diagnostics and actual DOS/Win16 memory measurement.

Next: investigate the two legacy robot-center segment fields in #69;
review geometry coordinates and triangulation/normal checks, remaining
object/control, AI, resource, settings and between-level semantics;
independent mission/installation identity; common pre-/post-write and
Restore gates; original-game load/save tests. Do not claim full validation
until the corresponding checks are implemented and tested.

Other work: [#55](https://github.com/ixylon88/DescentMaster-Revival/issues/55)
(D2 Registered DGSS v22), [#52](https://github.com/ixylon88/DescentMaster-Revival/issues/52)
(D2 Demo), [#61](https://github.com/ixylon88/DescentMaster-Revival/issues/61)
(historical D1), and [#45](https://github.com/ixylon88/DescentMaster-Revival/issues/45)
(architecture/safety diagrams). Extend automatic format detection instead
of requiring users to guess Registered/Shareware/Demo; detection is not
write authorization. Game/Ship edition selection without a loaded save
is a separate UI concern.

## Resource errors and UI contract

The existing level resolver fails closed for malformed or inaccessible
higher-priority assets; only a missing file/entry permits the specified
original lookup fallback. For an affected save, allow at most independently
safe read-only preview. Block edit/save/restore activation and explain the
specific resource failure. Distinguish missing, unsupported, unreadable,
ambiguous and malformed data; do not say the save itself is corrupt merely
because its level cannot be verified.

Suggested DE diagnostic for a malformed asset (not yet wired into the GUI):
"Die zum Spielstand gehörende Leveldatei bzw. das HOG-Archiv ist beschädigt
oder strukturell ungültig. Bearbeitung gesperrt." Show asset/entry and
specific reason if available. EN equivalent: "The level file or HOG archive
required by this save is malformed. Editing is disabled." Use distinct
messages for other error statuses. Do not repair game archives automatically.

The supplied Anniversary Edition and Levels of the World archives contain
identical malformed BDROME10.HOG, DEEPFRST.HOG and HD.HOG. The user reports
the disc-pattern archives were copied directly from the discs; earlier VM
working directories may have mixed assets. This does not establish whether
the physical discs or a prior copying operation caused the malformed bytes.
Details and hashes are in the segment-geometry research document.

## Private reference corpus and reproducibility

The current research uses original installations and private reference saves
provided separately, including 17 DGSS v7 save/level pairs and historical
Shareware/Registered/Saturn/Anniversary files. Never commit those inputs,
EXEs, personal pilots, extracted HOGs/PIGs/RDLs or derived private copies.
Keep tests read-only except for synthetic fixtures or isolated test copies.

The current working environment has retained local archive/geometry
diagnostics and focused C89 helper sources/tests. Their maintained versions
are in the repository; see the tool README for commands. Earlier ad-hoc
mutation and sample-preparation commands have not all been preserved as
standalone scripts. Older chat-local working directories cannot be assumed
available to a new chat. Review prior chat records and GitHub for missing
tools, but mark unavailable artifacts as unverified; do not invent
reproducibility. Apply AGENTS.md to every future change.
