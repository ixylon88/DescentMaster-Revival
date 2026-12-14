# D1 Registered DGSS v7 — full-validation research

Status: source-derived layout with partial binary confirmation for [issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54). **Not a write authorization or a completed validator.** Reference game: DOS D1 Registered v1.5 (January 5, 1996). Four supplied v7 saves fit the corrected packed layout exactly. Two have independently confirmed level counts from the supplied Registered installation; two custom missions are missing. Full semantic verification and original-game load tests remain required.

## Evidence and fixed prefix

The published [STATE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C) defines version 7 in its non-Shareware branch. Both `state_save_all_sub` and `state_save_old_game` write a 100 x 50 byte indexed thumbnail, not an additional 768-byte palette. The latter is used in converting a legacy between-level save. The prefix up to the player block agrees with the existing field reader. Binary evidence requires correcting the player tail and settings offsets; all multibyte numbers are little endian for the DOS reference.

| Offset (hex) | Bytes | Field |
|---|---:|---|
| 0000 | 4 | DGSS identifier |
| 0004 | 4 | Format version = 7 |
| 0008 | 20 | Description |
| 001C | 5000 | Thumbnail |
| 13A4 | 4 | Between-level flag |
| 13A8 | 9 | Mission filename field |
| 13B1 | 4 | Current level (signed) |
| 13B5 | 4 | Next level (signed) |
| 13B9 | 4 | GameTime |
| 13BD | 116 | Packed player record |
| 1431 | 1 | Selected primary |
| 1432 | 1 | Selected secondary |
| 1433 | 4 | Difficulty |
| 1437 | 4 | Cheats enabled |
| 143B | 4 | Turbo mode |
| 143F | variable | In-level body if between-level flag is zero; otherwise footer |

Between-level saves omit the in-level body, AI and automap. For the candidate normal DOS layout the exact between-level file size is 0x1457 (5207 bytes), including the 24-byte version-7 footer. Its next level must still be resolved and validated; length alone does not prove safety. Whether to support editing this variant must be decided from actual game behavior, including legacy conversion.

## In-level body (serialization order)

Record widths below are derived from the original declarations assuming byte-packed DOS records, 32-bit integers/fix, 16-bit shorts/fixang, and original array constants. The four binary samples confirm the complete section-length equation, not every individual field or ABI detail. The original writer dumps native C structs, so never derive on-disk widths using the editor compiler's native `sizeof`. No original source code is copied into the editor.

| Section | Candidate bytes | Source maximum / dependency |
|---|---:|---|
| Object count + objects | 4 + 264 × O | O <= 350; includes unused object slots |
| Wall count + walls | 4 + 24 × W | W <= 175 |
| Active door count + doors | 4 + 16 × D | D <= 50 |
| Trigger count + triggers | 4 + 54 × T | T <= 100 |
| Segment side state | 36 × S | six sides × three 16-bit fields; S from loaded level |
| Reactor destroyed + time | 8 | two 32-bit fields |
| Robot center count + records | 4 + 16 × R | R <= 20 |
| Control-center triggers | 42 | 16-bit link count, ten segment and ten side indices |
| Fuel center count + records | 4 + 40 × F | F <= 50 |
| Control-center state | 20 | five 32-bit fields |
| AI state | 104588 | candidate breakdown below |
| Automap | 900 | MAX_SEGMENTS, Registered build (800 is the Shareware/non-editor branch) |
| Version-7 footer | 24 | six 32-bit fields |

Candidate in-level length:
`110789 + 264*O + 24*W + 16*D + 54*T + 36*S + 16*R + 40*F`.
This equation is a diagnostic cross-check, not a validity test.

The AI block (see [AI.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/AI.C) and [AISTRUCT.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/AISTRUCT.H)) consists of two leading 32-bit values, 350 local AI records (candidate 184 bytes each), 2500 path-point records (16 bytes each), eight cloak records (16 bytes each), and thirteen final 32-bit values. Check only meaningful active entries: unused capacity, union members, padding and stale state need not be zero. Footer fields are game ID, rapid fire, ugly robot cheat, ugly robot texture, physics cheat and Lunacy.

Source declarations: [OBJECT.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/OBJECT.H), [WALL.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/WALL.H), [SWITCH.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/SWITCH.H), [FUELCEN.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/FUELCEN.H), [SEGMENT.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/SEGMENT.H), [POLYOBJ.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/POLYOBJ.H).

## Binary cross-check (2026-12-11)

The supplied installation contains the executable version string `Registered v1.5 Jan 5, 1996`. The supplied four saves all have DGSS v7 and between-level flag zero. Using a bounded HOG directory walk (DHF header, 13-byte entry name, little-endian 32-bit entry size) and the LVLP mine offset, the built-in RDL mine header provides an independent little-endian segment count (16-bit, after compiled mine version and vertex count). Both built-in saves reach exact EOF with these counts.

| Sample (anonymized) | Bytes | O | W | D | T | S | R | F | Level evidence |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| A | 173245 | 144 | 98 | 1 | 10 | 587 | 0 | 10 | Custom mission, inferred only |
| B | 156399 | 111 | 66 | 0 | 1 | 403 | 0 | 4 | level02.rdl, independently confirmed |
| C | 173639 | 117 | 168 | 0 | 5 | 755 | 0 | 12 | Custom mission, inferred only |
| D | 203783 | 300 | 94 | 1 | 1 | 313 | 0 | 5 | level27.rdl, independently confirmed |

All four have a unique candidate with the corrected widths; none provides a positive robot-center record or between-level sample. The custom missions' matching HOG/MSN assets were not supplied. Automap entries are not limited to 0/1: sample D has visit values up to 38, so do not enforce a boolean restriction.

**Previously identified editor defect:** the old D1 reader assumed a 120-byte player record and read settings four bytes too late. The packed declaration plus the four samples instead place homing distance at player-relative 110 and hour bytes at 114/115 (rather than 116/117); settings begin at 0x1431. The subsequent offset-correction PR updates the reader, fixtures and field documentation; the full validation gate remains separate. Do not change D2 offsets by analogy.

The updated diagnostic passed 11 synthetic checks and Python compilation; the locally tested Git blob was `ec82ee55a8139b1bc5586aa263efeacd5a43fc1d`. Real inputs were not modified or committed.

## Why trusted level context is required

The segment-side array has **no stored count**. The original loader calls `StartNewLevelSub` before reading it, and iterates using `Highest_segment_index`. The level loader obtains this count from the mine data ([GAMEMINE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMEMINE.C), [GAMESAVE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESAVE.C)). An EOF-fitting segment count, even if unique, is not authoritative. The file may be malformed, or may belong to an unsupported mission or ABI. Do not scan for a plausible footer or silently assume a built-in mission.

Plan: resolve the mission and current/next level against the actual installation (including HOG/loose level precedence and secret-level mapping), parse only the needed metadata using bounded reads, and supply verified level context to the C89 validator. If context cannot be established, retain read-only access but refuse edits. Reuse the existing Open game directory... selection as the installation context. For individual save opening without verified context, retain read-only preview and request the matching game directory when editing. Report missing/incompatible required assets explicitly; show concise status-bar progress later. Do not ship copyrighted level assets. Support custom missions only when the required metadata and rules are verified.

The historical loader also has an alternate object-record retry path (Saturn variant, three fewer bytes per object). Do not support it implicitly because the header matches. Do not use the game ID alone as proof of single-player mode.

## Research diagnostic

`modern/tools/inspect_d1_layout.py` is a standalone Python 3 standard-library tool for development only. It opens saves read-only, bounds input size, checks record counts and exact EOF using candidate record widths, and reports *all* fitting segment counts. With independently known S, pass it explicitly. It does not inspect the semantic content of every record and is deliberately not linked to the editor or used by write planners.

From repository root:
```text
python modern/tools/inspect_d1_layout.py --self-test
python modern/tools/inspect_d1_layout.py path/to/PILOT.SG0
python modern/tools/inspect_d1_layout.py --segments N path/to/PILOT.SG0
```
Replace N with the actual level's known segment count. `[None]` means a matching between-level candidate; `[]` means no matching candidate. Multiple candidates are ambiguous. The synthetic self-test includes short/extra data, wrong version/flag/count and wrong segment count. It proves the diagnostic's layout arithmetic only, not game validity.

## Production implementation checklist

- Verify every ABI width against independently parsed real Registered v1.5 saves with independently resolved level counts; capture anonymized metadata, not personal saves, in the repository. Cross-check the original compiler's struct packing where possible.
- Implement a streaming, platform-neutral C89 parser using explicit widths, checked arithmetic and small buffers compatible with planned 16-bit frontends. Separate recognition, readable preview and full write validation.
- Validate references according to record type/active state: player/object references, active object segments, wall/side references, door parts, trigger links, robot/fuel center indices, reactor references, active AI paths, level/mission relationships, and weapon-selection/field constraints. Audit original consumers and legitimate sentinels before selecting invariants. Do not reject intentionally supported over-max values solely because they exceed pickup limits; do not equate structural consistency with guaranteed gameplay.
- Audit all current field planners in `modern/core/dms_fields.c` and all file destinations in `modern/win32/dms_save_copy.c`. Both copy output and in-place save activation need the same full input and actual output validation. The Restore path currently uses field reading and byte equality: validate the selected backup and its staged output before activation too. Define repair/restore behavior explicitly if the live original is already invalid.
- Keep byte-difference verification independent of full format validation. Validate the actual staged bytes before replacing/publishing. Fail closed; avoid partial publication, preserve original and backup semantics, and verify rollback on failure. Use the same cross-format contract in #55.
- Add synthetic positive/negative C89 regression fixtures for each section and write path, then load edited expendable copies in the reference game and save again. Do not mark #54 complete or change README compatibility promises until verified.

No editor code or behavior is changed by this research increment.

## Reproducing the independent HOG cross-check

The companion diagnostic reads only HOG directory entries and the selected RDL header/mine counts, using seeks to skip payloads. It does not resolve missions or validate the full level.

```text
python modern/tools/inspect_d1_level.py --self-test
python modern/tools/inspect_d1_level.py path/to/DESCENT.HOG level02.rdl level27.rdl
```

Expected reference results: level02.rdl has 1390 vertices and 403 segments; level27.rdl has 1120 vertices and 313 segments. Eight synthetic HOG/header checks and Python compilation passed locally. No asset data is included.

## C89 level metadata reader

`modern/core/dms_level.[ch]` adds a read-only primitive for explicitly named DOS RDL entries in a HOG or a loose RDL file. It checks HOG signature and entry boundaries, rejects duplicate matching names, checks the supported LVLP/mine header and bounds counts and offsets to the entry. It reads only small headers, using seeks to skip payloads. It does **not** resolve the mission or validate geometry, resource references or the complete save. No editor write path uses it yet. The supported header is the new compiled D1 Registered layout, not a general RDL/RL2 parser.

`modern/tests/test_level.c` is included in the strict C89, MSVC and Open Watcom test builds. It exercises malformed headers, invalid lengths/counts, missing and duplicate entries, byte preservation, and cleared results on failure. It also accepts a private HOG path and explicit level names as optional arguments, e.g.:

```text
dms-level-tests.exe C:\\DESCENT\\DESCENT.HOG level02.rdl level27.rdl
```

Local GCC C89/pedantic/warnings-as-errors run: 77 checks, zero failures. All 27 regular and three secret levels of the supplied Registered HOG returned vertex/segment counts matching the independent Python extraction. No game assets or saves are committed. Mission resolution, additional resource metadata and full validation remain in #54; a successful metadata read is not permission to edit a save.

## C89 mission target mapping

`modern/core/dms_mission.[ch]` reads the raw DGSS v7 mission name, between-level flag and current/next level directly from the saved header. For the empty built-in mission name, it maps levels 1..27 to LEVEL01.RDL..LEVEL27.RDL and -1..-3 to LEVELS1.RDL..LEVELS3.RDL. A between-level save selects the next level. For a named mission it reads the corresponding MSN descriptor from the selected game directory and uses the declared regular/secret level ordering and optional HOG override. Source: [MISSION.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/MISSION.C).

The parser deliberately accepts a conservative subset of MSN syntax: first name, then type=normal; bounded ASCII lines, ordinary DOS filenames, max 30 regular / 5 secret levels, valid secret entry levels, one optional HOG override. Inline semicolon comments in normal directives and whitespace-separated level filename comments are supported; HOG override names remain strict to avoid disagreeing with the original loader. It rejects unsupported directives/variants and malformed lists; no fallback to the built-in mission. Native filesystem case rules apply to the MSN path; no CD/alternate-directory search is implemented. No mission or level contents are changed. A successful mapping is **not** validation of the installation, the actual level or the save.

`dms_resolve_d1_level` now uses the target together with `dms_level`, following the original [CFILE.C](https://github.com/videogamepreservation/descent/blob/master/CFILE/CFILE.C) lookup order: loose level, alternate mission HOG, then DESCENT.HOG. Only a missing file (CRT ENOENT) or an absent archive entry permits fallback; malformed, ambiguous or otherwise inaccessible higher-priority assets stop resolution. Unknown open failures do not fall back. Return metadata, selected source and attempted asset basename for later UI diagnostics. The resolver is conservative and uses native filesystem case rules for loose files (DOS/Windows case-insensitive; Linux test paths may differ). It does not yet validate the installation, PIG data, full geometry, or save contents.

Tests: local GCC strict C89 and ASan/UBSan, 125 mission/resolution checks each, zero failures; 77 level-reader checks pass after the missing-file status change. The four private reference saves map as expected: two built-in targets (LEVEL02.RDL and LEVEL27.RDL, 403/313 segments resolved via DESCENT.HOG), two custom targets rejected because their MSN files are not supplied. Using synthetic save headers with real supplied mission assets, CATACOMB (625 segments), CHAOS (154) and MERIDIAN (284) resolve successfully; GUIDO is refused because its extended MNX directives are outside the supported MSN subset. These are asset-resolution checks, not game-load tests. To reproduce on private data, run `dms-mission-tests.exe <game-directory> <save-path> ...` (diagnostic mode prints each result, not an authorization). No private data is committed. The new modules are tested together; GUI and writer are not linked to them yet. Run synthetic tests only in a clean build/test directory; the precedence fixture uses a synthetic DESCENT.HOG and refuses to run if its asset names already exist. Full save validation is the next step.

## Streaming C89 structural check

`modern/core/dms_d1_structure.[ch]` consumes all sections of the packed v7 layout, using a 256-byte streaming buffer, bounded record counts and a caller-supplied independently resolved RDL segment count. It rejects unsupported headers/flags, invalid counts, truncated sections, trailing bytes and missing/invalid segment context; reports the first failing section and consumed offset. The between-level branch checks only layout shape. It does not establish semantic validity or validate resource references. The caller must resolve the matching mission and level; this is not yet wired into the editor or write paths.

`modern/tests/test_d1_structure.c` exercises the six counted sections, all section boundaries, malformed headers/counts and both layout branches. Local strict C89 and sanitizer runs: 119 checks each, zero failures. The two supplied built-in saves reached exact EOF (156399 and 203783 bytes) with independent HOG segment counts 403 and 313. The other two require unavailable custom mission assets. Source and test blobs match the locally tested files. No private data committed. Further semantic checks and write gating are mandatory before calling the result safe to edit.

## Selected in-level reference checks

`dms_check_d1_references` extends the same streaming parser (no second layout implementation) with initial semantic checks: player object index and type (player/ghost), active object segment and object/movement/render type ranges, wall segment/side and linked-wall bounds, wall type/state, wall trigger indices, active door part count and wall indices, trigger link counts and the segment/side indices used by door/illusion/materialization triggers, and the wall indices stored in segment-side records. Object next/prev links are rebuilt by the original loader; unused object slots and inactive door parts are not interpreted. The original loader accepts a wall side of -1, and the no-wall/no-trigger sentinels are retained. Matcen triggers use the segment only; do not impose a side-index constraint on them. Sources: [STATE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C), [OBJECT.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/OBJECT.H), [PLAYER.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/PLAYER.H), [WALL.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/WALL.H), [WALL.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/WALL.C), [SWITCH.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/SWITCH.H) and [SWITCH.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/SWITCH.C).

The checker reports `DMS_D1_STRUCTURE_REFERENCE` with the section and consumed byte offset (not necessarily the precise field offset). `dms_check_d1_structure` remains a shape-only entry point; the new entry point is **not** a full validation or write authorization either. Reciprocal wall/side and door relationships, object control/union references and resource IDs, robot/fuel centers, reactor/AI state, mission/installation identity, editable-field semantics and between-level semantics still require validation. The two APIs share the same parser. The production GUI and writer are not linked to this work yet.

Local strict GCC C89 regression: 188 checks, zero failures; combined ASan/UBSan: 188 checks, zero failures. Both real built-in reference saves pass the new reference checks with independently established 403/313 segments and are byte-identical after reading. A separate expendable copy of each with the player object's segment set to the first out-of-range index is rejected in the objects section. Both original save files remain unchanged. The synthetic checks exercise accepted sentinels, invalid player reference, out-of-range segment, movement/render code, wall links, trigger links, active doors and the no-wall sentinel. No game assets or personal data committed. No original-game load tests in this increment.

## Reciprocal wall, station and reactor references

The same in-level reference pass now checks non-sentinel linked walls for reciprocal, non-self references; segment-side wall indices for unique ownership and agreement with the wall's saved segment/side; and active door parts for distinct door-type walls with no wall reused by another active part. A wall side of -1 remains the documented exception, and the checker does not require identical front/back animation states. These checks are internal to the save; adjacency against actual RDL geometry still needs verification.

Robot-center records are checked for in-range segment/station references, and each robot-maker station must match exactly one robot-center record in the same segment. Station type, segment bounds and uniqueness are checked. Reactor links are bounded to ten entries, with valid segment/side indices. The saved dead-reactor object index must be in range or -1; object identity/liveness and remaining reactor state are not yet validated. Sources: [FUELCEN.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/FUELCEN.H), [FUELCEN.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/FUELCEN.C), [CNTRLCEN.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/CNTRLCEN.C), [WALL.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/WALL.C). Fixed-size compact reference tables avoid loading the full save; the core remains C89 and read-only.

Strict GCC C89 and combined ASan/UBSan: 233 checks, zero failures each. Both supplied built-in saves pass with independently resolved segment counts of 403/313 and exact EOF. Each was copied privately and separately corrupted at a wall-side assignment and at the reactor link count; all four modified copies were refused in the expected section, and the original bytes remain unchanged. Positive robot-center records are synthetic only; the four supplied saves contain no robot-center records. Real in-game testing remains pending. Tested core/test blobs: e8646ff6a5e66ddd934042bfa2f2aab40d2dfb92 and 74ba1d0cf27f37895f073701a30479e9c07dd08b. No game data committed.

Remaining: actual level geometry and resource cross-checks, active object control/union and AI path checks, reactor state and settings semantics, between-level semantics, installation identity and write gates. No production editor behavior changes, no write authorization.


## Active AI state and path references

The packed object's control union starts at +158. Only live CT_AI objects contribute an AI record and path references; the original loader stores all 350 local records and all 2500 point records regardless of use. The same streaming parser now calls the small C89 helper in `dms_d1_ai.[ch]` and tracks referenced indices with two bitsets (357 bytes total), not with another copy of the save. Source: [AISTRUCT.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/AISTRUCT.H), [AI.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/AI.C) and [AIPATH.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/AIPATH.C).

For live AI objects, validate known behavior codes, local mode, path start/length/cursor and direction when a path exists, and the segment number of each referenced point against the independently obtained RDL count. Preserve the -1 no-path sentinel and zero-length paths; ignore stale unused local records and unreferenced point capacity. All bytes are still consumed. The path-direction check is currently conservative (forward or backward). This is not yet a check of actual path adjacency, all AI flags, animation states, boss/cloak state, or object control unions. Neither structural nor reference success permits writes.

Local strict C89 and combined ASan/UBSan: 248 integrated structure/reference checks plus 25 focused AI checks (273 total), zero failures. Exact repository blob hashes verified for the compiled parser, helper and both tests. Seven newly supplied original-game saves and the two older built-in mission saves pass the complete currently implemented compiled C89 reference check. Independently resolved HOG counts for the new files: 498, 285, 285, 467, 285, 399, 285. The seven new files contain 326 live CT_AI records and 20 nonempty allocated paths, as well as positive real robot-center records (seven total), an active door, destroyed reactor, and a secret level. No editor-generated data is used as positive reference.

19 private modified copies (seven invalid active AI modes, six out-of-range referenced path segments, six overflowing path lengths) are rejected by the integrated C89 reference checker in the expected section, while the shape-only checker accepts all 19. Original files were verified unchanged. No game data or personal saves are committed. The test executable also supports a read-only diagnostic mode to reproduce the positive check without creating synthetic fixtures:

```text
dms-d1-structure-tests.exe --check path/to/SAVE.SG0 467
```

Use the actual independently obtained segment count for the selected level (e.g. via the existing HOG diagnostic); 467 is only an example. Original-game load tests remain pending. The two older custom-mission saves still lack their matching assets. The production writer and GUI remain unchanged.


## Object control and attachment references

The new internal C89 helper `dms_d1_object.[ch]` is called in the existing object-table walk and once after the last object. Known control codes come from [OBJECT.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/OBJECT.H). Reference rules are based on actual consumers in [OBJECT.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/OBJECT.C), [FIREBALL.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/FIREBALL.C), [LASER.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/LASER.C), and [AI.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/AI.C).

- Check recognized control codes only for non-OBJ_NONE slots. Interpret active control unions, not spare bytes.
- AI danger-laser index allows -1 or a slot within the full 350-object array; weapon parent index must be within that capacity. These references may outlive their target; do not require the target's current type/signature or index to match the saved live count. One real sample has a danger-laser reference beyond its saved object count, demonstrating why a count-based check would be incorrect.
- For CT_EXPLOSION with a nonnegative spawn or deletion timer, check the referenced index is within the saved object count and not the explosion itself. Negative timers cannot trigger after lifeleft is clamped to zero. Unscheduled deletion indices are not interpreted. Target liveness/type and timer interactions remain to be reviewed.
- Validate active attached fireballs, parent/head and previous/next links, membership, back-links, unused slots, duplicate membership and cycles within each attachment list. Ignore inactive attachment union members. A table of four unsigned shorts per object (2800 bytes on 16-bit-short targets) plus a temporary 44-byte visited bitset avoids rereading the save or keeping all objects. Actual 16-bit stack budget has not yet been measured.

Local evidence: GCC strict C89 with -pedantic -Wall -Wextra -Werror, ASan/UBSan, 25 focused synthetic checks with zero failures. The exact tested source/header and test blobs are 3cfa3e7587a12ca99aef3a32dd872bfc5497b492, 81bbb8ccdfef8797a22ea6e5a4fc406c5f6cbe2d and 2080399b6bf36f931511090c955a2a8130799ed6. The compiled standalone object diagnostic passes all 17 available DGSS v7 reference files (11 earlier v1.5 samples and six historical v7 samples, including Anniversary custom missions): 1903 slots, 1523 live objects, seven weapons, 13 explosions, nine attached fireballs. In-memory mutations to the same inputs (17 invalid AI danger indices, five invalid weapon parent indices, two self-linking attached fireballs) were rejected in all 24 trials by the compiled helper. Inputs were read only, with temporary diagnostic copies separate from the originals.

Reproduce the standalone object check using the new test executable:

```text
dms-d1-object-tests.exe
dms-d1-object-tests.exe --check-objects path/to/SAVE.SG0
```

The diagnostic checks the object table only; it does not authorize edits or assert a valid complete save. The integrated structural regression fixtures now include invalid control and attachment head cases. Local evidence for this increment applies to the standalone helper, not the integrated parser or Windows binaries; CI is required for the latter. Remaining work includes resource-dependent homing targets, control/type compatibility, pending explosion target liveness, other AI state, actual geometry/resources, settings and pre/post-write gates. No GUI or writer changes.

## Spatial prerequisite for the future common write gate

See [D1 spatial research](D1_SPATIAL_RESEARCH.md) for the conservative
position decision API and source/model evidence. Only a successful
complete location diagnostic with all active centers accepted in their
declared segments satisfies this spatial prerequisite. Alternatives and
unmatched positions require review, not automatic repair or a corruption
verdict. Missing resources, incomplete or failed calculations do not
satisfy it. This is one necessary condition, not permission to edit.
All other format/identity/semantic and independent patch/output checks
remain mandatory; the production writer and GUI are not changed here.

## Independent D1 v7 edit-intent and staged-byte verification

Refs #54, after merged #94 (final GCC/MSVC and Open Watcom runs
49018687537 / 49018687550 succeeded). The existing Win32 writer
compares the original and staged bytes against the planner and
reads selected fields back. That establishes fidelity to the plan,
not the correctness of the plan itself. This increment adds a
separate portable read-only verifier; it does not yet alter the
production writer or permit editing a save.

The caller supplies the original requested raw values independently
of DmsStatsPatch. For the current in-level DGSS v7 packed layout,
the verifier reads the 155-byte window [0x13a4, 0x143f) from the
original, checks magic/version and between-level flag, copies that
window, and encodes only the explicitly requested groups. Its
layout is derived from the packed-player documentation above,
not from the planner's private offset definitions.

| Relative to player at 0x13bd | Permitted edit |
|---|---|
| 28..31 | Approved inventory bits, plus explicitly requested timed bits |
| 32..39 | Raw signed 16.16 energy and shields |
| 40 | Lives |
| 42 | Explicit raw laser-level request |
| 46, 47 | Primary and secondary ownership, preserving unknown bits and existing protected selection |
| 50..51 | Raw Vulcan ammunition |
| 58..67 | Five raw secondary ammunition counts |
| 84..87, 88..91 | Cloak/invulnerability start time on explicit renewal only |

The inventory mask is independently encoded as 0x44e. Unknown
bits, the primary laser ownership bit and currently owned equipped
weapon flags are preserved. Keep leaves timestamps and timed bits
unchanged; Off clears only the relevant bit; renewal copies the
saved GameTime bytes, within the established renewal domain. The
verifier does not reinterpret signed or over-max raw gameplay
values beyond the existing edit contract. D2 and between-level
saves are intentionally unsupported by this D1-specific helper.

dms_d1_verify_edit_plan compares the exact set of changed bytes in
ascending offset order with the planner result, including original
and requested byte values, no omissions, duplicates, no-op entries
or extras. dms_d1_verify_edit_output independently compares the
entire staged stream with the expected edited window and all
unchanged original bytes; identical length is required. Neither
function calls the production planner or writes a file. Both
require stable, seekable binary input streams. The caller must
prevent concurrent mutation and independently validate the full
source and staged output, resolve identity/resources, and safely
activate the output. This fixed-length verifier is not an integrity
algorithm for insertions/deletions or an authorization token.

The existing DmsBytePatch representation moves to a common header,
without layout change. Maximum D1 edit set is 36 bytes; the verifier
uses two 155-byte windows and, for output comparison, two 256-byte
read buffers. Actual peak stack usage on DOS/Win16 remains unmeasured.

Actual local GCC 14.2.0 strict C89, ASan and UBSan: 38 focused tests,
zero failures. They cover independently specified byte expectations,
no-op and all requested groups, forged offsets/values, duplicate,
omitted and excess changes, unrelated bytes, truncation/trailing
bytes, protected fields, bounds and effect modes. These are
synthetic prefix fixtures, not game-valid save files. The tested
local blobs are:

- dms_byte_patch.h: 78ad8999de7032c1faa8c349692cb84c089d2b2f
- dms_d1_edit_integrity.h: ce22397b1eed1c3267fa2e7b628a90596ad639a3
- dms_d1_edit_integrity.c: 5f37f45864880e6af72c2f0acbf46e455c4c5a61
- test_d1_edit_integrity.c: 1db6dab1ecf6dc5415a979ea9f96ed3235b7186e

The existing save-field regression suite now exercises each actual
D1 planner mode and both extensions against the new verifier with
a separate request, including a temporary staged stream. These
cross-planner tests and Windows builds are configured for CI, not
claimed executed locally (full checkout still fails DNS). No new
private corpus or original-game execution in this increment.
Next: verify planner/CI agreement and private edited copies,
then connect the independent intent verifier and full pre/post
semantic validation to the common safe write/restore path.

### Verified private edited-copy matrix, PR #95

The code head 5dbe4242229ca043835c9e2b28670f8626e033af passed
GCC/MSVC workflow 49019679855 and Open Watcom workflow 49019679859.
Linux job 150778040750 ran the field suite including its actual
planner/extension cross-checks, the 38 independent integrity checks,
258 structural checks, 32 spatial-policy checks, and seven integrated
assessment cases successfully. The local standalone sanitizer binary
was rerun: 38 checks, zero failures.

The Linux diagnostic artifact 16636147012 (ZIP SHA-256
0a5472c1d1f87b9be2f333ccd47fdb30fde73d09e4d7a0c8fa23cbd5d996e781,
matching GitHub metadata; internal checksums verified) records checkout
c101d1c1041fa0887a001987d3d333d61ec9f4be. Its structure test CLI ran
locally with 258 checks and zero failures. The independent integrity
shared library was compiled locally with GCC 14.2.0 strict C89;
its source and header blobs are the same as above. Python 3.13.5
and the archive resolver from #94 were used for the final rerun.

With the same explicit resource roots and reference assumptions as
#92/#93, verify_d1_archive_edits.py ran on all 21 v7 occurrences.
For each original, run the read-only spatial prerequisite, construct
eight temporary copies (one no-op, seven edited group combinations:
lives, stats, primary, ammo, effects, laser, effects+laser),
compare an independently encoded Python byte plan and actual staged
stream with the C89 intent verifier, then rerun the integrated
structure/resource/topology/location/spatial assessment. The entire
CLI output for each staged file had to equal the original report.
All 21 full-group cases used cloak renewal and invulnerability Off.

| Private trial | Result |
|---|---:|
| Original spatial assessments | 21/21 accepted |
| No-op copies | 21/21 accepted |
| Edited copies | 147/147 accepted |
| Omitted planned byte | 21/21 rejected |
| Changed unrelated final byte | 21/21 rejected |
| Truncated output | 21/21 rejected |
| Extra trailing byte | 21/21 rejected |

All 168 positive copies passed both the independent byte contract
and the repeated existing C89 validator; all 84 negative cases
returned the expected integrity failure. Original archive hashes
(fabbff4154b735fe5f5e0c88495b954a77f94a01aff4ed861b2e53dccba980f1,
2a0f11c1cd2f8b73c34b1ac58bf591790affae5d353097392213c137db4a2a5c)
and temporary input/output byte checks passed. The helper writes
only isolated temporary copies, removed on exit, and never activates
a slot. No private inputs or logs uploaded.

Locally executed script blob:
verify_d1_archive_edits.py 16712419bd59dc9689d3a3f6923279a0260c4f1c.
Dependencies: verify_d1_archive_positions.py
e0890c80207542cca88594a1d027a8535cbc353a, audit_d1_assets.py
0c98205299c2cac98ac6680830ecf3ae5ba54776, inspect_d1_layout.py
7d4689f406f45c8560410eaa32efef78f23284f6. Python compilation passed.
Reproduction commands are in the tool README.

The private byte plans come from the Python test encoder, not the
production C89 planner; actual planner agreement was tested on
synthetic fixtures in CI. The existing integrated validator is still
partial semantic validation, not proof of full runtime compatibility.
No original-game load/save test, D2 or between-level coverage,
complete resource identity proof or production write/Restore gate.
The local Git checkout remains blocked by DNS; the verified binary
and locally compiled independent library bypassed it for this batch.

During final blob verification the local archive helper was found to
be the previous #93 revision. It was synchronized to the exact #94
blob above and the complete private copy matrix was rerun with identical
results. The #94 --assess archive batch was also executed locally:
21 original spatial prerequisites accepted and all 35 coordinate
mutations held (21 object, 14 AI), eight mapping checks passed;
original hashes unchanged. No private data uploaded.

## Common candidate and edit review (incomplete validation)

Refs #54, after merged #95. Both final #95 workflows (49020484998
and 49020484949) succeeded. The independent byte contract and the
existing structural/resource/spatial checks are composed in the
new portable dms_d1_validation.[ch] module. The common candidate
function is called for the original and for the actual staged
file. It calls the existing location validator and spatial decision
without duplicating their algorithms.

The API intentionally has no fully-valid or write-authorized result.
The two pending prerequisites, independent mission/installation
identity and remaining semantic validation, are always reported by
the candidate function (mask 3). No caller can clear them by passing
a boolean. Candidate INCOMPLETE means all implemented checks passed;
FAILED and SPATIAL_HOLD remain distinct. Review INCOMPLETE is not
permission to create, publish, activate or replace a save.

- dms_d1_validate_candidate: read-only common candidate check, usable
  before planning or for a future Restore candidate.
- dms_d1_review_plan: repeats candidate check, then independently
  verifies the actual plan against separately supplied raw intent.
- dms_d1_review_staged: repeats candidate and plan checks, compares
  all staged bytes with independent intent, then calls the same
  candidate check for the staged path.

A failed source check prevents later checks; plan failure prevents
output verification; output mismatch prevents staged validation.
The detailed reports retain the source/staged statuses, pending
bits, spatial observations, and plan/output status and whether each
was attempted. Not-attempted fields are not proof of success.
The module does not create any file or issue an activation token.

The caller must supply independently matched resources and ensure
that source, staged and resource paths remain bound to the same
stable contents throughout the checks. The current parser still
opens files by path; this is NOT a handle-bound transaction or a
TOCTOU guarantee. Staged and source must be distinct files, including
hardlink/alias cases; this portable module only rejects identical
path strings. Future Win32 and DOS/Win16 filesystem layers must
enforce these preconditions, lock or isolate the actual inputs and
validate the actual staged file before activation. Restore requires
independent backup/slot identity and full validation, not the edit
intent contract. No production writer, Restore or GUI change here.

Local GCC 14.2.0 strict C89 with ASan/UBSan: 29 orchestration checks,
zero failures, against the actual independent integrity and position
policy modules; only dms_locate_d1_positions is stubbed to exercise
source and staged failures/holds and check invocation order and
resource context. The fixture is not a valid complete game save.
The local new file blobs:

- dms_d1_validation.c: d20c0768c69af15a1ab5c6a16d46e39f970f39e5
- dms_d1_validation.h: 492e6a67eae9c120419f23cc4d68a0b53091720f
- test_d1_validation.c: d45bb88de36e15764da44f50e18cf395b3df8659

Unchanged linked dependency blobs: dms_d1_position_policy.c
4a1febd3e1bac15001561786a122cbb69e871d9d, its header
1dd8393393fe66ebf5c9f8e41214c272f9be6ee3, dms_d1_structure.h
ef39c3b206a59003e78fae412bddd4732c43104b, dms_d1_edit_integrity.c
5f37f45864880e6af72c2f0acbf46e455c4c5a61, its header
ce22397b1eed1c3267fa2e7b628a90596ad639a3, dms_byte_patch.h
78ad8999de7032c1faa8c349692cb84c089d2b2f.

Ten additional integration scenarios are configured in the existing
Python CLI fixture suite with actual three-cube geometry and the
full current validator: candidate and missing entry, no-op and
valid lives edit, wrong intent, unrelated byte, short/long output,
truncated source and source spatial hold. The test-only lives plan
is constructed independently of the writer. CLI exits 3 on
INCOMPLETE (never an authorization exit), 1 on failed review,
2 for command/fixture input error. Old diagnostic modes unchanged.
Full integration CI and a new private run remain to be verified;
the full local source checkout was not available for this step.
The prior private #95 results are not a rerun through this API.

Next: close remaining semantic and resource identity prerequisites,
then design handle-bound pre-/post-write and Restore activation
without bypasses. No claim of complete D1 validation.

## In-level settings index semantics

Refs #54, after merged #96. Both final #96 workflows 49021771504
and 49021771520 passed; Linux job 150784845012 explicitly reports
29 orchestration checks and ten common-review integration cases,
zero failures. No private #96 common-review rerun is implied.

Source evidence is pinned to f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
writes the two selected weapon bytes followed by three DOS int
values and restores the selection through select_weapon without
checking the saved indices. [WEAPON.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.H)
defines five primary and five secondary slots; [WEAPON.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.C)
indexes the corresponding weapon tables. [GAME.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.H)
defines NDL=5 and [AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C)
indexes difficulty-dependent rapidfire_count and firing_wait arrays.
These are safety-relevant index limits, not arbitrary gameplay limits.

| Absolute offset (packed in-level v7) | Width | Rule |
|---|---:|---|
| 0x1431 | 1 | Primary selection 0..4 |
| 0x1432 | 1 | Secondary selection 0..4 |
| 0x1433 | 4 LE | Difficulty 0..4 |
| 0x1437 | 4 LE | Cheats_enabled, no new restriction |
| 0x143b | 4 LE | Game_turbo_mode, no new restriction |

The parser already consumes the entire 14-byte settings block in
its fixed prefix. Check these three indices in reference mode
for in-level saves only. The full unsigned 32-bit comparison
rejects both negative signed difficulty encodings and large
positive values, including those whose low 16 bits are zero.
DMS_D1_STRUCTURE_SETTINGS is appended as status 12; old values
unchanged. The section identifies the offending field, and the
offset remains the consumed end of prefix 0x143f, not the exact
field start. Failure clears position/location reports and blocks
the common candidate review before plan verification. Shape-only
parsing and between-level handling are unchanged.

Do not confuse selected weapon index with raw laser level,
possession bits or ammunition. No new ownership/quantity
restriction is inferred from this array bound. In particular,
selecting a valid slot with no ammo is not rejected by this rule.
GAME.C tests turbo as a truth value and toggles it with XOR 1;
normal emitted flags are not the same thing as safe array indices.
Noncanonical cheat/turbo values are deliberately left unclassified
by this increment; not a claim that every such value is valid.

Actual local Python 3.13.5 inventory from the two private archives,
21 in-level v7 occurrences, no between-level save in this subset:

| Setting | Raw value distribution |
|---|---|
| Primary | 0:21 |
| Secondary | 0:19, 1:1, 3:1 |
| Difficulty | 0:17, 1:2, 4:2 |
| Cheats | 0:19, 1:2 |
| Turbo | 0:21 |

Python compilation and inventory passed; both input archive hashes
match the earlier #95 values. No private names or data committed.
Locally executed script blob verify_d1_settings.py
201ae6de831ea10f4e755b78b825088998fb03e2 and imported helpers
verify_d1_archive_positions.py e0890c80207542cca88594a1d027a8535cbc353a,
audit_d1_assets.py 0c98205299c2cac98ac6680830ecf3ae5ba54776,
inspect_d1_layout.py 7d4689f406f45c8560410eaa32efef78f23284f6.
The preliminary ad-hoc histogram is superseded by the maintained
script's inventory mode; it gives the same aggregate counts.

New reference tests exercise 0..4, both invalid weapon bytes,
three invalid 32-bit difficulties, unchanged shape-only behavior,
and noncanonical flags deliberately outside this rule. The position
policy test now covers the new parser status and the real-parser
common-review fixture suite adds two cases. The private script
can run 21 originals, 42 boundary copies and 147 single-field
negative cases with the new diagnostic CLI. These are configured
test counts, not yet executed at the new revision. The new full C
build and private mutation run require CI/artifact verification.
The common report remains INCOMPLETE with both pending bits;
no new write or Restore permission.

## In-level player identity and level consistency

Refs #54, after merged #97. Final #97 GCC/MSVC and Open Watcom
workflows 49022504312 and 49022504263 succeeded. Linux artifact
16636903731 (ZIP SHA-256
ff4095fb3c7f04da3232ee246aca6f818e49cfb52f48d2071d6ce8d7b920da71,
matched GitHub metadata; internal checksums verified) records checkout
140d11529d20c9ba84555a33ba947b27d6b7223a. Its structure CLI ran
locally: 301 checks, zero failures. The previously pending #97
private settings matrix passed on this binary: all 21 originals,
42 valid boundary copies, 42 invalid primary selections, 42 invalid
secondary selections and 63 invalid difficulties (147 expected
rejections). Archive hashes unchanged. Script and dependencies
match the four #97 blobs recorded above.

The original source at f6fb1c30a06725b403dfa7db4b251ecea1c3efc1
establishes two additional consistency checks for the supported
in-level single-player profile:

- [PLAYER.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H)
  defines player.level as a signed byte (secret levels can be
  negative). [GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C)
  init_player_stats_level assigns Current_level_num to this member.
  [STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
  saves the current level separately as a DOS int and restores the
  player block after starting the current level, only overriding
  player.level for a between-level restore. Compare the full
  32-bit encoding at 0x13b1 against the sign-extended byte at
  player+41 (0x13e6). No narrowing comparison or host signed cast.
  This is a consistency rule, not mission-specific level validation.
- GAMESEQ.C InitPlayerObject sets Player_num to 0 for the local
  player and initializes the console object. verify_console_object
  asserts OBJ_PLAYER and object.id == Player_num. STATE.C selects
  GM_NORMAL and one player during non-multiplayer restore. The
  existing player.objnum range/type check is extended to require
  id byte zero in the referenced record. Its existing acceptance
  of OBJ_GHOST is not tightened in this step; OBJECT.C shows the
  death sequence can change the console object's type to OBJ_GHOST,
  and GAME.C bypasses the usual save hotkey during the death
  sequence. Actual saved death-state support is not established.
  Do not require objnum itself to be zero solely from the corpus;
  uniqueness, live control/movement/render compatibility and
  complete single-player identity still require investigation.

Both new rules use existing status REFERENCE (7), with section
"player level" (consumed prefix ends at 0x143f) or
"player object id" (end of referenced record). Only the in-level
reference parser is extended; shape-only and between-level
behavior remain unchanged. No additional allocation. No
restriction on callsign content, connected byte, raw laser level,
weapon ownership, ammo, energy, shields, lives, cheat/turbo flags
or time values. STATE.C replaces the stored callsign with the
currently selected pilot's callsign, so the stored name is not
proof of pilot/installation identity.

Local Python 3.13.5 inventory using verify_d1_player_identity.py
on all 21 in-level v7 occurrences: all current/player levels
agree (including the secret level), all referenced objects are
slot 0, type 4, ID 0, control 4, movement 1, render 1; 20
connection bytes are zero and one is 3. All callsign fields contain
a terminator, without publishing the actual strings. The connection
byte observation is a concrete reason not to impose a zero-only
rule. Python compilation and inventory passed, archive SHA-256
unchanged (same hashes as #95). The maintained script supersedes
the preliminary local histogram. Local script blobs:

- verify_d1_player_identity.py: 862c4473e5df9e193be87626539300fc4e8d4a60
- verify_d1_archive_positions.py: e0890c80207542cca88594a1d027a8535cbc353a
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- inspect_d1_layout.py: 7d4689f406f45c8560410eaa32efef78f23284f6

New synthetic reference tests cover positive and signed secret level,
mismatch, high-bit mismatch, player ID 1/255, existing ghost and
connection-byte handling, unchanged shape-only parsing. Four new
common-review invocations verify failure propagates before plan
verification. The private harness is prepared for 21 original
checks, 21 connection-byte copies, 42 level mismatches, 42 ID
mutations and 21 out-of-range player object references. These new
C89/CLI tests require CI and an artifact rerun; the #97 test
results are separate. No original-game runtime test, full
identity decision, production writer change or new write permission.

## Active effect timing and arithmetic review

Refs #30 and #54. Final #98 workflows 49026381229 and 49026381254
passed. Locally verified Linux artifact 16638344627, ZIP SHA-256
a4cf9ec9c66143355cec9201f143738b79333c53d0fb304fcbbc79960fc0ef82,
checkout e9666f6148f9f363e0235f82396902406b4722ca, internal checksums
matched. All 332 structure checks passed. The private player matrix
passed 21 originals, 21 connection-byte copies and all 105 expected
reference failures (42 level, 42 ID, 21 out-of-range index). Original
archive hashes unchanged; the #98 script and dependencies match.

Pinned original D1 source f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[PLAYER.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H)
defines both durations as 30 seconds in signed 16.16.
[POWERUP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C)
sets the respective flag and start timestamp to GameTime.
[GAME.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C)
tests expiry only when the flag is set, with strict greater-than,
not greater-than-or-equal; its invulnerability cheat explicitly sets
start = GameTime + 1000 seconds, also on toggling off.
[GAUGES.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C)
uses expressions including start + duration - GameTime for the HUD.
Do not transplant D2 clock-wrap behavior into D1 or claim equivalence
to the original binary on signed overflow. Other game clock consumers
and long-running game behavior remain open.

Read the packed v7 fields GameTime (0x13b9), flags (0x13d9,
cloak bit 2048, invulnerability bit 1), cloak start (0x1411) and
invulnerability start (0x1415), each four bytes LE. Off ignores
the associated timestamp. For active effects classify the mathematical
signed difference as future, running, exact 30-second boundary or
expired. Compare the original mathematical expressions with signed
32-bit bounds: expiry subtraction; HUD deadline addition; if that
addition is representable, HUD subtraction. The unsigned biased
representation (xor 0x80000000) retains signed order and permits
differences without signed overflow, native64 or floating point.
Risk bits are not a claim of actual original runtime failure.

The common candidate check now applies this diagnostic after successful
spatial assessment. It reopens the stable source path for a bounded
108-byte total prefix read; no full save reread, no extra heap.
A read/close failure fails the candidate; timing_checked marks successful
inspection. A risk sets TIMING_HOLD (4), stops the review before plan
verification on the source, and blocks the staged review if detected
there. Ordinary future/expired/boundary values alone are not holds.
The source and staged use the same check. No write authorization,
new GUI or actual writer changes; both existing pending bits remain.
The independent edit planner's conservative renewal policy remains
unchanged; the new timing diagnosis is not a replacement for #30's
remaining in-game expiry/restore tests or the UI's duration display.

Local GCC 14.2.0 strict C89 ASan/UBSan: 25 timing checks and 39 common
review orchestration checks, all passed (location parser stubbed in
the latter; actual timing, policy and integrity modules). Python 3.13.5
cross-check: 10,338 exact arithmetic comparisons (338 edge combinations
and 10,000 deterministic generated inputs), zero differences. C89 read
helper and independent Python decoding agreed on all 42 effect states
from 21 private v7 saves:

| State | Cloak | Invulnerability |
|---|---:|---:|
| Off | 18 | 19 |
| Running | 2 | 0 |
| Boundary | 0 | 0 |
| Expired with flag set | 1 | 1 |
| Future | 0 | 1 |
| Arithmetic risk | 0 | 0 |

This confirms no blanket rejection of expired or future values.
Archive hashes unchanged, no private filenames or save contents
committed. Local tested blobs:
- dms_d1_effect_timing.c 364987bb65f205ab8a1384f712d87abc0b44ae68
- dms_d1_effect_timing.h 93ff3fa77794b521ff944742de8f61b2cb537d71
- test_d1_effect_timing.c 88809fffbdff16ee5296f9270ecafd4a5552da07
- dms_d1_validation.c 3aafccc0450a45f7d12e2aeea58e1b00fa5623f6
- dms_d1_validation.h bb9c1889e34ab1e76b28f4d6f02d1eae09ffe665
- test_d1_validation.c 2a8fb98eda18bf3af9bf2802b404c397cab2de9b
- verify_d1_effect_timing.py d9fe5494b30b4c2cf5c63e04a7cee9048b8aff58
The imported archive helpers match the #98 blobs; linked unchanged
integrity/policy headers and sources match #96, with structure header
6722ec954f1cf685ddb74a725d64dbd445dbffcb.

Five added real-parser common review invocations are configured in CI;
the full new CLI and private common-candidate rerun are not yet verified.
Standalone private timing comparison is not a full common-review run.
No original game runtime test, no claim of comprehensive time validation.

## Active reactor references and countdown arithmetic

Refs #54, after merged #99. Final #99 workflows 49028258210 and
49028258375 succeeded. The Linux diagnostic ZIP 16639623584 has
SHA-256 93fc20a5d05b5e5b1660f5d07a3cc98e3a69fd1d14b37373ee942e48163ba4d8,
matching the API metadata; internal checksums passed. Its checkout
is cc4606b8100d624dca78260eb423261c21ed49cc. Local execution of the
structure suite gave 332 checks, zero failures. The new archive
harness --baseline-only ran all 21 originals through that binary's
location and common candidate checks: 21 INCOMPLETE (implemented
checks pass, identity and semantics still pending), no timing hold.
This confirms the previously pending private #99 candidate rerun.

Pinned source f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
serializes destroyed flag and remaining seconds, the robot and fuel
station tables, then the five reactor-state int values. In
[CNTRLCEN.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C)
do_controlcen_dead_frame uses the saved dead-object reference only
when Control_center_present is nonzero, the index is not -1 and
seconds is positive. It does NOT test the destroyed flag.
The effect accesses the target's position and segment and can
attach a new explosion ([OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C)).
Require a live slot only in that active case. Retain the existing
unconditional range/sentinel check. Reuse the already populated
attachment metadata's unused-slot marker via dms_d1_object_live;
no additional object table or allocation. Do not require object
type 9 for that index: a destroyed model may persist, or the slot
may have been reused; identity/lifetime guarantees remain open.

[FUELCEN.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C)
controlcen_proc runs for type-3 stations when the destroyed flag
is nonzero. It takes the old saved seconds as fc, caps fc above 16,
then evaluates 65536*(16-fc) before dividing by 32 for ship rumble.
For signed 32-bit arithmetic, fc must be at least -32751 in that
expression: 65536*32767 = 2147418112 fits; fc=-32752 yields
2147483648, beyond signed maximum. The check compares the raw
negative encoding against 0xffff8011, avoiding signed overflow.
It is only evaluated when destroyed and a type-3 station exists.
No general countdown range, canonical flag rule or proof of
actual original overflow behavior. Negative seconds (including
-4) are not categorically invalid and the countdown is recalculated
from the station timer during the game. No rule equates the old
seconds to that timer. Other countdown arithmetic remains open.

The streaming reference parser reads the existing eight-byte
timer section once, keeps two unsigned longs, then applies the
checks after the station table. Failure uses REFERENCE (7) and
section "active dead reactor object" or "reactor countdown arithmetic";
offset is the consumed end of the 20-byte reactor record. Old
shape-only path and existing status values remain unchanged.
These are conservative editing prerequisites, not proof of
corruption; no automatic fix or production write gate.

Actual Python 3.13.5 inventory with explicit matching RDL resources
and verified exact layout on all 21 original v7 occurrences:
18 present/intact reactors, two present/destroyed reactors (seconds
48 and 31, both target type 9), one not-present reactor with 18
saved seconds. One intact reactor has -4 saved seconds and three
type-3 stations. All 21 have at least one type-3 station and at least
one unused object slot. These observations motivate checking the
active consumer, not a single expected canonical station count.

The boss tail consists of nine fixes and four ints from ai_save_state
in [AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C).
Inventory: the four flags (dying, sound, hit this frame, been hit)
are all zero in 20 saves; only been hit is one in the other.
Teleport interval 8 s, cloak interval 10 s and cloak duration 7 s
are observed in all 21; gate interval 5 s in 17, 4.5 s in two,
3 s in two. These are observed values, not validation limits.
The source initializes gate interval using difficulty, while
STATE.C restores difficulty and boss values separately. Boss death
calls the shared reactor destruction routine with NULL rather
than setting the dead reactor reference. No new boss rejection
rule until activation/type/resource semantics and death states are
established. Boss-death original coverage is absent here.

The locally run inventory and prior-binary baseline helper
verify_d1_reactor_state.py has blob
077b84e2db95c91acd56c2299c613c08adae0143; its three imported
helpers match the #98 blobs. Python compilation passed. Both original
archive SHA-256 values match #95. The new C89 object liveness test
and 11 actual-parser synthetic cases (type-3 station and no station,
active/inactive reference, bounds and signed arithmetic) are
configured in CI. The new private mutation matrix is configured
for 21 originals, 63 countdown boundary/inactive copies, 42
countdown rejections, 42 inactive-target copies and 21 active-target
rejections. These are expected counts, not yet executed at this
revision. No new local full C89 compilation or runtime game test.

## Resource-defined bosses and active death-time arithmetic

Refs #54, after merged #100. Final #100 workflows 49029476496 and
49029476490 succeeded. Verified Linux diagnostic artifact 16640301292:
ZIP SHA-256 fca9ab7d8263f6be949445c1415a044f182c805ba429a04d306b294dd2c45cad,
matching API metadata; internal hashes passed; checkout
4a8803b1eafe6bf5ba26296d958a45d39ab96bba. Local structure suite:
332 checks, zero failures. The maintained reactor matrix actually ran:
21 originals, 21 common candidates INCOMPLETE, 63 accepted countdown
copies, 42 countdown rejections, 42 inactive-target copies, 21 active
target rejections. Archive hashes unchanged. The #100 helper and
dependencies match the recorded blobs.

Pinned original source f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[ROBOT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.H)
defines robot_info. For the packed 486-byte DOS record, the boss byte
is at relative offset 298: 8 bytes for two ints, 96 for eight gun
vectors, 8 gun submodels, 10 for five shorts, 4 contained-object
bytes, 4 score bytes, 16 scalar fix bytes, 140 for seven five-entry
fix arrays, 10 rapidfire/evade bytes and 2 cloak/attack bytes.
The existing PIG table begins at 38444, after its count at 38440.
The PIG metadata reader now retains one raw byte for each declared
robot type, leaving unused capacity zero. No new full PIG ABI or
identity claim. It keeps all prior size/count and layout checks.

[OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C)
dispatches CT_AI to do_ai_frame. In
[AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C),
the AI switch uses Robot_info[obj->id].boss_flag (0 normal, 1 boss,
2 super boss; default is an unexpected case). Check the flag for
a non-unused CT_AI record only after the existing resource check
bounds the robot ID. A flag above 2 yields RESOURCE (8), section
"AI boss resource flag". Do not hardcode robot IDs, or reject stale
metadata of unused robot types. Track whether the object scan saw
a CT_AI record selecting a boss branch, not whether it necessarily
executes that branch on the next frame (skip-AI and other conditions
exist).

The saved boss tail contains Boss_dying_start_time at +32 and
Boss_dying at +36. If a resource-defined AI boss exists and the
dying flag is nonzero, check that GameTime - Boss_dying_start_time
and Boss_dying_start_time + 6*65536 are representable as signed
32-bit values. The original do_boss_dying_frame uses both
expressions, including the six-second deadline; the sound deadline
subtracts a smaller positive duration from the latter. Compare
biased unsigned encodings rather than performing overflowing
signed arithmetic. Return REFERENCE (7), "boss death arithmetic",
offset at the consumed end of the 52-byte boss tail, if either
expression exceeds its range. Shape-only or resource-less
reference checking cannot establish a boss classification; no
new boss-time rejection in those modes. Do not infer that a
future or expired death timestamp, absent AI boss, or stale
Boss_dying flag is automatically invalid. The full boss arithmetic
(e.g. fixmul of the roll value), teleport/gate timing, other AI
and object compatibility and actual binary overflow behavior
remain open. No repair, additional write permission or writer change.

Actual local Python 3.13.5 inventory with explicitly paired PIG
and RDL resources: all 21 table occurrences have robot 17 flagged
1 and robot 23 flagged 2. Twenty saves have no CT_AI boss; one
has one super boss (flag 2). No save has an active dying boss.
The independent extraction checks exact save layout via the
matching level segment count and bounds the resource ID. No
private names, bytes or resources committed; archive hashes
unchanged. The maintained helper verify_d1_boss_state.py is blob
0a263e7bc5b48fb5487efa8785e18e8004ae75e0. Its local dependencies:
verify_d1_reactor_state.py 077b84e2db95c91acd56c2299c613c08adae0143,
verify_d1_archive_positions.py e0890c80207542cca88594a1d027a8535cbc353a,
audit_d1_assets.py 0c98205299c2cac98ac6680830ecf3ae5ba54776,
inspect_d1_layout.py 7d4689f406f45c8560410eaa32efef78f23284f6.
Python compilation passed. New PIG fixture assertion and nine
integrated boss scenarios (0/1/2/invalid flag, inactive and
active death, exact arithmetic boundaries) are configured in CI,
not yet executed at this revision. Private matrix is prepared
for 21 original checks and 105 mutations (103 accepted by this
diagnostic, two expected death-time arithmetic failures). Only
one private original includes a boss; the mutations are not
original-game save or runtime evidence.

## Active AI transition and gun-state indices

Refs #54, after merged #101. Final #101 GCC/MSVC and Open Watcom
workflows 49030367302 and 49030366882 succeeded; Linux job
150812661104 reports nine resource-defined boss integration cases.
Verified Linux artifact 16641055633, ZIP SHA-256
d25545955b8194dee44c250d8b481a4baff8932ddc9e6b5d0b14d6bec355d463,
matching API metadata, internal checksums passed, checkout
c654fbd541de37d2ef85ffa8b8e74364575833f1. Local structure suite:
332 checks, zero failures. The #101 private boss matrix ran with
the maintained helper: 21 originals, 103 accepted timing mutations,
two expected death arithmetic rejections. Original archive hashes
unchanged. The local #101 helper and dependencies match recorded
blobs.

Pinned original source f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[AISTRUCT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H)
defines AI_MAX_STATE=7, AI_MAX_EVENT=4, and the eleven flags
following ai_static.behavior. [AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C)
indexes the transition table with awareness-1, current state,
goal state when awareness is nonzero. AIS_ERR_ (7) is a possible
table result normalized to AIS_REST, not a valid transition index.
Although the animation translation table has eight entries,
this does not establish safe transition-table indexing at 7.
The firing path indexes ai_local.goal_state and achieved_state
with CURRENT_GUN; [POLYOBJ.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.H)
defines MAX_SUBMODELS=10, their capacity. [ROBOT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.C)
calc_gun_point clamps a nonnegative gun index at or above the
robot's n_guns to zero before looking up a gun point. A negative
signed byte is not made safe by that upper-bound check. This
increment bounds the physical local arrays, not the actual
resource-specific gun count, which must be reviewed separately.
It does not assert that 8/9 are canonical gun numbers.

| Record-relative offset | Field | New allowed encoding |
|---|---|---|
| Object +159 | CURRENT_GUN | 0..9 |
| Object +160 | CURRENT_STATE | 0..6 |
| Object +161 | GOAL_STATE | 0..6 |
| ai_local +0 | player_awareness_type | 0..4 |

The first three checks apply only to non-OBJ_NONE CT_AI records;
awareness applies only to the local record marked by that same
successful AI object scan. 0 awareness does not index the table.
Bounds are checked conservatively even if a transition or firing
branch is skipped in the first frame; execution can enter it later.
Unsigned byte comparisons reject negative encodings. No new
allocations, no resource ABI changes. Existing reference status
7 and sections "objects" / "AI local state" are retained, with
consumed end-of-record offset. Shape-only behavior and ignored
inactive unions/local records remain unchanged. No new checks on
the individual local goal/achieved state values, resource gun
counts, joint lists, joint submodel references or angle values.
Those need source and resource evidence, not blanket restrictions.

Actual local Python 3.13.5 inventory from all 21 explicitly paired
v7 occurrences, exact EOF verified by independent layout probe:
918 live CT_AI records, present in all 21 saves. Distributions:

| Field | Value: count |
|---|---|
| Gun | 0:629, 1:268, 2:19, 3:2 |
| Current | 1:888, 3:14, 5:11, 6:5 |
| Goal | 1:888, 2:1, 3:14, 5:11, 6:4 |
| Awareness | 0:893, 1:12, 2:8, 3:5 |

No original values outside the new domains; 3672 field observations.
Python compilation and inventory passed. Archive SHA-256 unchanged
(same as #95). Maintained script and locally executed dependency blobs:
- verify_d1_ai_indices.py e638b1cfb59d994316f07ce2427cacca8e876f8e
- verify_d1_boss_state.py 0a263e7bc5b48fb5487efa8785e18e8004ae75e0
- verify_d1_reactor_state.py 077b84e2db95c91acd56c2299c613c08adae0143
- verify_d1_archive_positions.py e0890c80207542cca88594a1d027a8535cbc353a
- audit_d1_assets.py 0c98205299c2cac98ac6680830ecf3ae5ba54776
- inspect_d1_layout.py 7d4689f406f45c8560410eaa32efef78f23284f6

Focused AI unit suite extended with boundary, negative signed-byte,
error-state and stale-slot cases; the existing Python streaming
suite adds 13 real-parser cases. The private script prepares 84
boundary copies and 168 invalid-index mutations, one selected
AI object per save, not every individual AI record mutated.
These new C89/CI and mutation results remain unverified at this
revision. The local full Git checkout still fails DNS; previous
artifact run and Python inventory are separate evidence. No
original-game execution or production write permission.

## Saved robot model identity (PR #109, research only)

Pinned published source:
[GAMESAVE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESAVE.C)
verify_object (580ff) replaces the level object's polygon robot model
with Robot_info[id].model_num and adjusts size.
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
(686ff, 928ff) completes morphing before saving or handles a missing
morph record; the restore loop reads raw object records, resets
alt_textures, relinks segments and restores the signature counter,
but does not call verify_object there.
[OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C)
special_reset_objects reconstructs object bookkeeping.
[FIREBALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C)
(920ff, 938ff, 1016ff) can change the model during destruction and
sets CT_NONE while exploding.
[AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C)
(1039ff, 1173ff) uses the saved polygon model's submodel count,
whereas [ROBOT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.C)
calc_gun_point uses the robot definition model. A model number
mismatch therefore needs consumer-specific interpretation, not a
blanket claim of corruption or guaranteed runtime failure.

The separate diagnostic compares live OBJ_ROBOT records and counts
CT_AI records of other types without interpreting an inactive render
union. The packed object uses type +4, ID +5, control +10, render +12,
signed model index +188 when RT_POLYOBJ or RT_MORPH; robot_info model
is at +0 and gun count at +4. Existing exact-layout and explicit
mission-resource mapping are reused, and the reference PIG must match
the known SHA-256. Inventory: 21 originals, 918 live OBJ_ROBOT
records, all CT_AI and RT_POLYOBJ, all model IDs equal the definition;
909 nonzero-gun and nine zero-gun cases. No non-AI robots or
alternate render records occurred. Three asset-free Python tests
passed (equal/different and scope, invalid IDs, fingerprint failure).
Both private archive hashes unchanged. No new C89 rejection policy
or production write authorization. Actual saved-model compatibility
checks, alternate states and original-game runtime evidence remain
open. See [tools](../../modern/tools/README.md) for reproducibility.

## Saved active robot model joint compatibility (PR #110)

For occupied OBJ_ROBOT (2), CT_AI (1), RT_POLYOBJ (1) records only,
the resource helper now requires the saved model's actual submodel
count to cover the joints referred to by the robot definition's
normal animation lists. The PIG reader retains a per-robot minimum
of one plus the largest referenced joint index, or zero when no
joint is consumed (including zero guns). The existing model-definition
check also considers gun positions; that requirement is deliberately
not transferred to this saved-model rule. ROBOT.C calc_gun_point
uses the definition model while AI.C do_silly_animation uses the
saved model's n_models. A positive too-large joint is skipped by
the published consumer; rejection here is a conservative animation
compatibility prerequisite, not a claim of an inevitable crash.
Different model IDs with sufficient submodel count are accepted by
this rule, not certified as equivalent. Other object/control/render
states, destruction models, payload compatibility and identity
remain open. No saved union is newly interpreted outside scope.

The shared metadata reader adds 30+85 bytes of compact arrays
(per-robot joint minimum and declared model size) without duplicate
reads or allocation. Local focused C89 ASan/UBSan 184 PIG and
31 resource checks, four Python tests, 918 original active robot
records and all 71,604 model substitutions compared with the
independent oracle (15,652 accepted, 55,952 rejected). Earlier
1,144 PIG trials passed again. Both archives unchanged.
Full integrated CLI tests configured but not yet executed; no
runtime or write authorization change. See #109 sources and
[tools](../../modern/tools/README.md).

## Object mode tuples and transient morph selectors (PR #111)

The packed object stores type at +4, control at +10, movement at
+11 and render at +12. Their individual numeric bounds do not prove
that their combination is meaningful. Published source at
f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[OBJECT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H)
defines the selectors; [MORPH.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C)
morph_start changes CT_AI/RT_POLYOBJ to CT_MORPH/RT_MORPH and saves
transient movement/control data in memory. [OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C)
dispatches CT_MORPH to do_morph_frame and falls through to AI.
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
686ff explicitly finishes occupied RT_MORPH objects before writing
the object table. With morph data it restores saved control and
movement and sets RT_POLYOBJ; without morph data it sets
OF_SHOULD_BE_DEAD, CT_NONE, MT_NONE and RT_POLYOBJ. The transient
morph work records are not serialized/restored by that object-state
path. A persistent CT_MORPH selector, even if the render selector
is inconsistent, is outside the supported ordinary in-level v7
save state. Reject CT_MORPH (11) or RT_MORPH (6) in occupied slots
as a conservative reference prerequisite; do not repair them.
Unused OBJ_NONE slots remain ignored. Shape-only reading and
the standalone resource helper are unchanged. The shared reference
parser returns REFERENCE in section objects; no writer integration.
This is not a general judgment of corruption or a claim of a crash.

The independent inventory of 21 matched original saves yields:

| Object type | Control | Movement | Render | Occupied |
|---|---|---|---|---:|
| 1 | 2 | 0 | 2 | 14 |
| 2 | 1 | 1 | 1 | 918 |
| 3 | 13 | 0 | 4 | 58 |
| 4 | 4 | 1 | 1 | 21 |
| 5 | 9 | 1 | 1 | 2 |
| 5 | 9 | 1 | 7 | 9 |
| 7 | 13 | 0 | 5 | 698 |
| 7 | 13 | 1 | 5 | 55 |
| 9 | 0 | 0 | 1 | 2 |
| 9 | 16 | 0 | 1 | 18 |
| 12 | 16 | 0 | 0 | 1 |
| 13 | 14 | 0 | 0 | 1 |

Total 1,797 occupied records; no occupied morph selectors. In
particular the observed ghost with control 16 and hostages with
control 13 show why a naive type/control equality table or a
whitelist from only ordinary robot objects is inadequate. These
observations are not a guarantee that all observed tuples are
canonical; investigate the consumers and special ghost/reactor
state separately. No other combination is newly rejected.

Local strict C89 ASan/UBSan: 32 object checks, five Python tests,
21 originals plus 21 unused-slot positive mutations and 63
expected occupied-slot rejections (105 object-table runs).
Both archive hashes unchanged. Five integrated fixture scenarios
configured, syntax checked; full new CLI and CI pending.
See [tools](../../modern/tools/README.md).

## Ghost reactor and global presence state (PR #112, research)

The observed (OBJ_GHOST, CT_CNTRLCEN, MT_NONE, RT_NONE) tuple is
intentional in the published source. Pinned source revision
f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[CNTRLCEN.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C)
init_controlcen_for_level (approximately 340-405) scans for a
physical reactor and a robot with a nonzero boss flag. With a boss
and outside multiplayer without robots, it changes the reactor's
type to OBJ_GHOST and render to RT_NONE, and clears the global
Control_center_present. It does not change the object's control
or movement selectors in that branch. The alternate branch computes
reactor gun positions and sets presence to one. The routine resets
the hit/seen/fire-time fields and the dead-object sentinel.
[GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C)
StartNewLevelSub calls the initializer.
[OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C)
dispatches CT_CNTRLCEN regardless of the type selector;
CNTRLCEN.C do_controlcen_frame returns immediately if presence is
zero. [STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
starts the level during restoration, then reads raw object records
and separately restores the global reactor fields (1025ff).
Presence (+12 in the 20-byte reactor state) is distinct from the
destroyed flag (+0 in the earlier timer block).

Independent matched reference inventory:

| Present | Destroyed | Physical reactors | Ghost reactors | Noncanonical other control | Dead index sentinel | Boss flags/counts | Saves |
|---:|---:|---:|---:|---:|---|---|---:|
| 1 | 0 | 1 | 0 | 0 | yes | none | 18 |
| 1 | 1 | 1 | 0 | 0 | no | none | 2 |
| 0 | 0 | 0 | 1 | 0 | yes | 2:1 | 1 |

The last row is built-in level 27. Boss presence in this inventory
means an occupied OBJ_ROBOT whose independently selected PIG
definition has a nonzero boss byte, not a proof of a live boss
or of the initial level population. The producer explains the
observed exception; it does not establish a complete cross-field
rejection rule for altered or unusual missions. In particular,
do not require a boss still present in a saved object table, or
equate presence with not destroyed. Future independent level-object
identity and initialization checks should establish the scope before
tightening these cross-field constraints. No C89 rejection change,
repair, runtime or writer authorization in this research step.
Six Python tests and 21 original inventories passed; both archives
unchanged. See [tools](../../modern/tools/README.md).

## Powerup-control Vclip consumer (PR #113)

Pinned source revision f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[GAMESAVE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESAVE.C)
verify_object (676ff) explicitly sets hostage render to RT_HOSTAGE
and control to CT_POWERUP.
[OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C)
dispatches CT_POWERUP to do_powerup_frame without checking the
render selector. [POWERUP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C)
194ff reads the saved rtype.vclip_info.vclip_num, subtracts frame
time, advances frames and handles expiry.
[HOSTAGE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/HOSTAGE.C)
331ff draws a hostage as a rod; POWERUP.C draws a powerup as a blob.
[COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C)
dispatches hostage rescue and powerup pickup separately by object type.
Thus the shared control does not make a hostage a powerup.

The resource helper now requires a defined Vclip index for every
occupied CT_POWERUP (13) object, independent of render selector.
The signed saved index at +188 must address a defined physical slot
0..69, using the existing metadata's 1..30 frame-count check.
An unused OBJ_NONE slot remains ignored. Frame-number draw bounds
remain specific to their existing rendering consumers; no blanket
type/control/render whitelist, and no hostage ID rule in this step.
The resource frame duration at packed PIG record +8 and saved
frametime at object +192 are distinct and not newly validated.
A nonpositive resource frame duration may prevent the animation
while-loop from progressing; overflow and time-dependent behavior
require separate treatment.

Private inventory of 21 exact paired originals: all 811 CT_POWERUP
objects have defined clips: 58 hostages use Vclip 33 (8 frames,
12288 raw 16.16 duration per frame, or 0.1875 seconds); 753 ordinary
powerups use 22 other clips. All 23 referenced clips have positive
resource frame durations. Of 70 physical slots, 53 are defined.

39 focused C89 sanitizer checks and seven Python tests passed.
The independent Python oracle and new C89 helper agreed on 58,392
in-memory clip substitutions with rendering disabled (42,983
accepted, 15,409 rejected), plus 811 originals and 811 inactive-union
variants. The 71,604 model substitutions also passed again.
Both private archive hashes unchanged. Five new full-parser
fixtures prepared and syntax checked; new integrated execution,
duration/arithmetic rule, original-game runtime and production
write authorization remain open. See [tools](../../modern/tools/README.md).

## Positive Vclip frame duration and loop progress (PR #114)

Pinned published
[POWERUP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C#L193-L215)
subtracts FrameTime from the saved signed remaining frametime
and repeatedly adds the signed resource frame_time while negative.
Let t0 be the result of the subtraction, and d the resource increment.
For t0 < 0 and d > 0 in exact integer arithmetic, t(k)=t0+k*d
reaches nonnegative values after ceil(-t0/d) additions. The
addition from a negative signed 32-bit value with positive signed
32-bit d cannot itself overflow; the initial subtraction can.
A zero increment cannot make progress, a negative increment
moves away from zero and can underflow. A very small positive d
can still cause excessive iterations, so positivity alone is not
a bound on runtime or proof of safe initial subtraction.

The PIG reader now records 70 byte-sized flags for defined clips
with signed frame_time > 0 (packed 82-byte Vclip record +8).
The resource helper requires this flag only for occupied
CT_POWERUP (13) objects after the existing clip-index check.
This is a conservative progress prerequisite even for currently
positive saved timers, not a global PIG rejection, automatic
repair, or render-only duration rule. No saved timer limit is
introduced. The raw signed timer lives at saved object +192;
the resource duration and saved timer are independent values.

All 811 original timers from the 21 matched saves were positive
(raw 18..12192), none above its matching resource duration.
All 53 defined reference clips have positive duration. Focused
C89 ASan/UBSan 44 checks, eight Python tests. In 350 private PIG
duration mutations (70 slots times five signed boundary values),
the flags and 1,400 independent object-consumer outcomes matched
(1,071 accepted, 329 rejected). Previous 58,392 clip and 71,604
model record trials also passed. Both archives unchanged.
Five additional full-parser fixtures are configured and syntax
checked, execution pending. FrameTime bounds, first subtraction
and practical iteration limit remain separate research questions.
No production writer change or original-game runtime claim.
See [tools](../../modern/tools/README.md).

## Saved powerup timer subtraction (PR #116)

Pinned published [GAME.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1254-L1329)
calc_frame_time applies the turbo multiplier before clamping
ordinary gameplay FrameTime to F1_0/150..F1_0/5 (raw 436..13107).
The debug fixed_frametime override occurs afterwards; arcade
halves the value. This is not a guarantee for all builds, debug
or demo paths. The conservative normal-play check uses nonnegative
delta up to 13107, including zero.

Let s be the signed saved timer, f the runtime delta and d the
positive resource duration established by #114. The first
subtraction s-f stays in signed 32-bit range for every such f
iff s >= INT32_MIN+13107 (-2147470541). The resource helper
checks the corresponding unsigned encoding interval
0x80000000..0x80003332, only for occupied CT_POWERUP records.
No signed subtraction, native64 or new storage required. Other
render/control states and unused slots retain their existing
rules. Negative timers outside that extreme interval and large
positive timers are not rejected by this new rule. This is
a conservative possible-underflow prerequisite, not a claim of
an actual crash or of complete timing safety.

If the first subtraction is representable, the exact number of
POWERUP.C while-loop additions is max(0, ceil((f-s)/d)).
With d=1 and s=INT32_MIN+13107 at f=13107, it reaches
2^31 additions despite representable arithmetic and eventual
termination. No arbitrary iteration budget or frame-number
arithmetic rule is introduced. Original timer range 18..12192;
at the maximum regular delta the 811 reference objects require
1:54, 2:298, 3:226, 4:84, 6:149 additions. This is a computed
upper bound for these snapshots, not a measured runtime or a
bound on every future frame.

Local 52 focused sanitizer checks, nine Python tests, 7299
active timer boundary trials (5677 accepted, 1622 rejected),
811 inactive and 811 unused timer mutations accepted; prior
clip/model/duration matrices passed. Both archives unchanged.
Seven additional integration cases configured and syntax checked,
full new CLI and CI pending. No original-game execution or
production writer authorization. See [tools](../../modern/tools/README.md).

## Signed frame index and lifetime-based rendering (PR #117, research)

Pinned published sources at f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[INCLUDES/TYPES.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/INCLUDES/TYPES.H)
defines byte as signed char.
[OBJECT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H)
vclip_info has signed byte framenum at packed object +196.
[POWERUP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C)
increments and resets the frame to zero when it reaches num_frames.
For canonical indices 0 <= i < n <= 30 and k nonnegative increments,
the result is (i+k) mod n; no signed-byte narrowing problem occurs
from canonical input. For a noncanonical input this equivalence is
not automatic: negative values can persist until advanced and the
127-to-128 signed-byte conversion is implementation-defined in C.
Visible hostage/powerup frame accesses are already bounded by the
existing resource helper. Do not impose a blanket new hidden-frame
rule merely from the sample or infer a guaranteed runtime failure.

[FIREBALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C)
draw_fireball only invokes draw_vclip_object when lifeleft > 0,
using object.id. [VCLIP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/VCLIP.C)
draw_weapon_vclip uses Weapon_info[id].weapon_vclip (signed byte,
packed weapon record +15; absolute 57832+115*id+15), not the saved
render union. It subtracts clip play_time until modtime <= play_time.
draw_vclip_object then uses a multiplication and a fixed-point division
by play_time. Resource play_time is a separate signed 16.16 field
at packed Vclip +0; saved lifeleft is signed 16.16 at object +90.
A nonpositive play_time poses a progress or division hazard; positive
duration alone does not prove safe multiplication or fixed-point
division. For positive play_time p and lifeleft L > p, the wrap
count in exact arithmetic is floor((L-1)/p), not floor(L/p).
When L <= p the loop is not entered. The strict comparison retains
p at exact positive multiples of p.

Private inventory of 21 exact paired v7 saves:
811 canonical frame records (range 0..14), nine weapon-vclip records
(IDs 5:7, 6:1, 27:1; clips 56,64,56, each 5 frames and play_time 32768),
all nine require wrapping; positive raw lifeleft 51820..651976.
14 fireballs, four nonpositive-lifetime draws skipped; ten active
references: clip 2 (8), 10 (1), 11 (1), raw lifeleft 664..48672.
All 19 active lifetime references defined with positive play_time.
No new C89 rejection rule, no assumption about unused weapon_vclip
fields, no change to earlier fireball index checks. Next retain
resource-selected weapon clip IDs and positive play_time for active
consumers, then derive arithmetic constraints separately.
Eleven Python tests passed, including 28,365 canonical modular frame
comparisons. Archive hashes unchanged. No original-game execution
or new production write authorization.

## Lifetime Vclip resource prerequisites (PR #119)

The consumers identified in #117 are now checked in the shared
C89 resource helper. Pinned published
[FIREBALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L376-L382)
calls draw_vclip_object with object.id only if signed lifeleft > 0.
The earlier defined-clip check for every RT_FIREBALL record is
retained, including expired objects; the additional positive
play_time rule applies only when lifeleft > 0.
[VCLIP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/VCLIP.C#L79-L118)
draw_weapon_vclip selects Weapon_info[id].weapon_vclip without
the fireball's lifetime guard. After the existing weapon-ID bound,
the new rule for occupied RT_WEAPON_VCLIP requires the referenced
physical clip to be defined and its signed play_time positive,
including zero/negative weapon lifeleft. An unsigned byte value
>=70 also rejects negative signed encodings. Neither path uses
the saved vclip union. Other render modes do not receive a new
weapon_vclip restriction; OBJ_NONE slots remain ignored.
The existing CT_POWERUP frame_time rule remains separate.

The PIG reader stores 70 defined-positive-play flags and 30 raw
weapon clip bytes in its existing traversal (100 additional
bytes of metadata). Nonpositive total duration and invalid
weapon clip bytes are not global metadata errors: the active
consumer determines the prerequisite. See
[D1 PIG metadata](D1_PIG_METADATA.md).

The refreshed private reference collection contains 22 selected
v7 saves, including the restored Venture sample. All nine
weapon-vclip records and all 14 fireball records passed the
component check; ten fireballs have positive lifeleft. The
other lifetime references and values remain as in #117.
14 focused sanitizer checks, eleven Python tests, 590 PIG
mutations, 1880 consumer checks (1157/723), plus previous
enlarged component matrices passed locally. Both archives
unchanged. Eleven integrated cases prepared, syntax checked,
execution pending CI. No mathematical multiplication/division
bounds or wrapping-loop cost policy yet; a positive total
duration is not proof of safe fixed-point evaluation. No
original-game execution, full save validation, or production
writer change. See [tools](../../modern/tools/README.md).

## Lifetime Vclip fixed-point arithmetic (PR #120)

Pinned [VCLIP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/VCLIP.C#L79-L118)
computes bitmapnum = nf - f2i(fixdiv((nf-1)*timeleft, play_time)) - 1.
Pinned [FIX.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L76-L123)
defines f2i as a signed shift and fixdiv via sign extension,
a 16-bit shift of the signed numerator into EDX:EAX and signed
x86 IDIV. In the published DOS source the mathematical quotient
is truncated toward zero and must fit signed 32 bits; IDIV
overflow or a zero divisor raises a divide exception.

Let n be the defined frame count, p the positive signed total
duration in raw units and t the signed time passed to the draw
routine. For weapons with saved lifetime L > p, the original
strict > wrap is equivalent to t = ((L-1) mod p)+1; otherwise
t = L. Exact positive multiples remain p, not zero.
Fireballs do not wrap and draw only for L > 0.
The two independently bounded expressions are
x = (n-1)*t and q = trunc(65536*x/p).
Both must lie in [-2147483648,2147483647].
A positive q corresponds to at most 32767 integer fixed-point
units; a negative q can equal -2147483648 exactly.
For representable q the original arithmetic shift gives the
integer part floor(q/65536). The renderer clamps an overly high
index to n-1 and skips negative indices; no blanket rule t <= p
or nonnegative weapon lifetime is introduced.

C89 uses unsigned magnitudes, checks multiplication by division
before computing it, and compares quotient integer and remainder
without constructing a native 64-bit numerator. In particular,
when the negative quotient magnitude has whole part 32768,
the fractional part truncated at raw precision must be zero.
If a = |x| and r = a mod p, this is r <= floor((p-1)/65536).
The old per-clip positive flag is replaced by the raw signed
little-endian duration bytes (net 210 additional bytes); the
reader still traverses the Vclip table once. The previous
defined-clip and consumer scope rules are preserved.

The validation is conservative against source-level signed
overflow and the documented IDIV quotient bounds. No claim of
binary-level behavior for the earlier or different executables.
It does not bound the original weapon wrapping loop's practical
cost, and it does not integrate production write authorization.

Local results: 26 focused sanitizer checks, 12 Python tests,
11230 independent arithmetic cases (8733 accepted, 2497 rejected:
1288 product, 1209 IDIV quotient); all 23 actual lifetime records
and enlarged prior private matrices passed. Both archives
unchanged. Seven additional integrated cases syntax checked,
new complete parser execution pending CI.
See [tools](../../modern/tools/README.md).

## Door frame duration and animation loop inventory (PR #121)

Pinned [WALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L575-L765)
do_door_open and do_door_close use WallAnims[w->clip_num].
They divide signed raw play_time by num_frames before dividing
the elapsed door time by that quotient. Given the existing
defined-frame check (1..20), positive per-frame duration requires
positive signed play_time >= num_frames. The condition is tested
without dividing. The shared wall-resource checker applies it
to WALL_DOOR (2), including closed and waiting doors because
they can later animate. WALL_BLASTABLE (1) keeps the existing
clip/frame-count check but no new duration constraint, since
the hit-point-driven frame selection is different. Other wall
types and unreferenced resource slots remain unrestricted by
this new duration rule. No new global PIG rejection.

With nonnegative elapsed T and positive frame divisor d, the
preliminary indices are floor(T/d) for opening and
n-1-floor(T/d) for closing; original transition and texture
assignment conditions still apply. The saved active door time
at +12 of a 16-byte record, its addition once per part, state
dispatch through the first front wall and reversal
play_time - d->time are separate future checks. Do not infer
a valid elapsed range merely from resource duration: waiting
doors can have clocks beyond one clip duration.

Exact weapon wrapping count for signed L and positive raw p:
max(0,floor((L-1)/p)), evaluated mathematically, not by performing
a signed 32-bit L-1 at the minimum. Powerup steps for a valid
first subtraction and positive frame_time d:
max(0,ceil((FrameTime-s)/d)). Reference weapons require 1..19
subtractions, reference powerups at the maximum normal frame
time require at most six increments. Worst arithmetically valid
input can still be very expensive; no practical loop-cost
threshold or new loop rejection is introduced. EFFECTS.C timer
and frame consumers are future work.

The 22 original v7 samples contain 1404 wall records (738
door walls, 58 blastable walls), six active door entries of
one part each, and 19 different door clip IDs. All original
wall records passed. 15 focused C89 sanitizer checks, 13
Python tests (2520 direct wrap-loop comparisons), 630 PIG
mutations and 1890 wall consumer variants (1230 accepted,
660 rejected) passed. Prior full component matrices passed;
both archives unchanged. Nine new integrated wall cases
verified against the earlier #120 CLI in baseline mode and
syntax checked. New complete parser execution pending CI.
No new save-write authorization. See
[tools](../../modern/tools/README.md).

## Active door elapsed time and reversal (PR #122)

Pinned WALL.C wall_frame_process selects its consumer from the first
front wall's state (0 closed, 1 opening, 2 waiting, 3 closing).
The active_door record is 16 bytes: n_parts at +0, front indices
at +4, back indices at +8, signed 16.16 time at +12. Existing
part count and wall-reference checks run first. The streaming
reader retains one additional state byte per physical wall
(175 bytes); no extra PIG metadata. Reference-only and resource
checks share the same clock prerequisite and diagnostic "door timer".
Shape-only validation is unchanged.

WALL.C initializes elapsed time to zero, increments it during
ordinary frames, and when reopening a closing door computes
play_time - time then clamps negative results to zero. We require
a nonnegative active clock (a semantic prerequisite), not a
canonical upper limit based on clip duration. Given positive
play_time from #121, the subtraction of two nonnegative signed
32-bit operands fits signed 32 bits before the clamp.

For ordinary gameplay, bound each possible addition using
D = F1_0/5 = 13107. For waiting k=1, for opening/closing k=n_parts.
Require 0 <= time <= INT32_MAX - k*D. This is intentionally
conservative for the maximum possible frame additions; early
transitions, list changes, or blocked closing can avoid some
additions. Not an exact simulation of the original frame loop.
Closed state has no clock consumer in wall_frame_process and is
not newly restricted. No new equality requirement for front/back
or linked-part states and no claim that closed active entries are
canonical. Debug/demo timing and full active-list consistency are
separate. No blanket time <= play_time rule.

Local: all six actual active clocks (one opening, three waiting,
two closing; all one part) accepted, 240 focused sanitizer checks,
14 Python tests, 20640 independent boundary comparisons (5676
accepted, 14964 rejected), all prior private component matrices
passed in 22 selected v7 saves. Both archives unchanged.
Eleven new integrated one-part cases syntax checked and executed
on the previous #121 CLI in baseline mode; the new parser source
is not built locally. CI pending. Two-part behavior tested in
isolated arithmetic, not demonstrated by the private samples.
No write authorization or original-game execution. See
[tools](../../modern/tools/README.md) and the German journal.

## Active door membership and reciprocal level faces (PR #123)

Pinned WALL.C wall_open_door searches the existing ActiveDoors
entries (both front/back indices of each declared part) when
reopening a closing wall. The previous count, type and uniqueness
checks already establish a set of participating wall indices
(door_seen). After the door table, require each WALL_DOOR wall
with WALL_DOOR_CLOSING state to belong to that set. Diagnostic
"door reversal membership" (reference). No blanket requirement
for every nonclosed wall: do_door_open removes nonautomatic
doors from the list without setting their wall state to CLOSED.
Nor require front/back state equality: wall_frame_process changes
only the first front wall from WAITING to CLOSING before the
closing routine updates both sides.

When independently validated level topology is available, for
each part of an entry whose first front wall has state != CLOSED,
require both wall side indices < 6 and reciprocal children
at the specified segment sides. Existing geometry validation
ensures unique matching reciprocal faces; the later saved-side
walk checks ownership of each wall index. Diagnostic "door face
pair" (reference). Preserve the old shape-only and missing-
geometry scopes, and do not add a new geometric rule to closed
entries. No new linked_wall equivalence rule between distinct
parts; that and full state-transition/list consistency remain
future work. The implementation reuses reader arrays and adds
no retained metadata.

Independent private inventory of 22 matched v7 saves: 738 door
walls (716 closed unlisted, 10 opening unlisted, 2 opening
listed, 7 waiting listed, 3 closing listed); 6 reciprocal
active pairs, states (1,1):1, (2,2):3, (3,3):1, (3,2):1.
No linked door wall or two-part sample. All satisfy the new
prerequisites. Ten synthetic full-parser fixtures include
two-part entries, misplaced opposite walls, asymmetric states
and missing reversal membership; all accepted by previous
#122 CLI in baseline mode. New full parser not built locally;
three expected rejections/seven acceptances pending CI.
14 Python self-tests passed, archives unchanged. No separate
rerun of previous mutation matrices or original game, no
production write authorization.

### Front/back state asymmetry: reachable intermediate state (PR #124)

The three-phase example (WAITING, WAITING) -> (CLOSING, WAITING)
-> (CLOSING, CLOSING) is source-grounded, not a guarantee of
three consecutive frames. WALL.C wall_frame_process selects
Walls[d->front_wallnum[0]] and, after the wait threshold, sets
only that wall to CLOSING and resets the clock. The later
do_door_close routine sets both states when drawing an
intermediate closing frame; an obstructed door can return early,
and completion can set both to CLOSED instead. The texture
assignment in wall_set_tmap_num updates the corresponding
primary or secondary texture on both sides during normal play.
A wall record represents a segment face, not an individual
visible door leaf. The observed (3,2) pair remains valid under
the existing #123 checks. This documents a reachable transition,
not a complete characterization of all state pairs or the
precise provenance of the observed sample.

See the [illustrated explanation and source excerpts](../research/DESCENT_TECHNIK_UND_MATHEMATIK.md#warum-vorder--und-rückwand-verschiedene-zustände-haben-können).
Both #123 CI workflows passed, including all ten new door
membership fixtures. Documentation only; no new validation rule.

## Linked door prerequisites (PR #125)

Pinned MEDWALL.C wall_link_doors selects two WALL_DOOR wall
records and assigns reciprocal linked_wall indices. WALL.C
wall_open_door uses the linked wall as the second front
wall and independently resolves its opposite face using
the level topology. The existing bounds, non-self and
reciprocity checks of linked_wall remain unchanged.

For any WALL_DOOR with a non-sentinel link, additionally
require the linked target to be WALL_DOOR (reference error
"linked door type"). This prerequisite also applies to
closed doors since wall_open_door can later consume the
link. If independently validated geometry is present,
both selected sides must be in 0..5 and both child indices
must be internal segments. The two selected faces must
not be each other's reciprocal faces: that would duplicate
the front/back indices in the two-part ActiveDoors entry
constructed by wall_open_door. Reference error "linked door
faces". Reuse existing reader arrays; no retained storage.
Shape-only mode unchanged, reference-only mode checks target
type without requiring level geometry. Non-door to non-door
links retain prior scope.

These are prerequisites for a potential consumer, not a
complete reconstruction of reachable door-list states.
No additional requirement for linked_wall on opposite
sides, spatial proximity of the two passages, membership
equivalence between existing linked walls and ActiveDoors
parts, or proof of all opposite wall existence. The original
editor may allow malformed link choices; the new geometry
rule avoids a duplicate-part construction rather than
claiming all editor outputs are canonical.

The independent inventory of 22 original v7 saves was
rerun: 738 door walls, none linked. Thus no real linked
door is available in the corpus. Nine new synthetic
integration fixtures passed the prior #123 CLI in baseline
mode; five accepted/four rejected expected under the new
parser. The tested Python script passed compilation and
its Git blob matched. New C89 parser not compiled locally,
CI pending. Both private archive hashes unchanged; previous
mutation matrices not rerun. No write authorization.

## Linked door opposite ownership and active-list reserve (PR #126)

For a linked WALL_DOOR with independently validated geometry,
#125 already proves the selected side and child are internal
and the link selects a distinct passage. The actual opposite
side must also own a WALL_DOOR record. After the saved
segment-side walk, use wall_seen and the validated reciprocal
child relation to find this record. Retain the actual owned
side in wall_side when a record had the permitted side sentinel;
the prior ownership check remains in force. A free-standing
wall record with no saved side reference does not satisfy the
condition. Apply only to linked door endpoints with geometry.
No new requirement for unlinked wall records. Diagnostic
"linked door opposite" (reference). Existing reader storage
is reused, with at most 175 candidate walls per endpoint.

WALL.H defines MAX_DOORS=50. WALL.C reads/writes
ActiveDoors[Num_open_doors] in removal shifts and animation
transitions and asserts Num_open_doors < MAX_DOORS after
allocating a new entry. The physical table is indexed 0..49.
For a saved active count m, reference/resource validation
requires m < 50 (conservative reserve prerequisite even
when the current state would not use the slot). Shape-only
validation retains m <= 50. Diagnostic "door list capacity"
(reference) at count end for m=50; m>50 still fails the old
structural count check. This does not simulate later list
growth or prove all list transitions safe.

Both #125 workflows passed. The verified #125 artifact rerun
passed 332 structure, 184 PIG, 32 object, 14 Python tests and
14 integration groups. Independent 22-save inventory rerun:
six active door entries total, 738 door walls, none linked;
both archives unchanged. Nine new integration fixtures passed
the old CLI baseline, including 49/50/51 entries, actual
opposite ownership and a mapped/unmapped side sentinel.
New parser expects five acceptances/four rejections (51
already rejected by baseline). New C89 code not locally
compiled; CI pending. No real linked door sample, previous
mutation matrices not rerun, no writer authorization.

## One-shot Eclip texture restore research (PR #134)

Pinned [STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
writes wall_num, tmap_num and tmap_num2 for all six sides of
each segment (lines 725–733). The in-level restore invokes
StartNewLevelSub before reading these fields (lines 900 and
1006–1014). [GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C)
calls reset_special_effects; [EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C)
clears ownership and EF_ONE_SHOT. The saved secondary texture
does not reconstruct that ownership. The resulting hypothetical
orphaned temporary texture is not a reproduced game defect.

The independent read-only inventory derives temporary texture
roles from declared TmapInfo source links, dest_bm_num and
dest_eclip, and the latter's changing_wall_texture. It compares
the low 14 bits of original and saved secondary textures and
separately counts unchanged full encoded values. Candidate faces
are exterior faces or faces with an original or saved wall;
internal faces without either wall are not counted. Require exact
in-level v7 layout with independently resolved RDL segment count
and the known PIG fingerprint. No attempt to infer hit history,
visibility, or original ownership from a texture alone.

Actual result: 22 selected original saves, 11 distinct matched
RDLs, 50,244 side records, 29,952 candidate face observations.
Seven temporary roles and nine source/final pairs in the matching
PIG. Six original and six saved temporary-role observations;
all six retain the full encoded original secondary texture.
Zero source-to-temporary or other-to-temporary observations.
Four source-to-final candidates, not proof of actual hits.
Counts include repeated observations of the same level. The
six unchanged observations disprove a blanket assumption that
a texture used as a one-shot destination is necessarily a
transient state in a save. No new rejection or repair policy.
Nine synthetic comparisons/layout checks passed, both archives
unchanged. No C89 change or runtime game reproduction.
