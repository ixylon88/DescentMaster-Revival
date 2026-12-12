# D1 Registered compiled mine geometry and side textures

Refs #54, following merged #65. Source: [GAMEMINE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMEMINE.C) (load_mine_data_compiled_new), [WALL.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/WALL.H) (WALL_IS_DOORWAY), [WALL.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/WALL.C) (wall_is_doorway), [RENDER.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/RENDER.C) (render-side gate), and [PAGING.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/PAGING.C) (paging_touch_side).

## Texture 1056 investigation

The 17 private DGSS v7 samples have 40,278 saved sides, of which 16 carry primary texture 1056 (beyond the 584 defined textures and the original 800-slot array). Every one is present with exactly the same primary/secondary value (1056/0) in the matching original RDL. The wall indices also match the RDL on all 40,278 sides. The outliers are eight reciprocal internal wall pairs, all WALL_OPEN (type 4), never boundary or external sides.

| Level | Outlier sides |
|---|---:|
| abyss10.rdl | 2 |
| cavern11.rdl | 2 |
| sechrist.rdl | 2 |
| obsrv13.rdl | 8 |
| serenity.rdl | 2 |

The original doorway macro tests child -1 (boundary), -2 (external), or missing wall before calling wall_is_doorway. WALL_OPEN returns WID_NO_WALL before transparency lookup. Both rendering and texture paging skip sides without WID_RENDER_FLAG. Thus these values are not evidence of corruption introduced by saving; the reason the level authors chose 1056 is unknown. Do not normalize or rewrite them. Future state changes must be considered: door/blastable/illusion surfaces remain subject to texture bounds even when currently open/off.

## C89 implementation

Extend the existing bounded HOG/RDL lookup with an optional geometry walk. The metadata-only API still reads only headers. For geometry, read the compiled segment records after the vertex table up to the game-data offset. Check child indices (including -1 and -2 sentinels), no self-child, eight distinct in-range vertex indices, mask bits and wall-index bounds, variable texture and UVL record lengths, exact end of mine section. Retain two six-bit side masks per segment (boundary and external), 1800 bytes plus a segment count. No second HOG parser, vertex coordinate array or full neighbor table. This does not establish reciprocal connections, face matching, convexity, special-segment relationships, or object position validity.

The optional geometry-aware save check reads the selected level once and PIG metadata once before the existing save walk. The caller must supply the actual independently resolved level (loose RDL or HOG/entry) and matching PIG; this API does not yet establish installation identity or call the mission resolver itself. Validate wall indices before looking up wall type. Check primary texture and the low 14 bits of the secondary texture on solid boundary sides and internal sides with potentially rendered walls. No wall or WALL_OPEN on an internal side, and external openings, do not consume texture IDs. Fail closed if geometry or PIG reading fails. Resource-aware between-level checks remain unsupported. No production UI/writer changes or write authorization.

## Verification and reproduction

Local standalone helper: GCC strict C89 (-pedantic -Wall -Wextra -Werror) with AddressSanitizer and UndefinedBehaviorSanitizer, 18 checks, zero failures. Compiled helper also read the RDL mine section corresponding to each of the 17 reference saves, checked all 40,278 saved side records against actual PIG count 584, accepted all 16 original 1056 values, and rejected 34 in-memory negative checks (invalid primary and rotated invalid secondary on one boundary side per save). The independently written Python cross-check confirms all 16 outliers exactly match the RDL and there are zero wall-index differences. No originals written. Three unrelated HOGs in the Anniversary collection failed the preliminary directory bounds walk and were not used for these reference levels; wider mission archive auditing remains separate.

Tested blob hashes: geometry header bdbe8707915a636798e5506f05ff0ab3bd429b30; C source 1121605910140b23cabd3cc3e84b6b7f8e15cfc4; synthetic test f456531d9e232e97da6f162f8225d786618e8df0; Python diagnostic d1d8af0070f36208c908731ce96397704738ed91 (Python compilation and 17 real sample cross-checks passed).

```text
python modern/tools/inspect_d1_side_textures.py SAVE.SG0 LEVEL01.RDL --textures 584
dms-d1-geometry-tests.exe
dms-d1-structure-tests.exe --check-geometry SAVE.SG0 DESCENT.PIG DESCENT.HOG LEVEL01.RDL
dms-d1-structure-tests.exe --check-geometry SAVE.SG0 DESCENT.PIG LEVEL01.RDL
```

Supply the independently resolved real level, not an arbitrary level with matching segment count. The Python diagnostic compares outliers; exit zero does not imply validity. The integrated C89 mode is provided for further testing; local evidence in this increment is for the standalone geometry helper and independent cross-check, not an integrated full-validator run. New integrated context-error and HOG/loose geometry fixtures are included in CI. Full geometry/reference semantics and pre/post-write gates remain pending.

### Malformed HOG archives in the supplied mission collections

A separate read-only directory audit of both private Anniversary Edition and Levels of the World archives reproduced these byte-identical HOG files in both collections:

| File | File bytes | Directory finding | SHA-256 |
|---|---:|---|---|
| BDROME10.HOG | 108140 | DHF valid, first entry slimod12.rdl declares 180017 bytes; only 108120 remain | 8c8856bfbed09129f2352e909f1ac949f50e87c375c0727d97a79d6b938f4a8d |
| DEEPFRST.HOG | 116701 | Invalid signature 00 f4 78 | 58ebc915eabd4b70eed07d41ce0dbf1c73ddc2e1c742e5d60501505b5e5c0c3f |
| HD.HOG | 80160 | Invalid signature ff 00 00 | eaf8a5488f0d137bff21fbea5b3b3c2fd14541394e373918da53ff6e9656f906 |

The origin of the malformed bytes is unknown; do not assume the retail CDs themselves were defective. Do not repair or normalize the supplied files. None was used for the 17 reference levels above.

The reusable audit and C89 geometry batch scripts are documented in [modern/tools/README.md](../../modern/tools/README.md). Both were rerun against the private corpus with the same results. Tested Git blobs: archive audit e019bdead8e20869bb6d9076efa18c9e9ec638ba and geometry batch 48e82b4ab660ac3c895bf14d2fed0eb4156d95e6.


## Reciprocal connections and shared face winding

Following #66, the same C89 mine reader now validates the complete internal
connection graph before returning its side masks. Each nonnegative child
must have exactly one side pointing back to the originating segment, and
the four global vertex indices of the shared face must match in reverse
cyclic order (the first vertex may differ). This is consistent with the
original [GAMESEG.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESEG.C)
connection check for quadrilateral sides; the original also checks
triangulation and normals, which are not covered here. The -1 boundary
and -2 external sentinels require no return link.

During the existing bounded segment walk, retain six child indices and
eight vertex indices per segment in a temporary heap allocation; on
16-bit-short targets this is 28 bytes per segment, at most 25,200 bytes.
Free the table before returning; the persistent side masks are unchanged.
No second disk walk or duplicate parser is introduced. An allocation
failure rejects the geometry; the current boolean helper cannot
distinguish that failure from malformed geometry. A dedicated diagnostic
and actual DOS/Win16 memory budget measurement remain pending.

Local verification (GCC strict C89, ASan/UBSan): 25 focused tests, zero
failures, including seven new reciprocal/face cases. The extended
compiled-helper batch test on the 17 private save/level pairs accepted
all 17,528 directed internal connections (8,764 pairs, counting repeated
reference levels), all 40,278 sides and the same 16 original texture
outliers. In addition to the existing 34 negative texture checks, it
replaced one internal child by the external sentinel in a temporary RDL
copy for each reference, leaving the serialized length unchanged. All
17 broken return links were rejected and output geometry cleared.
Input hashes unchanged. Both Python tools passed compilation. The
original game was not run; the complete integrated save validator was
not rerun locally in this increment.

The exact tested Git blobs are:
- `dms_d1_geometry.c`: `37e36eed22bd9b7be2c6f7a04421f5427db23cfa`
- `test_d1_geometry.c`: `5f0834facfff734a04978c71a002a8c000e7cdad`
- `inspect_d1_side_textures.py`: `349343263ed7888855e7c4336373aa4cfc1177d6`
- `verify_d1_side_textures.py`: `5ff0fbd0c320bc9161147b163ad007b07d01a5fb`

Reproduce with the existing shared-library build and batch command in
[modern/tools/README.md](../../modern/tools/README.md). The same API and
build scripts are used; no additional local test harness is needed.
Remaining geometry checks include actual vertex coordinates, convexity,
triangle/normal consistency, object positions, level identity and
adjacency of saved AI paths. The temporary table is not retained for
AI-path validation. This does not authorize writes.


## Active AI path topology

Following merged #67, retain the already validated six child indices per
segment through the geometry-aware save walk. The original
[AIPATH.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/AIPATH.C)
`validate_path` accepts consecutive points in the same segment or in
directly neighboring segments. Repeated segment indices are legitimate
(e.g. inserted safety points). Do not require a connection between two
independent paths merely because their pool entries are consecutive.
Track an additional 2500-bit (313-byte) mask of required transitions
while reading live CT_AI objects, in addition to the existing referenced
point mask. At each marked transition, both points have already passed
the index check; verify the step against the checked RDL graph. No extra
file pass, no checking unused points, no demand that a door currently be
open. Report "AI path adjacency" for a disconnected step. The actual
3D point coordinates, physical accessibility and current path/robot
position relationships are not validated by this rule.

The retained geometry table is now 10,800 bytes for child indices plus
1,800 bytes for side masks and a segment count (on 16-bit-short targets).
The temporary topology table no longer duplicates the child indices:
16 bytes per segment for vertex indices, at most 14,400 bytes. Thus the
maximum geometric storage for the two tables is essentially unchanged
(27,000 bytes plus count/alignment), but the adjacency table lives until
the save walk ends. Allocate the geometry result on the heap in the
integrated entry point and release it on all exit paths. Its allocation
failure has the new MEMORY status. The inner allocation still returns
a boolean; full propagation, deterministic failure tests and 16-bit
measurements are tracked in #68.

Local tests, GCC 14.2.0 strict C89 with ASan/UBSan: 37 AI checks and 33
geometry checks, zero failures. The expanded private batch harness
(Python 3.13.5) used compiled C89 helpers and the actual matching RDLs
for all 17 save/level pairs: 52 allocated paths, 173 distinct required
pool transitions (57 within the same segment, 116 between adjacent
segments), and ten deliberate in-range but nonadjacent transitions
rejected. The old 40,278 side, 17,528 directed link, 34 invalid texture
and 17 broken-return-link checks also pass. Original saves and levels
unchanged.

For the first time since the recent resource/geometry additions, the
entire integrated geometry-aware parser was also built locally with
strict C89 and run against the 17 private saves and actual reference
PIG. It passes 15/17 at exact EOF and rejects all ten mutated saves
with the intended "AI path adjacency" diagnostic. Two original
Anniversary custom-mission saves fail the *earlier* fuel-center
cross-reference rule (not the new AI check): Sechrist and Observatory
1.3 have robot-center segnum 0 while their referenced station segments
are 58, and 10/26 respectively. Issue #69 tracks verifying those legacy
fields against actual RDL data and original code. The batch script
prints these failures and exits nonzero; do not mark them as passing or
weaken the rule prematurely. The PIG hash is unchanged as well.

No original game execution or production write-gate integration in this
increment. See the updated [tool README](../../modern/tools/README.md)
for the full shared-library build and repeatable test commands.


## Original robot-center fields and station linkage (issue #69)

The earlier integrated run rejected Sechrist and Observatory 1.3 because
it assumed that each saved matcen_info.segnum equals the segment of its
referenced fuel station. The actual matching original RDLs demonstrate
that the assumption is too strict:

| Level | Robot center index | Original RDL segnum | DGSS segnum | Reconstructed station index | Station segment |
|---|---:|---:|---:|---:|---:|
| sechrist.rdl | 0 | 0 | 0 | 1 | 58 |
| obsrv13.rdl | 0 | 0 | 0 | 0 | 10 |
| obsrv13.rdl | 1 | 0 | 0 | 1 | 26 |

The source in [GAMEMINE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMEMINE.C)
activates special segments in ascending segment order. In
[FUELCEN.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/FUELCEN.C),
fuelcen_create and matcen_create assign the station index (segment.value),
and matcen_create assigns matcen_num. The later game-data loader in
[GAMESAVE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESAVE.C)
copies the original 16-byte matcen_info records and reconstructs
fuelcen_num using those runtime links, but leaves the copied segnum
unchanged. trigger_matcen and robotmaker_proc use the station link and
Station.segnum to locate the actual materialization segment. The save
writer in [STATE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C)
copies both arrays. The above three differences were present before any
save editing. Why the level authors left zero in that field is unknown.

The geometry-aware reader now records the activation order and types of
special segments during the existing mine walk. It independently reads
the original robot-center array through the bounded RDL game-data
header: signature 0x6705, version 25, packed header size 119, offset/
count/record size at +107/+111/+115. All 17 reference RDLs have this
header. Validate the count against the derived materialization centers,
the 16-byte record width, the bounds within the selected RDL's game-data
section (before hostage data), and original segnum bounds. Other game
header versions are deliberately not accepted by the geometry-aware
mode yet; the metadata-only API is unchanged.

The streaming save check then requires the exact original matcen segnum,
the independently reconstructed station index, and the expected station
count, order, type and segment. Existing capacity and bijection checks
remain. This is not a blanket exception for zero, and an incorrect
in-range index is still rejected. The reference-only mode without the
original level retains its previous conservative equality requirement.
The added storage is approximately 234 bytes on 16-bit-int/short targets.
No original asset is normalized or written. Other matcen fields (robot
flags, timers, capacities), triggers and remaining resource semantics
are separate checks; this is not a complete validation of game data.

Verification on 2026-12-12: GCC 14.2.0 strict C89 (-pedantic -Wall
-Wextra -Werror); focused geometry 36/36 and level 88/88 checks with
ASan/UBSan. The integrated shared library and extended Python 3.13.5
private harness were built/run again: **17/17 originals at exact EOF,
0 failures**, ten AI transition mutations and 44 in-range station/
robot-center mutations rejected in the expected sections. The independent
Python comparison reads the original RDL matcen records and reproduces
all three discrepancies. Previous geometry, texture and topology
checks pass unchanged. Input save/RDL/PIG hashes remain unchanged.
Full integrated batch was run with strict C89, not sanitizers; the
focused test executables used both sanitizers. No original-game execution
or production write-gate changes.

Modified locally tested Git blobs:
- dms_d1_geometry.c: cb82077e08239f63cdc286013bdbf49762528d94
- dms_d1_geometry.h: 1920778805175784f5dd769663dd31ff65bd261d
- dms_level.c: 5eb35221aed55c7a3850c886b8466c94a3284e16
- dms_d1_structure.c: 6a66faa9a9ad292c9f6cb76900dfeade56e40ced
- test_d1_geometry.c: 9dc136bb5628650045a374c2e4d88c34a66fdb83
- test_level.c: 8a4b53902c2640df9dec4a9369cfc429969c4b18
- verify_d1_side_textures.py: 8e18e2d0690a3a1862ece058f5696bb46e6b58f5

Reproduction: use the existing full shared-library command and
`--pig` batch invocation in [modern/tools/README.md](../../modern/tools/README.md).
The focused geometry and level tests run using the existing build/CI
commands. The updated private batch also compares the RDL robot-center
records without PIG; `--pig` is required for the 44 center mutations and
full integrated checks.
