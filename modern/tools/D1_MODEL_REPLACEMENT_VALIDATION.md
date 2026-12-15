# Reproduce PR #157 — D1 replacement table bounds

See [format notes](../../docs/file-formats/D1_MODEL_REPLACEMENT_VALIDATION.md)
and [research](../../docs/research/DESCENT_TECHNIK_UND_MATHEMATIK.md#pr-157).
Run from the candidate checkout with a separate checkout of
baseline `5930ec94acad301de384963a6a8ffbafd52a340d` (#156).
Commands below use Linux Bash, GCC 14.2.0, Python 3.12.16,
libarchive 3.7.4 (7z read via ctypes), Git 2.56.1, and optionally
Inkscape 1.4. No game assets are necessary for synthetic tests.

```sh
# Set OLD to the separate baseline checkout.
OLD=/path/to/baseline
mkdir -p out/replacement
B=out/replacement
flags="-std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined"
cc $flags modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c -o "$B/resources"
"$B/pig"
"$B/resources"
cc $flags -shared -fPIC "$OLD/modern/core/dms_d1_pig.c" "$OLD/modern/core/dms_d1_resources.c" -o "$B/baseline.so"
cc $flags -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/reader.so"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_model_replacements.py "$B/baseline.so" "$B/reader.so"
# Optional: private reference archive supplied separately (read-only).
python3 modern/tools/verify_d1_model_replacements.py "$B/baseline.so" "$B/reader.so" --archive /path/to/private-reference.7z
inkscape docs/research/figures/d1-model-replacements.svg --export-type=png --export-filename="$B/model-replacements.png" --export-width=1120
```

The differential tool uses signed Python unpacking and membership in
a set of valid targets; it checks that all replacement-only variants
pass the previous reader, the new reader matches the oracle, accepted
metadata bytes are identical, rejected metadata is cleared, and all
input bytes are preserved. It exhaustively varies both fixed source
tables in four synthetic shape/capacity cases with boundary values
and single-hop cycle patterns. The reference matrix tests every
physical source slot with -1 and one-past-declared values, as well
as whole-table absence, self references and cycles, on one matching
reference PIG. The archive fingerprint is checked only inside the
process; no private file names, checksums or assets are published.

Executed results: 1351 PIG checks, 85 resource checks, zero failures;
18 integrated groups (12 newly added replacement cases); 4788
synthetic and 347 reference comparisons (5135 total, 876 expected
rejections), archive unchanged. Reference matching installations: 5.
The SVG was rendered and visually inspected. No full private save
matrix, original-game execution, 16-bit compiler or Windows runtime
test performed locally.

## Source identity

Public original source pinned at
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`:
`MAIN/BM.C` blob `07f0c5dc309cbe5afad84d82c0836b707683d99e`,
`MAIN/BMREAD.C` blob `f7273a9c56838545bba463ddcac219e1513ce3bb`,
`MAIN/FIREBALL.C` blob `8dcc41ebacbeb04e8ae41509917326d725779b84`.
Exact line references are in the format document.

Tested baseline source blobs:

```text
8e6ae35c649da5d625a78d2626cd89533cee76b1  modern/core/dms_d1_pig.c
d675023ba486dc74d9b4264449a965341e89f2eb  modern/core/dms_d1_pig.h
efd8f17c04c0a969b6bf9eb6a56b6954daa82f73  modern/core/dms_d1_resources.c
c65451d941401ee7bd4b6ef4cebd394fd022e03b  modern/core/dms_d1_resources.h
```

Tested candidate C sources/headers, Python entrypoints and project
imports, and rendered figure (Git blob IDs, not private-data hashes).
Dependencies were enumerated with `cc -MM` on the compiled C files and
`python3 -X importtime` on both Python entrypoints. Compare the list
against `git ls-tree -r HEAD` or `git hash-object PATH`.

```text
8dc9ddaed840fb7ebb47ea959d0e3cf62c1a406b  docs/research/figures/d1-model-replacements.svg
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
513f1cabf784e615fd192c4de96f608131aa9975  modern/core/dms_d1_object.c
723e0ae3b3829fccd410e947fc02fe262c6b72fa  modern/core/dms_d1_object.h
dbdf425a0ae096ff639b4bbf4a8f17e2c721d1bd  modern/core/dms_d1_pig.c
d675023ba486dc74d9b4264449a965341e89f2eb  modern/core/dms_d1_pig.h
f943751837a0e4d1e6223da076b9a6bbf28d5db6  modern/core/dms_d1_point.c
bb276a99e458bf690c899fe1889279bb28e180ce  modern/core/dms_d1_point.h
4a1febd3e1bac15001561786a122cbb69e871d9d  modern/core/dms_d1_position_policy.c
1dd8393393fe66ebf5c9f8e41214c272f9be6ee3  modern/core/dms_d1_position_policy.h
efd8f17c04c0a969b6bf9eb6a56b6954daa82f73  modern/core/dms_d1_resources.c
c65451d941401ee7bd4b6ef4cebd394fd022e03b  modern/core/dms_d1_resources.h
61e060a2c63eeba330b865fe1643b5ec0b4f2fb6  modern/core/dms_d1_side.c
570bc2f2170f8e093bc6cda9897e06051aec4a6d  modern/core/dms_d1_side.h
36826e1d94c10b9537c82b8767eb7af1eda4e0ab  modern/core/dms_d1_structure.c
6722ec954f1cf685ddb74a725d64dbd445dbffcb  modern/core/dms_d1_structure.h
3aafccc0450a45f7d12e2aeea58e1b00fa5623f6  modern/core/dms_d1_validation.c
bb9c1889e34ab1e76b28f4d6f02d1eae09ffe665  modern/core/dms_d1_validation.h
29b4c4b8ef844d14b31268e1037463eb24e701b3  modern/core/dms_d1_vertices.c
458e0a5e7939a041ffe4422709d2af8750729fe0  modern/core/dms_d1_vertices.h
8aff0c50edbff9662f99ea00f57ee1017d76a648  modern/core/dms_level.c
4fa46968123f8f83b694a16d7b2c0ee3906be90f  modern/core/dms_level.h
858c512c275eec13c2496387fabeda40c051c44e  modern/tests/test_d1_pig.c
168476f5d9c24d01cd0d64957161d70d5eaafced  modern/tests/test_d1_resources.c
08d42bdb7313785ebfacf4f7575e3ff742f9baec  modern/tests/test_d1_structure.c
0c98205299c2cac98ac6680830ecf3ae5ba54776  modern/tools/audit_d1_assets.py
7d4689f406f45c8560410eaa32efef78f23284f6  modern/tools/inspect_d1_layout.py
31292fa6949399b8a8202e252f4cf05681521ec0  modern/tools/inspect_d1_normals.py
e20d492e17897d31280ce268d37c67d123675c18  modern/tools/inspect_d1_object_bitmaps.py
243912762617dcc38fd8e0a63974ffdc30322e86  modern/tools/inspect_d1_polygon_commands.py
4d4212f41f4402e2fd7b27bd66c291349564adf6  modern/tools/inspect_d1_robot_joints.py
b7dc0307c25a39b27b6304e05ee249dfc6d49510  modern/tools/inspect_d1_saved_models.py
996309eef2cd072e5eabaf08bf2cd538c39040c4  modern/tools/inspect_d1_side_textures.py
93eb26f80f0f143f6f0759d41d1a9e1ae9277f20  modern/tools/inspect_d1_side_types.py
7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e  modern/tools/inspect_d1_wall_bitmaps.py
e0890c80207542cca88594a1d027a8535cbc353a  modern/tools/verify_d1_archive_positions.py
042df604a5e6e029c85951cf30950a764df729f8  modern/tools/verify_d1_eclip_basics.py
8b392d80f2f026c6ecc7e2c334c32ff1393ca540  modern/tools/verify_d1_model_replacements.py
f1a71602c5f1db6c3d547aa8f5bee99bab6dd064  modern/tools/verify_d1_points.py
06cd28dd194d27613afaa6b0197061ea48496d71  modern/tools/verify_d1_polygon_commands.py
077b84e2db95c91acd56c2299c613c08adae0143  modern/tools/verify_d1_reactor_state.py
60baaf302c4f2f10204d8599e11c1c8d45d0667a  modern/tools/verify_d1_saved_points.py
98f92aa61a54583715c01f840a00aae101124a50  modern/tools/verify_d1_sound_directory.py
cf2781ed4353891016699f02428be884b7282f54  modern/tools/verify_d1_streaming_positions.py
```
