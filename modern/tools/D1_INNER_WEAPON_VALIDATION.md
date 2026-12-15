# PR #156 — Reproduce inner weapon draw validation

GCC 14.2.0, Python 3.12.16, libarchive 3.7.4, Inkscape 1.4.
The source snapshot was reconstructed from GitHub-backed files
because direct checkout was unavailable, and code/dependency
blob IDs checked against the merged base and proposed commit.
On a regular checkout, use the exact merged #155 baseline:

```sh
set -e
tmp=$(mktemp -d)
base=42991d168487b7470a9853b5d274ff2a3ac7bc2c
mkdir -p "$tmp/old/modern/core" "$tmp/old/modern/tests"
for f in modern/core/dms_d1_pig.c modern/core/dms_d1_pig.h \
         modern/core/dms_d1_resources.c modern/core/dms_d1_resources.h \
         modern/tests/test_d1_pig.c modern/tests/test_d1_resources.c; do
  git show "$base:$f" > "$tmp/old/$f"
done
flags='-std=c89 -pedantic -Wall -Wextra -Werror'
san='-fsanitize=undefined -fno-sanitize-recover=undefined'
for name in old new; do
  src=.
  if [ "$name" = old ]; then src="$tmp/old"; fi
  cc $flags $san "$src/modern/core/dms_d1_pig.c" "$src/modern/tests/test_d1_pig.c" -o "$tmp/$name-pig"
  cc $flags $san "$src/modern/core/dms_d1_resources.c" "$src/modern/tests/test_d1_resources.c" -o "$tmp/$name-resources"
  cc $flags -shared -fPIC "$src/modern/core/dms_d1_pig.c" "$src/modern/core/dms_d1_resources.c" -o "$tmp/$name.so"
  (cd "$tmp" && "./$name-pig" && "./$name-resources")
done
python3 modern/tools/verify_d1_inner_models.py "$tmp/old.so" "$tmp/new.so" \
  --archive /path/to/private-reference.7z
python3 modern/tools/inspect_d1_saved_models.py --self-test
cc $flags \
  modern/core/dms_d1_structure.c modern/core/dms_d1_ai.c modern/core/dms_d1_object.c modern/core/dms_d1_pig.c \
  modern/core/dms_d1_resources.c modern/core/dms_level.c modern/core/dms_d1_geometry.c \
  modern/core/dms_d1_vertices.c modern/core/dms_d1_normal.c modern/core/dms_d1_side.c modern/core/dms_d1_point.c \
  modern/core/dms_d1_position_policy.c modern/core/dms_d1_edit_integrity.c \
  modern/core/dms_d1_validation.c modern/core/dms_d1_effect_timing.c modern/tests/test_d1_structure.c \
  -o "$tmp/structure"
python3 modern/tools/verify_d1_streaming_positions.py "$tmp/structure" --self-test
inkscape docs/research/figures/d1-inner-model-validation.svg --export-type=png \
  --export-filename="$tmp/inner-model.png" --export-width=1120
```

Omit archive for synthetic-only checks. The matching public
reference criteria are documented in the preceding tooling;
no private names, checksums or inputs are included here.
Expected 1282/1297 metadata and 64/85 resource checks, 72
finite synthetic graphs / 55935 synthetic comparisons,
1219 reference object comparisons, 13104 targeted field
mutation comparisons. All agree with the signed-byte/set
oracle composed with #155. 14 new integrated cases, 17
streaming groups and 14 Python self-tests pass. Data unchanged.
The isolated original tuple count is not a complete save
validation, and no original game or local platform build was run.

For the separately rerun #155 regression, reconstruct the
baseline library from merged #154 (48f5339b56ea9b196359cdd6c6c9263286f8d6f8)
using the same two C sources and their two headers, then run
`python3 modern/tools/verify_d1_override.py /path/to/154.so "$tmp/new.so" --archive /path/to/private-reference.7z`.
Expected the same 12230 + 23796 cases as #155. The new inner
test result is separate; the historical #155 accept/reject
matrix is unchanged on this corpus.

Exact baseline blob IDs:
- modern/core/dms_d1_pig.c: 6b0708e62c4ca3822d624f3e84593d39464c5c39
- modern/core/dms_d1_pig.h: ee3dc82f2be660b21e25fb0de4adb492b902dbda
- modern/core/dms_d1_resources.c: fdc87f63773457a646eb3a7aab88ed458b717a29
- modern/core/dms_d1_resources.h: c65451d941401ee7bd4b6ef4cebd394fd022e03b
- modern/tests/test_d1_pig.c: 3f2f84748e54634578e446a030b916ba44663b8c
- modern/tests/test_d1_resources.c: 5ca95f173c0d37a0711ee90e6192736e62ade4c6

Pinned original public source blobs used only as evidence:
- MAIN/OBJECT.C: abecf7abceb472073d56a69375a301185520a731
- MAIN/POLYOBJ.C: 9776ff78dd36a92e6e13c41cad607da45a70ada0
- MAIN/WEAPON.H: 17cb66bd1eab01b16361c766a3af4a3a4a505db7
- MAIN/STATE.C: 49acde87f394f336ab9167b3970d701ad7494204
- MAIN/LASER.C: 4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647

Exact tested current source / dependencies / SVG (C include
dependencies via cc -MM, Python dependencies via
python3 -X importtime, figure visually checked):

- docs/research/figures/d1-inner-model-validation.svg: 3334294bc89c2e3e2e4b4db0c2209ddc50451e38
- modern/core/dms_byte_patch.h: 78ad8999de7032c1faa8c349692cb84c089d2b2f
- modern/core/dms_d1_ai.c: 1808b4abc770a7acede154e79a0f77b748cf1fcd
- modern/core/dms_d1_ai.h: 701fdacfc3ccdabb4ac1b304ecae44b07c3db129
- modern/core/dms_d1_edit_integrity.c: 5f37f45864880e6af72c2f0acbf46e455c4c5a61
- modern/core/dms_d1_edit_integrity.h: ce22397b1eed1c3267fa2e7b628a90596ad639a3
- modern/core/dms_d1_effect_timing.c: 364987bb65f205ab8a1384f712d87abc0b44ae68
- modern/core/dms_d1_effect_timing.h: 93ff3fa77794b521ff944742de8f61b2cb537d71
- modern/core/dms_d1_geometry.c: 8f8fa2f967638428a96cea5e9259f2ca4af7ac53
- modern/core/dms_d1_geometry.h: ee12c7681bc2bca7b884be1bf001a92ef613697d
- modern/core/dms_d1_normal.c: 36888f11c102ce993783cd0e7a4cb501bf38e8b6
- modern/core/dms_d1_normal.h: 497ea039f6d683564cbc0017529518ad6d100f5c
- modern/core/dms_d1_object.c: 513f1cabf784e615fd192c4de96f608131aa9975
- modern/core/dms_d1_object.h: 723e0ae3b3829fccd410e947fc02fe262c6b72fa
- modern/core/dms_d1_pig.c: 8e6ae35c649da5d625a78d2626cd89533cee76b1
- modern/core/dms_d1_pig.h: d675023ba486dc74d9b4264449a965341e89f2eb
- modern/core/dms_d1_point.c: f943751837a0e4d1e6223da076b9a6bbf28d5db6
- modern/core/dms_d1_point.h: bb276a99e458bf690c899fe1889279bb28e180ce
- modern/core/dms_d1_position_policy.c: 4a1febd3e1bac15001561786a122cbb69e871d9d
- modern/core/dms_d1_position_policy.h: 1dd8393393fe66ebf5c9f8e41214c272f9be6ee3
- modern/core/dms_d1_resources.c: efd8f17c04c0a969b6bf9eb6a56b6954daa82f73
- modern/core/dms_d1_resources.h: c65451d941401ee7bd4b6ef4cebd394fd022e03b
- modern/core/dms_d1_side.c: 61e060a2c63eeba330b865fe1643b5ec0b4f2fb6
- modern/core/dms_d1_side.h: 570bc2f2170f8e093bc6cda9897e06051aec4a6d
- modern/core/dms_d1_structure.c: 36826e1d94c10b9537c82b8767eb7af1eda4e0ab
- modern/core/dms_d1_structure.h: 6722ec954f1cf685ddb74a725d64dbd445dbffcb
- modern/core/dms_d1_validation.c: 3aafccc0450a45f7d12e2aeea58e1b00fa5623f6
- modern/core/dms_d1_validation.h: bb9c1889e34ab1e76b28f4d6f02d1eae09ffe665
- modern/core/dms_d1_vertices.c: 29b4c4b8ef844d14b31268e1037463eb24e701b3
- modern/core/dms_d1_vertices.h: 458e0a5e7939a041ffe4422709d2af8750729fe0
- modern/core/dms_level.c: 8aff0c50edbff9662f99ea00f57ee1017d76a648
- modern/core/dms_level.h: 4fa46968123f8f83b694a16d7b2c0ee3906be90f
- modern/tests/test_d1_pig.c: 6a35c6ffbd8f3233f7d8f108287cd780ea8e38d5
- modern/tests/test_d1_resources.c: 168476f5d9c24d01cd0d64957161d70d5eaafced
- modern/tests/test_d1_structure.c: 08d42bdb7313785ebfacf4f7575e3ff742f9baec
- modern/tools/audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- modern/tools/inspect_d1_layout.py: 7d4689f406f45c8560410eaa32efef78f23284f6
- modern/tools/inspect_d1_normals.py: 31292fa6949399b8a8202e252f4cf05681521ec0
- modern/tools/inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- modern/tools/inspect_d1_polygon_commands.py: 243912762617dcc38fd8e0a63974ffdc30322e86
- modern/tools/inspect_d1_robot_joints.py: 4d4212f41f4402e2fd7b27bd66c291349564adf6
- modern/tools/inspect_d1_saved_models.py: b7dc0307c25a39b27b6304e05ee249dfc6d49510
- modern/tools/inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- modern/tools/inspect_d1_side_types.py: 93eb26f80f0f143f6f0759d41d1a9e1ae9277f20
- modern/tools/inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- modern/tools/verify_d1_archive_positions.py: e0890c80207542cca88594a1d027a8535cbc353a
- modern/tools/verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- modern/tools/verify_d1_inner_models.py: 169b3415879a83c4f75bf454e18bfec3c308cc1d
- modern/tools/verify_d1_override.py: fa6c80a7a134c0c219351554722e0e83066c6fb4
- modern/tools/verify_d1_points.py: f1a71602c5f1db6c3d547aa8f5bee99bab6dd064
- modern/tools/verify_d1_polygon_commands.py: 06cd28dd194d27613afaa6b0197061ea48496d71
- modern/tools/verify_d1_reactor_state.py: 077b84e2db95c91acd56c2299c613c08adae0143
- modern/tools/verify_d1_saved_points.py: 60baaf302c4f2f10204d8599e11c1c8d45d0667a
- modern/tools/verify_d1_sound_directory.py: 98f92aa61a54583715c01f840a00aae101124a50
- modern/tools/verify_d1_streaming_positions.py: 53806d17dbd73838ef4b3812ffa01849ac18cbe0

CI checked independently.
