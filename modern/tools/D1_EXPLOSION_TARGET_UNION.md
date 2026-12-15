# Reproduce PR #159 — scheduled nonpolygon explosion target union

[Format notes](../../docs/file-formats/D1_EXPLOSION_TARGET_UNION.md) ·
[Research continuation in PR #159](https://github.com/ixylon88/DescentMaster-Revival/pull/159).

Run from the candidate checkout. Use separate unmodified baseline
checkouts #158 (99a5e9f35cc2159ce2e82a80c38ebcf13694d65a),
#157 (21e205ffe65da6374fb8190a23a69a30b657f0c5) and
#156 (5930ec94acad301de384963a6a8ffbafd52a340d).
Linux Bash, GCC 14.2.0, Python 3.12.16, Git 2.56.1,
libarchive 3.7.4 via ctypes, optional Inkscape 1.4.
Synthetic tests require no original assets.

```sh
OLD=/path/to/pr158
PR157=/path/to/pr157
PR156=/path/to/pr156
B=out/explosion-union
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c -o "$B/resources"
cc $flags modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
"$B/pig"
"$B/resources"
"$B/object"
"$B/structure"
cc $flags -shared -fPIC "$OLD/modern/core/dms_d1_pig.c" "$OLD/modern/core/dms_d1_resources.c" -o "$B/baseline.so"
cc $flags -shared -fPIC "$PR157/modern/core/dms_d1_pig.c" "$PR157/modern/core/dms_d1_resources.c" -o "$B/pr157.so"
cc $flags -shared -fPIC "$PR156/modern/core/dms_d1_pig.c" "$PR156/modern/core/dms_d1_resources.c" -o "$B/pr156.so"
cc $flags -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/reader.so"
python3 modern/tools/inspect_d1_saved_models.py --self-test
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_explosion_union.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_explosion_models.py "$B/pr157.so" "$B/reader.so"
python3 modern/tools/verify_d1_model_replacements.py "$B/pr156.so" "$B/reader.so"
# Optional separately supplied private reference input, aggregate output only.
A=/path/to/private-reference.7z
python3 modern/tools/verify_d1_explosion_union.py "$B/baseline.so" "$B/reader.so" --archive "$A"
python3 modern/tools/verify_d1_explosion_models.py "$B/pr157.so" "$B/reader.so" --archive "$A"
python3 modern/tools/verify_d1_model_replacements.py "$B/pr156.so" "$B/reader.so" --archive "$A"
inkscape docs/research/figures/d1-explosion-target-union.svg --export-type=png --export-filename="$B/union.png" --export-width=1120
```

The independent oracle reads the signed table and clip lengths
directly, rather than consuming the C89 summary. Iterate model
counts 0, 1, 3, 69 and 85, physical source slots and signed
boundary cases, 13 raw link values, ten render/control/frame/timer
combinations, four stage selections, and inactive target controls.
Check that current-object verdicts are unchanged, input buffers
are untouched, and new transition verdicts equal the oracle.
Private archive operations verify unchanged archive bytes locally;
no archive fingerprints or individual file identifiers are published.
The #158 polygon-only oracle now explicitly keeps that scope and
does not constrain the later summary of undeclared Dead slots.

## First increment: local results (2026-12-15)

- C89/UBSan: 1365 PIG, 126 resources, 332 structure, 32 object
  checks, zero failures. 20 streaming groups including 40 new
  nonpolygon/union cases in both record orders. 14 Python tests.
- 242970 synthetic comparisons: 172620 accept, 70350 reject,
  2463 previously accepted current objects rejected as transitions.
- 12642 hypothetical reference comparisons: 9030 accept,
  3612 reject, 36 previously accepted current-object variants
  rejected as transitions. Reference 5 matching installations,
  15 distinct paired saves, 602 active nonpolygon records, all with
  physical source values, zero active scheduled explosion sources
  or nonpolygon targets. The seven undeclared Dead slots are -1.
  These are hypothetical transitions, not observed active events.
- Previous polygon draw matrix: 118500 comparisons,
  56285 accept / 62215 reject; 5135 previous table comparisons,
  4259 accept / 876 reject. Both match earlier results.
- The private reference input was unchanged. No original-game,
  Windows or legacy runtime, complete writer or temporal simulation
  tested in this increment.

## Published source inspection

Pinned [DOS source](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN),
public Git blobs (not private asset fingerprints).

```text
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C
8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H
abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C
745a6a8e598ff47c359384b3a690ea209380f383 MAIN/VCLIP.C
d28b300527063ab5170b2d694f3ea2f33791c67a MAIN/POWERUP.C
c34c58e98688c523d6d5a994913a22fb5b362da3 MAIN/HOSTAGE.C
4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C
07f0c5dc309cbe5afad84d82c0836b707683d99e MAIN/BM.C
f7273a9c56838545bba463ddcac219e1513ce3bb MAIN/BMREAD.C
```

## Tested repository source identity

Baseline #158, #157 and #156 C/header blobs, and candidate tested
source/figure blobs below. Compare with `git ls-tree -r HEAD`
or `git hash-object PATH`. Enumerate local C/header dependencies
with `cc -MM` on the compiled translation units and local Python
modules with `python3 -X importtime` on the five test entrypoints
above. Compare the SVG after rendering.

Baseline #158:
```text
be22377069e73cb71208f054c2bdaeb273b2a55a  modern/core/dms_d1_pig.c
8e041673228396a96393179e082e48b3ddd814e5  modern/core/dms_d1_pig.h
d40ce6c738f02cf15dd70c18c334b3a804edc375  modern/core/dms_d1_resources.c
6d477078fa9435d1eca83d3903f04f93053d0c4a  modern/core/dms_d1_resources.h
```

Baseline #157:
```text
dbdf425a0ae096ff639b4bbf4a8f17e2c721d1bd  modern/core/dms_d1_pig.c
d675023ba486dc74d9b4264449a965341e89f2eb  modern/core/dms_d1_pig.h
efd8f17c04c0a969b6bf9eb6a56b6954daa82f73  modern/core/dms_d1_resources.c
c65451d941401ee7bd4b6ef4cebd394fd022e03b  modern/core/dms_d1_resources.h
```

Baseline #156:
```text
8e6ae35c649da5d625a78d2626cd89533cee76b1  modern/core/dms_d1_pig.c
d675023ba486dc74d9b4264449a965341e89f2eb  modern/core/dms_d1_pig.h
efd8f17c04c0a969b6bf9eb6a56b6954daa82f73  modern/core/dms_d1_resources.c
c65451d941401ee7bd4b6ef4cebd394fd022e03b  modern/core/dms_d1_resources.h
```

First increment candidate (e911cc1ed248c7cb1e2911b87fc5bf511d85cfa9):
```text
42ea8022a3b66bd0f578ea7ef271cfd404a236ed  docs/research/figures/d1-explosion-target-union.svg
78ad8999de7032c1faa8c349692cb84c089d2b2f  modern/core/dms_byte_patch.h
1808b4abc770a7acede154e79a0f77b748cf1fcd  modern/core/dms_d1_ai.c
701fdacfc3ccdabb4ac1b304ecae44b07c3db129  modern/core/dms_d1_ai.h
5f37f45864880e6af72c2f0acbf46e455c4c5a61  modern/core/dms_d1_edit_integrity.c
ce22397b1eed1c3267fa2e7b628a90596ad639a3  modern/core/dms_d1_edit_integrity.h
364987bb65f205ab8a1384f712d87abc0b44ae68  modern/core/dms_d1_effect_timing.c
93ff3fa77794b521ff944742de8f61b2cb537d71  modern/core/dms_d1_effect_timing.h
8f8fa2f967638428a96cea5e9259f2ca4af7ac53  modern/core/dms_d1_geometry.c
ee12c7681bc2bca7b884be1bf001a92ef613697d  modern/core/dms_d1_geometry.h
36888f11c102ce993783cd0e7a4cb501bf38e8b6  modern/core/dms_d1_normal.c
497ea039f6d683564cbc0017529518ad6d100f5c  modern/core/dms_d1_normal.h
dd70952af83c1e2c34f88681973efc375499948e  modern/core/dms_d1_object.c
6c52997f074e837a04012a43de014f46efe5e1bc  modern/core/dms_d1_object.h
b30463611dfc0f5f4dca5685f46a4fcc89c63c17  modern/core/dms_d1_pig.c
c92ea72f69fd0cc9b279b1ddc2e88304ef6b8db8  modern/core/dms_d1_pig.h
f943751837a0e4d1e6223da076b9a6bbf28d5db6  modern/core/dms_d1_point.c
bb276a99e458bf690c899fe1889279bb28e180ce  modern/core/dms_d1_point.h
4a1febd3e1bac15001561786a122cbb69e871d9d  modern/core/dms_d1_position_policy.c
1dd8393393fe66ebf5c9f8e41214c272f9be6ee3  modern/core/dms_d1_position_policy.h
b4400cd70919f5a63e133576d09fee8ef3e420f5  modern/core/dms_d1_resources.c
d9c1b4034539aab87939de458ecc397ceaa59cac  modern/core/dms_d1_resources.h
61e060a2c63eeba330b865fe1643b5ec0b4f2fb6  modern/core/dms_d1_side.c
570bc2f2170f8e093bc6cda9897e06051aec4a6d  modern/core/dms_d1_side.h
a400d2e851b306a0befd9991d1fbf6c5c63a20b3  modern/core/dms_d1_structure.c
6722ec954f1cf685ddb74a725d64dbd445dbffcb  modern/core/dms_d1_structure.h
3aafccc0450a45f7d12e2aeea58e1b00fa5623f6  modern/core/dms_d1_validation.c
bb9c1889e34ab1e76b28f4d6f02d1eae09ffe665  modern/core/dms_d1_validation.h
29b4c4b8ef844d14b31268e1037463eb24e701b3  modern/core/dms_d1_vertices.c
458e0a5e7939a041ffe4422709d2af8750729fe0  modern/core/dms_d1_vertices.h
8aff0c50edbff9662f99ea00f57ee1017d76a648  modern/core/dms_level.c
4fa46968123f8f83b694a16d7b2c0ee3906be90f  modern/core/dms_level.h
5574b6bca62abd261196c3f76051fb90c37728ec  modern/tests/test_d1_object.c
1f67bbe3659646e8d49ecbb3d19acb25460deb28  modern/tests/test_d1_pig.c
699b82d0cd924dafff39c05264d5c5ece24936a4  modern/tests/test_d1_resources.c
08d42bdb7313785ebfacf4f7575e3ff742f9baec  modern/tests/test_d1_structure.c
0c98205299c2cac98ac6680830ecf3ae5ba54776  modern/tools/audit_d1_assets.py
7d4689f406f45c8560410eaa32efef78f23284f6  modern/tools/inspect_d1_layout.py
31292fa6949399b8a8202e252f4cf05681521ec0  modern/tools/inspect_d1_normals.py
e20d492e17897d31280ce268d37c67d123675c18  modern/tools/inspect_d1_object_bitmaps.py
243912762617dcc38fd8e0a63974ffdc30322e86  modern/tools/inspect_d1_polygon_commands.py
4d4212f41f4402e2fd7b27bd66c291349564adf6  modern/tools/inspect_d1_robot_joints.py
8863a35783f347bfb3f786e6c13dce63eaebf99e  modern/tools/inspect_d1_saved_models.py
996309eef2cd072e5eabaf08bf2cd538c39040c4  modern/tools/inspect_d1_side_textures.py
93eb26f80f0f143f6f0759d41d1a9e1ae9277f20  modern/tools/inspect_d1_side_types.py
7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e  modern/tools/inspect_d1_wall_bitmaps.py
e0890c80207542cca88594a1d027a8535cbc353a  modern/tools/verify_d1_archive_positions.py
042df604a5e6e029c85951cf30950a764df729f8  modern/tools/verify_d1_eclip_basics.py
d39d333f8379f8ff0fcc6dce42b83d6ec908f465  modern/tools/verify_d1_explosion_models.py
6f3dc9c172aa1324bc237257765a32cb91c1f9e8  modern/tools/verify_d1_explosion_union.py
35084a67ecf4364f3e1b29306b8c94a6cc1cd494  modern/tools/verify_d1_model_replacements.py
fa6c80a7a134c0c219351554722e0e83066c6fb4  modern/tools/verify_d1_override.py
f1a71602c5f1db6c3d547aa8f5bee99bab6dd064  modern/tools/verify_d1_points.py
06cd28dd194d27613afaa6b0197061ea48496d71  modern/tools/verify_d1_polygon_commands.py
077b84e2db95c91acd56c2299c613c08adae0143  modern/tools/verify_d1_reactor_state.py
60baaf302c4f2f10204d8599e11c1c8d45d0667a  modern/tools/verify_d1_saved_points.py
98f92aa61a54583715c01f840a00aae101124a50  modern/tools/verify_d1_sound_directory.py
a490f9f523f419a79c15280412bbfd9328cd079c  modern/tools/verify_d1_streaming_positions.py
```


## Follow-on: scheduled secondary-explosion physical robot index

Keep the first increment's baseline/reader commands for the
unchanged model/union predicates. Additionally compare this
candidate with the first increment checkout
`e911cc1ed248c7cb1e2911b87fc5bf511d85cfa9`.
Use the same compiler flags, tool versions and private-input
limitations as above.

```sh
UNION=/path/to/first-increment
cc $flags -shared -fPIC "$UNION/modern/core/dms_d1_pig.c" "$UNION/modern/core/dms_d1_resources.c" -o "$B/union-base.so"
python3 modern/tools/verify_d1_explosion_spawn_index.py "$B/union-base.so" "$B/reader.so"
# Optional separately supplied reference input:
python3 modern/tools/verify_d1_explosion_spawn_index.py "$B/union-base.so" "$B/reader.so" --archive "$A"
inkscape docs/research/figures/d1-explosion-spawn-robot-index.svg --export-type=png --export-filename="$B/spawn.png" --export-width=1120
```

The independent implementation enumerates all 256 object IDs,
all supported ordinary type/renderer selectors (0..14 and unused
255, render 0..5 and 7), three target flag settings, four active
stage selections, including a non-unit spawn bitset mask, and
declared robot counts 0, 24 and 30. Assert byte-identical PIG
metadata, unchanged old/new current-object and model/union
verdicts and agreement for the new independent index predicate.
The new check is separate from the earlier helper and uses the
same targeted reader pass. Tests deduplicate reference saves
locally; no input names or fingerprints are published.

- 1032192 synthetic comparisons: new index accepts 747432,
  rejects 284760. Combined with previous model/union predicate:
  746076 accept, 286116 reject. 130176 cases passed the previous
  current-object and transition checks but now fail the index.
- 25260 hypothetical reference comparisons: index accepts 20208,
  rejects 5052; combined 20206 accept, 5054 reject. 292 previously
  accepted current-object/model-union variants fail the index.
- 15 distinct paired saves, 5 matching installations, 1263
  active supported records; 1263 IDs fit the physical table.
  Zero stored active sources/targets. No actual positive
  scheduled-stage coverage; private input unchanged.
- 394 resource checks (268 new), 332 structure checks, 1365 PIG
  checks, 32 object checks. 21 integrated streaming groups
  (40 additional cases in both record orders), 14 Python
  self-tests. Old model/union and table matrices unchanged.
  No writer, original-game or Windows runtime test.

Public source blobs additional to those above:

```text
348df42c7122178906a5cd9ca2f56ad3f080a4d8 MAIN/ROBOT.H
d26a561ffb0b267f6afe396164fdf1284b27958f MAIN/ROBOT.C
a5b8b4bf0f35e09c888cc8d98607987d92863d0c MAIN/DIGI.C
```

The first-increment source IDs above remain the historical
baseline. Current tested dependency identities, normalized
with `cc -MM` and import-time traces, follow:

```text
9689389433194bcae8c5873a6091c82164ac5ae9  docs/research/figures/d1-explosion-spawn-robot-index.svg
42ea8022a3b66bd0f578ea7ef271cfd404a236ed  docs/research/figures/d1-explosion-target-union.svg
78ad8999de7032c1faa8c349692cb84c089d2b2f  modern/core/dms_byte_patch.h
1808b4abc770a7acede154e79a0f77b748cf1fcd  modern/core/dms_d1_ai.c
701fdacfc3ccdabb4ac1b304ecae44b07c3db129  modern/core/dms_d1_ai.h
5f37f45864880e6af72c2f0acbf46e455c4c5a61  modern/core/dms_d1_edit_integrity.c
ce22397b1eed1c3267fa2e7b628a90596ad639a3  modern/core/dms_d1_edit_integrity.h
364987bb65f205ab8a1384f712d87abc0b44ae68  modern/core/dms_d1_effect_timing.c
93ff3fa77794b521ff944742de8f61b2cb537d71  modern/core/dms_d1_effect_timing.h
8f8fa2f967638428a96cea5e9259f2ca4af7ac53  modern/core/dms_d1_geometry.c
ee12c7681bc2bca7b884be1bf001a92ef613697d  modern/core/dms_d1_geometry.h
36888f11c102ce993783cd0e7a4cb501bf38e8b6  modern/core/dms_d1_normal.c
497ea039f6d683564cbc0017529518ad6d100f5c  modern/core/dms_d1_normal.h
dd70952af83c1e2c34f88681973efc375499948e  modern/core/dms_d1_object.c
6c52997f074e837a04012a43de014f46efe5e1bc  modern/core/dms_d1_object.h
b30463611dfc0f5f4dca5685f46a4fcc89c63c17  modern/core/dms_d1_pig.c
c92ea72f69fd0cc9b279b1ddc2e88304ef6b8db8  modern/core/dms_d1_pig.h
f943751837a0e4d1e6223da076b9a6bbf28d5db6  modern/core/dms_d1_point.c
bb276a99e458bf690c899fe1889279bb28e180ce  modern/core/dms_d1_point.h
4a1febd3e1bac15001561786a122cbb69e871d9d  modern/core/dms_d1_position_policy.c
1dd8393393fe66ebf5c9f8e41214c272f9be6ee3  modern/core/dms_d1_position_policy.h
f951011ba4975bb938c28d6bd9b6c43a0e7684a3  modern/core/dms_d1_resources.c
2ffd26867053e04dec1dcdc6352d4a818d583c32  modern/core/dms_d1_resources.h
61e060a2c63eeba330b865fe1643b5ec0b4f2fb6  modern/core/dms_d1_side.c
570bc2f2170f8e093bc6cda9897e06051aec4a6d  modern/core/dms_d1_side.h
b6d625c3f0418a9e8c7007b4ed360f6d2e6540ee  modern/core/dms_d1_structure.c
6722ec954f1cf685ddb74a725d64dbd445dbffcb  modern/core/dms_d1_structure.h
3aafccc0450a45f7d12e2aeea58e1b00fa5623f6  modern/core/dms_d1_validation.c
bb9c1889e34ab1e76b28f4d6f02d1eae09ffe665  modern/core/dms_d1_validation.h
29b4c4b8ef844d14b31268e1037463eb24e701b3  modern/core/dms_d1_vertices.c
458e0a5e7939a041ffe4422709d2af8750729fe0  modern/core/dms_d1_vertices.h
8aff0c50edbff9662f99ea00f57ee1017d76a648  modern/core/dms_level.c
4fa46968123f8f83b694a16d7b2c0ee3906be90f  modern/core/dms_level.h
5574b6bca62abd261196c3f76051fb90c37728ec  modern/tests/test_d1_object.c
1f67bbe3659646e8d49ecbb3d19acb25460deb28  modern/tests/test_d1_pig.c
2342841f4c5882551ec835e941fcc95ba5fe2782  modern/tests/test_d1_resources.c
08d42bdb7313785ebfacf4f7575e3ff742f9baec  modern/tests/test_d1_structure.c
0c98205299c2cac98ac6680830ecf3ae5ba54776  modern/tools/audit_d1_assets.py
7d4689f406f45c8560410eaa32efef78f23284f6  modern/tools/inspect_d1_layout.py
31292fa6949399b8a8202e252f4cf05681521ec0  modern/tools/inspect_d1_normals.py
e20d492e17897d31280ce268d37c67d123675c18  modern/tools/inspect_d1_object_bitmaps.py
243912762617dcc38fd8e0a63974ffdc30322e86  modern/tools/inspect_d1_polygon_commands.py
4d4212f41f4402e2fd7b27bd66c291349564adf6  modern/tools/inspect_d1_robot_joints.py
8863a35783f347bfb3f786e6c13dce63eaebf99e  modern/tools/inspect_d1_saved_models.py
996309eef2cd072e5eabaf08bf2cd538c39040c4  modern/tools/inspect_d1_side_textures.py
93eb26f80f0f143f6f0759d41d1a9e1ae9277f20  modern/tools/inspect_d1_side_types.py
7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e  modern/tools/inspect_d1_wall_bitmaps.py
e0890c80207542cca88594a1d027a8535cbc353a  modern/tools/verify_d1_archive_positions.py
042df604a5e6e029c85951cf30950a764df729f8  modern/tools/verify_d1_eclip_basics.py
d39d333f8379f8ff0fcc6dce42b83d6ec908f465  modern/tools/verify_d1_explosion_models.py
27c31d871d4271ee7d5048b7b623edf3e61b47bf  modern/tools/verify_d1_explosion_spawn_index.py
6f3dc9c172aa1324bc237257765a32cb91c1f9e8  modern/tools/verify_d1_explosion_union.py
35084a67ecf4364f3e1b29306b8c94a6cc1cd494  modern/tools/verify_d1_model_replacements.py
fa6c80a7a134c0c219351554722e0e83066c6fb4  modern/tools/verify_d1_override.py
f1a71602c5f1db6c3d547aa8f5bee99bab6dd064  modern/tools/verify_d1_points.py
06cd28dd194d27613afaa6b0197061ea48496d71  modern/tools/verify_d1_polygon_commands.py
077b84e2db95c91acd56c2299c613c08adae0143  modern/tools/verify_d1_reactor_state.py
60baaf302c4f2f10204d8599e11c1c8d45d0667a  modern/tools/verify_d1_saved_points.py
98f92aa61a54583715c01f840a00aae101124a50  modern/tools/verify_d1_sound_directory.py
10987372bf6028ceb3bffb03e15340e109058070  modern/tools/verify_d1_streaming_positions.py
```
