# Reproduce PR #158 — scheduled explosion target draw compatibility

[Format notes](../../docs/file-formats/D1_EXPLOSION_TARGET_MODELS.md) ·
[Research](../../docs/research/DESCENT_TECHNIK_UND_MATHEMATIK.md#pr-158)

Run from the candidate checkout, with separate baseline checkouts
#157 (`21e205ffe65da6374fb8190a23a69a30b657f0c5`) and
#156 (`5930ec94acad301de384963a6a8ffbafd52a340d`).
Linux Bash, GCC 14.2.0, Python 3.12.16, Git 2.56.1, libarchive
3.7.4 (ctypes 7z reader), optional Inkscape 1.4. The synthetic
checks do not require assets.

```sh
OLD=/path/to/pr157
OLDER=/path/to/pr156
B=out/explosion
mkdir -p "$B"
flags="-std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined"
cc $flags modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c -o "$B/resources"
cc $flags modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
"$B/pig"
"$B/resources"
"$B/object"
"$B/structure"
cc $flags -shared -fPIC "$OLD/modern/core/dms_d1_pig.c" "$OLD/modern/core/dms_d1_resources.c" -o "$B/baseline.so"
cc $flags -shared -fPIC "$OLDER/modern/core/dms_d1_pig.c" "$OLDER/modern/core/dms_d1_resources.c" -o "$B/pr156.so"
cc $flags -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/reader.so"
python3 modern/tools/inspect_d1_saved_models.py --self-test
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_explosion_models.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_model_replacements.py "$B/pr156.so" "$B/reader.so"
# Optional private reference archive, separately supplied; aggregate output only.
python3 modern/tools/verify_d1_explosion_models.py "$B/baseline.so" "$B/reader.so" --archive /path/to/private-reference.7z
python3 modern/tools/verify_d1_model_replacements.py "$B/pr156.so" "$B/reader.so" --archive /path/to/private-reference.7z
inkscape docs/research/figures/d1-explosion-target-models.svg --export-type=png --export-filename="$B/explosion-target-models.png" --export-width=1120
```

The independent oracle decodes signed model links, uses explicit
sets of selected root positions, evaluates LOD texture-list sizes
and enumerates possible debris part draws. The old/new ordinary
resource-object verdict must agree for every comparison. Check
the common #157 metadata prefix, the new one-based link summaries,
and input preservation. The historical #157 differential tool now
compares only its historical metadata prefix so it remains usable
with appended fields.

Executed:
- 1357 PIG, 104 resources, 32 object and 332 structure C checks
  with zero failures. 19 streaming groups (28 new scheduled model
  cases, including both record orders); 14 Python tests.
- Synthetic: 88755 comparisons, 40421 pass, 48334 fail; 4948
  transition rejections with previously accepted current object.
- Hypothetical reference variants: 29745 comparisons, 15864 pass,
  13881 fail; zero transition rejections with previously accepted
  current object. Matching installations: 5; distinct paired
  in-level saves: 15; normal polygon records: 661; actual active
  explosion sources and targets: 0. No positive real active
  explosion-stage coverage.
- Previous replacement table bounds: 4788 synthetic + 347
  reference comparisons; 4259 pass, 876 fail as before.
  Both private archive checks confirm unchanged bytes. No
  personal names, archive hashes or game assets are published.
- Figure rendered and visually inspected. No Windows or 16-bit
  compiler run locally, no original-game or complete save/write
  validation run. Timing/repeated action and nonpolygon target
  hazards remain open.

## Source identity

Public original source pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`:
`MAIN/OBJECT.C` blob `abecf7abceb472073d56a69375a301185520a731`;
`MAIN/OBJECT.H` blob `8eba158be8a009a3813251c8ef04caabeb542788`;
`MAIN/FIREBALL.C` blob `8dcc41ebacbeb04e8ae41509917326d725779b84`.
Line references in the format document.

Baseline #157 tested blobs:
```text
dbdf425a0ae096ff639b4bbf4a8f17e2c721d1bd  modern/core/dms_d1_pig.c
d675023ba486dc74d9b4264449a965341e89f2eb  modern/core/dms_d1_pig.h
efd8f17c04c0a969b6bf9eb6a56b6954daa82f73  modern/core/dms_d1_resources.c
c65451d941401ee7bd4b6ef4cebd394fd022e03b  modern/core/dms_d1_resources.h
```

Baseline #156 tested blobs:
```text
8e6ae35c649da5d625a78d2626cd89533cee76b1  modern/core/dms_d1_pig.c
d675023ba486dc74d9b4264449a965341e89f2eb  modern/core/dms_d1_pig.h
efd8f17c04c0a969b6bf9eb6a56b6954daa82f73  modern/core/dms_d1_resources.c
c65451d941401ee7bd4b6ef4cebd394fd022e03b  modern/core/dms_d1_resources.h
```

Candidate tested C/header/Python source and rendered figure blob
IDs. Dependencies enumerated using `cc -MM` on the compiled
translation units and `python3 -X importtime` on the four Python
entrypoints. Compare with `git ls-tree -r HEAD` or
`git hash-object PATH`.
```text
54a652b8fac1cb4c8915af6eb06f39fe3c1caabf  docs/research/figures/d1-explosion-target-models.svg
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
be22377069e73cb71208f054c2bdaeb273b2a55a  modern/core/dms_d1_pig.c
8e041673228396a96393179e082e48b3ddd814e5  modern/core/dms_d1_pig.h
f943751837a0e4d1e6223da076b9a6bbf28d5db6  modern/core/dms_d1_point.c
bb276a99e458bf690c899fe1889279bb28e180ce  modern/core/dms_d1_point.h
4a1febd3e1bac15001561786a122cbb69e871d9d  modern/core/dms_d1_position_policy.c
1dd8393393fe66ebf5c9f8e41214c272f9be6ee3  modern/core/dms_d1_position_policy.h
d40ce6c738f02cf15dd70c18c334b3a804edc375  modern/core/dms_d1_resources.c
6d477078fa9435d1eca83d3903f04f93053d0c4a  modern/core/dms_d1_resources.h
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
a704ead35f3e7293544e834c5e127c07880aae16  modern/tests/test_d1_pig.c
02dfc3873d73666600bd2a6a3c7abc8fd64f36ba  modern/tests/test_d1_resources.c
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
0054ec667c5ba008a43d66fbeaccee8016ca9882  modern/tools/verify_d1_explosion_models.py
35084a67ecf4364f3e1b29306b8c94a6cc1cd494  modern/tools/verify_d1_model_replacements.py
fa6c80a7a134c0c219351554722e0e83066c6fb4  modern/tools/verify_d1_override.py
f1a71602c5f1db6c3d547aa8f5bee99bab6dd064  modern/tools/verify_d1_points.py
06cd28dd194d27613afaa6b0197061ea48496d71  modern/tools/verify_d1_polygon_commands.py
077b84e2db95c91acd56c2299c613c08adae0143  modern/tools/verify_d1_reactor_state.py
60baaf302c4f2f10204d8599e11c1c8d45d0667a  modern/tools/verify_d1_saved_points.py
98f92aa61a54583715c01f840a00aae101124a50  modern/tools/verify_d1_sound_directory.py
c6eecf0eb9c48640a61c35909a4bce95995b60ed  modern/tools/verify_d1_streaming_positions.py
```
