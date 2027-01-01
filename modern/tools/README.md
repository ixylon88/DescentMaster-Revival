# D1 research and reference test tools

These are development-only, read-only diagnostics. Neither a matching header nor a successful probe authorizes edits. Keep original game assets, personal pilots and saves outside the repository. Use copies of private reference inputs; no game executable is run by these tools.

## Python diagnostics

Python 3 is sufficient for extracted files. Direct 7z inventory additionally requires libarchive discoverable by ctypes (on Windows, extract the archive first if unavailable). Run from the repository root.

| Script | Purpose |
|---|---|
| `inspect_d1_layout.py` | DGSS v7 section-length research; explicit or candidate segment count |
| `inspect_d1_level.py` | Independent RDL counts in a HOG |
| `inspect_d1_historical.py` | Explicit Registered v6/v7, Saturn v6 and partial Shareware v5 layout probes |
| `inspect_d1_side_textures.py` | Compare saved texture outliers with the matching loose RDL |
| `inspect_d1_spatial.py` | Measure raw coordinate, plane, triangle and candidate halfspace properties; optionally cross-check C89 collinearity |
| `inspect_d1_normals.py` | Source-derived DOS fixed-point normal and initial plane-distance reference model; compare with exact geometry |
| `audit_d1_assets.py` | Inventory EXEs, PIGs, HOGs, pilots and saves with SHA-256; check HOG directory boundaries |
| `extend_d1_weapons.py` | Compare historical D1 resource files and extend WEAPONS.md reproducibly |
| `verify_d1_side_textures.py` | Batch check of actual C89 geometry helper against matched private save/RDL pairs, including negative texture cases |

### Historical D1 weapon reference supplement

The baseline generator `generate_weapons.py` builds the original five-edition
reference from matching private D1/D2 files and naming lists. The historical
supplement compares additional **D1** releases and keeps the existing D2
tables intact. Run the following with Python 3.13.5 and libarchive (or
equivalently arranged extracted private directories). Replace example
paths with the actual archives; the expected member paths are explicit in
the script. No original assets or decoded BITMAPS text are emitted.

```sh
python modern/tools/extend_d1_weapons.py \
  --shareware /private/shareware.7z \
  --registered /private/registered-1.0-1.4-1.4a.7z \
  --saturn /private/saturn.7z \
  --anniversary /private/anniversary.7z \
  --reference /private/registered-1.5.7z \
  --weapons modern/WEAPONS.md
node modern/tools/render_weapons_text.js
```

To verify the supplement against original inputs without writing, repeat
the Python command with `--check`. To regenerate the baseline and historical
reference together, first run the same Python command **without**
`--weapons` and redirect stdout to a temporary ASCII section file. Pass
that file as `--d1-history-section` to the original baseline generator
alongside its existing required input arguments, then run the text renderer.
The baseline generator rejects overwriting an extended reference without
the explicit historical section.

Verification on 2026-12-12: the supplied private archives for Shareware
1.0-1.4, Registered 1.0/1.4/1.4a, Saturn, Anniversary and Registered 1.5
were opened directly. The source-derived six numeric fields of all 29
configured early Registered declarations and all Shareware declarations
were compared; the complete Saturn 3,450-byte packed table was compared
against Registered 1.5. The five archive hashes were checked unchanged.
The generated section is 5,550 ASCII bytes (Git blob
360174584f4eca3bfe289d0bb28047f8ef51c6d1). The local asset-free regression test for HOG bounds, unused/registered-only
slots, packed metadata bounds and idempotent merge passed (test blob
bf6f3c3977cd48aa1e83dd27400d10629fb96a26). The exact script blob
48a3834c1105f6c115a5ba90d5609b2eb04ea449 and reused audit helper
e019bdead8e20869bb6d9076efa18c9e9ec638ba match the repository.
Levels of the World is a level collection; the inspected archive
contains no PIG or main DESCENT.HOG and adds no independent weapon table.
No early executable behavior or save compatibility was inferred from
resource identity. The earlier D2 baseline tables are retained, not
regenerated from private HAM files in this increment.

### Spatial research

The spatial probe is diagnostic only; it is not an engine-equivalent
geometry validator. Read the
[D1 spatial research notes](../../docs/file-formats/D1_SPATIAL_RESEARCH.md)
before interpreting its findings. For the standalone C89 helper and
independent Python comparisons (Linux host):

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=address,undefined \
  -fno-omit-frame-pointer -no-pie modern/core/dms_d1_spatial.c \
  modern/tests/test_d1_spatial.c -o /tmp/d1-spatial-tests
/tmp/d1-spatial-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_spatial.c -o /tmp/d1-spatial.so
python modern/tools/inspect_d1_spatial.py --self-test \
  --library /tmp/d1-spatial.so /private/levels
```

The tested corpus yields 13 C89 checks, 20,000 generated integer
comparisons, 120,834 triangle comparisons from 17 RDL occurrences
(11 distinct contents), no zero-area candidate triangles and no
coincident segment coordinates. It reports outside-corner findings
rather than rejecting them. The command without `--library` runs
the independent mathematical probe only. Use actual privately
supplied loose RDL files; no private input preparation is needed
beyond the matching-level extraction documented for the other tools.

### Bounded coordinate reader

The standalone reader and its private corpus comparison can be reproduced
on a Linux host:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=address,undefined \
  -fno-omit-frame-pointer -no-pie modern/core/dms_d1_vertices.c \
  modern/tests/test_d1_vertices.c -o /tmp/d1-vertices-tests
/tmp/d1-vertices-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_vertices.c -o /tmp/d1-vertices.so
python modern/tools/verify_d1_vertices.py /tmp/d1-vertices.so /private/levels
```

Use the same matching loose RDLs as in the spatial probe. The test
compares each returned 12-byte coordinate against the original file,
checks stream position and input hashes, and compares cache configurations.
Expected reference result: 26 focused tests, 53,704 exact coordinate
comparisons, 6,709 page loads and 643,152 requested data bytes for the
selected 8-by-8 cache. These are logical read counts, not physical disk
I/O or measured DOS runtime. See the spatial research document.

### Fixed-point normal research

The Python reference model is diagnostic only. It reuses the existing
mine walker and archive inventory and supports loose RDLs, HOGs and an
explicit HOG member of a private 7z archive. Run without private data:

```sh
python modern/tools/inspect_d1_normals.py --self-test
```

The original campaign can be measured using the supplied Registered
installation (replace paths and member name as necessary):

```sh
python modern/tools/audit_d1_assets.py /private/installation.7z
python modern/tools/inspect_d1_normals.py --self-test \
  --archive /private/installation.7z --member DESCENT.HOG
python modern/tools/inspect_d1_normals.py /private/DESCENT.HOG
```

Python 3.13.5 and libarchive 3.7.4 were used for the private run.
The self-test has 15 focused assertions and 120,000 square-root
comparisons. On the documented original HOG, the model reports
30 RDLs, 91,998 side occurrences, 394 different initial threshold
decisions and zero canonical zero-normal results. Original archive
hash unchanged. See the
[spatial research notes](../../docs/file-formats/D1_SPATIAL_RESEARCH.md)
for the exact source blobs, hashes, scope and limitations.
This is not an original executable comparison or a final side-type
validator.

### Portable normal and plane arithmetic

The C89 arithmetic helper is standalone and not yet a production validator.
Compare against the source-derived Python reference model:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=address,undefined \
  -fno-omit-frame-pointer -no-pie modern/core/dms_d1_normal.c \
  modern/tests/test_d1_normal.c -o /tmp/d1-normal-tests
/tmp/d1-normal-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_normal.c -o /tmp/d1-normal-model.so
python modern/tools/verify_d1_normals.py /tmp/d1-normal-model.so --self-test
python modern/tools/verify_d1_normals.py /tmp/d1-normal-model.so --self-test \
  --archive /private/installation.7z --member DESCENT.HOG
```

The focused suite has 20 checks on 32-bit-long hosts and 21 on wider-long
hosts. Generated comparisons cover 20,000 normals and 40,000 plane distances.
The documented campaign archive adds 91,998 comparisons of each kind.
The Python reference is source-derived, not output from the original
DOS executable. See the spatial research document for the precise limits.

### Final side selection research and historical Windows VM tests

The Python side-type model reuses the existing normal and archive
diagnostics. It compares both published GAMESEG.C normal storage
profiles, including de-triangulation. No assumption is made about
which profile the released DOS executable uses.

```sh
python modern/tools/inspect_d1_side_types.py --self-test
python modern/tools/inspect_d1_side_types.py --self-test \
  --archive /private/installation.7z --member DESCENT.HOG
```

The original 30-level HOG produces 91,998 side decisions per profile.
Ten synthetic checks cover both diagonals, orientation, the tolerance,
de-triangulation and a profile-dependent result. See the spatial research
notes for exact counts, SHA-256 and modeled limitations.

The legacy workflow additionally publishes the existing Open Watcom
console test executables in the separate artifact
`DescentSaveEditor-Legacy-D1-CoreTests-x86`. Extract this ZIP into a
writable directory in a Windows XP or Windows 95 VM; start a command
prompt there and run the following individually (no game data needed):

```bat
dms-d1-normal-tests.exe
dms-d1-vertices-tests.exe
dms-d1-spatial-tests.exe
```

Expected summaries: 20, 26 and 13 checks respectively, zero failures.
The vertex reader test creates and closes a temporary synthetic file.
Report the Windows version, BUILD-INFO.txt, each output and any startup
or runtime error. These are the existing generic Watcom NT console
builds, not separately certified Win95 executables; actual Windows 95
and XP runtime compatibility needs testing. The original DOS engine
is not executed by these tests. The modern MSVC build is not the
recommended binary for old Windows.

Examples (paths and counts are illustrative):

```sh
python modern/tools/inspect_d1_layout.py --self-test
python modern/tools/inspect_d1_layout.py --segments 285 /private/SAVE.SG0
python modern/tools/inspect_d1_level.py /private/DESCENT.HOG level01.rdl
python modern/tools/inspect_d1_historical.py --self-test
python modern/tools/inspect_d1_historical.py --profile saturn-v6 --segments 285 /private/SAVE.SG0
python modern/tools/inspect_d1_side_textures.py /private/SAVE.SG0 /private/LEVEL01.RDL --textures 584
python modern/tools/audit_d1_assets.py /private/game-directory
python modern/tools/audit_d1_assets.py --bad-hogs-only /private/Anniversary.7z /private/LevelsOfTheWorld.7z
```

The archive audit exits 0 for no HOG directory errors, 1 if any HOG is rejected, 2 for an input/read failure. It does not validate embedded level contents. Outputs may contain private filenames; do not commit raw output. The historical probe returns 2 for a partial Shareware result, not a success. Use independently resolved levels rather than choosing a level by matching file length.

For the geometry batch test, prepare private directories containing anonymized copies with matching stems (e.g. `01.sg` and `01.rdl`). Supply the actual texture count from the associated PIG. This Linux-host command compiles the same C89 helper used by the editor tests:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_geometry.c modern/core/dms_d1_ai.c -o /tmp/d1-geometry.so
python modern/tools/verify_d1_side_textures.py /tmp/d1-geometry.so /private/saves /private/levels --textures 584
```

The batch harness checks every side, all reciprocal internal connections and active AI path transitions, compares outliers against original level records, rejects two boundary-texture mutations per sample and one deliberately broken return link in a temporary RDL copy, and checks that the input hashes remain unchanged. It expects unchanged wall indices and original outlier values for this reference corpus; it is not a general save validator.

## Compiled C89 tests

The test programs in `modern/tests` and their build invocations in `modern/Build-Win32.ps1`, `modern/Build-LegacyWin32.ps1` and `.github/workflows/modern-win32.yml` are the canonical maintained tests. The workflow contains the exact strict host C89 compiler commands. No argument means run the synthetic fixtures for each executable.

Private positive-reference diagnostics (replace the example paths and segment count):

```text
dms-level-tests.exe DESCENT.HOG level01.rdl
dms-d1-structure-tests.exe --check SAVE.SG0 285
dms-d1-object-tests.exe --check-objects SAVE.SG0
dms-d1-pig-tests.exe DESCENT.PIG
dms-d1-structure-tests.exe --check-resources SAVE.SG0 285 DESCENT.PIG
dms-d1-structure-tests.exe --check-geometry SAVE.SG0 DESCENT.PIG DESCENT.HOG LEVEL01.RDL
dms-d1-structure-tests.exe --check-geometry SAVE.SG0 DESCENT.PIG LEVEL01.RDL
```

The focused AI, object, PIG, resource and geometry tests are also individually runnable. For a sanitizer host run, add `-fsanitize=address,undefined -fno-omit-frame-pointer` to the corresponding C89 compile/link command. The tests do not themselves establish the correct mission or installation identity.

## Research records and reproducibility limits

See [D1 Registered validation](../../docs/file-formats/D1_REGISTERED_VALIDATION.md), [historical formats](../../docs/file-formats/D1_HISTORICAL_FORMATS.md), [PIG metadata](../../docs/file-formats/D1_PIG_METADATA.md), and [segment geometry](../../docs/file-formats/D1_SEGMENT_GEOMETRY.md) for exact observed layouts, test scopes and remaining limitations.

The archive audit consolidates the earlier local archive/inventory scripts and temporary libarchive listing utility; the geometry batch harness replaces the local corpus-specific geometry script with explicit paths. The earlier interactive one-off mutation commands and private sample-preparation commands were not all preserved verbatim. Their observed results are documented; the checked-in synthetic tests and diagnostic modes cover the maintained rules. Do not describe those historical ad-hoc runs as fully reproducible until corresponding batch scripts are checked in and tested. Keep future reusable analysis and test scripts here with usage notes and avoid machine-specific paths.

Verification on 2026-12-11: both new Python scripts compile; archive audit reproduced the same three malformed HOG files in both supplied collections; the geometry batch reproduced 17 pairs, 40,278 sides, 34 negative checks and 16 original outliers. No original game data is included.

### Handoff audit (2026-12-11)

For the retained current-chat working files, compare local `git hash-object FILE` with the Git blob SHA at the PR head. The audit confirmed 16 distinct maintained source/test/tool files byte-identical: four Python tools (archive audit, historical probe, side-texture comparison and batch verification), and the C source, header and focused test for each of the object, PIG, resource and geometry helpers. Earlier superseded local inventory/listing utilities and geometry probes are covered by the documented replacements, not verbatim copies. Older chat-local workspaces were not accessible; complete historical script coverage is not established.

The archive audit was rerun with Python 3.13.5 and libarchive 3.7.4; the current host compiler reports GCC 14.2.0 (Debian 14.2.0-19). Both disc-derived archive copies report the same three HOG directory errors. Follow [AGENTS.md](../../AGENTS.md) for future handoffs.


### Topology increment

The existing geometry batch command now reports directed internal links
and rejects one length-preserving broken connection per sample. The
17 reference pairs produced 17,528 directed links, 17 rejected broken
links, 40,278 sides, 34 negative texture checks and 16 original outliers.
The updated focused C89 test reports 25 checks. Both modified Python
scripts passed compilation; the modified C source, focused test and
both Python scripts match the locally tested Git blobs listed in the
segment-geometry document. The shared-library command above now includes the AI helper.


### AI path and integrated private reference tests

The same batch script now checks all active AI path transitions and
mutates one in-range nonadjacent step in each sample with a usable path.
The geometry helper and AI helper are both required. With `--pig`,
also build/link the full currently implemented geometry-aware save
validator (explicit source list, Linux host):

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_structure.c modern/core/dms_d1_ai.c \
  modern/core/dms_d1_object.c modern/core/dms_d1_pig.c \
  modern/core/dms_d1_resources.c modern/core/dms_level.c \
  modern/core/dms_d1_geometry.c modern/core/dms_d1_vertices.c \
  modern/core/dms_d1_normal.c modern/core/dms_d1_side.c \
  modern/core/dms_d1_point.c -o /tmp/d1-full.so
python modern/tools/verify_d1_side_textures.py /tmp/d1-full.so \
  /private/saves /private/levels --textures 584 --pig /private/DESCENT.PIG
```

The full mode checks the actual consumed file length, verifies the PIG
hash as well as save/level hashes, and invokes the complete parser
again on temporary copies with disconnected AI transitions. Expected
current corpus result: 52 allocated paths, 173 required transitions
(57 same-segment), ten rejected AI mutations at both helper and
integrated levels. The original #70 run had 15/17 integrated originals pass. The Sechrist and
Observatory fuel-center failures (#69) are resolved in the subsequent
center-validation increment documented below. Without `--pig`, the focused geometry/AI batch passes all
17 pairs. The 37 AI and 33 geometry synthetic checks pass strict C89
and both sanitizers. No new standalone ad-hoc test script was needed.

Local Git blob IDs for changed sources and scripts:
- `dms_d1_ai.c`: db3224ad990f808ef741aaa2d6414e5c579fdac1
- `dms_d1_ai.h`: 85e252fdbab9ed28cf40086b507d67e90b04d3b0
- `dms_d1_geometry.c`: 403d144c5ae6782d4e6c992767992ecbb5b8776b
- `dms_d1_geometry.h`: 63c911e26983dcb52ba424f5965663fc3bf54b25
- `dms_d1_structure.c`: 1e1745ad5cda1795381f2c1b96a826ab876117e8
- `dms_d1_structure.h`: c37f853ca7d3fd37c385d6805c8e3168861c528f
- `test_d1_ai.c`: 27939491bc9115312b88412238ba578558d50d78
- `test_d1_geometry.c`: d5748519d9cc90a04dc68f3113c41a65feaa0e85
- `verify_d1_side_textures.py`: d0904dbfd6d8844c61761df5578b9b620acdff34

The existing `inspect_d1_side_textures.py` was used unchanged
(349343263ed7888855e7c4336373aa4cfc1177d6). Python compilation passed.
Full-mode evidence was obtained with GCC 14.2.0 strict C89 (not with
sanitizers); focused tests were run with ASan/UBSan separately.


### Original robot-center and station regression tests

The same full shared-library build and batch command above now also
compares the original RDL matcen records and verifies the independent
station activation order through the integrated C89 parser. It prints
the three historical field discrepancies, and mutates the first
available robot-center segment/station indices and station type/segment
in temporary save copies, using only in-range values. Expected reference
corpus result: 17/17 integrated originals, 0 failures, ten AI mutations,
44 center mutations rejected, three original matcen discrepancies,
and all earlier geometry/texture/path totals unchanged. The full batch
exits 0 on this corpus. The current focused geometry and level suites
report 36 and 88 checks respectively. Both use the existing C89 build
commands; run with ASan/UBSan as described above.

The earlier temporary RDL field-inspection command is now represented
by the independently implemented compare_original_centers function in
verify_d1_side_textures.py. No separate one-off diagnostic remains
necessary for reproducing these three findings. The seven changed
code/test/tool Git blobs are recorded in the segment-geometry document.

### Released DOS normal-storage profile

Python 3.13.5 and GNU objdump 2.44 were used. The optional archive mode
reuses libarchive and audit_d1_assets.py. Use the separately obtained
fingerprint-matched Registered 1.5 executable or its private 7z archive:

```sh
python modern/tools/inspect_d1_normal_profile.py --self-test
python modern/tools/inspect_d1_normal_profile.py /private/DESCENTR.EXE
python modern/tools/inspect_d1_normal_profile.py /private/INSTALLATION.7z --member DESCENTR.EXE
```

Use `--objdump PATH` if the GNU x86 disassembler is not on PATH. Expected
reference result: stored normals, 80-byte sides, 520-byte segments,
three targeted instruction ranges, unchanged input hash. The temporary
code object is deleted automatically. The tool refuses other executable
hashes; no general LE format support or runtime execution is claimed.
See [binary confirmation](../../docs/file-formats/D1_SPATIAL_RESEARCH.md).


### Portable stored-normal side construction

Standalone local focused test and Python cross-check (GCC 14.2.0,
Python 3.13.5; no original assets required for the synthetic tests):

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_normal.c modern/core/dms_d1_side.c \
  modern/tests/test_d1_side.c -o /tmp/dms-d1-side-tests
/tmp/dms-d1-side-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC -O2 \
  modern/core/dms_d1_normal.c modern/core/dms_d1_side.c -o /tmp/dms-d1-side.so
python modern/tools/verify_d1_sides.py /tmp/dms-d1-side.so --self-test
python modern/tools/verify_d1_sides.py /tmp/dms-d1-side.so \
  --archive /private/INSTALLATION.7z --member DESCENT.HOG
```

The tool also accepts loose RDL/HOG inputs after the library argument.
Expected: 15 focused checks, 40,000 generated comparisons, and for the
documented Registered HOG 91,998 matching sides across 30 levels.
All archive inputs remain read-only. Archive mode requires libarchive;
use extracted files otherwise. The legacy core-test package now includes
dms-d1-side-tests.exe. No original game execution or full validator test.


### Radius-zero center mask

GCC 14.2.0 and Python 3.13.5, using the existing side and normal helpers:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_normal.c modern/core/dms_d1_side.c \
  modern/core/dms_d1_point.c modern/tests/test_d1_point.c -o /tmp/dmr-point-tests
/tmp/dmr-point-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -O2 -shared -fPIC \
  modern/core/dms_d1_normal.c modern/core/dms_d1_side.c \
  modern/core/dms_d1_point.c -o /tmp/dmr-point.so
python -m py_compile modern/tools/verify_d1_points.py
python modern/tools/verify_d1_points.py /tmp/dmr-point.so \
  --self-test --archive /private/INSTALLATION.7z --member DESCENT.HOG

```

The synthetic-only run uses --self-test without --archive/--member.
Loose RDL/HOG inputs are also accepted after the library argument.
Expected campaign results: 17 focused checks, 40,000 generated face
queries, 45,999 segment queries; all comparisons match. The 25 outside
vertex-zero probes are diagnostic only. Input hashes unchanged.
Legacy core-test package adds dms-d1-point-tests.exe. No game execution.


### Saved object and active AI center diagnostics

Use GCC 14.2.0 and Python 3.13.5; for 7z input the existing libarchive
helper is required. The tool reads files and archives locally and does
not extract or overwrite originals. Compile the same point library as
above, then run:

```sh
python modern/tools/verify_d1_saved_points.py /tmp/dmr-point.so --self-test
python modern/tools/verify_d1_saved_points.py /tmp/dmr-point.so \
  --pair /private/SAVE.SG0 /private/LEVEL.RDL \
  --pair '/private/SAVES.zip::member/SAVE.SG1' '/private/DESCENT.HOG::level02.rdl' \
  --pair '/private/INSTALL.7z::SAVE.SG2' '/private/INSTALL.7z::MISSION.HOG::level.rdl'
```

Pass each save with its independently identified matching RDL; archive
members use exact names, HOG RDL entries are case-insensitive. Check
mission field/current level and the actual MSN entry before pairing;
no count-based guessing. The ten reference occurrences are listed in
D1_SPATIAL_RESEARCH.md, without personal filenames. The local command
used the earlier private archives directly via these pair arguments.
Expected synthetic result: seven record checks passed. The reference
run yielded 922 live objects, 103 active AI pool entries and 16
in-memory outside mutations, no original outside masks. Nonzero masks
are observations, not rejection; the tool does not validate every
field or establish original runtime equivalence. The whole-level
Python model is not the bounded production C89 reader.


### Streaming C89 position diagnostics

Build the existing structure test CLI (strict C89 host):

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  modern/core/dms_d1_structure.c modern/core/dms_d1_ai.c \
  modern/core/dms_d1_object.c modern/core/dms_d1_pig.c \
  modern/core/dms_d1_resources.c modern/core/dms_level.c \
  modern/core/dms_d1_geometry.c modern/core/dms_d1_vertices.c \
  modern/core/dms_d1_normal.c modern/core/dms_d1_side.c \
  modern/core/dms_d1_point.c modern/core/dms_d1_position_policy.c \
  modern/core/dms_d1_edit_integrity.c modern/core/dms_d1_validation.c \
  modern/tests/test_d1_structure.c \
  -o /tmp/dms-d1-structure-tests
python modern/tools/verify_d1_streaming_positions.py /tmp/dms-d1-structure-tests --self-test

```

Use the same binary directly with a correctly matched resource set:

```text
dms-d1-structure-tests.exe --check-positions SAVE.SG0 DESCENT.PIG DESCENT.HOG level01.rdl
dms-d1-structure-tests.exe --check-positions SAVE.SG0 DESCENT.PIG LEVEL01.RDL
```

The report includes objects/AI counts, outside counts and the first
outside coordinate byte offset and mask for each kind. Exit 0 means
structural checks and calculations succeeded, not that every center
was inside; any nonzero exit invalidates the position report. No write
permission. For the private batch, compile the point shared library
above, then use:

```sh
python modern/tools/verify_d1_streaming_positions.py /tmp/dms-d1-structure-tests \
  --model-library /tmp/dmr-point.so --pig /private/DESCENT.PIG \
  --pair /private/SAVE.SG0 '/private/DESCENT.HOG::level01.rdl'

```

Repeat --pair for independently identified save/level pairs, with a
matching PIG for the entire invocation. The batch compares model counts
and exact EOF and verifies original/temporary copy hashes. Archive
specifiers are the same as the saved-point diagnostics. The synthetic
fixtures are generated locally and not game-valid gameplay examples.

Actual local fixture/model check (using the previously built point
library, not the new full structure executable):

```sh
cd modern/tools
python -m py_compile verify_d1_streaming_positions.py
python - <<'PY'
from verify_d1_streaming_positions import fixture, U
from verify_d1_saved_points import records, inspect
from verify_d1_points import load
from inspect_d1_layout import probe
from inspect_d1_normals import hog_levels
from pathlib import Path
import struct
s,p,r,h,o,a = fixture()
assert probe(s,1) == [1]
assert list(hog_levels(h)) == [('LEVEL01.RDL',r)]
assert len(list(records(s,1))) == 4
lib = load(Path('/tmp/dmr-point.so'))
print(inspect(lib,s,r))
t = bytearray(s)
struct.pack_into('<i',t,o,U+251)
struct.pack_into('<i',t,a,U+251)
print(inspect(lib,t,r))
assert len(p) == 69140
PY
```

Expected fixture result: two objects/two AI points, zero outside;
mutated fixture: one outside in each category. Full integration
self-test and private batch are pending until actually run.


### All campaign corner masks and alternative candidates

Use the same compiled point library as for #89. Python 3.13.5 and GCC
14.2.0 were used. The command is read-only:

```sh
python modern/tools/inspect_d1_corner_masks.py /tmp/dmr-point.so --self-test
python modern/tools/inspect_d1_corner_masks.py /tmp/dmr-point.so /private/DESCENT.HOG
```

Expected campaign result: 30 RDLs, 122664 corner occurrences, 326
outside, 315 accepting neighbors, 3 other incident candidates,
8 with no candidate; 329 violated sides. The HOG hash is recorded
in D1_SPATIAL_RESEARCH.md. All declared masks and positive alternative
masks are checked in C89; exact-plane comparison uses Python integer
arithmetic and is diagnostic only. Five focused assertions in CI.

The Linux CI job publishes DescentSaveEditor-Linux-D1-Diagnostics
for seven days, containing only dms-d1-structure-tests,
dms-d1-point.so, dms-d1-build-commit.txt and dms-d1-sha256sums.txt.
Use the artifact matching the checked-out source/test revision;
for a PR the recorded SHA may be the synthetic merge commit. Verify
checksums and executable compatibility before running locally:

```sh
cd /path/to/extracted/artifact
sha256sum -c dms-d1-sha256sums.txt
chmod +x dms-d1-structure-tests
cat dms-d1-build-commit.txt
```

Then invoke verify_d1_streaming_positions.py with that executable
and model library as described above. Never supply private inputs to
public CI. The artifact build runs only on the existing CI triggers.


### Expanded private installation archive

The archive-oriented harness reads 7z members with the existing libarchive
helper, inventories pilot/save headers and tests explicitly selected v7
installations. Python 3.13.5 was used. The CI CLI is the verified artifact
binary described above. Example (replace private archive paths):

```sh
python modern/tools/verify_d1_archive_positions.py --self-test \
  --archive /private/INSTALLATIONS.7z --description-member info.txt \
  --root Descent-14 --root Descent-14a --root Descent-15 \
  --root DescentAnniversary-14a --fallback Descent-LevelsOfTheWorld \
  --special /private/SPECIAL-SAVES.7z --special-root Descent-15 \
  --executable /path/to/artifact/dms-d1-structure-tests

```

The roots identify the reference installations from the supplied description;
`--special-root` is an explicit resource pairing, not edition detection.
The optional description is displayed locally; omit it for aggregate-only
output. Never upload private archive inputs or local logs to CI. The
custom mission parser intentionally supports positive level indices in
the supplied subset, not arbitrary mission syntax or custom secret levels.
It refuses malformed HOG directories and duplicate matching entries.
The harness uses the existing integrated CLI and independent record
extraction to check counts, exact EOF and 35 coordinate-only mutations.
Expected reference result: 21 successful originals, 1797 objects,
291 AI points, zero original outside counts, 21 object mutations,
14 AI mutations. Nonzero exit means incomplete processing or a diagnostic
failure; a reported nonzero position mask is not itself a rejection.
The input archive SHA-256 values and binary identity are in the spatial
research document. No private filenames, pilots or game assets belong
in the repository.

### Optional bounded alternative-segment lookup

Compile the structure test CLI as in the streaming diagnostics section.
The old --check-positions mode retains its original output and does
not search for alternatives. The new mode is read-only:

```text
dms-d1-structure-tests.exe --locate-positions SAVE.SG0 DESCENT.PIG DESCENT.HOG level01.rdl
```

The third output line counts alternative and unmatched occurrences for
objects and active AI points, and reports the first alternative's
coordinate offset and segment index for each. Counts partition outside
observations; zero outside means no alternative search. Failure clears
both reports, so check the exit status first. An accepting alternative
is not a relocation instruction or a write authorization.

The existing test_d1_point.c now includes 14 bounded-search cases.
The existing verify_d1_streaming_positions.py --self-test adds seven
three-cube integration cases. Run both using the previous documented
strict C89 build commands; the Linux CI already invokes both suites.
The code head CI passed both suites. Local focused build used
GCC 14.2.0 with the previous, checksum-verified CI point library
as the link dependency (not a full sanitizer rebuild):

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_point.c modern/tests/test_d1_point.c \
  /path/to/previous/dms-d1-point.so \
  -Wl,-rpath,/path/to/previous -o /tmp/point-tests
/tmp/point-tests
```

Expected 31 checks, zero failures. For the full validator, use the
new verified Linux artifact (IDs/checksums in the spatial research
document). Repeat the expanded private archive command above with
its executable and append `--locate`. Actual: all 21 originals
accepted, no alternatives or unmatched originals; all 35 coordinate
mutations unmatched, original hashes unchanged. Python compilation
and eight mapping assertions passed. Positive alternatives are tested
in the synthetic three-cube fixture.


### Spatial prerequisite policy (read-only)

Local GCC 14.2.0 strict C89 focused check:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_position_policy.c modern/tests/test_d1_position_policy.c \
  -o /tmp/dms-d1-position-policy-tests
/tmp/dms-d1-position-policy-tests

```

Expected: 32 checks, zero failures. Build the complete structure test CLI
using the updated command above, then run:

```text
dms-d1-structure-tests.exe --assess-positions SAVE.SG0 DESCENT.PIG DESCENT.HOG level01.rdl
```

The extra line is position_decision=0 unavailable, 1 accepted,
2 hold alternative or 3 hold unmatched. Exit 0 = accepted spatial
prerequisite, 1 = unavailable, 3 = either hold. No full write permission.
Old CLI modes and return codes unchanged. The integrated fixture
suite runs the same seven lookup cases with the additional assessment
mode. For private archives use the existing explicit-root invocation
of verify_d1_archive_positions.py with --assess (implies --locate),
using a new matching diagnostic artifact. Expected for the #92/#93
corpus: 21 accepted prerequisites and 35 coordinate mutation holds;
these are expected values until the new CLI is actually run. Keep all
private inputs local. No game execution or production writer change.


### Independent D1 edit integrity

Focused local command (GCC 14.2.0):

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_edit_integrity.c modern/tests/test_d1_edit_integrity.c \
  -o /tmp/dms-d1-edit-integrity-tests
/tmp/dms-d1-edit-integrity-tests

```

Expected: 38 checks, zero failures. The existing save-field test
suite now also links the independent D1 verifier:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  modern/core/dms_probe.c modern/core/dms_format.c \
  modern/core/dms_fields.c modern/core/dms_fixed16.c \
  modern/core/dms_d1_edit_integrity.c modern/tests/test_fields.c \
  -o /tmp/dms-fields-tests
/tmp/dms-fields-tests

```

The six planner/extension stages use separate raw intents, a
synthetic source file and temporary staged streams. This latter
command is configured in CI but has not been executed locally in
this increment. Windows/legacy test builds include the new
standalone executable. This verifies fixed-length in-level DGSS
v7 edits only; no production write gate or full save validation.

### Private edited-copy matrix (Linux host)

The strict-C89 focused verifier and the existing cross-planner fixture
suite passed in #95 CI. To reproduce the separate private test encoder
matrix, build the integrity shared library with the local compiler:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_edit_integrity.c -o /tmp/d1-integrity.so
python -m py_compile modern/tools/verify_d1_archive_edits.py
python modern/tools/verify_d1_archive_edits.py /tmp/d1-integrity.so \
  /path/to/verified/dms-d1-structure-tests \
  --archive /private/variants.7z --root INSTALLATION_ROOT \
  --fallback CUSTOM_COLLECTION_ROOT --special /private/special.7z \
  --special-root MATCHING_INSTALLATION_ROOT
```

Repeat --root for the same explicitly chosen v7 installation roots as
the archive-position harness. Omit optional arguments if not needed.
Use the checksum-verified #95 artifact or a matching complete build.
Requires Python 3.13.5 on the tested Linux host, native ctypes ABI and
libarchive for 7z. Expected for the supplied corpus: 21 original
assessments, 168 accepted copies (21 no-op, 147 edited), 21 omitted-plan
rejections and 63 bad-output rejections; original hashes unchanged.
The helper encodes an independent test plan, not the production
planner, and repeats the existing C89 spatial/structural checks.
It creates only temporary copies and never activates an edited save.
No original-game runtime or full semantic safety assertion.


### Common candidate/plan/staged review

Local GCC 14.2.0 strict C89 orchestration tests:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_validation.c modern/core/dms_d1_position_policy.c \
  modern/core/dms_d1_edit_integrity.c modern/tests/test_d1_validation.c \
  -o /tmp/dms-d1-validation-tests
/tmp/dms-d1-validation-tests

```

Actual local result: 29 checks, zero failures. The location parser is
stubbed; the byte verifier and spatial decision are real. For actual
parser integration, build the updated structure CLI (see above) and
run the existing streaming fixture self-test. Ten new review scenarios
are configured in that suite. The read-only CLI commands are:

```text
dms-d1-structure-tests.exe --validate-candidate SAVE.SG0 DESCENT.PIG DESCENT.HOG level01.rdl
dms-d1-structure-tests.exe --review-lives ORIGINAL.SG0 STAGED.SG0 DESCENT.PIG DESCENT.HOG 3 level01.rdl
```

The second command constructs a test-only lives plan, does not write
any file, and reviews an independently supplied actual staged copy.
For loose RDL omit the final entry name. Exit 3 = INCOMPLETE, exit
1 = failure/hold, exit 2 = command input error. The common candidate
report shows pending=3 for identity and semantics; never interpret
it as permission to write. The review report distinguishes source,
plan, output, and staged failures. Caller must keep inputs stable
and ensure distinct files. Full new CLI CI and private rerun pending.


### In-level settings index checks

Python 3.13.5 local inventory (read only):

```sh
python -m py_compile modern/tools/verify_d1_settings.py
python modern/tools/verify_d1_settings.py --archive /private/variants.7z \
  --special /private/special.7z

```

Actual: 21 v7 occurrences; distributions and original SHA-256 values
in D1_REGISTERED_VALIDATION.md. The same helper can check the updated
structure CLI with the explicit resource roots used by the archive
position batch:

```sh
python modern/tools/verify_d1_settings.py --archive /private/variants.7z \
  --root INSTALLATION_ROOT --fallback CUSTOM_COLLECTION_ROOT \
  --special /private/special.7z --special-root MATCHING_INSTALLATION_ROOT \
  --executable /path/to/new/dms-d1-structure-tests

```

Repeat --root for all selected installation roots. The expected matrix
is 21 original successes, 42 boundary copies and 147 settings failures
(42 primary, 42 secondary, 63 difficulty), exact section and cleared
position reports. This mutation matrix is pending the new build, not a
reported test result yet. Only isolated temporary working files are
changed; archive hashes are checked. No gameplay or write authorization.


### In-level player identity and level consistency

Python 3.13.5 read-only inventory:

```sh
python -m py_compile modern/tools/verify_d1_player_identity.py
python modern/tools/verify_d1_player_identity.py --archive /private/variants.7z \
  --special /private/special.7z

```

Actual inventory: 21 in-level v7 occurrences with consistent signed
level and local player object identity; 20 connection bytes zero, one
3. Original archive hashes unchanged. For the integrated mutation
matrix use the new matching structure CLI and explicit resource roots
(as in the settings/position harness):

```sh
python modern/tools/verify_d1_player_identity.py --archive /private/variants.7z \
  --root INSTALLATION_ROOT --fallback CUSTOM_COLLECTION_ROOT \
  --special /private/special.7z --special-root MATCHING_INSTALLATION_ROOT \
  --executable /path/to/new/dms-d1-structure-tests

```

Repeat --root as needed. Expected: 21 originals, 21 connection-byte
copies, 105 expected reference failures (42 level, 42 ID, 21 player
object range), exact consumed offsets and zeroed partial reports.
This new matrix awaits the updated C89 binary. The #97 settings
matrix has now actually passed using its checksum-verified artifact:
21 originals, 42 boundary copies, 147 expected rejections. No private
inputs or logs committed, no original-game runtime or write permission.


### Active D1 effect timing

Local GCC 14.2.0 / Python 3.13.5 on Linux:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_effect_timing.c modern/tests/test_d1_effect_timing.c \
  -o /tmp/dms-d1-effect-timing-tests
/tmp/dms-d1-effect-timing-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_effect_timing.c -o /tmp/dms-d1-effect-timing.so
python modern/tools/verify_d1_effect_timing.py /tmp/dms-d1-effect-timing.so \
  --self-test --archive /private/variants.7z --archive /private/special.7z

```

25 focused checks, 10338 comparisons and 42 matching private effect
states passed. Add modern/core/dms_d1_effect_timing.c to the earlier
orchestration and full structure CLI build commands; local orchestration
result 39/39 with the parser stubbed. Candidate code 4 is an arithmetic
risk hold (not a corruption verdict). The private helper uses stable
temporary input streams; no original-game run or complete validation.


### Active reactor references and countdown arithmetic

Python 3.13.5, explicit roots as in the earlier private archive batch:

```sh
python -m py_compile modern/tools/verify_d1_reactor_state.py
python modern/tools/verify_d1_reactor_state.py --archive /private/variants.7z \
  --root INSTALLATION_ROOT --fallback CUSTOM_COLLECTION_ROOT \
  --special /private/special.7z --special-root MATCHING_INSTALLATION_ROOT

```

Repeat --root for each installation. The inventory uses the matching
RDL segment count, not a guessed save layout. Append `--executable
/path/to/verified/dms-d1-structure-tests --baseline-only` for the
read-only original location/common-candidate rerun. Actual #99
artifact result: all 21 originals INCOMPLETE, no timing hold, 332
structure tests. To test the new reactor rules, omit --baseline-only
and use a new matching binary. Expected: 21 originals, 63 accepted
countdown copies, 42 countdown failures, 42 inactive-target copies,
21 active-target failures. This new matrix and the 11 added synthetic
integration cases are pending execution. The extreme boundary
mutations test only the added expression/reference rules, not safe
original-game play. No private inputs or logs committed.


### Resource-defined boss state

Python 3.13.5, same explicit resource roots as reactor matrix:

```sh
python -m py_compile modern/tools/verify_d1_boss_state.py
python modern/tools/verify_d1_boss_state.py --archive /private/variants.7z \
  --root INSTALLATION_ROOT --fallback CUSTOM_COLLECTION_ROOT \
  --special /private/special.7z --special-root MATCHING_INSTALLATION_ROOT

```

Repeat --root for all chosen installations. Actual inventory: 21
originals, one active super boss, no active boss death sequence.
Append `--executable /path/to/new/dms-d1-structure-tests` for the new
private mutation matrix (expected 103 accepted and two rejected
mutations, not yet executed). The regular C89 PIG metadata fixture
and streaming fixture self-test now cover the boss byte and the
resource-gated arithmetic. These test outcomes do not establish
safe original-game play for mutated times. The #100 reactor matrix
has actually passed with its verified CI artifact: 21 originals,
105 accepted copies, 63 expected rejections. See the validation
document for artifact checksums and source evidence.


### Active AI transition and gun-state indices

Python 3.13.5, same explicit resource roots as the reactor and boss
matrices:

```sh
python -m py_compile modern/tools/verify_d1_ai_indices.py
python modern/tools/verify_d1_ai_indices.py --archive /private/variants.7z \
  --root INSTALLATION_ROOT --fallback CUSTOM_COLLECTION_ROOT \
  --special /private/special.7z --special-root MATCHING_INSTALLATION_ROOT

```

Repeat --root as needed. Actual inventory: 21 originals, 918 active
AI records, all 3672 field observations within new limits. Append
`--executable /path/to/new/dms-d1-structure-tests` to verify the new
private mutations (84 expected boundary successes, 168 expected
rejections; pending new build). The existing C89 test_d1_ai suite
and streaming self-test add focused and 13 integrated cases.
Boundary gun index 9 tests physical local array bounds only; not
a promise that the actual robot can fire from gun 9. No runtime game
claim. The previous #101 boss matrix actually passed using the
verified artifact: 21 originals, 103 accepted and two rejected
mutations, 332 structure checks. See validation document for hashes.


### D1 robot gun and joint metadata inventory (#103)

Python 3.13.5; no third-party packages. The diagnostic reads a separately
supplied packed DOS Registered PIG, checks relevant fixed table boundaries
and reports aggregate counts and findings, not a write authorization.
```sh
python modern/tools/inspect_d1_robot_joints.py --self-test
python modern/tools/inspect_d1_robot_joints.py /private/DESCENT.PIG
```
Eight synthetic unittest cases passed locally, including after the
archive-mode addition. Tested script Git blob:
`78aa543d5983a512df52d7a9a8a6b2d856b05373`.
Use the existing libarchive-backed reader for private 7z archives:
```sh
python modern/tools/inspect_d1_robot_joints.py --archive /private/INSTALLATIONS.7z
```
This selects only the known Registered reference by SHA-256, counts all
PIG occurrences and distinct hashes, and verifies that the input archive
hash remains unchanged. On the supplied archive: 23 PIG occurrences,
13 distinct fingerprints, five matching the reference; 24 robot types,
78 models, 345 lists (105 empty), 500 joint references, no findings.
Other fingerprints are counted, not interpreted. Python 3.13.5; the
existing audit reader blob was 0c98205299c2cac98ac6680830ecf3ae5ba54776. Expected reference PIG fingerprint and
layout: [D1 PIG metadata](../../docs/file-formats/D1_PIG_METADATA.md).
The tool reports findings without treating them as rejection rules;
malformed input preventing the inventory raises an error. It checks
input SHA-256 before/after reading. Do not commit private inputs or logs.


### Physical robot capacity checks (#105)

The shared PIG reader now checks the physical gun count, gun submodel
indices and animation list ranges for each declared robot. See the
[format reference](../../docs/file-formats/D1_PIG_METADATA.md).
Reproduce locally (GCC 14.2.0, Python 3.13.5, existing libarchive reader):

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/dms-d1-pig-tests
/tmp/dms-d1-pig-tests
python modern/tools/inspect_d1_robot_joints.py --self-test
python modern/tools/inspect_d1_robot_joints.py --archive /private/INSTALLATIONS.7z \
  --executable /tmp/dms-d1-pig-tests
```

Local results: 64 C89 checks, eight Python tests, 94 accepted runs
(including the original and possible no-op boundary cases), 180
expected rejections. The input archive SHA-256 was unchanged.
Tested Git blobs: C source 2c02cb6f940d259b3bbe3285f35f5850f79e7471,
header 558608d0207d6a294866e60fb45ddb8a91251b46,
C test 26ffb4436f1497ac1b52d423a0ed3d85d6b0df23,
Python tool 1f0f0ca8eea9a5c9ac95f51b8eff8c446fb07f9e and
archive reader 0c98205299c2cac98ac6680830ecf3ae5ba54776.
Only the known Registered PIG fingerprint is used for the mutation matrix.
The C89 checks do not establish all model/joint relationships.

The Linux CI artifact is configured to additionally include the PIG
test executable with its SHA-256. A second artifact
`DescentSaveEditor-Linux-D1-Diagnostic-Scripts` contains only the public
Python tools from the matching CI checkout, to permit running the
private test matrices even if a direct Git checkout is unavailable.
Verify ZIP digests and compare the script blob IDs against the build
commit before use. No private inputs are uploaded. New CI execution
and the #102 private save mutation rerun are pending.


### Physical referenced joint indices (#106)

Same compilation and archive commands as #105 above; the current
`inspect_d1_robot_joints.py --archive ... --executable ...` runs both
capacity and joint-index matrices. Local GCC 14.2.0 strict C89 with
ASan/UBSan: 92 checks, zero failures; Python 3.13.5: eight tests.
Known PIG: 485 distinct slots referenced by nonzero-gun robots,
115 unreferenced physical slots. The #105 capacity matrix still
passes (94 accepted runs including original, 180 rejected).
The new matrix selects 42 referenced slots (first/last per robot
and available bit boundaries), plus the first/last unreferenced
slots; each receives 0, 9, 10 and 65535. All 92 accepted and 84
rejected runs matched their expected outcomes. Original archive
hash unchanged. No inference about actual model counts or
runtime game compatibility.

Tested Git blobs: source `817228414677f2e668ed7f383bed95392b3608d4`,
C test `a784f22c7fcea96f339954a3d8bcc1cda85502c4`, Python tool
`f736ba88e168509ee001636c0c05db82fa3a0b77`, header and archive
reader unchanged from #105. The full new integrated CLI is pending CI.

The earlier private AI mutation matrix (#102) was rerun using the
verified #102 diagnostic artifact 16641172325 and scripts recovered
from #105 artifact 16643630693. The same matrix passed on #105's
verified diagnostic artifact 16643332235. Each run: 21 originals,
918 active AI records, 84 accepted boundary cases, 168 expected
rejections. Both archive hashes remained unchanged. The five script
blob IDs matched the #105 merged tree: verify_d1_ai_indices.py
e638b1cfb59d994316f07ce2427cacca8e876f8e, verify_d1_archive_positions.py
e0890c80207542cca88594a1d027a8535cbc353a, verify_d1_reactor_state.py
077b84e2db95c91acd56c2299c613c08adae0143, inspect_d1_layout.py
7d4689f406f45c8560410eaa32efef78f23284f6, audit_d1_assets.py
0c98205299c2cac98ac6680830ecf3ae5ba54776.
Use the existing AI-index command with explicit matching roots and
a separately verified executable from each revision. #105 artifact
ZIP digests: scripts 35641c8d98cd225bf13b91140a7b5e877e83677038b58ff788123967befbe90f,
diagnostics ff5b97b89ad6fc9fc7499f2a629708efa8b3c29221f5bf976a3c6493fd2e8605.
All three internal diagnostic checksums verified; build identity
2225a6bcd386a79822a9510f15b8ef4eec35928f, the #105 test merge.


### Robot definition model bounds (#107)

Use the same C89 compilation and archive command as #105/#106.
The current tool checks all three matrices with a Python per-reference
oracle for the new model-dependent bounds. Older executables must use
their matching script versions; the expectations for some previously
valid physical boundaries intentionally change. The new reader accepts
the original reference PIG. Capacity matrix: 72 accepted, 202 rejected;
joint index matrix: 50 accepted, 126 rejected; new model matrix:
169 accepted, 185 rejected. All 804 runs matched the expectations
(including unchanged/no-op cases), with 22 distinct active robot models.
Original archive SHA-256 unchanged. Local GCC 14.2.0 strict C89 ASan/UBSan:
142 checks, zero failures; Python 3.13.5: 11 tests.

Tested Git blobs: source 6aa76769762755ba26d31474b86161c0ede4d988,
C test 54a8a923df89dee8c1ebd876ca637c3eff45a534, Python tool
3fecd286c7df4e1cd780e5c9cf8bf727cba5bfbe; header and archive reader
unchanged from #106. The new full integrated parser and CI remain pending.

#106 follow-up: verified Linux diagnostics artifact 16644228198
(ZIP SHA-256 708feb300f281c59decbd019ac8c756414292852cf303a9accbf5627543add61)
and scripts artifact 16644288894
(ZIP SHA-256 b3c6c8c6815438dcf98811c749c2a43e249337e34fd3a1343c515074002968ce).
All three internal checksums, build test merge
b12239aba7706a31ffa70d4c4c95b123131f5e4d, and six relevant script blob
IDs verified (five unchanged AI dependencies listed above, plus #106
robot joint tool). Local artifact: 332 structure, 92 PIG checks, 274
capacity and 176 joint matrix runs matched previous expectations.
The private AI matrix on the #106 executable passed again: 21 originals,
918 active AI records, 84 accepted and 168 rejected mutations. Both
archives unchanged. No private data added to Git.


### Gun-position parent chains (#108)

Use the same focused C89 build and private archive invocation as #105.
The current inspect_d1_robot_joints.py runs four mutation matrices;
the independent oracle uses a visited-node set rather than the C89
bounded step counter. GCC 14.2.0 strict C89 with ASan/UBSan: 182 checks;
Python 3.13.5: 13 tests. Previous three matrices still pass
(72/202, 50/126, 169/185 accepted/rejected); new parent matrix
119/221, 340 cases. Totals: 1144 runs, 410 accepted and 734 rejected,
including no-op possibilities. The original reference PIG has 45 gun
positions with depths 0:7, 1:9, 2:29; 64 distinct model/parent links.
Archive SHA-256 unchanged. The new C89 rule covers only paths starting
at defined gun positions, not all submodel hierarchies.

Tested Git blobs: C source b8f4a3100261470458ca35ebbb52fa8cccd57eed,
C test 77e52527a81c3127647411e1e15d50af2f62e4da, Python tool
4d4212f41f4402e2fd7b27bd66c291349564adf6; header and archive reader
unchanged. New CI and integrated CLI verification remain pending.

#107 follow-up: CI artifacts 16645195507 (diagnostics ZIP SHA-256
b35ea25816dee548f7b627aabf1c1c79b149fd2a4605bb068af196a53ea87020)
and 16645460162 (scripts ZIP SHA-256
f855838c84227c6397930c65ad927d959b48a0a651033a8e35df014555f095c8).
All three internal checksums and build test merge
6a5fdca6f5188318dc04d7454fe034b93d2c7fdb verified. Six script blob
IDs checked against #107 (five AI dependencies unchanged from #106;
robot tool 3fecd286c7df4e1cd780e5c9cf8bf727cba5bfbe).
Local rerun: 332 structure and 142 PIG checks, 11 Python tests, 804
PIG matrix cases and the private AI matrix (21 originals, 918 active
AI records, 84 accepted and 168 rejected mutations). Both private
archive hashes remained unchanged. The first AI invocation used an
incorrect custom mission fallback and stopped; the corrected run used
the explicitly supplied Levels of the World collection and completed.
Use the existing command with matching roots, fallback and special
root; no source or private data modified by that correction.

### Saved robot model inventory (#109)

Python 3.13.5 and the same libarchive reader and explicit installation
roots as the existing AI-index matrix. No original-game execution.
```sh
python modern/tools/inspect_d1_saved_models.py --self-test
python modern/tools/inspect_d1_saved_models.py --archive /private/variants.7z \
  --root REGISTERED_ROOT --root OTHER_MATCHING_ROOT \
  --fallback CUSTOM_COLLECTION_ROOT --special /private/special.7z \
  --special-root MATCHING_INSTALLATION_ROOT
```
Repeat --root for each intended installation; the special saves use
the explicitly selected matching resource assumption. The script
uses the existing exact v7 layout and resource resolver; only the
known Registered PIG fingerprint is interpreted. Findings are
aggregate diagnostic counts, not a rejection policy. Three local
synthetic tests passed. All 21 originals had 918 live robots, all
CT_AI/RT_POLYOBJ, matching model IDs; 909 nonzero-gun and nine
zero-gun. No non-AI robot or alternate render state observed.
Both private archive SHA-256 values were unchanged. Tested new
script blob 7ef324356d777a51da86759673ac5fefe31a53d2.
Reused script blob IDs matched #108:
inspect_d1_robot_joints.py 4d4212f41f4402e2fd7b27bd66c291349564adf6,
verify_d1_archive_positions.py e0890c80207542cca88594a1d027a8535cbc353a,
verify_d1_reactor_state.py 077b84e2db95c91acd56c2299c613c08adae0143,
inspect_d1_layout.py 7d4689f406f45c8560410eaa32efef78f23284f6,
audit_d1_assets.py 0c98205299c2cac98ac6680830ecf3ae5ba54776.
The CI now includes the asset-free self-test (new run pending).

#108 follow-up: verified diagnostic artifact 16645875534
(ZIP SHA-256 3c2526b90272f2145059b7cb8f32877c36a7f0b8a98b766035fe1d5cfbf0e751)
and script artifact 16645785744
(ZIP SHA-256 cf55882dd90750fa6461d3a2d4f09c4fecb76e38cf5d661defd044c437a062f4).
All three diagnostic file checksums and test merge identity
6d6de08291abe646a16310b240b44740c90e9113 verified. Six script
blobs (five above plus verify_d1_ai_indices.py
e638b1cfb59d994316f07ce2427cacca8e876f8e) matched #108.
Local rerun passed: 332 structure checks, 182 PIG checks,
13 Python tests, 1144 PIG trials (410 accepted, 734 rejected),
21 originals and 252 AI mutations (84 accepted, 168 rejected).
Both private archives unchanged. No private data or logs committed.

### Saved AI polygon-model joint compatibility (#110)

Compile the existing focused PIG and resource tests as in the CI
workflow. GCC 14.2.0 strict C89, ASan/UBSan: 184 PIG and 31 resource
checks passed. Python 3.13.5: four saved-model inventory tests.
For private object-record comparisons, build the matching host
library (not a legacy DLL; ctypes uses this native host ABI):
```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o /tmp/dms-d1-resources.so
python modern/tools/inspect_d1_saved_models.py --archive /private/variants.7z \
  --root REGISTERED_ROOT --root OTHER_MATCHING_ROOT \
  --fallback CUSTOM_COLLECTION_ROOT --special /private/special.7z \
  --special-root MATCHING_INSTALLATION_ROOT --library /tmp/dms-d1-resources.so
```
Same explicit roots and reference PIG assumption as #109. The Python
oracle decodes the resource joint lists and model sizes independently.
Check all 918 original robot records and all 78 declared model IDs
for each record on isolated in-memory copies: 71,604 trials (15,652
accepted, 55,952 rejected, including unchanged model IDs). The C89
metadata arrays also matched Python in each case. No original bytes
changed; both archive SHA-256 hashes unchanged. This matrix exercises
the resource helper, not a full save restore or production write.
The previous 1,144 PIG mutations were rerun on the new PIG reader
and passed. Three new integrated fixture cases are configured in
verify_d1_streaming_positions.py; script syntax checked, execution
against the new full CLI and final CI pending. CI packages the
matching host library and includes its checksum.

Tested Git blobs: dms_d1_pig.c 0f9616bdf158e1b632ccffffb7a8a0da13c38363,
dms_d1_pig.h ef8c172d4dd2162a71bec616174ff1bd1f36ac0e,
dms_d1_resources.c cf9c44fe1990206f8702fc542bbdc63f05416904,
dms_d1_resources.h c6976281088f23554588099b484fed7be19a778c,
test_d1_pig.c 4ac2b1bb8e71155ab8e50ebdf3c6ff55d412e4c2,
test_d1_resources.c 487d73a874bea4e876dc3dbfa5c043f756fe65cd,
inspect_d1_saved_models.py 15eae32b01f9af2f8fe5ee089d4ba4e45b32540c.
The five reused Python dependencies are unchanged from #109.
Integrated script syntax checked at blob ae99d6316e963de3137efdfdc3546499da884b01.

### Object mode inventory and transient morph states (#111)

GCC 14.2.0 strict C89 with ASan/UBSan; Python 3.13.5.
```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o /tmp/dms-d1-object-tests
/tmp/dms-d1-object-tests
python modern/tools/inspect_d1_saved_models.py --self-test
python modern/tools/inspect_d1_saved_models.py --archive /private/variants.7z \
  --root REGISTERED_ROOT --root OTHER_MATCHING_ROOT \
  --fallback CUSTOM_COLLECTION_ROOT --special /private/special.7z \
  --special-root MATCHING_INSTALLATION_ROOT --object-executable /tmp/dms-d1-object-tests
```

The existing exact-layout and resource pairing command now additionally
reports occupied object (type, control, movement, render) tuples.
Use the same explicit roots as #110; the optional object executable
checks the object table, not the entire save. 32 C89 checks and five
Python tests passed locally. The 21 originals have 1,797 occupied
slots with 12 distinct tuples, no occupied morph selector. For each
original, test three independent occupied morph mutations and both
selectors in one unused slot. All 105 runs matched expectations:
21 originals and 21 unused-slot mutations accepted, 63 occupied
mutations rejected. Both private archive SHA-256 values unchanged.
Five new full-parser fixture cases are configured and syntax checked,
not yet executed against #111. The CI artifact adds the matching
object-table executable and checksum.

Tested Git blobs: dms_d1_object.c 513f1cabf784e615fd192c4de96f608131aa9975,
dms_d1_object.h 723e0ae3b3829fccd410e947fc02fe262c6b72fa,
test_d1_object.c 5574b6bca62abd261196c3f76051fb90c37728ec,
inspect_d1_saved_models.py d379d71dbf63f25e0ef5ddb304fbb23cfb2d01a6.
Integrated fixture script syntax checked at 885af72236314d88cb5c46ff61f961856d0f9689.
The five private inventory Python dependencies are unchanged from #109.
The integrated fixture's other dependencies remain unchanged from #110.

#110 follow-up: both CI workflows passed. Downloaded diagnostics
artifact 16645774755 (ZIP SHA-256
25e9912358bbd30c69dcefd1ee7626ec36391c89132cc7d588e70dc1b9ff74c6)
and scripts artifact 16646900915 (ZIP SHA-256
cb79007d4bf152df4f532fd1d1613ea4151e8eb5c92da17ecd0c00e90ff92b48).
All four diagnostic file checksums verified; build test merge
f1b064de83722d56ae2709260f25f57ccc4c80f6 verified. Script hashes
for the private and integration tests matched the corresponding
source revisions (as listed above and in #110).
Local rerun: 332 structure, 184 PIG checks, all integrated synthetic
diagnostics including three saved-model cases, four inventory tests,
71,604 object-model substitutions, 1,144 PIG trials, 21 original
saves and 252 AI mutations. Both archives unchanged. No runtime
game execution or production authorization claim.

### Ghost reactor inventory (#112)

Use the same explicit roots and command as #111. The maintained
inspect_d1_saved_models.py now additionally correlates the global
reactor fields, occupied physical/ghost reactor records, other
reactor-control records and PIG-defined boss flags. For the private
archive currently in use, the exact relative installation selections
are Descent-14, Descent-14a, Descent-15 and DescentAnniversary-14a;
fallback Descent-LevelsOfTheWorld and special root Descent-15.
These are archive member roots, not required local filenames.

Python self-test: six tests passed. The 21 original snapshots:
18 present/undestroyed physical reactors, two present/destroyed
physical reactors, and one absent/undestroyed ghost reactor
with a flag-2 boss, dead-object sentinel -1, in built-in level 27.
No other reactor-control object observed. Both archives unchanged.
Tested tool blob 3bebe0efcf3023ed7a39045908052bf38d1f08c1; the
five inventory dependencies are unchanged from #111.

#111 follow-up: both final CI workflows passed. Verified diagnostics
artifact 16647228427 (ZIP SHA-256
3585ae5b194ec013101be512b012e6449fa69a636daf30cc42cce5dcc4bbd324)
and scripts artifact 16646989334 (ZIP SHA-256
9ecce53d95ba6ad4d7a2006ddbc8a2aca716de5dd79a9637b0557a6ddf3dc96d).
All five internal diagnostic checksums passed, test merge identity
ff2fb1d36c5e3bffd51b50573b6a7887b910d165 confirmed. Local artifact
rerun: 332 structure, 184 PIG and 32 object checks, all integrated
fixture groups including five morph-state cases, five Python inventory
tests, 105 private morph object-table runs and 71,604 saved-model
record substitutions. Both archives unchanged. The #111 scripts
and dependencies were recovered from the matching ZIP. No new C89
rule or writer change in #112; the prior PIG and AI private mutation
matrices were not repeated in this increment.

### Powerup-control clip references (#113)

Use the same explicit roots and archive command as #112, with
`--library /path/to/dms-d1-resources.so` as in #110. The maintained
inventory now also counts occupied CT_POWERUP records, their Vclip
indices, frame counts and raw resource frame durations. It compares
the C89 resource helper with an independent Python oracle for all 72
clip indices (-1 through 70) per original record, with rendering
disabled to isolate the control consumer. It additionally checks the
original record and one inactive-union variant per record.

GCC 14.2.0 strict C89 ASan/UBSan focused resource test:
```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c \
  -o /tmp/dms-d1-resources-tests
/tmp/dms-d1-resources-tests
python modern/tools/inspect_d1_saved_models.py --self-test
```
For the local host-library run, the unchanged PIG reader was reused
from the verified #111 Linux diagnostic library, not rebuilt:
```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_resources.c -Wl,--no-as-needed \
  /path/to/verified-pr111/dms-d1-resources.so -o /tmp/dms-d1-resources.so
```
The link uses the new resource checker and the existing PIG reader.
The normal complete-library build in #110 and CI instead compiles
both current sources directly. The #111 diagnostic ZIP SHA-256 and all
five internal file checksums were checked again (see #112).
The test-merge build identity remains ff2fb1d36c5e3bffd51b50573b6a7887b910d165.
The prior artifact passed 332 structure, 184 PIG and 32 object
tests and all eight integrated diagnostic groups again.

New local tests: 39 focused C89 checks, seven Python tests
(Python 3.13.5), 21 originals containing 811 CT_POWERUP objects
(58 hostages, 753 powerups). 23 distinct referenced clips,
all with positive resource frame durations. All hostages use clip
33, eight frames, duration 12288 raw fixed-point units per frame.
Of the 70 physical clips, 53 have defined frame counts.
The 58,392 clip variants produced 42,983 accepted and 15,409
rejected cases; 811 original records and 811 inactive-union cases
also accepted. All outcomes matched the independent oracle.
The 71,604 saved-model record substitutions passed again.
Both private archive hashes remained unchanged.
No full-game execution or new production writer integration.

Tested blobs: dms_d1_resources.c 3d7279c8e28389aeecac64169f0ca2472469a3f9,
test_d1_resources.c 050d587278d583cbbd832546d1ef423a8cd785cb,
inspect_d1_saved_models.py 82d70f9a3cbe9f5775e3c10cb512699e4e6ceffa,
dms_d1_pig.h ef8c172d4dd2162a71bec616174ff1bd1f36ac0e,
dms_d1_resources.h c6976281088f23554588099b484fed7be19a778c.
Five new full-parser fixtures are configured, syntax checked at
verify_d1_streaming_positions.py blob 96f3eac1f582d7e35d9484426df6a321a656ff5c,
but not yet executed against the new integrated CLI. The previously
verified private dependencies are unchanged from #112.
New CI, full parser rerun, positive frame-duration enforcement and
timer arithmetic remain open.

### Positive animation frame duration (#114)

Use the same archive roots and matching host-library build as #110
and #113. The extended private inventory independently decodes the
signed resource duration and tests the shared C89 reader and resource
consumer. Locally executed with GCC 14.2.0 and Python 3.13.5:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c \
  -o /tmp/dms-d1-resources-tests
/tmp/dms-d1-resources-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c \
  -o /tmp/dms-d1-resources.so
python modern/tools/inspect_d1_saved_models.py --self-test
python modern/tools/inspect_d1_saved_models.py --archive /private/variants.7z \
  --root Descent-14 --root Descent-14a --root Descent-15 \
  --root DescentAnniversary-14a --fallback Descent-LevelsOfTheWorld \
  --special /private/special.7z --special-root Descent-15 \
  --library /tmp/dms-d1-resources.so
python -m py_compile modern/tools/verify_d1_streaming_positions.py
```

44 resource checks and eight Python tests passed. The 21 originals
contain 811 occupied CT_POWERUP objects. Their raw saved timers
are all positive, range 18..12192, none above its resource duration.
All 58,392 clip substitutions (42,983 accepted, 15,409 rejected),
811 original and 811 inactive-union checks, and 71,604 saved-model
substitutions passed again. New matrix: each of 70 physical Vclip
slots receives signed frame_time INT32_MIN, -1, 0, 1, INT32_MAX in
isolated PIG copies. All 350 metadata reads, positive flags and
copy byte comparisons passed. For each PIG variant, four synthetic
object records are tested: active hidden CT_POWERUP, render-only
hostage, inactive and unused slot. All 1,400 outcomes agreed with
the independent oracle (1,071 accepted, 329 rejected). Resource
reader retains flag only, no global rejection for unused clip
durations. Both original archives SHA-256 unchanged.

Exact locally tested blobs: dms_d1_pig.c fc833fd8d3a9d5069efcbd46714e84ce692f1fa3,
dms_d1_pig.h 7cb4c128eeed0342f221d1f8656182090564b613,
dms_d1_resources.c 6eb8d0dfdaae0209dd7cfe78c21a4d6761baf092,
test_d1_resources.c f217ca182645b65635b0efa97018e10b83b924a1,
inspect_d1_saved_models.py 14cbeb3d0cf34083992ab93f067df2c0610b229d.
The integrated script was syntax checked at
7cab7ed4ff1395af6b02f40f0d504b9254f23ac8; five additional fixture
cases prepared, not executed against the new CLI. Unchanged
header and seven Python dependencies match #113. Direct Git
checkout remained blocked by DNS; the PIG reader was reconstructed
from its fetched public source with base blob verified, other local
sources and scripts were reused from verified prior copies/artifact.
Unlike #113, the current host library compiles both current C
sources directly. No previous PIG/AI private mutation rerun on
this revision; new full CLI and CI pending.

#113 follow-up: final CI passed. ZIP digests matched:
diagnostic artifact 16649667796
e74f20e4e26a360a6fe52765bed968115ab27d85cf6f2b97d201892e57546649,
scripts artifact 16649483525
e27d7d64f9856d2b4c17acbadccd685a306cb9b75c27c9f3feb6496d8b0f7b45.
All five internal diagnostic checksums matched, test merge
f9d5e5de693c4610642ecd4b2d2fdff27624d4fe verified.
Executed old artifact: 332 structure, 184 PIG and 32 object checks,
all nine integrated groups (five powerup-control cases) and seven
inventory tests passed. No original-game execution or production
write authorization.

### Powerup timer subtraction and loop cost (#116)

Source: pinned GAME.C calc_frame_time clamps the normal simulation
delta to 65536/150..65536/5; debug fixed_frametime can override
it, arcade halves it. This check covers the ordinary bounded
nonnegative delta, not arbitrary debug or demo timing. The resource
checker rejects possible signed underflow of the saved CT_POWERUP
timer at the maximum normal delta. No duration-dependent loop
budget is imposed. Python computes the exact count without
executing large loops, and tests the formula against 1050 short
explicit loops and signed endpoint cases.

Local reproducibility, GCC 14.2.0 and Python 3.13.5:
```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c \
  -o /tmp/dms-d1-resources-tests
/tmp/dms-d1-resources-tests
python modern/tools/inspect_d1_saved_models.py --self-test
```
Direct Git checkout failed DNS. Locally copied public core sources
and test/header text were verified against their base Git blobs.
The new local host-library run linked the new resource checker
against the unchanged, verified #114 PIG reader:
```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_resources.c -Wl,--no-as-needed \
  /path/to/verified-pr114/dms-d1-resources.so -o /tmp/dms-d1-resources.so
```
Use the full current-library build in #114 for an ordinary checkout.
Run the same private archive command and explicit roots as #114
with the matching library. Local 52 sanitizer checks, nine Python
tests, 7299 active timer variants (5677 accepted, 1622 rejected),
811 inactive and 811 unused timer variants accepted. The previous
58,392 clip substitutions, 71,604 model substitutions and 350
duration-mutated PIG reads / 1400 object checks passed again.
All 811 original active timers are representable at maximum
normal delta: worst-frame loop count distribution 1:54, 2:298,
3:226, 4:84, 6:149. Both archive hashes unchanged.
No private data committed, no original-game execution.

Verified local final blobs: dms_d1_resources.c
4b3f13d694a9f0018a2097abf985980681c35169, test_d1_resources.c
777158e648fd7f5f05ed5b7765fa041aa02eb9e7, inspect_d1_saved_models.py
efde1ea2b4cc1093766eea0ba1eb2e4da61fd26d. Header blobs unchanged
from #114. Seven private/integration Python dependencies match #114.
Integrated script syntax checked at blob
c7954321705e35e4e27c69b86be5a9cf3ce0cab1; seven additional
fixture cases prepared, not executed against the new full CLI.

#114 follow-up: both final CI workflows passed. Downloaded
diagnostics artifact 16650460324 (ZIP SHA-256
2205b00e3d00766749f5d5f98a3aa203af374f693b8f166ec14c31c71996b24d)
and scripts artifact 16649723513 (ZIP SHA-256
24ab1825a33283e052fc1df1c0280e16308217fa65f99f6a42ff072d742c03a8).
Both ZIP hashes and all five internal diagnostic checksums verified.
Build test merge 16eda2a4dde6d539501287bb5068674486376777
verified against the #114 head and base. The extracted artifact
passed 332 structure, 184 PIG and 32 object tests, eight Python
inventory tests and all nine integrated fixture groups, including
ten powerup-control/duration cases. The earlier private robot
PIG and AI mutation matrices were not repeated this increment.
New full CLI rebuild and CI remain pending.

### Signed animation frame indices and lifetime render references (#117)

Use the same explicit archive roots as #114, without --library for the
read-only inventory. Python 3.13.5, eleven local self-tests passed.
The new canonical frame formula is compared with 28,365 explicit
frame-update observations (sum of frame counts 1..30 times 61).
The tests also separate negative signed bytes, weapon definition clip
selection, active and expired fireballs, and unused slots.
The 21 matched originals contain 811 CT_POWERUP records, with
canonical frame indices 0..14 (all below the corresponding frame
count). Nine RT_WEAPON_VCLIP records use weapon IDs 5, 6, 27,
resolved to clips 56, 64, 56 respectively. All nine require at
least one wrap of the positive clip play_time 32768. Of 14 RT_FIREBALL
records ten have positive lifeleft and four are skipped by draw_fireball.
All 19 lifetime render references have defined frames and positive
play_time. No original archive bytes changed. Both SHA-256 values
match #116's reference archives. This is an inventory and mathematical
model, not full renderer emulation or a new rejection rule.

Locally executed script blob 9336855dda31bac24fab41bd132bc93c306c597d.
Five reused private inventory dependencies unchanged from #116.
#116 verified CI artifact 16668927839 ZIP SHA-256
ff83594004a413d3ad89362ae44418d56b1c8de709743359b7e8765942a74f5b,
script ZIP 16668822339 SHA-256
aaac54f6007df67a67afd5be4d89c5a76f04d3e5f14950ee4c91187496157e33.
All five diagnostic file hashes checked; build commit
87ee18e75b0d7ed8cf2bf1f0452a7202a99e9b9d is the test merge of
#116 head into its base. Local 332 structure, 184 PIG, 32 object,
nine previous Python self-tests and all nine integrated groups
(including 17 powerup cases) passed. Private mutation matrices
not rerun this increment. The new script is covered by the existing
CI self-test; new CI pending. No C89/writer change.

### EXE banner inventory (#118)

Python 3.13.5, using the existing libarchive-backed private reader.
```sh
python modern/tools/inspect_descent_exe_versions.py --self-test
python modern/tools/inspect_descent_exe_versions.py /private/installations.7z /private/special.7z > exe-versions.tsv
```
An extracted directory can also be supplied. The script records
all EXE occurrences, size, SHA-256, exact matching ASCII fragment
and byte offset, or an explicit no-match row. It uses narrowly
targeted banner/date patterns and nearby D2 format-string fragments,
not arbitrary generic driver or revision strings. Numeric D2
versions are not reconstructed from machine code. It does not
execute the EXEs, unpack internal executable compression, scan all
possible encodings or parse PE version resources. Utility and
launcher titles are labelled separately. Keep the private TSV out
of the repository.

Local four synthetic tests passed (Test Flight string fixture,
Registered, D2 fragments, driver version negative). Private scan:
66 EXE occurrences, 42 distinct SHA-256 hashes, 24 occurrences
with matching banner fragments, 42 without, 92 TSV data rows.
Both input archive SHA-256 hashes unchanged from #116.
Tested Git blobs: inspect_descent_exe_versions.py
b5277c724b1f1e0e19a46fd383bddfbf42383a93; reused audit_d1_assets.py
0c98205299c2cac98ac6680830ecf3ae5ba54776, recovered from the
#116 scripts ZIP (hash documented above). New Test Flight
binary not in scanned archives; synthetic test is not binary evidence.
The new self-test is included in CI; new CI pending.

#### Updated Test Flight archive (same PR #118)

Re-executed the unchanged scanner and four self-tests on the updated
private archive (SHA-256
b084f0ac990806f0270f11da5e76335920c19051c41d407bee2e06b535765af3)
and unchanged special archive. 69 EXE occurrences, 45 distinct hashes,
25 with matching fragments, 44 without, 95 TSV rows. Tested scanner
and reader blob IDs remain as above. The complete table is in
[EXE_VERSION_INVENTORY.md](../../docs/file-formats/EXE_VERSION_INVENTORY.md).
The original 66-EXE count above describes the earlier archive.

For the new Test Flight partial-layout comparison, run the existing
archive audit, then the following from the tools directory with
an explicit archive argument. No save names or private bytes are
published; the code uses the actual matched SDL segment count.

```sh
python audit_d1_assets.py /private/updated-installations.7z
python - /private/updated-installations.7z <<'PY'
from pathlib import Path
import sys, struct
from audit_d1_assets import archive_entries
from inspect_d1_historical import inspect
root = 'Descent-TestFlight/'
assets = [(n, d) for n, d in archive_entries(Path(sys.argv[1]),
          lambda n: n.startswith(root) and
          n.lower().endswith(('.hog', '.sg0')))]
hog, = [d for n, d in assets if n.lower().endswith('.hog')]
save, = [d for n, d in assets if n.lower().endswith('.sg0')]
assert hog[:3] == b'DHF'
pos = 3
while pos < len(hog):
    name = hog[pos:pos+13].split(b'\0')[0].lower()
    size = struct.unpack_from('<I', hog, pos+13)[0]
    pos += 17
    assert pos+size <= len(hog)
    if name == b'level01.sdl':
        level = hog[pos:pos+size]
        mine, = struct.unpack_from('<I', level, 8)
        segments, = struct.unpack_from('<I', level, mine+5)
        print(segments, inspect(save, 'shareware-v5', segments))
    pos += size
PY
```

Observed output: 285 ((74, 30, 0, 1, 0, 4), 35994, 85988, False).
False means the tail is unknown, not a full validation success.
The audit reports RLPD 5 / 472 bytes, DSSS 5 / 121982 bytes,
and HOG directory OK (96 entries). The executable and resource
hashes are in the historical format reference. No new writer rule.

The historical section probe was rerun from the command above;
locally used inspect_d1_historical.py blob
4e7376d0469d5fcf88b308930ce19e51ae106326. The updated info.txt
installation labels agree with the inventory. The generated
WEAPONS.txt was also checked against the unchanged canonical
renderWeaponsText function (370 records, 20 tables, 78-column
ASCII output); byte-identical result. No weapon values changed.

Latest archive refresh: SHA-256
`d2a35fe4578fde3f97cc15607286330d17da7d7fb5e4b379badc9e922250dc6d`.
Rerun the existing scanner and asset audit on both archive versions.
Sort TSV rows before comparison (archive member order changed); all
95 data rows match. Sorted Registered 1.0 EXE/HOG/PIG audit rows
also match. The Venture save header is DGSS v7, 141519 bytes.
No full new Venture save validation or runtime D2 banner test.

#### Runtime version banners (XP)

The maintainer executed `Descent-Versionen-XP.bat` under XP and
returned the log inside the updated archive. The script is retained
under [tools](Descent-Versionen-XP.bat); it is an opt-in launcher,
not executed by CI. No raw log or executable is committed.
Latest archive SHA-256:
`1ff1914da1a4927db6e8e3f617d2b97ecd6ddd999c861911d99e8002c5f90af0`.
The scanner and its four self-tests passed again. 68 EXE occurrences,
44 unique hashes, 25 with matching fragments and 43 without.
94 TSV rows match the preceding scan; the standalone Windows
EXE in Descent2-12 was removed (one no-match row). The other
EXE hashes are unchanged. Read-only log extraction, using the
existing archive helper (run from the tools directory):

```sh
python - /private/updated-installations.7z <<'PY'
from pathlib import Path
from audit_d1_assets import archive_entries
import re, sys
p = Path(sys.argv[1])
n, d = next(archive_entries(p, lambda n:
    n.lower().endswith('descent-versionen.log')))
s = d.decode('cp850')
blocks = re.split(r'^EXE: ', s, flags=re.M)[1:]
for b in blocks:
    print(b.splitlines()[0], '|', ' | '.join(l for l in b.splitlines()
          if re.match(r'^DESCENT\s+', l, re.I)
          and 'trademark' not in l.lower()), '|',
          ' | '.join(l for l in b.splitlines()
          if re.match(r'^(EXIT CODE|BANNER|SKIP|ERROR|MANUAL)', l, re.I)))
PY
```

Observed: 20 invocation blocks, 19 DOS banners with exit code 0;
one Win95 invocation with no console text and exit code 13.
No session-end marker. The D2 numeric arguments are now confirmed
from the runtime log rather than the folder names. The precise
cause of the Win95 exit code is not inferred. The batch was
executed by the maintainer, not in the Linux working environment.
The private archive remained unchanged. The scanner and helper
Git blobs match those documented above. The exact user-supplied
launcher file has Git blob b72e2fe7bf8867b3f80f67bc63b823afabc6bce0.

#### CI correction after runtime banner update

Run 49152542593, GCC job 151202513192, failed in
`test_weapons_reference.py` line 47 after the C89 checks passed:
the old hyphenated version string was still required. The test now
checks the actual runtime banner in WEAPONS.md and the EXE inventory,
the HAM version distinction, and the generator provenance paragraphs.
Both generator sources were synchronized; the historical supplement
heading no longer claims coverage of every supplied release.
Local `python -m py_compile modern/tools/generate_weapons.py modern/tools/extend_d1_weapons.py`
passed (Python 3.13.5). Verified Git blobs:
generate_weapons.py 2da3d06be0e26a19d0a23f14b22ab98668d1f352,
extend_d1_weapons.py 84ad96c86d54f391787d87f771d1f6a957390e44.
Direct checkout blocked by DNS; the full revised test suite has not
been run locally. New CI pending. No weapon table values changed.

### Lifetime Vclip references (#119)

Strict GCC 14.2.0 C89, Python 3.13.5. Locally executed:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_resources.c modern/tests/test_d1_lifetime_clips.c \
  -o /tmp/dms-d1-lifetime-tests
/tmp/dms-d1-lifetime-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c \
  -o /tmp/dms-d1-resources.so
python modern/tools/inspect_d1_saved_models.py --self-test
python modern/tools/inspect_d1_saved_models.py \
  --archive /private/updated-installations.7z \
  --root Descent-14 --root Descent-14a --root Descent-15 \
  --root DescentAnniversary-14a --root Descent-Venture-14a \
  --fallback Descent-LevelsOfTheWorld \
  --special /private/special.7z --special-root Descent-15 \
  --library /tmp/dms-d1-resources.so
python -m py_compile modern/tools/verify_d1_streaming_positions.py
```

The refreshed private collection includes the restored Venture save.
Input archive SHA-256 1ff1914da1a4927db6e8e3f617d2b97ecd6ddd999c861911d99e8002c5f90af0,
special archive 2a0f11c1cd2f8b73c34b1ac58bf591790affae5d353097392213c137db4a2a5c;
both unchanged. All 22 selected in-level v7 saves resolved to the
same fingerprinted reference PIG. This is a component-level test,
not complete save validation. 957 robot records, 837 CT_POWERUP
records (60 hostages, 777 powerups), nine RT_WEAPON_VCLIP and
14 RT_FIREBALL records. Ten fireballs have positive lifeleft.
All 23 original lifetime records accepted without modification.

New matrix mutates the 70 physical clip play_time values to five
signed boundaries (-2147483648, -1, 0, 1, 2147483647) and selects
each clip through weapon zero. Four object consumer checks per
copy. Additionally mutate each of 30 weapon_vclip bytes to eight
signed values (-128, -1, 0, 56, 64, 69, 70, 127), with two consumer
checks per copy. All 590 PIG metadata reads and 1880 object checks
(1157 accepted, 723 rejected) matched the independent oracle.
14 new focused sanitizer checks and all 11 Python tests passed.
The enlarged prior matrices also passed: 74646 model, 60264 clip,
7533 active timer variants, 350 frame-duration metadata mutations
with 1400 object checks; all 957 original robot and 837 original
powerup records and the three groups of 837 inactive/unused
powerup variants accepted. No original archive modification.

Git checkout unavailable (DNS); copied the two public C sources
and headers, verified base Git blobs and built both current sources
directly. Recovered scripts from the verified #118 artifact.
Locally tested or syntax-checked final blobs:
dms_d1_pig.c 8b5ebdb82b2bed6b4637a7cb3e6a696a62eb5fcb,
dms_d1_pig.h 14e593771edf4c47c1bb359e0e90f82cc29b09e0,
dms_d1_resources.c 54411029362c4002d4bf3825f3e91faee44a7503,
dms_d1_resources.h c6976281088f23554588099b484fed7be19a778c,
test_d1_lifetime_clips.c 5d9fa66ba9fe1d966152f9524fac65eff59bc396,
inspect_d1_saved_models.py 56d6dd65470b263d4175d361183412042b5b3e79,
verify_d1_streaming_positions.py b78e825edae98fff5b54bb4bd25edf48557f1285.
Seven unchanged Python dependencies matched the #116/117 sources.
The previous resource-test fixture now supplies a valid weapon clip
mapping. Eleven new full-parser fixtures configured and syntax
checked; new full parser and updated existing resource tests not
run locally. CI pending.

#118 final CI passed; verified ZIPs: diagnostics 16692008475,
SHA-256 93f51adf4f2d8d32a3cbee9a48ed2b2e4dbcbd387bd03efea03d39e2cc582748;
scripts 16692023360, SHA-256
8344563a04bb703db17f4ff447d54140c3ed8b07af8da7b7c078e9b76b99db46.
All five internal checksums match. Test merge
cc809f4e4a8d8787049bc3db9be6002eba0641c9 verified.
Executed #118 artifact: 332 structure, 184 PIG, 32 object tests,
all nine integrated groups and 11 Python tests passed.
No separate rerun of the older robot-PIG and AI private mutations.
No runtime or writer authorization claim for the new rules.

### Lifetime Vclip arithmetic (#120)

The source-verified guard covers the signed 32-bit product and
signed x86 IDIV quotient in the published VCLIP.C/FIX.H. The
reference Python model uses unbounded integers, truncates the
signed quotient toward zero and models the arithmetic right
shift by 16. For positive weapon lifetime, the strict wrapping
loop is represented by (life-1) % play + 1 when life > play.
No large original loop is executed by the validator.

Local commands (same two private archives and explicit five
Registered roots as #119; GCC strict C89 and Python 3.13.5):

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_resources.c modern/tests/test_d1_lifetime_clips.c \
  -o /tmp/dms-d1-lifetime-tests
/tmp/dms-d1-lifetime-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c \
  -o /tmp/dms-d1-resources.so
python modern/tools/inspect_d1_saved_models.py --self-test
python modern/tools/inspect_d1_saved_models.py \
  --archive /private/updated-installations.7z \
  --root Descent-14 --root Descent-14a --root Descent-15 \
  --root DescentAnniversary-14a --root Descent-Venture-14a \
  --fallback Descent-LevelsOfTheWorld \
  --special /private/special.7z --special-root Descent-15 \
  --library /tmp/dms-d1-resources.so
python -m py_compile modern/tools/verify_d1_streaming_positions.py
```

Executed 26 focused C89 sanitizer checks and 12 Python tests.
The new independent arithmetic matrix covers all 30 possible
frame counts, nine positive play_time boundary values and signed
lifetime boundaries for both renderer branches: 11230 cases,
8733 accepted and 2497 rejected (1288 product overflows and
1209 IDIV quotient overflows after a representable product).
The entire #119 private matrix was rerun successfully against
the new host library: 22 originals, 23 lifetime records,
74646 model, 60264 clip, 7533 timer and 1400 frame-duration
consumer trials, 590 PIG lifetime mutations with 1880 consumer
trials. Both archive SHA-256 values unchanged:
1ff1914da1a4927db6e8e3f617d2b97ecd6ddd999c861911d99e8002c5f90af0
and 2a0f11c1cd2f8b73c34b1ac58bf591790affae5d353097392213c137db4a2a5c.
Component checks, not full private save validation.

Copied the public sources and prior scripts from the locally
available #119 work directory; both current C sources built
directly. Exact tested/syntax-checked Git blob IDs:
dms_d1_pig.c 80301a5f1fc24c1f946ea364eb1e78460635d567,
dms_d1_pig.h 54e8798b4a3fb0cb7e3d037f8f54bfbab559dbc2,
dms_d1_resources.c 5dd44a9d497a1a3f359591f7a3088a9f50c976f7,
dms_d1_resources.h c6976281088f23554588099b484fed7be19a778c,
test_d1_lifetime_clips.c f4e5c822f42e1ac895ce3e69ad44e900237e8c54,
inspect_d1_saved_models.py 781e55b39a4f3238ce381cad5b7189b75dbdd780,
verify_d1_streaming_positions.py 894bd249f245ab1e4549a37d42d496a516afd89d.
Seven new integration cases configured and syntax checked;
the new full CLI and adapted older resource-test fixture
(test_d1_resources.c 88d4f0ab67410f9da405dc0ec339f496a3f766ff)
remain to be executed in CI.

#119 both final CI workflows passed. Downloaded diagnostic ZIP
16692966758 (SHA-256
7c8396ee6d2849815b456917fd3af5d60c83a61dda5c7b70953d574b4ca4ea4d)
and scripts ZIP 16692921881 (SHA-256
51aee9da4b3c3e921ce49f185a49e3a517d543807da719317725571343b133d2).
All five internal file checksums verified; test merge
b924dec89e3a2fdc507ea831bdb7ef291ad9e4c0 confirmed. Executed
332 structure, 184 PIG, 32 object tests, eleven Python self-tests,
and all ten integration groups (including eleven lifetime cases).
The earlier robot-PIG and AI private mutation matrices were not
rerun separately. No original-game execution, practical wrap-cost
threshold or new writer authorization.

### Door frame duration and exact loop-count inventory (#121)

GCC 14.2.0, Python 3.13.5, strict C89.
```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_resources.c modern/tests/test_d1_wall_animation.c \
  -o /tmp/dms-d1-wall-animation-tests
/tmp/dms-d1-wall-animation-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c \
  -o /tmp/dms-d1-resources.so
python modern/tools/inspect_d1_saved_models.py --self-test
python modern/tools/inspect_d1_saved_models.py \
  --archive /private/updated-installations.7z \
  --root Descent-14 --root Descent-14a --root Descent-15 \
  --root DescentAnniversary-14a --root Descent-Venture-14a \
  --fallback Descent-LevelsOfTheWorld \
  --special /private/special.7z --special-root Descent-15 \
  --library /tmp/dms-d1-resources.so
python -m py_compile modern/tools/verify_d1_streaming_positions.py
```

15 new focused C89 checks with ASan/UBSan, 13 Python tests
(2520 direct small wrap loop comparisons, plus signed limits)
passed. On 22 v7 samples, all 1404 original wall records
accepted unchanged (738 door, 58 blastable, 354 type 3,
54 type 4, 200 type 5). Six active door records, each one part,
raw times 0, 17317, 39321, 139498, 268918, 291096.
Weapon wrap histogram {1:1,5:1,12:1,15:1,16:2,18:1,19:2}.
Powerup maximum normal-frame loop histogram
{1:54,2:305,3:234,4:86,6:158}. No new cost rejection.
Independent Python oracle for each of 30 wall clip slots:
frame counts -1,1,20; signed durations INT32_MIN,-1,0,1,19,20,
INT32_MAX. 630 metadata reads and 1890 wall checks (1230
accepted, 660 rejected) agreed. Previous full component
matrix also passed: 74646 models, 60264 clips, 7533 active
timers, 1400 frame-duration, 1880 lifetime-resource and
11230 lifetime-arithmetic trials; all 23 original lifetime
records accepted. Both archive SHA-256 values unchanged:
1ff1914da1a4927db6e8e3f617d2b97ecd6ddd999c861911d99e8002c5f90af0
and 2a0f11c1cd2f8b73c34b1ac58bf591790affae5d353097392213c137db4a2a5c.

Recovered source from previous verified local copies of #120,
matching base blobs; compiled both current C sources directly.
Seven final local source/script blobs matched:
dms_d1_pig.c 57b701af99cb6d5a93c1c52c9b2ccb174e2600e2,
dms_d1_pig.h 430c43287fad0062955b27720b724215d7fd74dc,
dms_d1_resources.c 8fa9c72574ffbfc79e466494d4d1634c8d791626,
dms_d1_resources.h c6976281088f23554588099b484fed7be19a778c,
test_d1_wall_animation.c 8a0ad67ca422fbc6da46901c43a81dd5ae784f85,
inspect_d1_saved_models.py 6dfc37ee4127ebe03375d4103239bdc157a20967,
verify_d1_streaming_positions.py d9465c6347234341808648e2fdd827376b0ed41d.
Seven unchanged Python dependencies were byte-compared with
the verified #120 scripts artifact. New full CLI and adapted
old C resource fixture not run locally. Nine new integration
cases were syntax-checked and their old-parser baseline run
passed (all nine accepted before the new rule):
```sh
cd modern/tools
python -c 'from verify_d1_streaming_positions import wall_duration_self_test; from pathlib import Path; wall_duration_self_test(Path("/path/to/pr120/dms-d1-structure-tests").resolve(), baseline=True)'
```
Normal --self-test on the new CLI will require four duration
rejections and five acceptances with byte preservation.
No separate rerun of previous robot-PIG/AI private mutations.

#120 final CI succeeded. Verified ZIPs: diagnostics artifact
16692599260, SHA-256 02c214837fe6a2a383cd80c3d6280534068fc1c9f1675e70fd97584fafbf059c;
scripts 16692454819, SHA-256
e32a9c718e10a77f6a64e3d94528be641dd457752ae3e0a52c70f61e14b44268.
All five diagnostic file checksums matched; test merge
5b9c6ead11b89d73f0748160f00ec27acde9f8ce verified.
Reran 332 structure, 184 PIG, 32 object checks, 12 Python
tests and all ten integration groups including 18 lifetime
cases. #121 CI pending; no production writer or runtime claim.

### Active door clock prerequisites (#122)

GCC 14.2.0, Python 3.13.5. Local commands:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_resources.c modern/tests/test_d1_door_time.c \
  -o /tmp/dms-d1-door-time-tests
/tmp/dms-d1-door-time-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c \
  -o /tmp/dms-d1-resources.so
python modern/tools/inspect_d1_saved_models.py --self-test
python modern/tools/inspect_d1_saved_models.py \
  --archive /private/updated-installations.7z \
  --root Descent-14 --root Descent-14a --root Descent-15 \
  --root DescentAnniversary-14a --root Descent-Venture-14a \
  --fallback Descent-LevelsOfTheWorld \
  --special /private/special.7z --special-root Descent-15 \
  --library /tmp/dms-d1-resources.so
python -m py_compile modern/tools/verify_d1_streaming_positions.py
cd modern/tools
python -c 'from verify_d1_streaming_positions import door_time_self_test; from pathlib import Path; door_time_self_test(Path("/path/to/pr121/dms-d1-structure-tests").resolve(), baseline=True)'
```

240 focused ASan/UBSan checks and 14 Python tests passed.
20640 independent unbounded Python comparisons of state, part
count and signed clock boundaries (including +/-256 around both
upper limits): 5676 accepted, 14964 rejected. Original clock
histogram (state, parts, raw elapsed): {(1,1,39321):1,
(2,1,139498):1,(2,1,268918):1,(2,1,291096):1,(3,1,0):1,
(3,1,17317):1}. All six accepted; 22 original saves, both archive
hashes unchanged from #121. All prior component matrices passed:
74646 model, 60264 clip, 7533 timer, 1400 frame-duration,
1880 lifetime-resource, 11230 lifetime-arithmetic and 1890 wall
consumer trials; all 1404 original walls and 23 lifetime
records accepted. Earlier robot-PIG/AI private mutation suites
not separately rerun.

Reused previous verified local copies of the C sources/headers,
base blobs matched #121. Both C sources compiled directly.
Final locally tested or syntax-checked blobs:
dms_d1_resources.c b79d5e805317b1cd8a1a7a75804613f1f7f25261,
dms_d1_resources.h c65451d941401ee7bd4b6ef4cebd394fd022e03b,
test_d1_door_time.c d0924c51393f7d3427e30fd9e178da12b94f94b0,
inspect_d1_saved_models.py cc6fc696538f3a3c45398061439c6595cc241777,
verify_d1_streaming_positions.py 7bebe6f98dde8707e4b028eee2b9cccce5a09305.
All unchanged local Python scripts compared byte-for-byte to
the verified #121 script artifact. Streaming-parser integration
source changed on GitHub, not locally compiled; eleven new
one-part fixtures accepted by the old CLI in baseline mode.
Running the new full self-test on the old CLI passed all
eleven earlier groups, then deliberately failed the first new
negative timer assertion (the old parser lacks the rule).
New CI pending. No two-part private save or full runtime test.

#121 both CI workflows succeeded, including nine new wall
duration cases. Verified diagnostic artifact 16694198557,
SHA-256 bd343e2f68f52fb28f247b5ba407fe8d172521655b54a9e76e54fff826ed1c2d;
script artifact 16694138647, SHA-256
ce31aa8980b539ab1ca2dbb23058261fad9ca90a9503338cff92f375a3671e50.
All five internal diagnostic checksums matched; test merge
7fa7011d59836f877f6f7fead80976da09f0d0b0 verified.
332 structure, 184 PIG, 32 object checks reran successfully.
No production writer change.

### Active door reversal membership and face pairs (#123)

The independent inventory reuses the existing archive resolver
and mine_sides parser. Run from the tools directory with the
private inputs as in #122, omitting --library (inventory only).
```sh
python inspect_d1_saved_models.py --self-test
python inspect_d1_saved_models.py \
  --archive /private/updated-installations.7z \
  --root Descent-14 --root Descent-14a --root Descent-15 \
  --root DescentAnniversary-14a --root Descent-Venture-14a \
  --fallback Descent-LevelsOfTheWorld \
  --special /private/special.7z --special-root Descent-15
python -m py_compile inspect_d1_saved_models.py verify_d1_streaming_positions.py
python -c 'from verify_d1_streaming_positions import door_membership_self_test; from pathlib import Path; door_membership_self_test(Path("/path/to/pr122/dms-d1-structure-tests").resolve(), baseline=True)'
```
Python 3.13.5: 14 self-tests passed; 22 originals inspected.
Door membership inventory: 716 closed unlisted, 10 opening
unlisted, 2 opening listed, 7 waiting listed, 3 closing listed.
Six reciprocal active pairs, state pairs (1,1):1, (2,2):3,
(3,3):1, (3,2):1. No linked door walls observed. Both archive
hashes unchanged (1ff1914da1a4927db6e8e3f617d2b97ecd6ddd999c861911d99e8002c5f90af0
and 2a0f11c1cd2f8b73c34b1ac58bf591790affae5d353097392213c137db4a2a5c).
Ten new fixtures passed baseline=True; normal --self-test
requires three rejections/seven acceptances. Locally used
scripts match final Git blobs:
inspect_d1_saved_models.py fa84cf0bd53234178b4bb825092f1174ba05dce9,
verify_d1_streaming_positions.py ea7f377838dba304fdd69dc98b5209e15ef56446,
inspect_d1_side_textures.py 8e73a6bd12a2b50d9228e45b3973ed014338ea96.
Other dependencies extracted unchanged from the verified
#122 script archive. No new local C89 compilation, no new
private mutation matrices. New CLI integration pending CI.

#122 CI passed. Diagnostic ZIP 16695776827 SHA-256
834ecaf274cb44b91cdb89e15a1bb4d87ee6e2b6e2bacea984667adbe69a3362,
scripts ZIP 16696095872 SHA-256
a9c48e473d662cab57890bbcdfaa366764dc31581c0837c85091029797f97f4f.
Five internal diagnostic checksums verified; build commit
9584da0d4eb68955ad5fb30c967d2cd1d597c256 verified.
Reran 332 structure, 184 PIG, 32 object, 14 Python tests,
all twelve integration groups including eleven door time
cases. No new writer authorization.

### Linked door prerequisites (#125)

Local Python 3.13.5. Reused the verified #123 CI artifact;
diagnostic ZIP 16697247693 SHA-256
8789f75f41f25c1c2c7312b9352b8bec08c5fa2ced487a2db61d418ebf2ba6b8,
script ZIP 16697272489 SHA-256
fee7fe88fbec1bcb20e459805154c2809a16e7128ba2be4e7aafad2c630f16b0.
All five internal diagnostic checksums matched; build commit
251fd065ffb3fefcf543e4863a9815ace8f42980 is the test merge of
#123 into its base. Reran 332 structure, 184 PIG, 32 object,
14 Python tests and all 13 prior integrated groups with
byte preservation.

From the extracted scripts directory:
```sh
python inspect_d1_saved_models.py \
  --archive /private/updated-installations.7z \
  --root Descent-14 --root Descent-14a --root Descent-15 \
  --root DescentAnniversary-14a --root Descent-Venture-14a \
  --fallback Descent-LevelsOfTheWorld \
  --special /private/special.7z --special-root Descent-15
python -m py_compile verify_d1_streaming_positions.py
python -c 'from verify_d1_streaming_positions import linked_door_self_test; from pathlib import Path; linked_door_self_test(Path("/path/to/pr123/dms-d1-structure-tests").resolve(), baseline=True)'
```
22 originals inventoried, 738 door walls, no linked wall
observed for a door. Both archive hashes unchanged:
1ff1914da1a4927db6e8e3f617d2b97ecd6ddd999c861911d99e8002c5f90af0
and 2a0f11c1cd2f8b73c34b1ac58bf591790affae5d353097392213c137db4a2a5c.
No full private mutation matrix in this increment. Nine
new baseline fixtures passed with byte preservation. New
--self-test on #125 CLI expects five acceptances and four
rejections. Locally used script blobs verified against Git:
verify_d1_streaming_positions.py f25c85725e528cbad0622b66f9174de07ed0092c,
inspect_d1_saved_models.py fa84cf0bd53234178b4bb825092f1174ba05dce9,
inspect_d1_side_textures.py 8e73a6bd12a2b50d9228e45b3973ed014338ea96.
Other scripts extracted unchanged from #123 ZIP. Direct
checkout remains blocked by DNS. The new C89 parser source
was edited via the repository API, not compiled locally.
CI pending; no original-game test or new writer rule.

### Linked door opposite ownership and reserve (#126)

Local Python 3.13.5, verified #125 artifact:
diagnostics 16697893011 SHA-256
c9950504e5f115bea8514d0b6f437387b1782cecaf4e0eb711b74b519cae3939,
scripts 16697817737 SHA-256
8757ae5dc1f350cf834b83f24c0b540b7c2464a4e977d9b77a89f0c1a8d5e473.
All five internal diagnostic checksums matched; build commit
2e4c458d671003acc3f4124f83a4be27aa0790cc is the #125 test merge.
Reran 332 structure, 184 PIG, 32 object, 14 Python and 14
integration groups on this artifact, all passed.

From the scripts directory, run the existing inventory as
in #125 with the same two archives and roots, without --library.
Observed 22 saves, 738 door walls, six active doors total,
no linked door walls. Both archive hashes unchanged from #125.

```sh
python -m py_compile verify_d1_streaming_positions.py
python -c 'from verify_d1_streaming_positions import door_reserve_self_test; from pathlib import Path; door_reserve_self_test(Path("/path/to/pr125/dms-d1-structure-tests").resolve(), baseline=True)'
```

All nine new baseline cases passed, including byte preservation;
51 entries rejected by the existing count rule. The normal
--self-test on the new CLI expects five acceptances and four
rejections. Local tested script Git blob:
verify_d1_streaming_positions.py 025474e8887c4fc9a49f2e060fd43e9653127f39.
Unchanged inventory script came from the checksum-verified
#125 script ZIP. New streaming-parser C source edited via
repository API, not locally compiled; CI pending.
No new private mutation matrices or original-game tests.

### D1 Eclip inventory (PR #127, #54)

Python 3.13.5; existing audit_d1_assets.py libarchive helper for 7z
input. Run from repository root:

```sh
python modern/tools/inspect_d1_eclips.py --self-test
python modern/tools/inspect_d1_eclips.py --archive /private/variants.7z
python modern/tools/inspect_d1_eclips.py /private/DESCENT.PIG
```

Reference PIG SHA-256:
093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe.
Only matching PIGs are interpreted; no unsupported layout inferred.
12 synthetic cases passed, 24 archive PIG occurrences / five matching
reference occurrences, 55 declared effects, 46 destination effects,
293 destination frame references, zero findings under the diagnostic
scope. The input archive SHA-256 was unchanged. The separate special
save archive is not needed for this resource-only research. Tested
script blob 61be5831786555e5f3015bda2772e56fe8f05ff9; reused helper
blob 0c98205299c2cac98ac6680830ecf3ae5ba54776. Direct checkout DNS
failed, so the helper was reconstructed byte-identically from GitHub
and the new script tested locally before upload. Reproduction:
fetch these two scripts from the same revision and use the commands
above. No new C89 test, no new game execution, no private data committed.

### Direct Eclip prerequisite mutation matrix (PR #128)

Use GCC 14.2.0, Python 3.13.5 and the existing libarchive helper.
From repository root, run in a clean test directory if using the
C test executable without arguments (it creates a synthetic fixture):

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/dms-pig-tests
/tmp/dms-pig-tests
python modern/tools/verify_d1_eclip_basics.py /tmp/dms-pig-tests
python modern/tools/verify_d1_eclip_basics.py /tmp/dms-pig-tests \
  --archive /private/variants.7z
```

Expected local results: 224 C checks, zero failures; synthetic
matrix 33 trials (15/18); matching PIG matrix 1207 trials (517/690),
five matching reference PIG occurrences. Input SHA-256 unchanged.
Only temporary private copies are mutated and restored. The existing
archive helper and same fingerprint as #127 are used.
Direct checkout DNS unavailable; local source files were reconstructed
byte-identically from the GitHub content and verified using git
hash-object. Exact tested blobs:

- dms_d1_pig.c: d462d1bc02644133757ccf015e35bfeaa9540bc2
- dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- test_d1_pig.c: 6b0b749813b2351be8c6ac3df5eaec552ae7aa49
- verify_d1_eclip_basics.py: c7d436cba96210fab21d6c93a6b7f6479f58839d
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776

No separate original-game run, full parser or prior private matrices.

### Critical Eclip reference matrix (PR #129)

From the repository root, GCC 14.2.0 and Python 3.13.5,
existing libarchive helper and #128 synthetic fixture:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/dms-pig-tests
/tmp/dms-pig-tests
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/dms-pig-fast
python modern/tools/verify_d1_eclip_critical.py /tmp/dms-pig-fast \
  --archive /private/variants.7z
```

Use a clean test directory for the C self-test. The complete plain
matrix (sanitized matrix timed out) compares a separate signed-field
Python oracle with the compiled reader on temporary PIG copies:
31 synthetic trials (19 accepted, 12 rejected), 1668 reference
trials (894 accepted, 774 rejected), 5 matching occurrences, archive
hash unchanged. C89 sanitizer self-test: 273/273. Reference SHA-256
and archive dependency as in #128. Direct checkout DNS unavailable;
retained #128 source files were checked against dev Git blobs.
The final tested blob IDs are:

- dms_d1_pig.c: 448990e7f832f6f67af962932157a37b3ed8926f
- dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- test_d1_pig.c: 6426b5078edbf7705cc880d118995e8e4f911d9a
- verify_d1_eclip_critical.py: bbae04e3355b17069800eea45a4ece18185b9eef
- verify_d1_eclip_basics.py: c7d436cba96210fab21d6c93a6b7f6479f58839d
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776

No previous private matrices, full parser or original-game run.
The older direct-only Python matrix needs scope-aware expectations
before rerun on targets with incoming critical references.

### Eclip destruction resource inventory (PR #130)

Python 3.13.5, existing libarchive helper. From the repository root:

```sh
python modern/tools/inspect_d1_eclip_destruction.py --self-test
python modern/tools/inspect_d1_eclip_destruction.py --self-test /private/variants.7z
```

Only the known Registered reference PIG is interpreted (SHA-256
093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe).
Actual local result: 14 synthetic cases passed, five matching PIG
occurrences, 37 wall paging sources (9 texture, 37 Vclip, 9 Eclip
links), nine potential collision source clips with one-shot links,
zero findings. Archive SHA-256 unchanged. Direct checkout DNS failed;
existing audit_d1_assets.py was reconstructed and checked against its
Git blob. Local Git blobs:

- inspect_d1_eclip_destruction.py: eff2c217b8e78f97507326436818a830a2ebb161
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776

Only aggregate results are printed for matching PIGs; no game data
committed. Research only, no C89 test or write authorization.

### Destruction paging boundary matrix (PR #131)

Use GCC 14.2.0, Python 3.13.5 and the existing libarchive helper.
From repository root on the Linux host:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -fPIC -shared \
  -fsanitize=undefined modern/core/dms_d1_pig.c -o /tmp/dms-pig.so
UBSAN_OPTIONS=halt_on_error=1 python modern/tools/verify_d1_destruction_paging.py \
  /tmp/dms-pig.so --archive /private/variants.7z
```

Without --archive run only the synthetic cases. The host ctypes
metadata layout mirrors the existing public C struct; this is
not a DOS/Win16 ABI test. The independent paging oracle compares
acceptance/rejection and verifies cleared output on rejection.
Actual final local result: 39 synthetic trials (27/12), 1092
private reference trials (722/370), five matching occurrences,
archive SHA-256 unchanged. All temporary mutation copies restored.
The pre-optimization matrix also passed. Reconstructed source
and archive helper checked against GitHub because direct
checkout DNS remains unavailable. Exact final tested blobs:

- dms_d1_pig.c: d13e2f07958a50736836bf040271b51361cb42b6
- dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- verify_d1_destruction_paging.py: de85967e50893fc1bc683c7cc8edf19921830254
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776

New regressions in test_d1_pig.c are configured but were not
compiled/run locally; full CI pending. Earlier independent
matrices, previous CI artifacts and original game not rerun.

### Monitor hit prerequisite matrix (PR #132)

GCC 14.2.0, Python 3.13.5, existing libarchive helper. Obtain
the #131 source revision separately (e.g. merged dev commit
4791ffc536272b1c862b0aaeeb967b914486880e, before #132).
From the new checkout, with BASELINE pointing at that checkout:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -fPIC -shared \
  "$BASELINE/modern/core/dms_d1_pig.c" -o /tmp/dms131.so
cc -std=c89 -pedantic -Wall -Wextra -Werror -fPIC -shared \
  -fsanitize=undefined modern/core/dms_d1_pig.c -o /tmp/dms132.so
UBSAN_OPTIONS=halt_on_error=1 python modern/tools/verify_d1_monitor_hit.py \
  /tmp/dms131.so /tmp/dms132.so --archive /private/variants.7z
```

Actual results: 60 synthetic trials (26/34), 3874 reference trials
(1897/1977), five matching PIG occurrences, archive hash unchanged.
The baseline checks earlier prerequisites; the independent Python
oracle checks the new rules, including cleared failure output and
restored mutation copies. With the corrected shared fixture, the 60
synthetic tests were rerun successfully. The prior reference run
used the earlier fixture module (de85967e50893fc1bc683c7cc8edf19921830254);
the fixture change does not modify archive input. Local tested blobs:

- #131 baseline dms_d1_pig.c: d13e2f07958a50736836bf040271b51361cb42b6
- #132 dms_d1_pig.c: efc2431883195a1f66d9708b2f6eeae82d8cbd60
- dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- verify_d1_monitor_hit.py: bfa77449d5b037c7abd02e9b432d6978e558ec4d
- updated verify_d1_destruction_paging.py: d6f424e33fdfc99c9a955bd916b8f6caaedb1252
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776

Direct checkout DNS failed; reconstructed sources compared by git
hash-object. The existing C89 and integrated Python fixtures now
explicitly initialize absent TmapInfo links; their new versions
await CI. Older single-rule mutation matrices use their corresponding
reader revisions, not the stronger #132 policy without adapting
their expected results. No separate prior artifact rerun.

### Eclip clock and one-shot completion model (PR #133)

Python 3.13.5 with existing libarchive helper, from repository root:

```sh
python modern/tools/inspect_d1_eclip_clock.py --self-test
python modern/tools/inspect_d1_eclip_clock.py --self-test /private/variants.7z
```

Only fingerprint-matched reference PIGs are interpreted (same SHA-256
as #132). Actual local result: 22376 independent loop comparisons,
four explicit completion cases, all passed. 46 direct effects, seven
distinct one-shot targets; raw durations 72..16384, all 46 raw timer
values differ from duration, no negative raw timer. Normal catch-up
bound at most 183 for an individual reference direct clip. One-shot
duration products 32766..32768. Five matching occurrences, archive
SHA-256 unchanged. No engine runtime test.
Direct checkout DNS unavailable; local tested script and reused
archive helper compared against GitHub blobs:

- inspect_d1_eclip_clock.py: b9062cbd951befac1551b9a98128b3f8a586c9a3
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776

The two SVGs were rendered and visually inspected locally with
CairoSVG 2.8.2. Reproduce the render (output directory chosen locally):

```sh
python -m cairosvg docs/research/figures/d1-eclip-ownership.svg -o /tmp/eclip-ownership.png
python -m cairosvg docs/research/figures/d1-eclip-clock-boundary.svg -o /tmp/eclip-clock.png
```

The initial render used the equivalent cairosvg.svg2png Python API
on both SVG files. Rendered SVG blobs:
34c3baf76dbf2fbc65fe7347723102c122881b10 and
044e7b8831c20bdcd60ef984b73de1a7f1b230bd. No new C89 tests or
prior artifact/mutation reruns for this research-only change.

### One-shot texture restore inventory (PR #134)

Python 3.13.5 and existing libarchive helper. From repository root:

```sh
python modern/tools/inspect_d1_oneshot_restore.py --self-test
python modern/tools/inspect_d1_oneshot_restore.py --self-test \
  --archive /private/variants.7z \
  --root Descent-14 --root Descent-14a --root Descent-15 \
  --root DescentAnniversary-14a --root Descent-Venture-14a \
  --fallback Descent-LevelsOfTheWorld \
  --special /private/special.7z --special-root Descent-15
```

Use the same explicitly matched corpus and assumptions as the
previous private reference inventory. Actual result: nine synthetic
checks; 22 saves, 11 distinct RDLs, 50244 side records, 29952
candidate face observations. Seven temporary texture roles, nine
source/final pairs. Six initial and six saved temporary-role
observations, all unchanged including orientation bits; zero newly
observed temporary-role assignments; four source-to-final
candidates. Both archive hashes unchanged. No private member paths
or raw saves printed or committed.

The prior #133 GitHub Actions script ZIP (artifact 16762715859,
SHA-256 2a6ce9cc5809bb0b5b380425320889ecbe68a675942621c50ff9c6f7503c021c)
provided the reused modules because direct Git DNS is still
unavailable. Local tested blob IDs:

- inspect_d1_oneshot_restore.py: 7b68a21863043580c3b780187325233a9ae3f8db
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- verify_d1_archive_positions.py: e0890c80207542cca88594a1d027a8535cbc353a
- inspect_d1_layout.py: 7d4689f406f45c8560410eaa32efef78f23284f6
- inspect_d1_side_textures.py: 8e73a6bd12a2b50d9228e45b3973ed014338ea96

The new SVG was rendered and visually inspected locally using
CairoSVG:

```sh
python -m cairosvg docs/research/figures/d1-oneshot-restore.svg -o /tmp/oneshot-restore.png
```

SVG blob 7c5b2885ac45043897560d9c2c5a23c4f9351d5e.
No C89 tests or original-game runtime reproduction in this
research-only step. The earlier diagnostic executable artifact
and mutation matrices were not rerun.

### Eclip sound consumer inventory (PR #135, #54)

Python 3.12.16, standard library only. From the repository root:

```sh
python modern/tools/inspect_d1_eclip_sounds.py --self-test
python modern/tools/inspect_d1_eclip_sounds.py --self-test /path/to/DESCENT.PIG
```

The script requires the exact Registered reference fingerprint already
documented in D1_PIG_METADATA.md. One matching PIG was read; no previous
archive or executable test rerun. 11 translation, 11 mutation and six
inventory/boundary cases passed. Input hash unchanged; no sound payload
exported or played. See the illustrated report for aggregate findings
and limitations. The translation model does not test the retail driver.

Tested script blob: 4efd1a7757651900f64b206031b592adbd9b6af8.
Illustrations rendered and inspected with Inkscape 1.4:

```sh
inkscape docs/research/figures/d1-eclip-sound-consumers.svg --export-type=png --export-filename=/tmp/d1-eclip-sound-consumers.png
inkscape docs/research/figures/d1-eclip-sound-mapping.svg --export-type=png --export-filename=/tmp/d1-eclip-sound-mapping.png
```

SVG blobs: a6251f3d73341c7b2963f5c44d26baefb123e9d1 and
83974c957f164a77abc41de96653bc08c43d8678. Direct checkout transport
authentication unavailable; GitHub connector used. No C89 changes.

### Sound directory and alternate table matrix (PR #136, #54)

Local GCC 12.2.0, Python 3.12.16, strict ANSI C89 and UBSan.
Use the merge commit of #135 (dac804b5fc17fbd2ebcd7cfb619d68ec80981fb6)
as the baseline. From the new checkout (old worktree path must be free):

```sh
git worktree add --detach /tmp/dms-sound-old dac804b5fc17fbd2ebcd7cfb619d68ec80981fb6
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all /tmp/dms-sound-old/modern/core/dms_d1_pig.c /tmp/dms-sound-old/modern/tests/test_d1_pig.c -o /tmp/dms-pig-old
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/dms-pig-new
/tmp/dms-pig-old
/tmp/dms-pig-new
python modern/tools/verify_d1_sound_directory.py /tmp/dms-pig-old /tmp/dms-pig-new --pig /path/to/DESCENT.PIG
python modern/tools/verify_d1_eclip_basics.py /tmp/dms-pig-new
```

Add `--large-sparse` to the sound matrix only on a filesystem
supporting cheap 2 GiB sparse files and a host with 64-bit C long.
It creates temporary sparse files of sizes 2^31-1 and 2^31, not
original game files. The aggregate length test uses ~9 MB synthetic
overlapping sound spans, checks the exact signed allocation limit
and one beyond. The script imports the existing synthetic Eclip
fixture and reference hash; no new dependency besides the existing
Python helpers. Old reader acceptance plus independent Python
oracle determines expected results; successful reader stdout must
match the old reader. No original is modified.

Actual results: baseline 352, new 394 C89 checks, zero failures.
Synthetic matrix 1289 (775/514), allocation 2 (1/1), sparse size
2 (1/1), reference matrix 2537 (1447/1090); SHA-256 unchanged.
Existing basic Eclip synthetic 33 (15/18). Local fixture and
matrix test blobs:

- old reader: efc2431883195a1f66d9708b2f6eeae82d8cbd60
- old tests: 135b206740f59f2f4d10388fa8614fda9594c769
- new reader: 8782ff4b74aeda8e1c307e55489fd6dc9932f5f3
- new tests: 8bffa20bed40181db22577932310c5e97d6f4366
- verify_d1_sound_directory.py: d0826aa453b3a8659b6e3b72efa086f918f8336b
- dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- verify_d1_eclip_basics.py: a4083103b1d83e595569fdf24b643cd07bcd2a5c
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776

Direct checkout unavailable; verified base blobs recovered through
GitHub connector. Rendered and checked illustration using Inkscape 1.4:

```sh
inkscape docs/research/figures/d1-sound-directory-bounds.svg --export-type=png --export-filename=/tmp/d1-sound-directory-bounds.png
```

SVG blob b5bfd272f66c7d21e8a70a4a1168d7a0cc5da7a3.
CI separate; previous private save/archive matrices and retail
game execution not repeated.

### Registered DOS sound translation anchors (follow-up to #136, #54)

Python 3.12.16, GNU objdump 2.44 and the existing libarchive
helper. From the repository root:

```sh
python modern/tools/inspect_d1_retail_sound.py --self-test
python modern/tools/inspect_d1_retail_sound.py --self-test /private/variants.7z
inkscape docs/research/figures/d1-retail-sound-reference.svg --export-type=png --export-filename=/tmp/d1-retail-sound-reference.png
```

Only the exact EXE and PIG fingerprints in D1_PIG_METADATA.md
are accepted. The script selects matching archive occurrences,
extracts the LE code object into a private temporary file for
objdump, verifies branch/operand anchors, and inventories clip
fields and their mapped IDs. No disassembly dump, member paths,
samples or original assets are exported. The anchors corroborate
the manually inspected branch paths; they do not constitute
an emulator or a proof about all possible callers. The model
deliberately separates an unregistered in-bounds slot from a
physical out-of-bounds index. 17 synthetic cases and 72 static
anchors passed; one matching EXE, five matching PIG occurrences;
archive SHA-256 unchanged. Rendered SVG visually checked.
No original-game execution, no C89 change, earlier private
save/archive mutation matrices not rerun.

Tested Git blobs:

- inspect_d1_retail_sound.py: 0db9105866618377c55b7a14dc943f2203e515c7
- inspect_d1_normal_profile.py: 59ffce5ff847ac7f33bf5ebd31a2d3b2d1f2810b
- inspect_d1_eclip_sounds.py: 4efd1a7757651900f64b206031b592adbd9b6af8
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- d1-retail-sound-reference.svg: 2aeace787d1c7b276acd7ff86b5d46e5285f122b

Direct checkout unavailable; matching source blobs recovered via
the GitHub connector.

### Active Eclip/Vclip sound-ID bounds matrix (after PR #137, #54)

Local GCC 14.2.0, Python 3.12.16, GNU libarchive helper, strict
C89 and UBSan. The merge commit of #137
(55577c3fba4bc78ec2f437d33b1c2b911a37f2c2) is the baseline.
From the new checkout (worktree paths must be free):

```sh
git worktree add --detach /tmp/dms-active-old 55577c3fba4bc78ec2f437d33b1c2b911a37f2c2
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all /tmp/dms-active-old/modern/core/dms_d1_pig.c /tmp/dms-active-old/modern/tests/test_d1_pig.c -o /tmp/dms-active-old-reader
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/dms-active-new-reader
/tmp/dms-active-old-reader
/tmp/dms-active-new-reader
python modern/tools/verify_d1_active_sounds.py /tmp/dms-active-old-reader /tmp/dms-active-new-reader --archive /private/variants.7z
python modern/tools/verify_d1_eclip_basics.py /tmp/dms-active-new-reader
```

The previous #136 synthetic sound-directory/size regressions must
use its documented pre-#136 baseline, not the #137 reader:

```sh
git worktree add --detach /tmp/dms-pre-directory dac804b5fc17fbd2ebcd7cfb619d68ec80981fb6
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all /tmp/dms-pre-directory/modern/core/dms_d1_pig.c /tmp/dms-pre-directory/modern/tests/test_d1_pig.c -o /tmp/dms-pre-directory-reader
python modern/tools/verify_d1_sound_directory.py /tmp/dms-pre-directory-reader /tmp/dms-active-new-reader --large-sparse
```

Use --large-sparse only on cheap sparse filesystems and a host
with 64-bit long. On reference input do not reuse the prior
directory-only oracle to predict every new active-reference decision;
the new matrix compares the previous reader with the independent
active-consumer oracle. Each accepted metadata summary must match
the previous reader. The script patches and restores a temporary
copy, not the original PIG, and reuses the exact fingerprint gate.
Original archive SHA-256 unchanged. Counts: baseline 394, new 463
C89 checks, zero failures. Synthetic 4356 (3752/604), reference
4231 (3490/741), five matching occurrences; existing basic
Eclip 33 (15/18), directory synthetic 1289 (775/514), allocation
2 (1/1), sparse file size 2 (1/1). Original-game playback and
earlier private save/archive matrices not rerun.

Local tested Git blobs:

- baseline dms_d1_pig.c: 8782ff4b74aeda8e1c307e55489fd6dc9932f5f3
- baseline test_d1_pig.c: 8bffa20bed40181db22577932310c5e97d6f4366
- new dms_d1_pig.c: 4f62c3a86e47d93a1fb77d51754f3e15523f2433
- new test_d1_pig.c: a1ff576aa0cf2f23622f4a953a6f7e9549cc230e
- dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- verify_d1_active_sounds.py: 1e467824132840e81d198182795149129412a4cd
- verify_d1_sound_directory.py: d0826aa453b3a8659b6e3b72efa086f918f8336b
- verify_d1_eclip_basics.py: a4083103b1d83e595569fdf24b643cd07bcd2a5c
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776

For the pre-#136 synthetic rerun the existing earlier locally
compiled baseline executable was used (source blobs
efc2431883195a1f66d9708b2f6eeae82d8cbd60 and
135b206740f59f2f4d10388fa8614fda9594c769). Direct checkout
unavailable; base source blobs matched GitHub. Diagram rendered
and inspected using Inkscape 1.4:

```sh
inkscape docs/research/figures/d1-active-sound-bounds.svg --export-type=png --export-filename=/tmp/d1-active-sound-bounds.png
```

SVG blob f4d8c82aa0d9a038d813a38d7c5e23f42a106cc8. CI separate.

### Wall bitmap dimensions, UVs and rotations (after PR #138, #54)

Python 3.12.16 and existing libarchive helper. From the repository root:

```sh
python modern/tools/inspect_d1_wall_bitmaps.py --self-test
python modern/tools/inspect_d1_wall_bitmaps.py --self-test --archive /private/variants.7z
inkscape docs/research/figures/d1-uv-coordinates.svg --export-type=png --export-filename=/tmp/d1-uv-coordinates.png
inkscape docs/research/figures/d1-wall-texture-rotation.svg --export-type=png --export-filename=/tmp/d1-wall-texture-rotation.png
```

The tool uses the exact Registered PIG fingerprint and pairs only
Descent HOG files in matching installation roots. Redundant HOGs
and RDLs are deduplicated by SHA-256; no private save files read,
no originals republished, pixels not decoded. It reads bitmap
headers, the RLE size word for compressed records, mapping tables
and original compiled RDL UVLs via the existing mine_sides helper
(now with optional aligned UVL output; prior return values
unchanged). Actual results: 5 matching roots with HOG, 2 distinct
HOGs, 30 distinct RDLs; archive SHA-256 unchanged. 1555 bitmap
records, 998 64x64, 557 other dimensions, 1472 RLE; zero bad
offsets/basic spans. 765 potential wall source IDs, 592 distinct
low-memory targets, all registered 64x64. 58502 stored UVL
faces, 56932 outside unit interval, 468016 UV components.
See illustrated report for full aggregate inventory and limitations.

Synthetic: 65536 signed-coordinate cases, four 4096-coordinate
rotation bijections, six dimension/translation cases, eleven
directory/candidate assertions, compiled-face and corner checks.
Both SVGs rendered with Inkscape 1.4 and visually inspected.
Direct checkout unavailable; base helper blobs matched GitHub.
Tested Git blobs:

- inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- verify_d1_eclip_basics.py: a4083103b1d83e595569fdf24b643cd07bcd2a5c
- d1-uv-coordinates.svg: 3a8eedca769e410a22e181a73692a57a6b3f66ba
- d1-wall-texture-rotation.svg: dfe0b89ea11a91e55fc7c0371ca1bc854da9adef

No C89 code or runtime game test in this step; earlier complete
save/archive matrices not rerun.

## D1 bitmap bounds: differential C89 verification (PR #140)

Run from the repo root on a host with Python 3, GCC and (for an
optional private reference archive) the archive helper's dependencies:

```sh
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined \
    -I modern/core modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c \
    -o /tmp/pig-new
/tmp/pig-new

# Compile the same two sources from the exact merged #139 checkout
# (d4744ee0062eb5feb3d7e72039bc6a8ed6143c00) as /tmp/pig-old.
python modern/tools/verify_d1_bitmap_bounds.py /tmp/pig-old /tmp/pig-new
# Optional locally held archive; no private input is checked in.
python modern/tools/verify_d1_bitmap_bounds.py /tmp/pig-old /tmp/pig-new \
    --archive /path/to/local-reference.7z
```

The independent Python predicate combines the previous reader's
acceptance with the candidate-set and span rules. Accepted stdout
must be identical. The script creates and restores temporary copies;
the reference is fingerprint-gated and the archive SHA-256 checked
before/after. No original payload is emitted. Coverage includes
raw and RLE, wall and non-wall shapes, wide dimensions, offset and
size-word edges, placeholder, one-hop translation, unused entries,
frame and critical-link mutations. C89 unit tests additionally
exercise multi-header blocks, static/advancing critical substitutes,
paging-only and backwards links, and shared sound-directory positioning.

Observed local results (strict C89 + UBSan): 565 C checks, zero
failures; 302 synthetic mutations (205 accepted, 97 rejected);
730 reference mutations (394 accepted, 336 rejected); 5 matching
PIG occurrences, archive unchanged. Earlier synthetic Eclip
33/33, sound directory 1289/1289 plus aggregate and sparse-boundary
2/2 each (using the pre-#136 baseline), active sound 4356/4356
(using pre-#138 baseline). Earlier fixture helpers now optionally
supply valid synthetic 64x64 raw bitmaps and keep sound headers
before the shared payload. No historical reference-only or full
private save matrices rerun.

Tested Git blobs:
- modern/core/dms_d1_pig.c: 6969f68ba248f49590d5df25f538f35ca3d8782a
- modern/tests/test_d1_pig.c: 9a3de3bf633176394525c4798e2a5a672537bb3c
- verify_d1_bitmap_bounds.py: e83e6b7c14e2ae3644d3370da6737aa3a06cec0b
- verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- verify_d1_sound_directory.py: 98f92aa61a54583715c01f840a00aae101124a50
- docs/research/figures/d1-bitmap-bounds.svg: 2ecfcb1bce258649edc3d9c22262e03a6770504b (rendered and inspected)

Local source files reconstructed from exact base blobs, not a
full Git checkout. RLE row decoding and cache arithmetic are
outside this increment. See [format notes](../../docs/file-formats/D1_PIG_METADATA.md).

## D1 RLE row structure research (PR #141)

Run from the repository root with Python 3. No proprietary
resource is required for the synthetic tests. The optional 7z
reader uses libarchive via ctypes; the reference PIG is gated
by the same Registered SHA-256 as the preceding tools.

```sh
python modern/tools/inspect_d1_rle_rows.py --self-test
python modern/tools/inspect_d1_rle_rows.py --self-test --archive /path/to/local-reference.7z
# Alternatively, a separately held fingerprint-matched PIG:
python modern/tools/inspect_d1_rle_rows.py --pig /path/to/DESCENT.PIG
inkscape docs/research/figures/d1-rle-rows.svg --export-type=png --export-filename=/tmp/d1-rle-rows.png
```

The audit reuses the #139 directory and wall-candidate helpers.
It checks each RLE block against the total-size word, byte row
lengths, grammar and exact decoded width; no decoded pixel is
stored or written. Only aggregate counts/ranges are printed.
Normal, low-memory and union candidate counts can overlap.
Synthetic tests compare the exact bounded token-count model
against a regular grammar; they also exercise all run-count/value
pairs and malformed row/table boundaries. One-pixel run values
are not restricted to a particular palette range.

Observed with Python 3.12.16, libarchive.so.13 and Inkscape 1.4:
77,130 small grammar/width comparisons, 256 literal candidates,
7,936 run-count/value pairs, 1,024 generated rows (three checks
each), 8 positive/15 negative block cases all pass. All 1,472
RLE records, 85,020 rows, no outlier; 83 raw records excluded.
2,755,893 compressed bytes vs 5,858,546 raw-equivalent bytes;
five identical reference PIG occurrences; archive unchanged.
The SVG example and maximum block extent are included in the tests.
SVG rendered and visually inspected. Source basis and detailed
inventory: [format notes](../../docs/file-formats/D1_PIG_METADATA.md).

Exact local and GitHub source blobs used:
- inspect_d1_rle_rows.py: 1d5f2207e27b834b7bfa85dc328421166273acd9
- inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- docs/research/figures/d1-rle-rows.svg: 19f65892ec55759bc4f9be9d853ec046aee5eb1f

No local full checkout available; reused helper files matched the
actual merged base blobs. No new C89 code or Windows build, no
full save/archive mutation matrix or original game runtime rerun.

## D1 streamed RLE validation: C89 differential tests (PR #142)

Build the reader and unit test from the repo root with GCC:

```sh
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined \
    -I modern/core modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c \
    -o /tmp/pig-new
/tmp/pig-new
# Compile the same files from merged #141 (a1e92abe10137001934c327843c7a0c46698cd37)
# as /tmp/pig-old.
python modern/tools/verify_d1_rle_rows.py /tmp/pig-old /tmp/pig-new
python modern/tools/verify_d1_rle_rows.py /tmp/pig-old /tmp/pig-new \
    --archive /path/to/local-reference.7z
# Compile merged #139 (d4744ee0062eb5feb3d7e72039bc6a8ed6143c00)
# as /tmp/pig-pre140; reuse previous bitmap tests with stricter predicate.
python modern/tools/verify_d1_bitmap_bounds.py /tmp/pig-pre140 /tmp/pig-new \
    --rle --archive /path/to/local-reference.7z
# The archived baseline without row validation continues to use the
# former bitmap-only oracle (no --rle). Its synthetic RLE fixture is now
# a real encoded block instead of a size-only placeholder.
inkscape docs/research/figures/d1-rle-intuition.svg --export-type=png --export-filename=/tmp/d1-rle-intuition.png
```

The new differential script uses the source-derived independent
Python row model from #141 (with bytes-and-dimensions keyed
cache for unchanged blocks). The previous C89 reader supplies
the existing prerequisite predicate; all accepted diagnostic
stdout must be byte-identical. Reference input fingerprint
gated, temporary copies restored after each mutation, archive
SHA-256 verified. RLE cases cover width, height, large width
flag, size, row length, token positions, row end, adjacent
lengths with unchanged sum, zero dimensions, wide and maximum
block size, and both illustrated encodings. For the reference
choose representative wall/non-wall records and width, height,
size extremes; this is not an exhaustive all-reference-byte
mutation test.

Observed Python 3.12.16 and strict GCC C89/UBSan:
- Local C89 unit test 603 checks, zero failures; baseline 565.
- Row matrix: 426 synthetic (124 accepted/302 rejected), 705
  reference (178/527), nine synthetic and eight reference RLE
  records selected for mutation.
- Bitmap+row matrix: 302 synthetic (203/99), 730 reference
  (338/392); five matching archive occurrences per run.
- Synthetic Eclip 33/33; sound directory 1289/1289, aggregate
  2/2 and sparse 2/2 using pre-#136 baseline; active sound
  4356/4356 using pre-#138 baseline.

Tested Git blobs (exact local source reconstructed from the
merged base, not a full repository checkout):
- modern/core/dms_d1_pig.c: 2279bd0e7c36b635fef1bd6b68c9f6a8643af554
- modern/core/dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- modern/tests/test_d1_pig.c: d8aa4494d9b19c219ed7c122e76d2ede4109eea0
- verify_d1_bitmap_bounds.py: f43b17dd21aa8a28520e4f66728dec1584b320c8
- verify_d1_rle_rows.py: edd0cca771ba638c29c4e25806d16d24f0a31344
- inspect_d1_rle_rows.py: 1d5f2207e27b834b7bfa85dc328421166273acd9
- inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- verify_d1_sound_directory.py: 98f92aa61a54583715c01f840a00aae101124a50
- verify_d1_active_sounds.py: 1e467824132840e81d198182795149129412a4cd
- docs/research/figures/d1-rle-intuition.svg: 3ee66826f3797bb6b36b5daeaa5e2ee4fe794128 (rendered and inspected)

No local Windows/DOS/Win16 builds, original game runtime or
complete private save matrix rerun; no full paging/cache proof.

### PR #143: D1 model texture indirection and low-memory inventory

Run the read-only source-derived inspector on a local
fingerprint-matching Registered 1.5 PIG or archive:

```sh
python modern/tools/inspect_d1_object_bitmaps.py --self-test --archive /path/to/local-reference.7z
# Alternatively:
python modern/tools/inspect_d1_object_bitmaps.py --self-test --pig /path/to/DESCENT.PIG
inkscape docs/research/figures/d1-object-bitmap-indirection.svg --export-type=png --export-filename=/tmp/d1-object-bitmap-indirection.png
```

Python 3.12.16, libarchive.so.13 for the archive route.
41 synthetic tests passed, including the exact illustrated
two-model shared Eclip slot and one-hop translation.
Five archive members matched SHA-256
093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe;
archive SHA-256 unchanged. Aggregate counts only, no
original data published. 78 models, 122/92 normal/low
model candidates plus 14 network candidates; all 64x64.
Combined wall/object union 898/695; 456 nonidentity
registered translations; maximum per-model modeled stored
bytes 20480 in either mode. See the format notes for
assumptions, padding/unused slot distinctions, and
limitations. The tool is an inventory, not a general
arbitrary-file validator; it relies on the reference
fingerprint and previously established prerequisites.

Exact tested Git blobs (reconstructed from base
644321449568ef6e21f2f7e5654fd2f464937050, not a full checkout):

- inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- docs/research/figures/d1-object-bitmap-indirection.svg: bcf0ddde1f0b6656e2f05ff26f3e1668f90659c4 (rendered and inspected)

No C89 change, no full cache/POF validation, original game
runtime, complete private save matrix or platform builds.

## D1 normal model bitmap validation: C89 differential tests (PR #144)

From the repository root, with free temporary worktree paths,
GCC 14.2.0, Python 3.12.16 and libarchive.so.13 for 7z archives:

```sh
git worktree add --detach /tmp/dms-pre-object d507e66794f26cf994a4cfda4bad87508e689cc7
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    /tmp/dms-pre-object/modern/core/dms_d1_pig.c /tmp/dms-pre-object/modern/tests/test_d1_pig.c -o /tmp/pig-pre-object
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/pig-model-textures
/tmp/pig-pre-object
/tmp/pig-model-textures
python modern/tools/inspect_d1_object_bitmaps.py --self-test
python modern/tools/verify_d1_object_bitmaps.py /tmp/pig-pre-object /tmp/pig-model-textures \
    --archive /path/to/local-reference.7z
# Without --archive: synthetic matrix only.
# Reuse historical baseline builds from the sections above:
python modern/tools/verify_d1_eclip_basics.py /tmp/pig-model-textures
python modern/tools/verify_d1_rle_rows.py /tmp/pig-old /tmp/pig-model-textures
python modern/tools/verify_d1_bitmap_bounds.py /tmp/pig-pre140 /tmp/pig-model-textures --rle
python modern/tools/verify_d1_sound_directory.py /tmp/dms-pre-directory-reader /tmp/pig-model-textures --large-sparse
python modern/tools/verify_d1_active_sounds.py /tmp/dms-active-old-reader /tmp/pig-model-textures
```

The archived baselines in the last four calls are #141,
#139, pre-#136 and pre-#138 respectively; build them using
the earlier instructions. Use --large-sparse only on a
cheap sparse filesystem with 64-bit long. The new script
uses the normal-only inventory functions from #143
(read_layout, model_slots, slot_map, effect_candidates)
and an independent set/shape/one-hop predicate. The old
reader contributes all earlier prerequisites. Compare
every acceptance/rejection and accepted diagnostic stdout.
Fingerprinted reference input only, restored temporary
copies, archive SHA-256 checked. All 78 reference model
descriptors plus representative used/unused tables,
texture ID/dimension, xlat and Eclip mutations; not an
exhaustive all-byte reference mutation matrix. Synthetic
paired mutations cover shared slots, static/advancing
critical targets, one-hop chains and ignored network sentinel.

Results: base 603, new 735 strict C89 checks, zero failures.
Model matrix 456 synthetic (343 accepted, 113 rejected),
1503 reference (908 accepted, 595 rejected), five matching
PIG occurrences, archive unchanged. Previous synthetic
RLE 426 (124/302), bitmap+row 302 (203/99), Eclip 33
(15/18), sound directory 1289 (775/514) plus 2 aggregate
and 2 sparse (1/1 each), active sound 4356 (3752/604),
research model 41 checks; all matched. Historical regression
matrices repeated only on synthetic input this increment.

Exact tested Git blobs (local sources reconstructed from
the merged base, not a full repository checkout):

- modern/core/dms_d1_pig.c: cac8f3226ccef2756b93dd2f9a0ccb347c9fa48d
- modern/core/dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- modern/tests/test_d1_pig.c: 1e6269e877a3e26a7014264d67bcbaeeaa7f8b93
- verify_d1_object_bitmaps.py: f1e3db3c83c15296d842fb7cc042a76489edccbd
- inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- verify_d1_rle_rows.py: edd0cca771ba638c29c4e25806d16d24f0a31344
- inspect_d1_rle_rows.py: 1d5f2207e27b834b7bfa85dc328421166273acd9
- verify_d1_bitmap_bounds.py: f43b17dd21aa8a28520e4f66728dec1584b320c8
- verify_d1_sound_directory.py: 98f92aa61a54583715c01f840a00aae101124a50
- verify_d1_active_sounds.py: 1e467824132840e81d198182795149129412a4cd

Baseline source/test blobs:
- #143: 2279bd0e7c36b635fef1bd6b68c9f6a8643af554 / d8aa4494d9b19c219ed7c122e76d2ede4109eea0
- #141: 6969f68ba248f49590d5df25f538f35ca3d8782a / 9a3de3bf633176394525c4798e2a5a672537bb3c
- #139: 4f62c3a86e47d93a1fb77d51754f3e15523f2433 / a1ff576aa0cf2f23622f4a953a6f7e9549cc230e
- pre-#136: efc2431883195a1f66d9708b2f6eeae82d8cbd60 / 135b206740f59f2f4d10388fa8614fda9594c769
- pre-#138: 8782ff4b74aeda8e1c307e55489fd6dc9932f5f3 / 8bffa20bed40181db22577932310c5e97d6f4366

No local Windows/DOS/Win16 build, complete private save
matrix, original game run, POF/LOD/network/override or cache
lifecycle validation. CI tracked separately.

## D1 polygon command inventory (PR #145 (documentation follow-up))

Read-only source-derived decoder for the fingerprint-matched
Registered 1.5 model payloads. Python 3.12.16,
libarchive.so.13 for archive input. Run from repo root:

```sh
python modern/tools/inspect_d1_polygon_commands.py --self-test --archive /path/to/local-reference.7z
# Alternative private PIG:
python modern/tools/inspect_d1_polygon_commands.py --self-test --pig /path/to/DESCENT.PIG
inkscape docs/research/figures/d1-polygon-command-stream.svg --export-type=png --export-filename=/tmp/d1-polygon-command-stream.png
```

76 synthetic opcode, boundary, graph and must-define
tests passed. Model graph tested for both sort orders,
wrapper entry, shared child (execution cost saturation),
truncation, out-of-range offsets and overlapping decoded
spans. Exact diagram stream: 186 bytes, seven commands.
Reference 78 models, 187 declared roots, 6491 unique
reachable commands, 397170 decoded of 397544 bytes,
187 two-byte gaps. All whole/separate entry summaries
have empty required-incoming set. Five members match
SHA-256 093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe;
archive SHA-256 unchanged. Output is aggregate counts.
Not an arbitrary-file security validator or actual
renderer; morph/stack/glow/geometry are limited as
documented in format notes. No C89 changes or platform
builds, game runtime or complete private save matrix.

Exact locally tested Git blobs (source reconstructed
from merged base 7ed4029594972933ddc48b032a08158d868e2491,
not a full checkout):
- inspect_d1_polygon_commands.py: 243912762617dcc38fd8e0a63974ffdc30322e86
- inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- docs/research/figures/d1-polygon-command-stream.svg: 584a96d40681e6bc4cf95a945d450faa50fbc29b (rendered and inspected)


## D1 normal polygon command structural validation (C89, following #145/#146)

From repository root, GCC 14.2.0, Python 3.12.16, libarchive.so.13
for private 7z archive input. Use a free temporary worktree path.

```sh
git worktree add --detach /tmp/dms-pre-polygon 52bcc4cd7ab2ce7c913218b445e36538ab48271b
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    /tmp/dms-pre-polygon/modern/core/dms_d1_pig.c /tmp/dms-pre-polygon/modern/tests/test_d1_pig.c -o /tmp/pig-pre-polygon
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/pig-polygon
/tmp/pig-pre-polygon
/tmp/pig-polygon
python modern/tools/inspect_d1_polygon_commands.py --self-test
python modern/tools/inspect_d1_object_bitmaps.py --self-test
python modern/tools/verify_d1_polygon_commands.py /tmp/pig-pre-polygon /tmp/pig-polygon \
    --archive /path/to/local-reference.7z
# Omit --archive for synthetic matrices including exact policy boundaries.
# Reuse historical baselines built as specified above:
python modern/tools/verify_d1_object_bitmaps.py /tmp/pig-pre-object /tmp/pig-polygon
python modern/tools/verify_d1_eclip_basics.py /tmp/pig-polygon
python modern/tools/verify_d1_rle_rows.py /tmp/pig-old /tmp/pig-polygon
python modern/tools/verify_d1_bitmap_bounds.py /tmp/pig-pre140 /tmp/pig-polygon --rle
python modern/tools/verify_d1_sound_directory.py /tmp/dms-pre-directory-reader /tmp/pig-polygon --large-sparse
python modern/tools/verify_d1_active_sounds.py /tmp/dms-active-old-reader /tmp/pig-polygon
```

Use --large-sparse only on a cheap sparse filesystem with 64-bit long.
The new differential script combines the old C89 predicate with
the independent #145 Python decoder plus a set-based frontier and
distinct-command limit. Each trial compares both outcome and
accepted stdout; all mutations are on restored temporary copies.
Every declared root across all 78 fingerprinted models and
representative opcode/operand/local boundary mutations, not an
exhaustive byte matrix. Synthetic all nine opcode coverage, shared
calls, separate roots and 128/129 pending plus 65536/65537 distinct
command limits. Five matches of SHA-256
093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe;
unchanged archive. Aggregate output only.

Results: baseline 735, new 871 C89 checks, zero failures.
Inventory self-tests 76 polygon and 41 object checks.
257 synthetic (90/167), 4 policy cases (2/2), 2513
reference (812/1701). Maximum retail frontier 17, distinct
commands 457. Prior synthetic regressions: object 456 (343/113),
Eclip 33 (15/18), RLE 426 (124/302), bitmap+RLE 302 (203/99),
sound directory 1289 (775/514) plus 2 aggregate and 2 sparse
(1/1 each), active sounds 4356 (3752/604). All matched.

Exact locally tested Git blobs (sources reconstructed from merged
base 52bcc4cd7ab2ce7c913218b445e36538ab48271b, not a full checkout):

- modern/core/dms_d1_pig.c: 71a8c471ca41a9fcc1fd8a1b888ff9745134d015
- modern/core/dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- modern/tests/test_d1_pig.c: 906ca44ea4752de1ba89b033abb4e9ec63347806
- verify_d1_polygon_commands.py: 7865fcb7d2b786b8cd8b2a5a19883c892a8d79cc
- inspect_d1_polygon_commands.py: 243912762617dcc38fd8e0a63974ffdc30322e86
- verify_d1_object_bitmaps.py: f1e3db3c83c15296d842fb7cc042a76489edccbd
- inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- inspect_d1_rle_rows.py: 1d5f2207e27b834b7bfa85dc328421166273acd9
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- verify_d1_rle_rows.py: edd0cca771ba638c29c4e25806d16d24f0a31344
- verify_d1_bitmap_bounds.py: f43b17dd21aa8a28520e4f66728dec1584b320c8
- verify_d1_sound_directory.py: 98f92aa61a54583715c01f840a00aae101124a50
- verify_d1_active_sounds.py: 1e467824132840e81d198182795149129412a4cd

Baseline source/test: cac8f3226ccef2756b93dd2f9a0ccb347c9fa48d /
1e6269e877a3e26a7014264d67bcbaeeaa7f8b93. Other baseline blobs
unchanged from preceding #144 verification section.

Structure only; no must-define enforcement, runtime cost,
instance/GLOW, morph/LOD/network/override, geometry or cache
lifecycle validation. No local DOS/Win16/Windows build,
original game run or complete private save matrix.
CI tracked separately.


## D1 normal point definitions (C89, [PR #148](https://github.com/ixylon88/DescentMaster-Revival/pull/148))

From repo root, GCC 14.2.0, Python 3.12.16, libarchive.so.13.
Use a free temporary worktree directory.

```sh
git worktree add --detach /tmp/dms-pre-point-flow 55a9b5b93139b01da0199afe74b7650a6d0a25be
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    /tmp/dms-pre-point-flow/modern/core/dms_d1_pig.c /tmp/dms-pre-point-flow/modern/tests/test_d1_pig.c -o /tmp/pig-pre-point-flow
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/pig-point-flow
/tmp/pig-pre-point-flow
/tmp/pig-point-flow
python modern/tools/inspect_d1_polygon_commands.py --self-test
python modern/tools/inspect_d1_object_bitmaps.py --self-test
python modern/tools/verify_d1_point_definitions.py /tmp/pig-pre-point-flow /tmp/pig-point-flow \
    --archive /path/to/local-reference.7z
# Without --archive: synthetic + generated/policy cases.
# Historical baselines from preceding sections:
python modern/tools/verify_d1_object_bitmaps.py /tmp/pig-pre-object /tmp/pig-point-flow
python modern/tools/verify_d1_eclip_basics.py /tmp/pig-point-flow
python modern/tools/verify_d1_rle_rows.py /tmp/pig-old /tmp/pig-point-flow
python modern/tools/verify_d1_bitmap_bounds.py /tmp/pig-pre140 /tmp/pig-point-flow --rle
python modern/tools/verify_d1_sound_directory.py /tmp/dms-pre-directory-reader /tmp/pig-point-flow --large-sparse
python modern/tools/verify_d1_active_sounds.py /tmp/dms-active-old-reader /tmp/pig-point-flow
inkscape docs/research/figures/d1-sort-point-definitions.svg --export-type=png --export-filename=/tmp/d1-sort-point-definitions.png
```

Use --large-sparse only on a cheap sparse filesystem with 64-bit
long. The new tool reuses the old mutation matrix with a
supplied predicate (the default remains the structural oracle).
The old standalone structural-only synthetic fixture intentionally
contains undefined point uses, so use the new differential tool
for the tightened reader. It combines the merged #147 predicate
with independent full per-command must-define summaries,
entry lifetime intervals and exact policy boundaries. Seed 148,
300 six-block DAGs, independently executed directly in both
sort orders for comparison; 64-level shared double-call graph;
256/257 entries, 32/33 live nonempty summaries. Reference
mutations use all 78 model descriptors and their declared roots
with representative opcode and operand boundaries. Only aggregate
counts; temporary copies restored, no assets published.
Five matches of fingerprint SHA-256
093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe;
archive unchanged.

Results: baseline 871, new 974 strict C89/UBSan checks, zero
failures. Inventory self-tests 76 polygon and 41 object.
356 synthetic (103 accepted/253 rejected), 305 graph/policy
(107/198), 2513 reference (776/1737), maximum entries 115,
maximum live nonempty summaries 14. Earlier synthetic matrices:
object 456 (343/113), Eclip 33 (15/18), RLE 426 (124/302),
bitmap+RLE 302 (203/99), sound 1289 (775/514) plus 2 aggregate
and 2 sparse (1/1 each), active sounds 4356 (3752/604).
Accepted stdout unchanged and all expected negative cases rejected.
SVG rendered and visually checked.

Exact locally tested Git blobs (reconstructed sources from
merged base 55a9b5b93139b01da0199afe74b7650a6d0a25be, not a full checkout):

- modern/core/dms_d1_pig.c: 71d4c27ca28ae081779861e34339759d2bf2b507
- modern/core/dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- modern/tests/test_d1_pig.c: c65169fd27a08db10d501301521e5bef605ce5f3
- verify_d1_point_definitions.py: be456b073fa74f6e7540e6b2cfbf25a9c92f5824
- verify_d1_polygon_commands.py: 06cd28dd194d27613afaa6b0197061ea48496d71
- inspect_d1_polygon_commands.py: 243912762617dcc38fd8e0a63974ffdc30322e86
- verify_d1_object_bitmaps.py: f1e3db3c83c15296d842fb7cc042a76489edccbd
- inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- inspect_d1_rle_rows.py: 1d5f2207e27b834b7bfa85dc328421166273acd9
- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- verify_d1_rle_rows.py: edd0cca771ba638c29c4e25806d16d24f0a31344
- verify_d1_bitmap_bounds.py: f43b17dd21aa8a28520e4f66728dec1584b320c8
- verify_d1_sound_directory.py: 98f92aa61a54583715c01f840a00aae101124a50
- verify_d1_active_sounds.py: 1e467824132840e81d198182795149129412a4cd
- docs/research/figures/d1-sort-point-definitions.svg: aa7dafa7f7f20b4c665891c9db39575343ad92be

Baseline source/test blobs: 71a8c471ca41a9fcc1fd8a1b888ff9745134d015 /
906ca44ea4752de1ba89b033abb4e9ec63347806. Historical baseline
blobs as documented in #144. No local DOS/Win16/Windows build,
full private save matrix or original game run. CI tracked
separately. Point definition flow is not transform correctness
or runtime stack, GLOW, morph, LOD, network/override, geometry
or cache lifecycle validation.


## D1 normal polygon execution budgets (C89, [PR #149](https://github.com/ixylon88/DescentMaster-Revival/pull/149))

From repo root with a free worktree path, GCC 14.2.0,
Python 3.12.16, libarchive.so.13 for archive input.

```sh
git worktree add --detach /tmp/dms-pre-execution 9fe8b9891135d2b6b7611658be71604345568ef0
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    /tmp/dms-pre-execution/modern/core/dms_d1_pig.c /tmp/dms-pre-execution/modern/tests/test_d1_pig.c -o /tmp/pig-pre-execution
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/pig-execution
/tmp/pig-pre-execution
/tmp/pig-execution
python modern/tools/inspect_d1_polygon_commands.py --self-test
python modern/tools/inspect_d1_object_bitmaps.py --self-test
python modern/tools/verify_d1_polygon_execution.py /tmp/pig-pre-execution /tmp/pig-execution \
    --archive /path/to/local-reference.7z
# Without --archive: synthetic / generated / boundary tests.
# Historical baselines from preceding sections:
python modern/tools/verify_d1_object_bitmaps.py /tmp/pig-pre-object /tmp/pig-execution
python modern/tools/verify_d1_eclip_basics.py /tmp/pig-execution
python modern/tools/verify_d1_rle_rows.py /tmp/pig-old /tmp/pig-execution
python modern/tools/verify_d1_bitmap_bounds.py /tmp/pig-pre140 /tmp/pig-execution --rle
python modern/tools/verify_d1_sound_directory.py /tmp/dms-pre-directory-reader /tmp/pig-execution --large-sparse
python modern/tools/verify_d1_active_sounds.py /tmp/dms-active-old-reader /tmp/pig-execution
inkscape docs/research/figures/d1-polygon-execution-budgets.svg --export-type=png --export-filename=/tmp/d1-polygon-execution-budgets.png
```

Use --large-sparse only on a cheap sparse filesystem with 64-bit
long. New differential tool supplies an execution predicate to
the prior mutation matrix and reuses #145's per-instruction
summaries. The merged #148 reader contributes all earlier
predicates. Older standalone point-flow tests deliberately accept
unbounded instance / shared-call structures, so use the new
differential for this increment. Seed 149, 300 generated
six-block programs, a direct trace counter for small DAGs
in both global SORT order choices, plus 16 targeted runtime
cases. Includes mixed 64/65 SORT+SUBCALL depth, aliases,
separate-only entries, multiple returning siblings, tail suffix,
exponential doubled calls and exact expanded command counts.
The earlier C89 entry limit test has a new shallow four-group
fixture so 256/257 entries isolate that policy. Reference matrix
has all 78 descriptors/declared roots and representative opcode
and operand mutations. Aggregate output only; no assets exported.
Five occurrences with reference SHA-256
093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe;
archive hash unchanged.

Results: baseline 974, new 1007 strict C89/UBSan checks, zero
failures. Inspector self-tests 76 polygon / 41 object.
461 synthetic (138 accepted/323 rejected), 316 DAG/limits
(119/197), 2513 reference (767/1746), identical accepted stdout.
Retail maxima C/H/I: whole 457/32/4, separate 457/32/0.
Historical synthetic matrices: object 456 (343/113), Eclip
33 (15/18), RLE 426 (124/302), bitmap+RLE 302 (203/99),
sound 1289 (775/514) plus 2 aggregate / 2 sparse (1/1 each),
active sounds 4356 (3752/604). All matched. SVG rendered and
visually inspected.

Exact tested Git blobs (local sources reconstructed from merged
base 9fe8b9891135d2b6b7611658be71604345568ef0, not a full checkout):

- modern/core/dms_d1_pig.c: e9342158e9f79ab251aead37df43340276ed48a2
- modern/core/dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- modern/tests/test_d1_pig.c: eb268f52ecaa6cac2a5c34af0b59d345f370e91e
- modern/tools/audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- modern/tools/inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- modern/tools/inspect_d1_polygon_commands.py: 243912762617dcc38fd8e0a63974ffdc30322e86
- modern/tools/inspect_d1_rle_rows.py: 1d5f2207e27b834b7bfa85dc328421166273acd9
- modern/tools/inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- modern/tools/inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- modern/tools/verify_d1_active_sounds.py: 1e467824132840e81d198182795149129412a4cd
- modern/tools/verify_d1_bitmap_bounds.py: f43b17dd21aa8a28520e4f66728dec1584b320c8
- modern/tools/verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- modern/tools/verify_d1_object_bitmaps.py: f1e3db3c83c15296d842fb7cc042a76489edccbd
- modern/tools/verify_d1_point_definitions.py: be456b073fa74f6e7540e6b2cfbf25a9c92f5824
- modern/tools/verify_d1_polygon_commands.py: 06cd28dd194d27613afaa6b0197061ea48496d71
- modern/tools/verify_d1_polygon_execution.py: 29b53352cdecd1793c5bac4e8c6491d49a7852a1
- modern/tools/verify_d1_rle_rows.py: edd0cca771ba638c29c4e25806d16d24f0a31344
- modern/tools/verify_d1_sound_directory.py: 98f92aa61a54583715c01f840a00aae101124a50
- docs/research/figures/d1-polygon-execution-budgets.svg: b2df02b25247c4e0794bc5625d0446cf2cd1d436

Baseline source/test: 71d4c27ca28ae081779861e34339759d2bf2b507 /
c65169fd27a08db10d501301521e5bef605ce5f3. Other historical
baseline blobs documented above. Source reference commit and
individual original source blob IDs in format notes.
CI tracked separately. No local DOS/Win16/Windows builds,
original game run or complete private save matrix. This is not
a whole-runtime stack/performance proof or GLOW/morph/LOD/
network/override, geometry or cache lifecycle validation.


## D1 normal scalar GLOW pending state (C89, [PR #150](https://github.com/ixylon88/DescentMaster-Revival/pull/150))

From repository root with a free temporary worktree path;
GCC 14.2.0, Python 3.12.16, libarchive.so.13 for archive input.

```sh
git worktree add --detach /tmp/dms-pre-glow abf65f1ecfbf9a8c0a5a0403da76be7160029690
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    /tmp/dms-pre-glow/modern/core/dms_d1_pig.c /tmp/dms-pre-glow/modern/tests/test_d1_pig.c -o /tmp/pig-pre-glow
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/pig-glow
/tmp/pig-pre-glow
/tmp/pig-glow
python modern/tools/inspect_d1_polygon_commands.py --self-test
python modern/tools/inspect_d1_object_bitmaps.py --self-test
python modern/tools/verify_d1_polygon_glow.py /tmp/pig-pre-glow /tmp/pig-glow \
    --archive /path/to/local-reference.7z
# Without --archive: synthetic / generated / focused cases.
# Historical baselines from preceding sections:
python modern/tools/verify_d1_object_bitmaps.py /tmp/pig-pre-object /tmp/pig-glow
python modern/tools/verify_d1_eclip_basics.py /tmp/pig-glow
python modern/tools/verify_d1_rle_rows.py /tmp/pig-old /tmp/pig-glow
python modern/tools/verify_d1_bitmap_bounds.py /tmp/pig-pre140 /tmp/pig-glow --rle
python modern/tools/verify_d1_sound_directory.py /tmp/dms-pre-directory-reader /tmp/pig-glow --large-sparse
python modern/tools/verify_d1_active_sounds.py /tmp/dms-active-old-reader /tmp/pig-glow
inkscape docs/research/figures/d1-glow-pending-state.svg --export-type=png --export-filename=/tmp/d1-glow-pending-state.png
```

Use --large-sparse only on a cheap sparse filesystem with
64-bit long. The new differential tool supplies independent
per-command set relations to the existing mutation matrix;
merged #149 provides all earlier predicates. Prior execution
fixture intentionally had one consumed nonzero GLOW and is
adjusted in the new synthetic matrix. The old standalone
execution/point-flow oracles do not enforce glow semantics:
use the new tool for this tightened reader. Seed 150, 350
five-block DAGs. Direct concrete-value execution explores both
sort orders and both normal facing outcomes, checking incoming
off, zero, 1 and 65535 against abstraction; starts off with
NULL pointer also checked. 19 focused cases, including
0xffff (unsigned, not sentinel), overwrite before read and
after failure, flat/rod, child/caller, swapped SORT targets,
shared double child, tail vs independent root and large
shared GLOW-only graph. Reference all six GLOW operands each
mutated to 0/1/32767/32768/65535, plus usual 78 descriptor
reference matrix. Original data stays private; output counts
only, mutations restored. Five fingerprint matches SHA-256
093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe;
archive unchanged.

Results: baseline 1007, new 1132 strict C89/UBSan checks
zero failures. Inspector self-tests 76 polygon / 41 object.
507 synthetic (151 accepted/356 rejected), 369 DAG/focused
(205/164), 30 targeted reference GLOW (6/24), 2513 general
reference (763/1750). All expected outcomes match and accepted
stdout unchanged. Six GLOWs in three models, all zero; three
whole and four separate entries possibly leave zero pending
under conservative facing abstraction. Historical synthetic
object 456 (343/113), Eclip 33 (15/18), RLE 426 (124/302),
bitmap+RLE 302 (203/99), sound 1289 (775/514) plus 2 aggregate
/ 2 sparse (1/1 each), active sounds 4356 (3752/604).
All matched. SVG rendered and visually checked.

Exact tested Git blobs (local sources reconstructed from merged
base abf65f1ecfbf9a8c0a5a0403da76be7160029690, not a full checkout):

- modern/core/dms_d1_pig.c: 8e3efb1b646121b27dfed969033a7eb0ddd0129a
- modern/core/dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- modern/tests/test_d1_pig.c: ab09ed17091dd70b85a7bb5d90dee3691004e2b4
- modern/tools/audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- modern/tools/inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- modern/tools/inspect_d1_polygon_commands.py: 243912762617dcc38fd8e0a63974ffdc30322e86
- modern/tools/inspect_d1_rle_rows.py: 1d5f2207e27b834b7bfa85dc328421166273acd9
- modern/tools/inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- modern/tools/inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- modern/tools/verify_d1_active_sounds.py: 1e467824132840e81d198182795149129412a4cd
- modern/tools/verify_d1_bitmap_bounds.py: f43b17dd21aa8a28520e4f66728dec1584b320c8
- modern/tools/verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- modern/tools/verify_d1_object_bitmaps.py: f1e3db3c83c15296d842fb7cc042a76489edccbd
- modern/tools/verify_d1_point_definitions.py: be456b073fa74f6e7540e6b2cfbf25a9c92f5824
- modern/tools/verify_d1_polygon_commands.py: 06cd28dd194d27613afaa6b0197061ea48496d71
- modern/tools/verify_d1_polygon_execution.py: 29b53352cdecd1793c5bac4e8c6491d49a7852a1
- modern/tools/verify_d1_polygon_glow.py: 44b516543cf7e9db895462d6006e26f6e2860324
- modern/tools/verify_d1_rle_rows.py: edd0cca771ba638c29c4e25806d16d24f0a31344
- modern/tools/verify_d1_sound_directory.py: 98f92aa61a54583715c01f840a00aae101124a50
- docs/research/figures/d1-glow-pending-state.svg: e2ec10f1eda6e799b828f7f066742fcaab3bf626

Baseline source/test: e9342158e9f79ab251aead37df43340276ed48a2 /
eb268f52ecaa6cac2a5c34af0b59d345f370e91e. Historical baseline
blobs as documented above. Pinned original source and blob IDs
in format notes. No local DOS/Win16/Windows build, game run or
complete private save matrix; CI tracked separately. Normal
scalar caller abstraction only, no numeric lighting, actual
visibility, morph/LOD/network/override, geometry or cache
lifecycle proof.



## D1 morph candidate inventory ([PR #151](https://github.com/ixylon88/DescentMaster-Revival/pull/151), research)

Python 3.12.16 and libarchive.so.13; Inkscape 1.4 for
figure rendering. From repo root:

```sh
python modern/tools/inspect_d1_morph_models.py --self-test
python modern/tools/inspect_d1_morph_models.py --archive /path/to/local-reference.7z
# Or PIG-only inventory (no paired level masks):
python modern/tools/inspect_d1_morph_models.py --pig /path/to/DESCENT.PIG
python modern/tools/inspect_d1_polygon_commands.py --self-test
python modern/tools/inspect_d1_object_bitmaps.py --self-test
python modern/tools/inspect_d1_wall_bitmaps.py --self-test
inkscape docs/research/figures/d1-glow-thrust.svg --export-type=png --export-filename=/tmp/d1-glow-thrust.png
inkscape docs/research/figures/d1-morph-eligibility.svg --export-type=png --export-filename=/tmp/d1-morph-eligibility.png
```

Locally executed combined --self-test --archive. Four
synthetic factory-record cases plus 47 root, parent, range,
alternate-input and fan cases, all 51 pass. Older inspectors:
76 polygon, 41 object bitmap, wall bitmap 65536 signed
coordinate and four 4096-coordinate rotations plus
dimension/translation/directory/face assertions. Figures
rendered and visually inspected. Exactly matched PIG SHA-256
093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe,
five occurrences in five installation roots, all paired
with HOGs; two distinct HOGs, 30 distinct RDLs, 79 factory
records. Unchanged input SHA-256. Inventory: 78 models,
187 roots, eight roots > 200, 18 final UV read extent
outliers; 24 conservative robot models/124 roots/max end
160/five outliers; factory or boss union 18/94/142/four.
All counts are static (no spawn replay). No game data,
file names inside archive, coordinates or raw UV bytes
emitted. Model/type IDs are numerical metadata only.

Exact tested blobs (local sources reconstructed, not
full checkout, base 27128f90e6784fb9f574c2945d8538b23fbe6b7c):

- modern/tools/inspect_d1_morph_models.py: 725dd301c80fadcda08a98481c7af4ebc8085536
- modern/tools/inspect_d1_polygon_commands.py: 243912762617dcc38fd8e0a63974ffdc30322e86
- modern/tools/inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- modern/tools/inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- modern/tools/inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- modern/tools/audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- modern/tools/verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- docs/research/figures/d1-glow-thrust.svg: f8c5b8c4500664bc1a05626d00dae73570c18ebf
- docs/research/figures/d1-morph-eligibility.svg: 5b4a506e6ec1feb48518037c9bde83617cda308a

Pinned source links/blob IDs and precise assumptions in
[format note](../../docs/file-formats/D1_PIG_METADATA.md).
Not a full validator, does not run the engine or enforce
new C89 conditions. Custom levels, demo and network
callers and arbitrary runtime conditions not exercised.
No local platform builds or save matrix; CI separate.



## D1 candidate-only morph validation (C89, [PR #152](https://github.com/ixylon88/DescentMaster-Revival/pull/152))

From repository root with a free worktree path. GCC 14.2.0,
Python 3.12.16, libarchive.so.13, Inkscape 1.4.

```sh
git worktree add --detach /tmp/dms-pre-morph 745e54b4cfa8fde49322954a97486c0768be11ac
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    /tmp/dms-pre-morph/modern/core/dms_d1_pig.c /tmp/dms-pre-morph/modern/tests/test_d1_pig.c -o /tmp/pig-pre-morph
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O2 \
    modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o /tmp/pig-morph
/tmp/pig-pre-morph
/tmp/pig-morph
python modern/tools/inspect_d1_morph_models.py --self-test
python modern/tools/verify_d1_morph_models.py /tmp/pig-pre-morph /tmp/pig-morph \
    --archive /path/to/local-reference.7z
# Without --archive: normal-only, focused and generated synthetic cases.
# Earlier baseline executables from the corresponding sections:
python modern/tools/verify_d1_object_bitmaps.py /tmp/pig-pre-object /tmp/pig-morph
python modern/tools/verify_d1_eclip_basics.py /tmp/pig-morph
python modern/tools/verify_d1_rle_rows.py /tmp/pig-old /tmp/pig-morph
python modern/tools/verify_d1_bitmap_bounds.py /tmp/pig-pre140 /tmp/pig-morph --rle
python modern/tools/verify_d1_sound_directory.py /tmp/dms-pre-directory-reader /tmp/pig-morph --large-sparse
python modern/tools/verify_d1_active_sounds.py /tmp/dms-active-old-reader /tmp/pig-morph
inkscape docs/research/figures/d1-morph-validation.svg --export-type=png --export-filename=/tmp/d1-morph-validation.png
```

Large-sparse test requires cheap sparse filesystem and 64-bit
long. Baseline C89 1132, current 1203, no failures. The Python
differential tool uses the merged normal-reader predicates and
an independent set-based, per-command morph oracle. 507 normal
polygon trials (151/356), 61 focused (31/30), 400 fixed-seed
152 generated (110/290), 1728 targeted reference (419/1309),
2513 general reference (496/2017). All 400 generated cases
and the focused baseline probes accepted by old reader.
Earlier accepted stdout unchanged. Targeted matrix mutates
declared robot model index, candidate root parents and
DEFP_START first values. Reference PIG SHA-256
093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe,
five matches, archive unchanged. All 78 unmodified models pass.
Existing morph inspector self-test 51 passed. Historical
matrices: object 456 (343/113), Eclip 33 (15/18), RLE 426
(124/302), bitmap+RLE 302 (203/99), sound 1289 (775/514)
plus 2 aggregate and 2 sparse (1/1 each), active sounds 4356
(3752/604). SVG rendered and inspected.

Exact tested Git blobs (local sources reconstructed from merged
base 745e54b4cfa8fde49322954a97486c0768be11ac, not full checkout):

- modern/core/dms_d1_pig.c: 5ea8928e118687dd7e8088372aefd76cfdfbcf06
- modern/core/dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- modern/tests/test_d1_pig.c: 88158b6edb0ee06978fb90763907030903f0205c
- modern/tools/verify_d1_morph_models.py: 25de98c50d0b98a12334c47bbc4c5f70528fedcc
- modern/tools/inspect_d1_morph_models.py: 725dd301c80fadcda08a98481c7af4ebc8085536
- modern/tools/inspect_d1_polygon_commands.py: 243912762617dcc38fd8e0a63974ffdc30322e86
- modern/tools/inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- modern/tools/inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- modern/tools/inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- modern/tools/audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- modern/tools/verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- modern/tools/verify_d1_polygon_commands.py: 06cd28dd194d27613afaa6b0197061ea48496d71
- modern/tools/verify_d1_polygon_glow.py: 44b516543cf7e9db895462d6006e26f6e2860324
- modern/tools/verify_d1_polygon_execution.py: 29b53352cdecd1793c5bac4e8c6491d49a7852a1
- modern/tools/verify_d1_object_bitmaps.py: f1e3db3c83c15296d842fb7cc042a76489edccbd
- modern/tools/verify_d1_rle_rows.py: edd0cca771ba638c29c4e25806d16d24f0a31344
- modern/tools/inspect_d1_rle_rows.py: 1d5f2207e27b834b7bfa85dc328421166273acd9
- modern/tools/verify_d1_bitmap_bounds.py: f43b17dd21aa8a28520e4f66728dec1584b320c8
- modern/tools/verify_d1_sound_directory.py: 98f92aa61a54583715c01f840a00aae101124a50
- modern/tools/verify_d1_active_sounds.py: 1e467824132840e81d198182795149129412a4cd
- modern/tools/verify_d1_point_definitions.py: be456b073fa74f6e7540e6b2cfbf25a9c92f5824
- docs/research/figures/d1-morph-validation.svg: 40c483cf4370e8493c29c81f4c5837b3334c1ab4

Baseline core/test blobs from #150 8e3efb1b646121b27dfed969033a7eb0ddd0129a /
ab09ed17091dd70b85a7bb5d90dee3691004e2b4.
Earlier regression baseline sources/blobs as documented above.
C89 normal model checks remain separate; no original-game run,
local platform build or full save matrix. CI tracked separately.


### PR #152 integrated fixture follow-up

Initial GitHub C89 Conformance job
[152336152212](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49484609430/job/152336152212)
stopped in verify_d1_streaming_positions.py because its
synthetic PIG declared 24 robots referencing an EOF-only model.
The tightened validator correctly refused that fixture. The
fixture now emits synthetic one-point DEFP_START records with
disjoint slices, root parent 255 and valid computed model and
directory lengths. The saved-model test uses two complete
four-root payloads, initially declares only three roots for the
second (non-robot) model and then exposes its fourth root. No
expectation or validation rule weakened. Two integrated
negative cases corrupt the candidate root opcode and root
parent separately and require status 8, PIG metadata, offset
zero, cleared counters and unchanged save data.

Reproduce the integrated check with exactly the compile
command in the C89 Conformance workflow:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  modern/core/dms_d1_structure.c modern/core/dms_d1_ai.c modern/core/dms_d1_object.c modern/core/dms_d1_pig.c \
  modern/core/dms_d1_resources.c modern/core/dms_level.c modern/core/dms_d1_geometry.c \
  modern/core/dms_d1_vertices.c modern/core/dms_d1_normal.c modern/core/dms_d1_side.c modern/core/dms_d1_point.c \
  modern/core/dms_d1_position_policy.c modern/core/dms_d1_edit_integrity.c \
  modern/core/dms_d1_validation.c modern/core/dms_d1_effect_timing.c modern/tests/test_d1_structure.c \
  -o /tmp/dms-d1-structure-tests
python3 modern/tools/verify_d1_streaming_positions.py /tmp/dms-d1-structure-tests --self-test
```

GCC 14.2.0 / Python 3.12.16: full previously failed workflow
step "Check C89 language rules and run core tests" replayed
locally from first command to last, including 1203 PIG tests,
all integrated position/resource tests (nine initial cases,
two new negative cases) and later core/diagnostic tests,
exit zero. Not a local execution of the remaining CI steps
or Windows build. Reconstructed 95 source/dependency files
from pre-fix PR head 54778f2e7bbcbc1cbecc2e1bc62e2c96c84c11e1: all 94 unchanged
local blob IDs matched that head exactly. The only changed
executed source is modern/tools/verify_d1_streaming_positions.py,
blob a3855eeb89b7b5f357074d25101a3c5262bf5520.


## PR #153 – Normal model LOD and caller-owned lists

Python 3.12.16, same archive reader/7z prerequisites and
Registered reference hash as the polygon inventory above.
Only numerical metadata and aggregate counts are printed.
From repository root:

```sh
python3 modern/tools/inspect_d1_lod.py --self-test
python3 modern/tools/inspect_d1_lod.py --archive /path/to/private-reference.7z
# Or --pig /path/to/private/DESCENT.PIG
python3 modern/tools/inspect_d1_object_bitmaps.py --self-test
python3 modern/tools/inspect_d1_polygon_commands.py --self-test
python3 modern/tools/inspect_d1_morph_models.py --self-test
python3 modern/tools/inspect_d1_wall_bitmaps.py --self-test
inkscape docs/research/figures/d1-lod-selection.svg --export-type=png --export-filename=/tmp/d1-lod-selection.png --export-width=1120
```

Expected: 34 self-test checks; 78 models, 24 edges,
maximum chain three models, 14 target radii increase,
24 payloads decrease, 13 root count changes, 8 texture
counts decrease and none increase; no override outlier,
maximum scale-50 threshold 22710100 raw, no signed
domain violation. Four three-model chains with raw
thresholds 931704, 1863232 at scale 8; ship chain 43→44
both six, network start 156; 16 polygon weapons with
eight inners, nonpolygon slot 7 contains 0/0/0.
Five matching PIG occurrences and archive unchanged
(SHA-256 of matching PIG
093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe).
Older 41 object bitmap, 76 polygon, 51 morph self-tests and
wall bitmap self-test (65536 signed coordinates, four 4096
rotations, six dimension/translation cases, eleven
directory/candidate assertions, face/corner checks) passed.
The selection oracle is mathematical, on the explicitly
nonnegative representable threshold domain, not a runtime
emulator. The weapon table inventory concerns declared
polygon producers; its -1/-nonnegative reference check is
not a saved-object acceptance predicate. Rendered SVG
inspected. No local C89 or original game execution.

Published source commit f6fb1c30a06725b403dfa7db4b251ecea1c3efc1,
exact inspected source blob IDs:

- MAIN/POLYOBJ.C: 9776ff78dd36a92e6e13c41cad607da45a70ada0
- MAIN/POLYOBJ.H: 7bd62b7bb5126dea7f483be3a94c0147fcf10114
- MAIN/BMREAD.C: f7273a9c56838545bba463ddcac219e1513ce3bb
- MAIN/BM.C: 07f0c5dc309cbe5afad84d82c0836b707683d99e
- 3D/POINTS.ASM: dae20fb492114fb88e3e71c2acba5bac20d91042
- 3D/MATRIX.ASM: 1ad25187ee0ecd478dca67d06c2abc49d5f97032
- MAIN/MENU.C: 5c2ebafe2c577f505324e5400514c130441f1e21
- MAIN/OBJECT.C: abecf7abceb472073d56a69375a301185520a731
- MAIN/MULTI.C: df5d76a818424d5e8f377f4fc12ae03522d64b95
- MAIN/MULTI.H: 7c6773d80a860713dd7be9fc7f4e7eb6985563ff
- MAIN/WEAPON.H: 17cb66bd1eab01b16361c766a3af4a3a4a505db7
- MAIN/LASER.C: 4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647
- MAIN/GAMESAVE.C: 60653fc8a80c4f41a5e799bbba13be31b3180f64
- MAIN/STATE.C: 49acde87f394f336ab9167b3970d701ad7494204

Exact local tested source/dependency blobs:

- modern/tools/inspect_d1_lod.py: 44fa53afe2dc3698e4961364e790939f20a9c730
- modern/tools/audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- modern/tools/inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- modern/tools/inspect_d1_polygon_commands.py: 243912762617dcc38fd8e0a63974ffdc30322e86
- modern/tools/inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- modern/tools/inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- modern/tools/verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- modern/tools/inspect_d1_morph_models.py: 725dd301c80fadcda08a98481c7af4ebc8085536
- docs/research/figures/d1-lod-selection.svg: 9bf67d5c9c545cae832effbb73682e5b5563bcfe

Existing inspected C89 reader blob (not changed or run):
modern/core/dms_d1_pig.c: 5ea8928e118687dd7e8088372aefd76cfdfbcf06.
CI tracked independently.


## PR #154 – Bounded C89 LOD chain validation

GCC 14.2.0 with `-std=c89 -pedantic -Wall -Wextra -Werror`,
UBSan with no recovery on the metadata tests, Python 3.12.16.
Reproduce from the new checkout, using the immutable merged
#153 commit (b8a9c889453bbe209a8b8b95bc3736826b7c5fff) as the old reader:

```sh
tmp=$(mktemp -d)
base=b8a9c889453bbe209a8b8b95bc3736826b7c5fff
mkdir -p "$tmp/old/modern/core" "$tmp/old/modern/tests"
for f in modern/core/dms_d1_pig.c modern/core/dms_d1_pig.h modern/tests/test_d1_pig.c; do
  git show "$base:$f" > "$tmp/old/$f" || exit 1
done
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined \
  "$tmp/old/modern/core/dms_d1_pig.c" "$tmp/old/modern/tests/test_d1_pig.c" -o "$tmp/baseline"
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined \
  modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$tmp/reader"
(cd "$tmp" && ./baseline && ./reader)
python3 modern/tools/verify_d1_lod.py "$tmp/baseline" "$tmp/reader" \
  --archive /path/to/private-reference.7z --general-reference
```

Omit archive flags for synthetic-only matrices. Matching
PIG SHA-256 093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe.
Same archive/7z prerequisites as #153. Composed oracle uses
topological indegree/longest incoming path plus exact signed
Python integer product; C89 implementation uses bounded
walk and saturated quotient. The Python data are never
published. Expected baseline 1203 and new 1265 tests, zero
failures; 483 LOD synthetic (195/288), 507 polygon synthetic
(151/356), 1193 targeted reference (784/409), 2513 general
reference (496/2017); unchanged accepted stdout, five
matching occurrences, archive SHA-256 unchanged. General
matrix counts identical to #152.

Also ran integrated structure diagnostic and all synthetic
streaming position groups, using the workflow compilation:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  modern/core/dms_d1_structure.c modern/core/dms_d1_ai.c modern/core/dms_d1_object.c modern/core/dms_d1_pig.c \
  modern/core/dms_d1_resources.c modern/core/dms_level.c modern/core/dms_d1_geometry.c \
  modern/core/dms_d1_vertices.c modern/core/dms_d1_normal.c modern/core/dms_d1_side.c modern/core/dms_d1_point.c \
  modern/core/dms_d1_position_policy.c modern/core/dms_d1_edit_integrity.c \
  modern/core/dms_d1_validation.c modern/core/dms_d1_effect_timing.c modern/tests/test_d1_structure.c \
  -o "$tmp/structure"
python3 modern/tools/verify_d1_streaming_positions.py "$tmp/structure" --self-test
inkscape docs/research/figures/d1-lod-validation.svg --export-type=png --export-filename="$tmp/lod-validation.png" --export-width=1120
```

First group 15 cases (including 2 morph rejections and 4
LOD rejections, plus 2 valid LOD cases); status 8, PIG
metadata, offset zero, cleared counters, input file bytes
unchanged for invalid resource. Other 14 groups passed.
No local complete CI step/platform build or original game
execution. Figure visually inspected.

Original evidence/source blob IDs documented in #153.
Baseline compiled source/test/header blobs:
- modern/core/dms_d1_pig.c: 5ea8928e118687dd7e8088372aefd76cfdfbcf06
- modern/tests/test_d1_pig.c: 88158b6edb0ee06978fb90763907030903f0205c
- modern/core/dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc

Exact local tested current source/dependency blobs (headers
enumerated with `cc -MM` on the above integrated sources;
Python dependencies identified with `python3 -X importtime`
on the two command-line scripts):

- docs/research/figures/d1-lod-validation.svg: d5ca0449da642ec4fe4986146fb7550ad3bab25c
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
- modern/core/dms_d1_pig.c: c5d224fea3191813faa3653af937c2603984b9e5
- modern/core/dms_d1_pig.h: 430c43287fad0062955b27720b724215d7fd74dc
- modern/core/dms_d1_point.c: f943751837a0e4d1e6223da076b9a6bbf28d5db6
- modern/core/dms_d1_point.h: bb276a99e458bf690c899fe1889279bb28e180ce
- modern/core/dms_d1_position_policy.c: 4a1febd3e1bac15001561786a122cbb69e871d9d
- modern/core/dms_d1_position_policy.h: 1dd8393393fe66ebf5c9f8e41214c272f9be6ee3
- modern/core/dms_d1_resources.c: b79d5e805317b1cd8a1a7a75804613f1f7f25261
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
- modern/tests/test_d1_pig.c: fc607017b754f15c9ea2c6fbdb465a9a95382e24
- modern/tests/test_d1_structure.c: 08d42bdb7313785ebfacf4f7575e3ff742f9baec
- modern/tools/audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- modern/tools/inspect_d1_layout.py: 7d4689f406f45c8560410eaa32efef78f23284f6
- modern/tools/inspect_d1_normals.py: 31292fa6949399b8a8202e252f4cf05681521ec0
- modern/tools/inspect_d1_object_bitmaps.py: e20d492e17897d31280ce268d37c67d123675c18
- modern/tools/inspect_d1_polygon_commands.py: 243912762617dcc38fd8e0a63974ffdc30322e86
- modern/tools/inspect_d1_side_textures.py: 996309eef2cd072e5eabaf08bf2cd538c39040c4
- modern/tools/inspect_d1_side_types.py: 93eb26f80f0f143f6f0759d41d1a9e1ae9277f20
- modern/tools/inspect_d1_wall_bitmaps.py: 7cc6f4b535b3a3fff7f4fd7e12618d70149fd06e
- modern/tools/verify_d1_eclip_basics.py: 042df604a5e6e029c85951cf30950a764df729f8
- modern/tools/verify_d1_lod.py: 980b75476182bd11a1bf64486c0548eb92a1ca8e
- modern/tools/verify_d1_point_definitions.py: be456b073fa74f6e7540e6b2cfbf25a9c92f5824
- modern/tools/verify_d1_points.py: f1a71602c5f1db6c3d547aa8f5bee99bab6dd064
- modern/tools/verify_d1_polygon_commands.py: 06cd28dd194d27613afaa6b0197061ea48496d71
- modern/tools/verify_d1_polygon_execution.py: 29b53352cdecd1793c5bac4e8c6491d49a7852a1
- modern/tools/verify_d1_polygon_glow.py: 44b516543cf7e9db895462d6006e26f6e2860324
- modern/tools/verify_d1_saved_points.py: 60baaf302c4f2f10204d8599e11c1c8d45d0667a
- modern/tools/verify_d1_sound_directory.py: 98f92aa61a54583715c01f840a00aae101124a50
- modern/tools/verify_d1_streaming_positions.py: 02762a86e4a4be2b6ccfddf6d8bec52f8e25d407

The independent reader's public metadata structure and
writer remain unchanged. CI checked separately.

### Original-game load-test preparation (D1 Registered v1.5)

Use `prepare_d1_load_tests.py` with the native read-scope diagnostic.
Unlike the read-only probes, it generates disposable save copies in a
new, private ZIP; it never activates a copy. See the
[round-one test protocol](../../docs/file-formats/D1_ORIGINAL_GAME_LOAD_TESTS.md)
for commands, prerequisites, source references and manual observations.
CI runs its synthetic self-test on Linux and Win32; private reference
inputs and original-game observations are deliberately outside CI.

### D1 Recovery pair diagnostic (read-only)

`verify_d1_recovery_pair.py` drives the native diagnostic's
`--guarded-recovery-pair save|restore ORIGINAL STAGED GAME_DIR`.
Both files are independently checked with the existing integrated
DGSS/resource candidate in a single bounded scope; Save additionally
requires matching resolved contexts. No actual Recovery action,
receipt verification, write permission or production editor change.
The synthetic driver runs in Linux/MSVC CI. The optional private 7z
archive test uses Python 3.12.16 and libarchive 3.7.4 with distinct
installation groups and disposable copies (no original-game execution).
See the [technical contract, exact C89 build and reproduction commands](../../docs/file-formats/D1_RECOVERY_VALIDATION.md)
for the outcome codes, test counts, limitations and the `--archive` input.

### D1 read-only schema-2 receipt recovery

`verify_d1_bound_recovery_v2.py modern/out/dms-activation-win32-tests.exe`
uses synthetic Win32 fixtures and actual schema-2 preparation. Run via
Python 3 on native Windows (MSVC/x86 diagnostic build from CI).
It simulates rotation states using disposable files, then verifies that
recovery changes neither file contents nor IDs. See the
[format contract, commands, tests and limitations](../../docs/file-formats/D1_RECOVERY_RECEIPT_V2.md).


### D1 read-only schema-3 receipt recovery

`python modern/tools/verify_d1_bound_recovery_v3.py modern/out/dms-activation-win32-tests.exe`
requires native Windows, Python 3 and the same MSVC/x86 diagnostic as schema 2.
The driver prepares a real V3 receipt (independent 948-byte oracle),
closes that process, arranges synthetic rotation layouts, and compares
bytes and IDs before and after recovery. It additionally proves holds
for resource changes that preserve identity, length and raw FILETIME
metadata. The shared native fixture module now supplies the existing
replacement and metadata-preserving mutation helpers for both the
V2 confirmation and V3 recovery drivers. No private files or assets
are needed. See [the V3 contract](../../docs/file-formats/D1_RECOVERY_RECEIPT_V3.md).

### D1 continuous schema-3 forward activation

`python modern/tools/verify_d1_prepare_receipt_v2.py modern/out/dms-activation-win32-tests.exe --schema3 --activate`
requires native Windows and the same MSVC/x86 diagnostic build.
Uses the existing shared preparation/rotation matrix and V3 wire oracle,
plus synchronized synthetic late namespace changes in the actual adapter.
No interruption/power-loss or real-game tests here.
See the [format contract](../../docs/file-formats/D1_ACTIVATION_ROTATE_V3.md).

### Schema-3 actual activation process interruption (Win32)

Reuse the existing checkpoint-enabled MSVC/x86 diagnostic from
`modern-win32.yml` and the V2 process interruption driver with Python 3
on native Windows:

    python modern/tools/verify_d1_activation_interrupt_v2.py modern/out/dms-activation-win32-tests.exe --schema3

The flag adds six V3 profiles × seven actual process terminations,
fresh independent manifest and layout checks, reactivation and older
adapter holds, and post-exit resource mismatch/recovery checks.
Expected 383 observations. Without the flag the existing V2 matrix
still has 145. Generated fixtures only; no production fault injection,
real game data, or power-loss guarantee.
See the [format contract](../../docs/file-formats/D1_ACTIVATION_INTERRUPT_V3.md).

### Schema-3 read-only gap confirmation (Win32)

Use the same modern MSVC/x86 diagnostic from `modern-win32.yml`
and Python 3 on native Windows:

    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --schema3

Extends the V2 stdin decision-gap matrix with V3 preparation, independent
manifest oracles, fresh persistent/volatile evidence checks and
schema isolation. Observed 75/75 V3 observations in modern CI. The V2 variants without
this flag retain their respective 57/82/86/61 observations. Combine the flag with `--execute-return` for the separately tested return
or with `--archive` for read-only terminal confirmation, or
`--execute-archive` for the explicit terminal receipt-only move.
The [format contract](../../docs/file-formats/D1_RECOVERY_CONFIRM_V3.md)
defines the consuming offer and read-only confirmation. Synthetic data
only; no V3 return/archive execution or production write release.

### Schema-3 explicit gap return (Win32)

Reuse the same checkpoint-enabled modern MSVC/x86 diagnostic and Python 3:

    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --schema3 --execute-return

Observed 123/123 in modern CI: 98 execution/CLI observations plus
25 fresh terminal reviews (one for each completed return). Tests actual held no-replace returns, full-tree
bytes and IDs, post-move manifest agreement and synchronized late
namespace/resource changes at diagnostic checkpoints 8, 9 and 10.
The existing V2 and read-only V3 paths remain separate. See
[the V3 return contract](../../docs/file-formats/D1_RECOVERY_RETURN_V3.md).
Synthetic data only; no archive execution or production write release.

### Schema-3 terminal archive confirmation (Win32)

Use the same MSVC/x86 diagnostic from `modern-win32.yml` and Python 3:

    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --schema3 --archive

Observed 118/118 in native CI. Reuses the V2 terminal matrix and the V3
manifest oracle; includes actual terminal process interruptions and
prior explicit original return, matching choices and read-only
sharing, stale manifest and changed target. Compare full-tree bytes
and identities. See [the V3 archive confirmation contract](../../docs/file-formats/D1_RECOVERY_ARCHIVE_V3.md).
No archive move, production authorization or real game data.

### Schema-3 explicit terminal archive execution (Win32)

Use the same modern MSVC/x86 diagnostic and Python 3:

    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --schema3 --execute-archive

Observed 214/214 in native CI: 160 execution/CLI observations plus
54 fresh missing-active observations. Reuses the V3 terminal matrix and actual interrupted
fixtures, tests independent manifest checks before and after a single
no-replace receipt rename and 36 synchronized synthetic boundary cases.
Compare complete tree identities/bytes. See
[the V3 native archive contract](../../docs/file-formats/D1_RECOVERY_ARCHIVE_MOVE_V3.md).
No production write release, real game data or power-loss guarantee.

### D1 Lunacy resource-profile regression

Reuse the strict C89 structure diagnostic build in the
[resource-context contract](../../docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
Run `python3 modern/tools/verify_d1_installation.py <structure-executable>`
for the zero/nonzero difficulty matrix, controlled life-death row
witness and preserved input bytes. GCC 14.2/UBSan: 55 observations,
410 C structure checks. See
[the Lunacy contract](../../docs/file-formats/D1_LUNACY_PROFILE.md)
for the source evidence, results and native V2/V3 matrix extensions.
Still read-only/incomplete; no game execution required.

### D1 Ghosty/rapid-fire/turbo profile regression

Reuse the strict C89 structure diagnostic build in the
[resource-context contract](../../docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
Run `python3 modern/tools/verify_d1_installation.py <structure-executable>`
for the exact-magic cases, the 30-case turbo/countdown matrix,
precedence checks and independent integer timing witnesses. GCC
14.2/UBSan: 445 C structure checks, 95 installation observations.
The existing guarded review, recovery pair, V2/V3 native preflight
and V3 coherent-receipt recovery scripts extend the corresponding
matrices. See [physics/timing contract](../../docs/file-formats/D1_PHYSICS_TIMING_PROFILE.md).
No full frame simulation, new real game data or production authorization.


### D1 shared reactor station timer regression

Reuse the strict C89 structure diagnostic build in the
[resource-context contract](../../docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
Run the existing installation and streaming scripts:

    python3 modern/tools/verify_d1_installation.py <structure-executable>
    python3 modern/tools/verify_d1_streaming_positions.py <structure-executable> --self-test

GCC 14.2.0/UBSan: 445 structure checks, 130 installation observations
(15 new station timer holds, 20 new incomplete controls), 69 new
streaming station tests across all difficulties, dormant/ghost and
multiple-station fixtures. The existing native V2/V3 preparation and
activation scripts each add three station timer holds, and coherent
V3 receipt recovery adds six. See the [timer contract](../../docs/file-formats/D1_REACTOR_COUNTDOWN_ARITHMETIC.md)
for exact source blobs, signed boundaries and conditional elapsed-time
model. No new private game-data tests or production authorization.


### D1 countdown rotation-velocity regression

Reuse the strict C89 structure diagnostic build in the
[resource-context contract](../../docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
Run the existing installation and streaming scripts:

    python3 modern/tools/verify_d1_installation.py <structure-executable>
    python3 modern/tools/verify_d1_streaming_positions.py <structure-executable> --self-test

GCC 14.2.0/UBSan: 445/445 structure checks, 149 installation
observations (9 new rotation holds, 10 new incomplete controls),
91 new streaming rotation observations (X/Z limits, Y/other-object
controls, hidden reactor, two/50 stations), plus all 15-bit RNG
values exhausted for eight inputs in the independent endpoint model. The existing native
V2/V3 preparation/activation scripts each add three rotation holds;
V3 coherent receipt recovery adds six. See the
[rotation contract](../../docs/file-formats/D1_REACTOR_ROTATION_ARITHMETIC.md)
for exact source blobs, sequential-state bounds, and the conditional
snapshot assumptions. No private inputs, full simulation or new
production write support.


### D1 ordinary player rotation integration regression

Reuse the strict C89/UBSan builds and seven local regression commands
in the [resource-context contract](../../docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
In addition run the existing normal unit tests and the normal/distance
oracle (verify_d1_normals.py) against the shared arithmetic implementation.

GCC 14.2.0/UBSan: 445/445 structure checks, 47/47 normal/shared-arithmetic
checks, 163 installation observations (eight new holds and six new
incomplete controls), 61 new streaming cases. The Python oracle
exhausts the normal FrameTime range for two safe signed endpoint
witnesses and their adjacent overflowing values. The native V2/V3
preparation and activation matrices each add three preflight holds,
and coherent V3 receipt recovery adds six. See the
[ordinary rotation contract](../../docs/file-formats/D1_PLAYER_ROTATION_INTEGRATION.md)
for exact source blobs, the longest-prefix proof and conditional
snapshot assumptions. No private inputs, full simulation or new
production write support.


### D1 cyclic banking and orientation multiplication regression

Use the strict C89/UBSan commands in the
[resource-context contract](../../docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
For the additional read-only source verification:

    python3 modern/tools/inspect_d1_banking.py <pinned-original-source-checkout>

Requires the eight original DOS source blobs of revision
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1` (exact IDs in the
[banking contract](../../docs/file-formats/D1_PLAYER_BANKING_ORIENTATION.md)),
Python 3.12.16 locally. No table data is output or saved. The probe
checks all 65536 interpolated phase pairs and pure-bank matrices
and samples 12000 general/combined row products. The streaming
self-test includes 131072 cyclic bank transitions and 141 public
orientation fixtures; 445/445 structure checks, 174 installation
observations (5 new holds, 6 incomplete controls) passed locally
under GCC 14.2.0/UBSan. Native V2/V3 preparation and activation
each add three holds, coherent V3 receipt recovery adds six.
No full normalization or original-executable tests.


### D1 orientation normalization prerequisites

Reuse the C89/UBSan structure and shared-normal commands in the
[resource-context contract](../../docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence)
and [portable arithmetic instructions](#portable-normal-and-plane-arithmetic).
Run the independent public model and read-only pinned source probe:

    python3 modern/tools/verify_d1_orientation_normalization.py
    python3 modern/tools/inspect_d1_banking.py <pinned-original-source-checkout>

The public model is included in Linux CI; the source probe uses
the nine exact blobs in revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`
([contract](../../docs/file-formats/D1_PLAYER_ORIENTATION_NORMALIZATION.md)).
It never publishes source table data. Python 3.12.16 locally:
165906 root comparisons, 12022 basis reconstruction cases,
256 exact root guesses and leading-byte initial DIV bounds,
65536 phase pairs and pure-bank matrices, 12000 prior row samples
and 12000 conditioned forward-column samples. GCC 14.2.0/UBSan:
445/445 structure, 62/62 shared arithmetic tests, 20000 normal
and 40000 distance comparisons; 68 new streaming snapshot cases,
182 installation observations, earlier review/recovery/stage tests
passed. New native preflight and coherent receipt holds are
separate. No original executable run, private input, or full
orthonormality qualification.


### D1 ordinary player linear integration

Reuse the [resource-context C89/UBSan structure command](../../docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence)
and [portable arithmetic instructions](#portable-normal-and-plane-arithmetic).
The streaming, installation, guarded/direct review, recovery-pair
and stage commands exercise the shared diagnostic. The same
native V2/V3 preparation/activation and coherent V3 recovery
scripts add reciprocal/damping holds. Run the independent oracle:

    python3 modern/tools/verify_d1_linear_integration.py
    python3 modern/tools/inspect_d1_banking.py <pinned-original-source-checkout>
    inkscape docs/research/figures/d1-player-linear-integration.svg --export-width=1040 --export-filename=/tmp/d1-player-linear-integration.png

The public oracle is included in Linux CI; the prior source probe
already pins the necessary original source blobs. See the
[linear contract](../../docs/file-formats/D1_PLAYER_LINEAR_INTEGRATION.md).
Python 3.12.16: 1317888 ordinary scalar frame comparisons and two
overflowing prefixes. GCC 14.2.0/UBSan: 445/445 structure,
62/62 shared arithmetic, 20000 normal and 40000 distance comparisons;
85 new streaming cases and 197 installation observations. All
previous streaming and local review, recovery-pair and stage tests
passed. No original game execution or private references.


### D1 first player FVI wall masks

Reuse the [resource-context C89/UBSan structure command](../../docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence),
[portable arithmetic instructions](#portable-normal-and-plane-arithmetic)
and the existing point-mask build:

    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_normal.c modern/core/dms_d1_side.c modern/core/dms_d1_point.c modern/tests/test_d1_point.c -o /tmp/dms-d1-point-tests
    /tmp/dms-d1-point-tests
    cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_side.c modern/core/dms_d1_point.c -o /tmp/dms-d1-point.so
    python3 modern/tools/verify_d1_player_fvi_masks.py /tmp/dms-d1-point.so
    python3 modern/tools/verify_d1_player_fvi_masks.py /tmp/dms-d1-point.so --source <pinned-original-source-checkout>
    python3 modern/tools/verify_d1_visibility_masks.py /tmp/dms-d1-point.so
    inkscape docs/research/figures/d1-player-first-fvi-masks.svg --export-width=1040 --export-filename=/tmp/dms-d1-player-first-fvi-masks.png

The optional source probe requires the original DOS checkout at
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; it verifies seven
exact source blobs and working files without publishing any source
or private game data. The default public model is included in Linux CI.
See the [contract](../../docs/file-formats/D1_PLAYER_FIRST_FVI_MASKS.md).
Python 3.12.16: 8000 analytic box comparisons (1687 held),
101008 interior points, radius-one saturation witness and singleton
controls; 60612 prior side-mask tests, 40000 face/point comparisons
and five exact-plane checks. GCC 14.2.0/UBSan: 445/445 structure,
70/70 point, 62/62 arithmetic; 20000 normals and 40000 distances.
Streaming adds 72 cases, installation 8 (205 total).
Run the existing native preparation/activation and coherent V3
recovery commands for the additional radius/mask holds. The earlier
review, pair and stage scripts passed locally. No original executable
run or private input.


### D1 ordinary finite-radius face contacts

Reuse the [resource-context strict C89/UBSan structure command](../../docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence)
and the normal/point build commands above. Run:

    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_normal.c modern/tests/test_d1_normal.c -o /tmp/dms-d1-normal-tests
    /tmp/dms-d1-normal-tests
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_normal.c modern/core/dms_d1_side.c modern/core/dms_d1_point.c modern/tests/test_d1_point.c -o /tmp/dms-d1-point-tests
    /tmp/dms-d1-point-tests
    cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_side.c modern/core/dms_d1_point.c -o /tmp/dms-d1-point.so
    python3 modern/tools/verify_d1_ordinary_contacts.py /tmp/dms-d1-point.so
    python3 modern/tools/verify_d1_ordinary_contacts.py /tmp/dms-d1-point.so --source <pinned-original-source-checkout>
    python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
    python3 modern/tools/verify_d1_installation.py "$B/structure"
    inkscape docs/research/figures/d1-player-ordinary-contact.svg --export-width=1040 --export-filename=/tmp/dms-player-ordinary-contact.png

The source checkout must be `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
checks nine Git blobs and working files. The public oracle runs in
Linux CI without original files. See the [contract](../../docs/file-formats/D1_PLAYER_ORDINARY_FACE_CONTACT.md)
for exact inputs, proof domain, source and outcome meanings.
GCC 14.2.0/UBSan and Python 3.12.16: 445/445 structure, 72/72
arithmetic, 77/77 point, 24294 contact and 6000 initial-segment
comparisons, 175229 root boundary comparisons, 1721 leading-byte
intervals, wide-cube witness and external-entry control; 7 new
streaming cases and 210 installation observations. Existing native
schema-2/3 preparation/activation and coherent V3 recovery scripts now
include the large-cube hold. All prior Linux streaming/review/pair/stage
and normal/mask checks passed. No original executable or private data.

### D1 player starting-overlap face contacts

PR #248; [contract](../../docs/file-formats/D1_PLAYER_SPECIAL_FACE_CONTACT.md).
Same pinned source revision and seven base blobs as the first FVI mask
probe, and same strict C89 build as the ordinary contact probe above.
The independent Python integer model checks both historical parameter
guards, zero/quantized squared cross, negative range short circuit,
strict radius tolerance, separate sampled and returned parameters,
all three side layouts and external-side controls.

    python3 modern/tools/verify_d1_special_contacts.py /tmp/dms-d1-point.so
    python3 modern/tools/verify_d1_special_contacts.py /tmp/dms-d1-point.so --source <pinned-original-source-checkout>
    inkscape docs/research/figures/d1-player-special-contact.svg --export-width=1040 --export-filename=/tmp/dms-player-special-contact.png

Expect 24,013 primitive and 6,004 segment comparisons, 84 normal
and 81 point C checks, 7 new streaming cases and 216 installation
observations. Run the existing streaming, installation and review
suites with the rebuilt structure harness; native Windows
prepare/activate V2/V3 and bound recovery V3 cases also run in CI.
The standalone Python special-contact oracle is reproduced locally;
the CI workflow itself is unchanged in this PR. No original game data
needed. The previous MAX32-1 start mask
controls and wide-cube radius-Q control now have a later special
contact profile hold; earlier mask arithmetic remains unchanged.

### D1 player object sphere contacts

PR #249; [contract](../../docs/file-formats/D1_PLAYER_OBJECT_SPHERE_CONTACT.md).
Build the same strict C89 point/normal shared library and structure
harness as above. GCC 14.2.0 and Python 3.12.16 used locally.

    python3 modern/tools/verify_d1_sphere_contacts.py /tmp/dms-d1-point.so
    python3 modern/tools/verify_d1_sphere_contacts.py /tmp/dms-d1-point.so --source <pinned-original-source-checkout>
    inkscape docs/research/figures/d1-player-object-sphere.svg --export-width=1040 --export-filename=/tmp/dms-player-object-sphere.png

Expect 24,013 primitive and 12,000 radius comparisons, 103 normal,
81 point, 445 structure and 1486 PIG C checks, 24 new streaming cases
and 224 installation observations. For this increment use the previous
PR #248 exact build and library for the combined PIG differential
(earlier individual metadata layouts unchanged; update Python
ResourceSet layout together with the new combined C struct):

    python3 modern/tools/verify_d1_integrated_resources.py <previous-structure-exe> <current-structure-exe> <previous-resources.so> <current-resources.so>

Expect 32 synthetic PIG, 768 summary, 28 integrated snapshot and 3
geometry/candidate comparisons. This older differential's optional
private archive comparison assumes the compared position gates match;
a newly reached sphere hold is an expected changed scope, not a
claim of verified private compatibility. No private run performed here.
Run existing streaming, installation, guarded review, recovery pair
and stage-preparation suites with the rebuilt harness. Native Windows
V2/V3 prepare/activate and bound V3 recovery cases run in existing CI
steps. The standalone new Python oracle is reproduced locally; the
CI workflow is unchanged. Earlier individual mask bounds remain
intact; six exact destination-mask limit controls now hold later on
the new object radius sum.


### D1 player weapon relation

PR #250; [contract](../../docs/file-formats/D1_PLAYER_WEAPON_RELATION.md).
GCC 14.2.0 / Python 3.12.16, strict C89 and UBSan as in earlier
sections. Use the same structure harness build as the existing
workflow; build the isolated predicate and oracle:

    B=out/weapon-relation
    mkdir -p "$B"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object-tests"
    "$B/object-tests"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_object.c -o "$B/object.so"
    python3 modern/tools/verify_d1_player_weapon_relation.py "$B/object.so"
    python3 modern/tools/verify_d1_player_weapon_relation.py "$B/object.so" --source <pinned-original-source-checkout>
    python3 modern/tools/verify_d1_streaming_positions.py <structure-exe> --self-test
    python3 modern/tools/verify_d1_installation.py <structure-exe>
    inkscape docs/research/figures/d1-player-weapon-relation.svg --export-width=1040 --export-filename="$B/weapon-relation.png"

Expect 177 object and 445 structure checks; 24,168 independent
predicate comparisons (7 source blobs if provided), 29 new weapon
snapshot cases, 234 installation observations. One formerly skipped
weapon fixture in the 24-case object sphere matrix now reaches its
sphere hold. Native V2/V3 preparation/activation and coherent V3
recovery are tested by the existing Win32 workflow, not by this
local oracle. No private input or original-game run here.

### D1 initial moving weapon sphere prerequisites

PR #251; [contract](../../docs/file-formats/D1_WEAPON_MOVER_SPHERE_CONTACT.md).
Rebuild the structure harness from the exact C89 workflow compile
command (optionally with `-fsanitize=undefined -fno-sanitize-recover=undefined`),
and repeat the object build and oracle from PR #250. GCC 14.2.0 /
Python 3.12.16; source checkout pinned to the revision in the contract.
The oracle now checks 11 blobs, 24,168 previous and 24,480 new
ordered comparisons plus 256 pair-table comparisons.

    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig-tests"
    "$B/pig-tests"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/resources.so"
    python3 modern/tools/verify_d1_integrated_resources.py <pr250-structure> <current-structure> <pr250-resources.so> "$B/resources.so"
    python3 modern/tools/verify_d1_streaming_positions.py <current-structure> --self-test
    python3 modern/tools/verify_d1_installation.py <current-structure>
    python3 modern/tools/verify_d1_guarded_review.py <current-structure>
    python3 modern/tools/verify_d1_recovery_pair.py <current-structure>
    python3 modern/tools/verify_d1_stage_preparation.py <current-structure>
    python3 modern/tools/verify_d1_installation_review.py <current-structure>
    inkscape docs/research/figures/d1-weapon-mover-sphere.svg --export-width=1040 --export-filename="$B/weapon-mover.png"

Build the PR #250 comparison executable and resource library from its
verified checkout with the same commands. Expect 204 object, 1494 PIG,
445 structure and 113 native read-scope checks, 47 dedicated moving
weapon fixtures and 245 installation observations. Combined summary
differential: 768 legacy field comparisons, 32 PIG comparisons,
28 integrated snapshot comparisons. Existing Win32 workflows include
the new native V2/V3 prepare/activate holds and six V3 recovery holds;
the independent Python relation oracle runs locally. No private
reference/game-load run and no production write authorization.

### D1 weapon controller speed and linear prerequisites

PR #252; [contract](../../docs/file-formats/D1_WEAPON_SPEED_LINEAR_PROFILE.md).
Rebuild the existing C89 structure harness as in the modern workflow;
local GCC 14.2.0 with UBSan, Python 3.12.16. Use a separate verified
PR #251 checkout (tree 4bbb5f64bb2f031586a408e57a2cda81b76b0e2c)
to build comparison resources and structure executable by the same
commands. Reproduction from current checkout (B is a local build dir):

    B=out/weapon-speed
    mkdir -p "$B"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_normal.c modern/tests/test_d1_normal.c -o "$B/normal-tests"
    "$B/normal-tests"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_normal.c -o "$B/normal.so"
    python3 modern/tools/verify_d1_linear_integration.py --library "$B/normal.so"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig-tests"
    "$B/pig-tests"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/resources.so"
    python3 modern/tools/verify_d1_integrated_resources.py <pr251-structure> <current-structure> <pr251-resources.so> "$B/resources.so"
    python3 modern/tools/verify_d1_streaming_positions.py <current-structure> --self-test
    python3 modern/tools/verify_d1_installation.py <current-structure>
    python3 modern/tools/verify_d1_guarded_review.py <current-structure>
    python3 modern/tools/verify_d1_recovery_pair.py <current-structure>
    python3 modern/tools/verify_d1_stage_preparation.py <current-structure>
    python3 modern/tools/verify_d1_installation_review.py <current-structure>
    inkscape docs/research/figures/d1-weapon-speed-linear.svg --export-width=1040 --export-filename="$B/weapon-speed.png"

Repeat PR #251 relation oracle with the same pinned source checkout;
now 13 exact blobs including FIX.H and FIX.INC. Expect 112 shared
arithmetic, 1500 PIG, 445 structure and 113 local native read-scope
checks; 20,169 direct C division comparisons and prior 1,317,888
scalar-frame comparisons, cap-order raw witness
2621440 -> 1310720 -> 1745210, displacement 349036. Full streaming
includes 47 prior weapon and 74 new speed/linear cases, one previous
nonzero-drag control now reaches the sphere hold. 255 installation
observations; summary differential 768/32/28, previously listed.
The optional ctypes division comparisons run locally, scalar-frame
oracle and streaming/native regressions run in the existing workflows.
No private reference/game-load run or production write authorization.

### D1 robot aim, scatter and unreachable leading

PR #266; [source contract and reproducible commands](../../docs/file-formats/D1_ROBOT_AIM.md).
The read-only witness requires a separate original source checkout pinned to
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; it checks eight committed
and working-file blob hashes before modeling the reached aim.
Python 3.12.16; optional GCC 14.2.0 strict C89/UBSan shared arithmetic
library, built from existing normal/PIG/resources sources.

```sh
B=$(mktemp -d)
src=/path/to/pinned/descent-source
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
python3 modern/tools/verify_d1_robot_aim.py --source "$src"
python3 modern/tools/verify_d1_robot_aim.py --source "$src" --library "$B/math.so"
for name in branches geometry; do
    inkscape "docs/research/figures/d1-robot-aim-$name.svg" --export-filename="$B/robot-aim-$name.png"
done
```

Expect 163840 component offsets, 32768 branch draws (16383 direct,
16385 fallback, no leading), 7160 additional bounded comparisons
and 279549 arithmetic checks in each run, with C89 differential
checking in the second. Both figures are independent illustrations;
no original game, RNG, model animation or FVI execution is tested.

### D1 robot firing clocks and gun rotation

PR #267; [source contract](../../docs/file-formats/D1_ROBOT_FIRE_CLOCK.md).
Source checkout pinned to `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
ten verified source blobs and working files. Python 3.12.16, GCC
14.2.0 with strict C89 and UBSan for the optional arithmetic cross-check.

```sh
B=$(mktemp -d)
src=/path/to/pinned/descent-source
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
python3 modern/tools/verify_d1_robot_fire.py --source "$src"
python3 modern/tools/verify_d1_robot_fire.py --source "$src" --library "$B/math.so"
for name in cadence transitions; do
    inkscape "docs/research/figures/d1-robot-fire-$name.svg" --export-filename="$B/robot-fire-$name.png"
done
```

Expect 7 signed component cases, 146304 timer resets, 81 burst
cycles, 42 tick cases, three constant-F timing cases, 2592
dispatcher cases, eight called-routine outcomes, 432 combined
gun cases and eight repetition traces, 184 raw additions in each
run (second compares against existing C89 helpers).
No original game, AI animation, collision, RNG, private resources
or live boss sequence is executed.

### D1 robot joint animation, completion and cloak timing

PR #268; [source contract](../../docs/file-formats/D1_ROBOT_ANIMATION_STATES.md).
Separate original source checkout pinned to
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; 11 exact source
blobs and working files verified. Python 3.12.16, optional
GCC 14.2.0 strict C89/UBSan arithmetic cross-check.

```sh
B=$(mktemp -d)
src=/path/to/pinned/descent-source
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
python3 modern/tools/verify_d1_robot_animation.py --source "$src"
python3 modern/tools/verify_d1_robot_animation.py --source "$src" --library "$B/math.so"
for name in states quantization cloak; do
    inkscape "docs/research/figures/d1-robot-animation-$name.svg" --export-filename="$B/robot-animation-$name.png"
done
```

Expect 131071 raw signed angle differences, 1500 single-component
step cases, 16 scale cases, four paired constant-F time traces,
one stale-target trace, 447 synthetic group assignments, 1020
completion masks, 12 distance/zero-gun boundary cases, 60 cloak
cases and 4484 arithmetic checks (4454 multiply, 30 add; second
run compares against existing C89 helpers).
No original resource rows, full AI frames, renderer or actual saves
are executed. The SVGs are independent synthetic illustrations.

### D1 robot state transition table and phase ordering

PR #269; [source contract](../../docs/file-formats/D1_ROBOT_STATE_TRANSITIONS.md).
Separate original source checkout pinned to
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; eight exact
source blobs and working files verified. Python 3.12.16 and
optional GCC 14.2.0 strict C89/UBSan validation comparison.

```sh
B=$(mktemp -d)
src=/path/to/pinned/descent-source
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -shared -fPIC modern/core/dms_d1_ai.c -o "$B/ai.so"
python3 modern/tools/verify_d1_robot_transitions.py --source "$src"
python3 modern/tools/verify_d1_robot_transitions.py --source "$src" --ai-library "$B/ai.so" --figure-dir docs/research/figures
for name in table order; do
    inkscape "docs/research/figures/d1-robot-state-$name.svg" --export-width=900 --export-filename="$B/robot-state-$name.png"
done
```

Expect 196 extracted table cells against reduced rules, 52,920
reached-tail lookup comparisons, explicit phase witnesses,
810 time-slice and 1,260 firing-request boundaries. Second run
additionally compares all 65,536 state byte pairs and 512
active/inactive awareness encodings with the existing C89
validator and checks unchanged records. The table SVG is
generated from the extracted cells; the order SVG is a
standalone explanatory illustration. These are bounded models,
not full original AI, physics, RNG, renderer or live save tests.

### D1 robot behavior and movement modes

PR #270; [source contract](../../docs/file-formats/D1_ROBOT_MOVEMENT_MODES.md).
Source checkout pinned to `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
seven exact source blobs and working files verified. Python 3.12.16,
GCC 14.2.0 and strict C89/UBSan. Temporary compiler inputs are
generated by extracting pinned source fragments into isolated
record stubs; no source fragments are stored in this repository.

```sh
B=$(mktemp -d)
src=/path/to/pinned/descent-source
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -shared -fPIC modern/core/dms_d1_ai.c -o "$B/ai.so"
python3 modern/tools/verify_d1_robot_modes.py --source "$src"
python3 modern/tools/verify_d1_robot_modes.py --source "$src" --ai-library "$B/ai.so"
for name in d1-robot-mode-layers d1-robot-mode-transitions d1-robot-path-end; do
    inkscape "docs/research/figures/$name.svg" --export-width=900 --export-filename="$B/$name.png"
done
```

Expect 256 compiled mapper calls, 16,384 init-fragment cases,
61,440 hit-handler cases (1,440 valid-behavior unchanged, 74
changes only on invalid behavior 0/5), 232 endpoint fragments
and 30 fleeing awareness fragments. Bounded models: 480 early
awareness/chase, 576 FOLLOW_PATH tail and 1,944 chase predicates
with supplied visibility, distance and age; explicit cursor clamp
witnesses. Optional existing validator cross-check: 256 behavior
encodings, 3,072 active/inactive mode cases, 116 cursor records.
Three independently authored SVGs. No full original AI or FVI,
actual save/restore, private resources, RNG, or live game.

### D1 path cursor and pool lifecycle

PR #271; [source contract](../../docs/file-formats/D1_PATH_CURSOR_LIFECYCLE.md).
Pinned historical commit `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
six source blob IDs/working files checked. Python 3.12.16 and
GCC 14.2.0; strict C89 with UBSan, release-only compaction
(`NDEBUG`); the original unbraced clamp requires disabling the
dangling-else warning. Extract original fragments at runtime and
adapt the historical qsort callback to the host prototype.
No proprietary source or data is copied into the repository.

```sh
src=/path/to/pinned/descent-source
python3 modern/tools/verify_d1_path_cursor_lifecycle.py --source "$src"
# Optional: supply the five private DGSS v7 return snapshots independently.
python3 modern/tools/verify_d1_path_cursor_lifecycle.py --source "$src" --saves /path/to/private/saves/*.SG9
B=$(mktemp -d)
for name in d1-path-pool-restore d1-path-cursor-read; do
    inkscape "docs/research/figures/$name.svg" --export-width=900 --export-filename="$B/$name.png"
done
```

Expect synthetic AI stream roundtrip (104,588 bytes), omitted
frontier, global reset, end guard and compaction PASS, four
foreign-but-physical in-bounds stale-distance cases and 1,856
far cursor cases (station replan stub). With the five previously
confirmed original-game return saves (#193), optional read-only
inventory finds unique 403-segment layout candidates, 240 live
AI observations, 230 pathless, 10 owned paths, 76 owned point
observations, no out-of-span cursor, invalid direction, overlap,
pathless station FOLLOW_PATH or holes below minimum frontier.
Four minimum frontiers are 17, one is 8. This does not reconstruct
the historic frontier, repeat resource validation or run the game.
No invalid physical array access, full AI dispatcher, multiplayer,
FVI, randomness, full path creation or original-game reload executed.

### D1 relative robot movement

PR #273; [technical reference](../../docs/file-formats/D1_ROBOT_RELATIVE_MOVEMENT.md).
Eight exact pinned source blobs at
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; Python 3.12.16 and
GCC 14.2.0 (64-bit host longs, 32-bit ints), C89/UBSan.
Compiled original movement kernels/controller and CHASE distance
fragment with minimal stubs and independent Python raw oracle.
The historical negative signed left-shifts are translated at
extraction time to negations of bounded positive shifts (two
occurrences); the intentional type-limits warning for the original
ineffective cloak condition is suppressed. No unsafe overflow,
real weapon/robot resources or historical source stored in the repo.

```sh
src=/path/to/pinned/descent-source
python3 modern/tools/verify_d1_robot_movement.py --source "$src"
B=$(mktemp -d)
for name in d1-robot-distance-bands d1-robot-circle-projection; do
    inkscape "docs/research/figures/$name.svg" --export-width=900 --export-filename="$B/$name.png"
done
```

Expect 6,480 movement comparisons, 24,576 phase comparisons,
288 no-threat and 1,536 threat dispatch cases, 700 distance
radius cases, 2,560 cloak/strength cases, strict dot threshold
49153/49152/49151, soft limit witness -1979184, equal one-second
damping outcomes raw X=139776/69888/34944 at 30/60/120 visits,
five boost witnesses and 16 permutation identities. This validates
bounded arithmetic and reached fragments only, not a game
simulation or exact execution of historical assembly. No new
DOS/port run, private save, original resource or write permission.

### D1 far-path jump probability

PR #274; [technical reference](../../docs/file-formats/D1_ROBOT_FAR_JUMPS.md).
Eight exact source blobs pinned to
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; Python 3.12.16,
GCC 14.2.0 strict C89/UBSan, host 64-bit long and 32-bit int.
Extract original far branch, movement helper, positive fixed arithmetic
stubs and reached time-slice/clock fragments at runtime. The historical
15-bit RNG assumption is documented in GAME.C; use supplied draws,
not host or historical CRT. Geometry and replan are explicit stubs.
No unsafe cursor access, full AI execution or private data.

```sh
src=/path/to/pinned/descent-source
python3 modern/tools/verify_d1_robot_far_jumps.py --source "$src"
B=$(mktemp -d)
for name in d1-far-jump-probability d1-far-jump-cadence; do
    inkscape "docs/research/figures/$name.svg" --export-width=900 --export-filename="$B/$name.png"
done
```

Expect 19,200 gate/draw/mode boundaries, 10,000 seeded raw arithmetic,
six travel=goal boundary, 163,838 threshold-edge inputs covering all
65,536 q values, 327,680 exhaustive draw calls at ten thresholds,
48 move-helper, 18,000 reached clock/gate/reset cases and 4,314
successive clock visits in 96 schedules. Exact count is
`2*min(q,16384)` at stochastic threshold q; saturation still consumes
a draw. The equal-clock example yields E[wait] 0.25 s without thinning;
for 30/60/120 nominal Hz, one-second gate 7.75/15.25/30.25 s,
two-second gate 15.25/30.25/60.25 s. Four equal-total-time trial
partitions yield .25/.234375/.227523804/.224300120 at-least-one
probabilities. These are geometric/independent-draw models with frozen
inputs; no measured DOS/port RNG, cadence, gameplay or resource
validation. Full-arithmetic-domain F values need not be reachable.

### D1 path construction and door policy

PR #275; [technical reference](../../docs/file-formats/D1_PATH_CONSTRUCTION.md).
15 pinned source blobs at f6fb1c30a06725b403dfa7db4b251ecea1c3efc1.
Run with Python 3.12.16 and GCC 14.2.0 (strict C89, release fragments,
UBSan/bounds; generated C temporary, not committed).

```sh
src=/path/to/pinned/descent-source
python3 modern/tools/verify_d1_path_construction.py --source "$src"
B=$(mktemp -d)
for name in d1-path-depth-fallback d1-path-safety-points; do
    inkscape "docs/research/figures/$name.svg" --export-width=900 --export-filename="$B/$name.png"
done
```

Expect 207,360 door predicate cases, 96 integrated BFS door
cases and first-side witness; 46,656 shuffle index traces
plus 36 bucket upper edges, 720 reachable weighted permutations;
5,932 seeded reciprocal graphs and seven explicit depth/pool
witnesses (68 empty graphs excluded); 115,200 bounded reached
retry dispatch cases, 40 physics feedback cases, 96 cursor
resume boundaries and 32,768 station draws (24,575 station
relocations). Four expected isolated nonzero sanitizer exits
(index -1) constitute positive defect evidence, then PASS.
Test models use supplied 15-bit draws, substructure stubs,
synthetic center coordinates and independent Python oracle.
The shuffle declaration is made void in the temporary harness
because the original implicit int result is unused. Transparency,
geometry centers, wall activation, reset and replan side effects
are stubs. No full resource, save, DOS or port gameplay test.

### D1 Brain and boss special AI

PR #276; [technical reference](../../docs/file-formats/D1_SPECIAL_AI.md).
16 pinned source blobs at f6fb1c30a06725b403dfa7db4b251ecea1c3efc1.
Python 3.12.16, GCC 14.2.0 (strict C89, release fragments,
NETWORK with supplied authority/master, UBSan/bounds).
Temporary extraction only; no original code/assets committed.

```sh
src=/path/to/pinned/descent-source
python3 modern/tools/verify_d1_special_ai.py --source "$src"
B=$(mktemp -d)
for name in d1-boss-destinations d1-boss-clock; do
    inkscape "docs/research/figures/$name.svg" --export-width=900 --export-filename="$B/$name.png"
done
```

Expect 2,880 Brain special-dispatch and 4,536 resource boss
dispatcher cases; 3,000 bounded graph comparisons plus four
explicit witnesses, ten fit/jump cases, 196,608 exact teleport
index draws, 27,968 bounded time/authority dispatch cases,
six death-start cases, 196,608 exhaustive early/late explosion
draw cases. The logical 100-slot destination capacity
witness uses a 106-slot physical buffer and canaries; observes
101 logical entries without an out-of-allocation write.
Geometry/collision, movement, visibility, rendering/audio,
network and gate creation are synthetic stubs. The gate stub
updates time only on success to isolate scheduler; actual
failure cooldown is not modeled yet. No original CRT, save
or original-game/port run. All comparisons PASS.

### D1 robot creation and materializer clocks

PR #277; [technical reference](../../docs/file-formats/D1_ROBOT_CREATION.md).
25 pinned source blobs at f6fb1c30a06725b403dfa7db4b251ecea1c3efc1.
Python 3.12.16, GCC 14.2.0 (strict C89, release fragments,
NETWORK, UBSan/bounds). Host with 8-bit signed char, 32-bit int,
at least 64-bit long and the checked two's-complement byte
conversion. All source functions are temporarily extracted
from the independently supplied tree; no original code/assets committed.

```sh
src=/path/to/pinned/descent-source
python3 modern/tools/verify_d1_robot_creation.py --source "$src"
B=$(mktemp -d)
for name in d1-materializer-states d1-materializer-redraw-clock; do
    inkscape "docs/research/figures/$name.svg" --export-width=850 --export-filename="$B/$name.png"
done
```

Expect 7,200 gate creation/cooldown and placement cases;
74,120 materializer dispatch/state comparisons; 50 signed
creator-tag witnesses; 180 activation cases plus two namespace
witnesses; 2,700 morph slot/hierarchy cases; 32,768 supplied
two-type draws; 163,840 per-visit threshold draws; four
continuous state witnesses. Expected near-center phase-0
model mean 2.218239734 / 2.156408864 / 2.111672597 s for
raw F=2184/1092/546. PASS. Compiler warns about the original
creator assignment's unparenthesized arithmetic operand;
source untouched. Original implicit-int do_morph_frame is
declared void in the temporary harness (unused result).
Positive and bounded negative fixed multiplication models
assembly high bits. Supplied geometry, quick distance,
allocation, AI/path, audio/effect/network and morph point
callbacks isolate controller semantics; no actual geometry,
full morph point arithmetic, historical CRT, save, DOS or
port test.

### D1 AI snapshot contract audit

PR #278; [technical audit](../../docs/file-formats/D1_AI_SNAPSHOT_AUDIT.md).
The runner builds only the existing independent C89 code, reuses synthetic
fixtures and invokes prior source/model probes. Requires Python 3.10+,
GCC with UBSan, Git, and a separate pinned historical source tree at
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`
([source reference](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1)).
The runner tests the revision and seven Git blob IDs against working files;
each replay independently verifies its own inputs. No private save or
original game assets required. On the tested Linux host:

```sh
python3 modern/tools/verify_d1_ai_snapshot_audit.py --source /path/to/pinned/descent --replay
```

Omit `--replay` for the C89/unit/fixture and source-layout checks only.
`--cc` selects the local compiler (default GCC). The strict C89,
-pedantic, -Wall/-Wextra/-Werror, UBSan builds and all generated files
live in temporary storage. Earlier extracted-source probes retain their
own compiler flags and documented scope. Python 3.12.16, GCC 14.2.0:
15,686 core checks, 21 cross-layer snapshots (13 incomplete, eight
rejected), three factory mask cases and 37 reused integrated spatial/
boss/index/morph cases, followed by 18 replays. All passed locally;
expected isolated-source diagnostic cases retain their earlier
classification. An accepted incomplete snapshot never authorizes a
write. No original-game runtime or private data test was performed.

#### Conditional consumer follow-up (PR #279)

See [contract](../../docs/file-formats/D1_AI_CONSUMER_REFERENCES.md).
The same runner now checks 12 pinned blobs (up from seven) and the
producer/consumer ordering, including the omitted level-reader
danger-cache field and the station reset. It exercises the existing
danger-domain predicate over all 65,536 encodings and checks all
2,048 side/mode combinations; the 51 new cross-layer cases include
44 incomplete candidates, six structural failures and one independent
spatial hold. No raw consumer is executed on invalid data.
The full source mode and 18 replays passed with Python 3.12.16,
GCC 14.2.0: 15,698 C89 checks in total, the previous 21+3+37 fixtures
and the 51 additional cases.

CI uses the existing independently compiled structure executable
without requiring historical sources:

```sh
python3 modern/tools/verify_d1_ai_snapshot_audit.py --structure-exe /tmp/dms-d1-structure-tests
```

This runs both synthetic matrices and the factory resource cases.
The workflow already runs the full streaming-positions suite separately.
To reproduce the local CI-mode and full streaming-suite run using
the same temporary UBSan build (from the repository root):

```sh
PYTHONPATH=modern/tools python3 - <<'PY'
from pathlib import Path
import tempfile
from verify_d1_ai_snapshot_audit import build, run, ROOT
import sys
with tempfile.TemporaryDirectory() as temp:
    exe = build('gcc', Path(temp))
    run([sys.executable, ROOT/'modern/tools/verify_d1_ai_snapshot_audit.py',
         '--structure-exe', exe], cwd=ROOT)
    run([sys.executable, ROOT/'modern/tools/verify_d1_streaming_positions.py',
         exe, '--self-test'], cwd=ROOT)
PY
```

For read-only inspection using explicitly selected matching resources:

```sh
/tmp/dms-d1-structure-tests --inspect-ai-consumers SAVE PIG RDL
```

An optional final HOG entry is supported by the same integrated candidate
API. The first output line is unchanged from integrated-candidate status;
the second reports checked and count:first_slot for the door pair,
pathless station pair and outside-endpoint subset. Exit 3 continues to
mean INCOMPLETE, not success for writes. Other holds/failures exit 1.
No new reject based on an observation, no guessed repair. No private
reference or original-game run in this increment.

### AI phase arithmetic (PR #280)

See [contract](../../docs/file-formats/D1_AI_TIME_ARITHMETIC.md). The
same runner and invocation as the AI snapshot audit now pin 14 source
blobs (GAME.C a8b96b8c0dab275761f8e181b8dd225f85a4e19d and
PLAYER.H a5c8dd4d9a9d9036637b49c754f66189bec873dd added).
The ctypes oracle checks the independent C89 helpers using Python
unbounded integer arithmetic; it does not run invalid original-engine
operations. Use the existing historical checkout and GCC:

```sh
python3 modern/tools/verify_d1_ai_snapshot_audit.py --source SOURCE --replay
```

Local Python 3.12.16 and GCC 14.2.0, strict C89 and UBSan: 15717
C89 checks (96 AI checks, 19 added), 576752 clock/phase cases,
144 shared timestamp pairs, 360580 agitation/FOV/draw/cap cases;
all earlier integrated 21+3+37+51 fixtures and 18 replays passed.
CI's existing C89 AI unit-test build includes the 19 new assertions;
the larger oracle requires local source mode. CI synthetic-candidate
mode is unchanged; no production reader/writer invokes the models.
For the complete local CI-mode and streaming-suite reproduction,
use the existing recipe in the conditional-consumer follow-up above;
both passed locally. Render the research diagram with:

```sh
inkscape docs/research/figures/d1-ai-phase-clocks.svg --export-filename=/tmp/dms-ai-phase-clocks.png --export-width=1160
```

No private input, actual game runtime, DOS or Windows test.

### AI awareness and perception timestamps (PR #281)

See [contract](../../docs/file-formats/D1_AI_AWARENESS_TIMESTAMPS.md).
Use the same pinned source and source-mode command as #280:

```sh
python3 modern/tools/verify_d1_ai_snapshot_audit.py --source SOURCE --replay
```

18 source blobs now checked, including the four added pins:
AI.H 30a83719971fb9d778b126e0336b6e14640c4825,
GAME.H 1007a8648b8c7b3a0b1c7a73af07629632cf2602,
ROBOT.H 348df42c7122178906a5cd9ca2f56ad3f080a4d8,
INCLUDES/TYPES.H 199eee1cbe8e84537dfed07fa6077fe330fb2611.
The runner also searches the committed MAIN tree for dormant timer
names (matching blobs are pinned); source expressions and ordering
are checked. Python 3.12.16, GCC 14.2.0, strict C89 and UBSan.
15,741 total C89 checks, 120 AI checks (24 added); 524,320
awareness cases over every raw frame in the profile, three isolated
expiry traces, 25,920 fresh visibility cases, 720,896 all-draw
deadline edges, 100 chase pairs and 229,376 signed-byte reset cases.
The prior #280 matrix and 21+3+37+51 fixtures and 18 replays
passed again. The C89 unit tests are included in existing CI;
the larger oracle requires source mode. The same documented
CI-mode and complete streaming-positions recipe from #279 applies;
both passed locally. These are pure reached-phase predicates, not production admission.

Render the explanatory SVG (Inkscape 1.4):

```sh
inkscape docs/research/figures/d1-ai-awareness-timestamps.svg --export-filename=/tmp/dms-ai-awareness-timestamps.png --export-width=1200
```

No actual game or port run, Windows/DOS execution locally, or private input.

### Boss clock arithmetic and render pulse (PR #282)

See [contract](../../docs/file-formats/D1_BOSS_CLOCK_ARITHMETIC.md).
Same runner; the new source-independent mode builds the full independent
C89 test set and invokes the integer oracles and synthetic matrices.
Python 3.12.16, GCC 14.2.0, strict C89/UBSan, Linux:

```sh
python3 modern/tools/verify_d1_ai_snapshot_audit.py --synthetic-only
# With the separate pinned historical source tree (not rerun after chat switch):
python3 modern/tools/verify_d1_ai_snapshot_audit.py --source SOURCE --replay
inkscape docs/research/figures/d1-boss-clock-arithmetic.svg --export-filename=/tmp/dms282-boss.png --export-width=1120
```

23 source pins, five added (FIX/FIX.H, FIX/FIX.ASM, MAIN/MULTIBOT.C,
MAIN/COLLIDE.C, MAIN/NEWDEMO.C); exact SHA values in the source-contract
runner. All 23 remote blob IDs checked at the pinned revision, new source
anchors inspected. The previous historical local checkout was unavailable;
full source-mode checks including committed MAIN search/18 replays were
not rerun. No historical source/data committed.

Synthetic mode: 15768 C89 checks including 147 AI checks (27 new),
22848 common phases, 458773 middle-window cases, 104 fire adjustments,
1664 gate consumers, 104 failed creation clocks, 30 retry witnesses,
786690 death arithmetic/phase cases, 419456 shared render-pulse cases.
The four isolated traces give 0/13/25/49 steps for 0/1/2/4 reached robot
draws per tick at exactly 60 simulation ticks summing to one second.
Earlier clock/awareness oracles and synthetic 21+3+37+51 integration
cases passed. The documented #279 separate CI-mode/full streaming self-test
recipe also passed locally. The diagram was rendered and inspected.
No original game, DOS, Windows, port, or private-data test. Independent
phase helpers do not change production admission or writing.

### Game time lifetime and cloak vector boundaries

See [contract](../../docs/file-formats/D1_GAME_TIME_VECTOR_BOUNDARIES.md).
Standalone and integrated synthetic-only modes use strict C89 and UBSan
on Linux (GCC 14.2.0, Python 3.12.16):

```sh
python3 modern/tools/verify_d1_clock_vector_boundaries.py
python3 modern/tools/verify_d1_ai_snapshot_audit.py --synthetic-only
# Optional: 12 detached historical files; hash check only
python3 modern/tools/verify_d1_clock_vector_boundaries.py --source-files SOURCE_FILES
# Optional: pinned historical Git checkout; hash checks and 320-file committed scan
python3 modern/tools/verify_d1_clock_vector_boundaries.py --source SOURCE
inkscape docs/research/figures/d1-game-time-vector-boundaries.svg --export-filename=/tmp/dms-clock-vector.png --export-width=1160
```

15779 C89 checks total (158 AI, 11 added); 78863 clock checks,
6030 vector cases (1417 age / 899 scale / 460 position / 1925 relative
difference / 792 quick magnitude unqualified, 537 qualified). Previous
synthetic oracles, separate CI-mode recipe and complete streaming
self-test also passed, SVG rendered and inspected. Twelve detached
source files verified locally against the pinned raw Git blobs;
320 MAIN C/H files scanned remotely against the pinned tree. The full
local historical checkout, `--source SOURCE` and 18 earlier source
replays were unavailable/not rerun. No historical source/data committed.
No actual game, port, Windows/DOS or private-input execution; C89
research predicates never grant new production write authorization.

### D1 state-dependent dispatch reachability

See [contract](../../docs/file-formats/D1_DISPATCH_REACHABILITY.md).
Standalone Python 3.12.16 source/order and finite diagnostic checks:

```sh
python3 modern/tools/verify_d1_dispatch_reachability.py
# Optional: exact historical source files, paths relative to root
python3 modern/tools/verify_d1_dispatch_reachability.py --source-files SOURCE_FILES
# Optional: full pinned historical Git checkout (not run in PR #285)
python3 modern/tools/verify_d1_dispatch_reachability.py --source SOURCE
inkscape docs/research/figures/d1-dispatch-reachability.svg --export-filename=/tmp/d1-dispatch-reachability.png
```

Source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. The ten
required exact blob paths/hashes are in the verifier. Detached-source
mode and standalone mode passed locally: 470 finite diagnostic checks,
ten source hashes (matched to the pinned historical Git tree), 17 direct
local memo call sites, selected ordered source anchors. Rendered and
inspected SVG. The verifier is deliberately independent of the C89
production and research checks. No full C89 regression rerun, game
execution, private saves, port execution or source replay; no new
write authorization. Source checks never compile historical files.

### D1 AI FVI visibility contract

See [contract](../../docs/file-formats/D1_AI_FVI_VISIBILITY_CONTRACT.md).
This independent, read-only diagnostic supplements the existing general
FVI, face, sphere, relation and dispatch tools; it does not replace them
or reconstruct the engine. Python 3.12.16:

```sh
python3 modern/tools/verify_d1_fvi_visibility_contract.py
# Exact selected historical files relative to the root (tested)
python3 modern/tools/verify_d1_fvi_visibility_contract.py --source-files SOURCE_FILES
# Full pinned historical Git checkout (not run in PR #286)
python3 modern/tools/verify_d1_fvi_visibility_contract.py --source SOURCE
inkscape docs/research/figures/d1-fvi-query-provenance.svg --export-filename=/tmp/d1-fvi-query-provenance.png
inkscape docs/research/figures/d1-fvi-finite-sphere-witnesses.svg --export-filename=/tmp/d1-fvi-finite-sphere-witnesses.png
```

Source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; exact
eleven blob paths/hashes are in the verifier. Both standalone and
detached-source modes passed locally: 4745 finite checks (136 exact
start-contact, 389 exact after-end witnesses among them), 30 ordered
source regions, initialized robot row and selected field write sets.
Both SVGs rendered and inspected. No general physics replay, full local
C89 regression rerun, game or port execution, private inputs or change
in production write eligibility. CI reported separately.

### Restored visibility context

See [contract](../../docs/file-formats/D1_RESTORED_VISIBILITY_CONTEXT.md).
This independent read-only evidence checker supplements #286's FVI
diagnostics and the restored-object-order tool. It verifies source
anchors, classifies supplied possible WID masks and supplied identity
observations, and checks abstract door-list bookkeeping. It does not
simulate the game or process save files. Python 3.12.16, Inkscape 1.4:

```sh
# Exact selected MAIN files under this root (tested)
python3 modern/tools/verify_d1_restored_visibility_context.py --source-files SOURCE_FILES
# Full pinned checkout (not run in PR #287)
python3 modern/tools/verify_d1_restored_visibility_context.py --source SOURCE
inkscape docs/research/figures/d1-restored-visibility-context.svg --export-filename=/tmp/d1-restored-visibility-context.png
```

Source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
the verifier lists nine required file paths and Git blob SHA-1 IDs.
Acquire exact original sources separately; no resources or source
copies bundled. Expected result:
`PASS: 9 pinned source blobs, 114 ordered source anchors, 78 abstract evidence witnesses`.
Detached-source run passed locally (63 mask subsets, three explicit
gate cases, seven identity observations, one tie label, four ledger
witnesses). SVG rendered and visually inspected. No original runtime
execution, private saves, port execution, new local C89 regression
or production write authorization. CI reported independently.

### D1 visibility observation records

See [contract and retrospective audit ledger](../../docs/file-formats/D1_VISIBILITY_OBSERVATIONS.md).
The comparator checks supplied bounded JSON observation-v1 records,
not DGSS files or native save format. Python 3.12.16, Inkscape 1.4:

```sh
python3 modern/tools/verify_d1_visibility_observations.py --self-test
python3 modern/tools/verify_d1_visibility_observations.py --example > example.json
python3 modern/tools/verify_d1_visibility_observations.py --compare example.json example.json
# Historical finding source recheck (detached files, tested)
python3 modern/tools/verify_d1_retrospective_findings.py --source-files SOURCE_FILES
# Full pinned checkout (not run in PR #288)
python3 modern/tools/verify_d1_retrospective_findings.py --source SOURCE
inkscape docs/research/figures/d1-visibility-observation-comparison.svg --export-filename=/tmp/d1-visibility-observation-comparison.png
```

Local PASS: 49 synthetic comparison/schema controls; generated JSON
compared via the actual file-reader CLI, observed-equal. Status different,
incomplete or incomparable is a valid report (exit 0); invalid JSON/schema
returns 2. Source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`,
seven exact MAIN source paths and Git blob IDs in the retrospective
verifier: PASS, 64 ordered anchors, 14 abstract checks. SVG rendered
and visually inspected. Obtain original sources separately; no sources,
private game data or runtime traces bundled. No original runtime, current
port implementation audit, local full C89 rerun or save authorization.

### D1 visibility capture points

[Source-qualified measurement plan](../../docs/file-formats/D1_VISIBILITY_CAPTURE_POINTS.md).
Python 3.12.16; source revisions DOS
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`, Win64
`4aeaec9d1e4cc07ff8a14881414dd2e1468e0a88`. Obtain exact
files separately, preserving original line endings; the verifier lists
all required relative paths and Git blob IDs. Both source-root arguments
are required together (full checkout roots or detached files with
identical relative paths). No proprietary game data needed.

```sh
python3 modern/tools/verify_d1_visibility_capture_plan.py
python3 modern/tools/verify_d1_visibility_capture_plan.py --dos-source-files DOS_ROOT --win64-source-files WIN64_ROOT
python3 modern/tools/verify_d1_visibility_observations.py --self-test
inkscape docs/research/figures/d1-visibility-capture-points.svg --export-filename=/tmp/d1-visibility-capture-points.png
```

Local PASS: 10 synthetic capture-policy checks; both detached source
roots: 14 pinned blobs, 84 source anchors (39 DOS, 45 Win64);
49 observation-v1 regression controls. Inkscape 1.4 rendering and visual
inspection. The no-root invocation deliberately skips source checks.
Finite synthetic observation handling, not a live logger, DOS/Win64 build,
engine run, non-interference proof or save-format change.

### Minimal Win64 caller observer (first implemented slice)

[Research contract and observed results](../../docs/file-formats/D1_VISIBILITY_CALLER_OBSERVER.md).
The executable fixture lives in Descent-Win64
[PR #185](https://github.com/ixylon88/Descent-Win64/pull/185)
at head `dce6440e3acd5841f3133166b3e6ed836d382244`; no duplicate
implementation or source files in this repository.
[Exact build/test instructions](https://github.com/ixylon88/Descent-Win64/blob/dce6440e3acd5841f3133166b3e6ed836d382244/docs/robot-sight-capture.md).
Local GCC 14.2.0: portable core fixture PASS; CMake CTest registration
`robot-sight-capture` awaits separately reported CI. Detached subset
source-header checks PASS. The existing DMR comparator remains unchanged.

```sh
python3 modern/tools/verify_d1_visibility_observations.py --self-test
inkscape docs/research/figures/d1-visibility-minimal-caller-observer.svg --export-filename=/tmp/d1-visibility-minimal-caller-observer.png
```

Local PASS: 49 observation-v1 controls; Inkscape 1.4 render/inspection.
No local DOS or real-mission run, save-format change, complete
v1 export or global non-interference claim.

### Historical DOS witness readiness and path handling

[Prioritized runtime comparison protocol](../../docs/file-formats/D1_HISTORICAL_RUNTIME_PRIORITIES.md).
The host/staging verifier `verify_d1_dos_ai_witness.py` accepts exact
historical and reference input roots, either absolute or relative to the
invocation directory. `reference_sources` in `prepare_d1_dos_ai_witness.py`
resolves roots before `git apply` changes into a temporary directory.
The host verifier compares relative-root and absolute-root normalized
bytes for same-volume paths. Use the exact raw source blobs from
historical `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1` and reference
`dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac` as before:

```sh
python3 modern/tools/verify_d1_dos_ai_witness.py --historical "$HISTORICAL" --reference "$REFERENCE"
python3 modern/tools/verify_d1_dos_ai_witness.py --historical relative/historical --reference relative/reference
```

Both absolute and relative invocations passed in Debian 13 x86-64 with
Python 3.12.16, GCC 14.2.0 and Git 2.56.1: 14 exact input blobs, 3 staged
modules, 10 optimized/UBSan native adapter/decoder scenarios, 10
truncation and 10 no-overwrite tests each. No Watcom or DOSBox available
locally; target ABI/build/runtime remain deferred in
[Descent #50](https://github.com/ixylon88/Descent/issues/50). The private
runner still uses its original pinned public tool revision and absolute
paths; the path correction does not change diagnostic C or trace format.

### Retail D1 final-mine bonus pair (private evidence)

[Protocol and observed values](../../docs/file-formats/D1_RETAIL_BONUS_PAIR.md).
`verify_d1_retail_bonus_pair.py` reads the supplied private ZIP directly, checks
its ten member digests and optional three individual-file copies, and compares
three bounded Registered v7 player prefixes against the transcribed result
screens and source-derived arithmetic. It never extracts or executes archive
contents or writes the saves. Not a complete structure/resource validator.

```sh
python3 modern/tools/verify_d1_retail_bonus_pair.py --self-test
python3 modern/tools/verify_d1_retail_bonus_pair.py --archive "$PAIR_ZIP" \
  --standalone-save "$COMMON_SAVE" --standalone-a "$IMAGE_A" --standalone-b "$IMAGE_B"
```

Python 3.12.16: positive synthetic bonus and seven bad-prefix control cases,
private archive plus exact standalone copies and both bonus projections PASS;
providing the A image as the common save is rejected. No DOS execution by
this tool. The actual retail run is separately reported in the supplied
private record. Private images/saves/archive stay outside Git.

### Retail D1 normal-mine handoff (R1, actual pair in #353)

[Procedure, independent observations and scope](../../docs/file-formats/D1_RETAIL_NORMAL_HANDOFF.md).
`verify_d1_retail_normal_handoff.py` imports the bounded v7 prefix parser
from `verify_d1_retail_bonus_pair.py` (original defaults unchanged).
It reads only the common, two pre-exit and two new-entry prefixes,
compares each seven-row observed non-final result independently, and
checks score/baseline, count/hostage and life accounting, inventory floors,
flag/timer resets, short-clock projection and optional independent resource
counts. No mutation, full file/resource validation or game execution.

```sh
python3 modern/tools/verify_d1_retail_normal_handoff.py --self-test
python3 modern/tools/verify_d1_retail_bonus_pair.py --self-test
python3 modern/tools/verify_d1_retail_normal_handoff.py --level "$LEVEL" --difficulty "$DIFFICULTY" \
  --common "$C" --a-exit "$XA" --a-entry "$NA" --a-bonus $A_ROWS \
  --b-exit "$XB" --b-entry "$NB" --b-bonus $B_ROWS
```

Rows and optional `--next-counts ROBOTS HOSTAGES` must come from independent
observations as described in the procedure. Python 3.12.16 locally:
two synthetic branches, LVL-01 and absent-count control; 29 rejected
controls PASS. Original final-mine checker self-test and private actual
archive regression PASS. Source-only timing phase relation does not force
equal GameTime/campaign deltas. At #352 real normal-mine files/screens were not yet available; the actual evidence follows below. Private evidence remains outside Git.

#### Actual ordinary-mine pair (#353)

The bounded archive mode additionally verifies inventory/digests, optionally
links the preparation save, checks manually observed rows against the archive
transcription, and runs the same #352 handoff checker. It never extracts or
executes a member; caps: 64 non-directory members, 8 MiB each, 32 MiB total.

```sh
python3 modern/tools/verify_d1_retail_normal_handoff.py --archive "$PAIR_ZIP" \
  --preparation "$PREPARATION_ZIP" --level 2 --difficulty 2 --next-counts 79 3 \
  --a-bonus 0 0 0 4500 0 4500 25030 --b-bonus 0 0 0 4500 0 4500 25030
```

Python 3.12.16: 29 existing negative semantic controls and four new archive
controls, actual 11 + 10 member digests, preparation link and both branches
PASS; deliberately wrong observed A total score 25031 rejected. The images
were separately inspected, not OCR'd. The 79/3 resource counts are reported
from a separate original-resource count, not rerun here. Actual retail
execution occurred in the separate authorized session; this is offline
validation. Private raw archives and individual fingerprints remain outside Git.

### Registered DOS 1.5 ordinary respawn (R2a)

[Protocol, source and limitations](../../docs/file-formats/D1_RETAIL_RESPAWN.md).
Python 3 standard library only (locally Python 3.12.16); reuses
`inspect_d1_layout.py`, `verify_d1_retail_bonus_pair.py` and
`verify_d1_retail_normal_handoff.py`. No original resources or executable
are distributed. Supply the original mine segment count independently;
do not infer it from the test save and present inference as a resource oracle.

```sh
python3 modern/tools/verify_d1_retail_respawn.py --self-test
python3 modern/tools/verify_d1_retail_respawn.py --archive "$PRIVATE_R2_ZIP" \
    --level "$LEVEL" --difficulty "$DIFFICULTY" --segments "$SEGMENTS"
# Or three explicitly supplied saves:
python3 modern/tools/verify_d1_retail_respawn.py --common "$C" \
    --a-respawn "$RA" --b-respawn "$RB" \
    --level "$LEVEL" --difficulty "$DIFFICULTY" --segments "$SEGMENTS"
# Optional repeated --retain-slot N for independently chosen untouched live slots.
# Prior #353 archive calibration, not evidence of respawn:
python3 modern/tools/verify_d1_retail_respawn.py --calibrate-handoff "$PRIVATE_R1_ZIP" \
    --level 2 --difficulty 2
```

Expected self-test: positive, hour carry, 25 negative controls; archive
positive and four negatives. Expected prior calibration: three mine-2
destroyed flags 1 and two mine-3 flags 0, candidate counts 403 / 498.
Actual R2a pending. Both branches must satisfy the quiet-case projections;
a report and screenshots must still be reviewed separately. No writes
to saves, no save admission, no execution of game or archive members.

### R2a observations and I0/I1 actual DOS evidence (#355)

[Retail observations](../../docs/file-formats/D1_RETAIL_RESPAWN.md#actual-registered-dos-15-r2a-observations-pr-355)
and [instrumented results](../../docs/file-formats/D1_DOS_AI_BOUNDARY_WITNESS.md#6-first-actual-isolated-dos4g-build-and-gameplay-exports-pr-355).
Run Python 3.12.16 or compatible standard-library Python. Use the actual
private archives with their included manifests; no assets or game
executables are needed to review them. For the independent prior
decoder, obtain a separate checkout at 6c8e276c5858486366aece2051455518288ad5e9;
the tool checks the two exact decoder/preparation Git blob IDs before
executing the pinned decoder (never an archive member). From a current
checkout:

```sh
python3 modern/tools/verify_d1_runtime_evidence.py --self-test
python3 modern/tools/verify_d1_retail_respawn.py --archive "$PRIVATE_QUIET_ZIP" \
    --level 1 --difficulty 2 --segments 285 \
    --retain-slot 20 --retain-slot 25 --retain-slot 34 --retain-slot 35
# Same strict command on the collateral ZIP must reject "quiet-case ledger changed: score".
python3 modern/tools/verify_d1_runtime_evidence.py \
    --quiet "$PRIVATE_QUIET_ZIP" --collateral "$PRIVATE_COLLATERAL_ZIP" \
    --instrumented "$PRIVATE_I0_I1_ZIP" --segments 285 \
    --pinned-tools "$PINNED_DMR/modern/tools"
```

Each archive flag can also be used separately; segment count is sourced
independently from original resource indexing, not guessed from a
save. Current checker reuses #354 intact ship/clock/identity assertions,
with explicit collateral case score/kill projections and separately
declared screenshot/endpoint evidence. Expected: quiet 16 digests,
collateral 28 (2 + 3 scopes), instrumented 63; 7 successful dual
decoder comparisons (expected complete/IDLE/incomplete classes);
4 endpoint projections plus common. Six artificial collateral negatives
and three private temporary/in-memory controls PASS. Reported equal
private HOG/PIG digests across both lanes checked, without the asset
bytes. Actual run provenance and time alignment remain report-level;
no new game execution or save modification. Review PNG evidence
privately; no raw archives, fingerprints or traces in Git.

### Registered DOS 1.5 ordinary handoff after respawn (R2b)

[Evidence and protocol](../../docs/file-formats/D1_RETAIL_POST_RESPAWN_HANDOFF.md).
The verifier is read-only and links the actual R bytes to the chosen
previous quiet R2a branch, requalifies both prior respawn pairs, checks
a new C recapture and each bounded outgoing/next-mine layout, reactor
phase and campaign settlement. Independently transcribe each bonus image
in shield, energy, hostage, skill, full rescue, total bonus, total score
order. Supply independently counted segment and denominator values for
both mines. No extract/run, no complete save validation or authenticity
claim. The ordinary route intentionally excludes secret saves.

```sh
python3 modern/tools/verify_d1_retail_post_respawn_handoff.py --self-test
python3 modern/tools/verify_d1_retail_post_respawn_handoff.py \
  --archive "$PRIVATE_R2B_ZIP" --respawn-archive "$PRIVATE_R2A_ZIP" \
  --respawn-branch A --level 1 --difficulty 2 \
  --segments 285 --next-segments 403 --old-counts 39 2 --next-counts 64 2 \
  --retain-slot 20 --retain-slot 25 --retain-slot 34 --retain-slot 35 \
  --a-bonus 780 1095 0 3400 0 5275 12075 \
  --b-bonus 780 1020 0 3400 0 5200 12000
```

Python 3.12.16: artificial passenger-credit pair plus 12 negative controls, actual prior 16 + R2b 12 manifest entries, exact R linkage and both actual handoffs PASS. Unchanged bonus, ordinary-handoff, respawn and layout self-tests PASS. Keep both archives and individual fingerprints private. No game execution or new defect in this review.

### Registered DOS 1.5 menu, pilot and score transactions (R3)

[Evidence and scope](../../docs/file-formats/D1_RETAIL_PROFILE_TRANSACTIONS.md).
Read-only checker for the primary R3 ZIP and compact R3 subsection of the
supplementary archive, linked to the prior R2b archive. Validate every
manifest member and 13-file observation at each of 54 checkpoints per
trial, only CFG by reported digest/size (no raw CFG). Verify ordered input
labels and expected file changes, R2b seed bytes, v7 PLR/DHS v1 fields,
bounded DGSS v7 projection and independent screen rows.
The existing manifest helper retains its default bound of 64 members;
R3 explicitly permits up to 400 (unchanged 8 MiB/member, 32 MiB total).
Supply the neutral test filename stem and independently transcribed
top-row scores and seconds (primary, repeat):

```sh
python3 modern/tools/verify_d1_retail_profile_transactions.py --self-test
python3 modern/tools/verify_d1_retail_profile_transactions.py \
  --archive "$PRIVATE_R3_ZIP" --supplement "$PRIVATE_SUPPLEMENT_ZIP" \
  --r2b "$PRIVATE_R2B_ZIP" --pilot-stem COMPARE \
  --scores 12275 12675 --seconds 108 108
```

Python 3.12.16: artificial profile, score, timeline and 12 negative
controls PASS; 12 + 82 + 307 manifest entries, 108 checkpoints/1,404
file observations and two actual repetitions PASS; seven negative
in-memory controls per actual trial PASS. Normal handoff, post-respawn
handoff and respawn self-tests PASS. No executable, private file,
individual digest, raw screen or trace committed. Supplemental non-R3
cases are only verified for manifest integrity. No game execution,
complete file validation, I/O-failure proof or new defect.

## R4 retail environment continuation

The bounded read-only checker covers the delivered R4 repeat in stock mine
1 (285 segments), Hotshot. Supply privately retained original archive
names (the supplemental catalog uses them). See
[the R4 evidence document](../../docs/file-formats/D1_RETAIL_ENVIRONMENT.md)
for independent endpoint expectations, source references and limits.

```sh
python3 modern/tools/verify_d1_retail_environment.py \
  --archive "$PRIVATE_R4_ZIP" --r2b "$PRIVATE_R2B_ZIP" \
  --supplement "$PRIVATE_SUPPLEMENT_ZIP" --segments 285 --negative-controls
```

Optional `--private-contact-sheet /path/outside/repository/r4-review.png`
requires Pillow (13.0.0 used). Review the ordered pictures separately;
the automated check verifies PNG headers and reported marker order, not
pixel semantics. Do not commit the sheet, images, archive bytes or
individual hashes. Python 3.12.16: 103+12+307 manifest entries, 30 DGSS
observations, six exact seed links, selected input order and eight
mutated negative cases PASS. No game execution or private workflow
required. Supplemental non-R4 cases checked for integrity, not semantic
qualification. The two independent key/respawn seeds have no exact
earlier transition witness. No synthetic gameplay data needed.

## Supplemental H/T retail hostage settlement

Use the privately retained supplemental bundle and R2a collateral archive
with its original archive name (catalog linkage). This bounded checker
reuses the existing ordinary-death, exact-layout and strict handoff
helpers; the latter's settlement formula now also handles the historical
zero-skill gate for difficulty 0/1.

```sh
python3 modern/tools/verify_d1_retail_hostage_settlement.py \
  --supplement "$PRIVATE_SUPPLEMENT_ZIP" --collateral "$PRIVATE_R2A_COLLATERAL_ZIP" \
  --negative-controls
```

Optional `--private-contact-sheet /path/outside/repository/ht-review.png`
requires Pillow 13.0.0 (used to independently inspect all four bonus
pictures and selected death, pickup and arrival pictures). Do not commit
pictures, private archive data, individual hashes or pilot identifiers.
Python 3.12.16: 307+28 manifest payloads, 52 H/T save snapshots plus one
prior C, four seed links, four bounded settlements, ordinary death
projection, ten negative controls and three skill-gate cases PASS.
Normal handoff/R2b/respawn self-tests PASS. The screen gives the final
integer shield floor, not the exact raw shield at the exit; the
conservative <10 HP net-reduction domain is a checker condition, not an
independent damage measurement. Other fields and the campaign credit
are independently checked. See [the detailed evidence
and limits](../../docs/file-formats/D1_RETAIL_HOSTAGE_SETTLEMENT.md).
Existing R4 archive and eight negative controls, profile-transaction
artificial self-test and 12 negative controls, and both altered modules'
Python compilation also PASS.

## Repeated I1 DOS/4G witness and reference alignment

```sh
python3 modern/tools/verify_d1_i1_replay.py \
  --original "$PRIVATE_I0_I1_ZIP" --replay "$PRIVATE_I1_REPLAY_ZIP" \
  --pinned-tools "$PINNED_DMR_TOOLS" --win64-runner "$PINNED_WIN64_RUNNER" \
  --negative-controls
```

Use the original I0/I1 and later I1 replay archives, private throughout.
Both pinned original DMR tools (6c8e276c5858) and the actual Win64
route file (38ea24edba) are checked by Git blob identity. The
independent verifier runs the earlier I0/I1 validation first, then
rechecks matching declared action groups (no script execution),
manifest/config links, readback lengths, endpoint saves, exact
trace equivalence and reported build-input differences. Python
3.12.16: 111 payloads, nine dual-decoder checks, eight endpoint
projections and six new negative controls PASS. For a private visual
check only, `--private-contact-sheet /path/outside/repository/replay.png`
uses Pillow 13.0.0. See [pins, reproduction and qualifications](../../docs/file-formats/D1_I1_REPLAY_ALIGNMENT.md).
The checker does not run DOS, establish native scheduling equivalence
or estimate overhead.

## Controlled I1 timing and I2 restore

```sh
python3 modern/tools/verify_d1_controlled_clocks.py \
  --timing "$PRIVATE_TIMING_ZIP" --clock "$PRIVATE_I1_I2_ZIP" \
  --replay "$PRIVATE_I1_REPLAY_ZIP" --r2b "$PRIVATE_R2B_ZIP" \
  --mine02 "$PRIVATE_MINE02_AB_ZIP" --pinned-tools "$PINNED_DMR_TOOLS" \
  --win-tools "$PINNED_WIN64_DOSBOX_TOOLS" --negative-controls
```

Use the original private I1 Timing, I1/I2, I1 Replay, R2b and
Mine02-AB ZIPs; the original two DMR decoder tools 6c8e276c5858
and Win64 offline producer tools 44d638ab6d45 (exact Git blob
IDs checked). Python 3.12.16: 771 new + 71 earlier payloads,
60 captured runs (overlapping I1 roles), 2352 advance rows, six
dual-decoder checks, two byte-identical retail anchors, four
primary consumer/energy/projectile cases and two score cases PASS.
Five negative controls and artificial unused-title positive PASS.
The checker also runs the exact producer's two offline readers,
not their capture/build entry points.
[Details and full capture instructions](../../docs/file-formats/D1_CONTROLLED_CLOCKS_AND_RESTORE.md).
No private data is written to Git; no actual DOS restart/rebuild,
retail equivalence or wall-time overhead inferred from this review.

## I3 external view and motion

```sh
python3 modern/tools/verify_d1_i3_observations.py \
  --timing "$PRIVATE_TIMING_ZIP" --view "$PRIVATE_I3_ZIP" \
  --motion "$PRIVATE_I3_MOTION_ZIP" \
  --view-tools "$PINNED_WIN64_285_DOSBOX_TOOLS" \
  --motion-tools "$PINNED_WIN64_286_DOSBOX_TOOLS" --negative-controls
```

The two separate tools directories are the exact offline Python modules
from Win64 commits 2195c48b577c and 956dc0b2f7e1, respectively (see
[full pins and details](../../docs/file-formats/D1_I3_EXTERNAL_OBSERVATIONS.md)).
Use the earlier private I1 Timing ZIP and two actual I3 packages.
The independent checker verifies tool blob IDs before invoking their
offline readers, and reads all evidence from bounded ZIP manifests
without extracting or running members. Python 3.12.16: 488 new
payloads, 39 captures, 1113 + 1569 positive advances (warm includes
both flights), five negative controls PASS. Cheat-enabled endpoint
projection explicitly masks only the cheat-enable word in an in-memory
copy for the older retail-only parser and verifies the actual word
separately. No private files, game build or guest execution required.

## I4 external lifecycles

```sh
python3 modern/tools/verify_d1_i4_lifecycles.py \
  --door "$PRIVATE_I4_DOOR" --factory "$PRIVATE_I4_FACTORY" \
  --explosion "$PRIVATE_I4_EXPLOSION" --boss "$PRIVATE_I4_BOSS" \
  --reactor "$PRIVATE_I4_REACTOR" --motion "$PRIVATE_I3_MOTION" \
  --retail "$PRIVATE_RETAIL_NACHWEISE" --mine03 "$PRIVATE_MINE02_AB" \
  --mine27 "$PRIVATE_MINE27_AB" --win-tools "$PINNED_WIN64_DOSBOX_TOOLS" \
  --negative-controls
```

All nine inputs are separately supplied private ZIPs. The Win64 tools
directory is `tools/diagnostics/dosbox` from exact commit
`16dc45c6a9ddd88765c71afcd830b2bef99cb67b`; the verifier checks all
26 required Git blob IDs and executes the five pinned offline readers.
Python 3.12.16; no guest execution or extraction of ZIP members.
Expected: 1635 new payloads, 126 captures, 60 DGSS anchors, 3572
positive advances and six negative controls PASS. See
[I4 source pins, archive origins and limits](../../docs/file-formats/D1_I4_EXTERNAL_LIFECYCLES.md).

## I5 nested sight and movement

```sh
python3 -B modern/tools/verify_d1_i5_observations.py \
  --sight "$PRIVATE_I5_SIGHT" --player "$PRIVATE_I5_PLAYER" \
  --view "$PRIVATE_I3_VIEW" --motion "$PRIVATE_I3_MOTION" \
  --factory "$PRIVATE_I4_FACTORY" --reactor "$PRIVATE_I4_REACTOR" \
  --win-checkout "$PINNED_WIN64_CHECKOUT" --native
```

All six inputs are separately supplied private ZIPs. The Win64 checkout
is exact commit `fe8e160bbc416aae6fde9be4f58695a506a4d31d` (includes
#295 and #296); the verifier validates 125 Git blob IDs before running
offline readers and tests. Python 3.12.16, GCC 14.2.0, C++17, no DOS
or Windows executable required. Without `--native` run offline only.
Expected independent PASS: 479 new manifest payloads, 36 captures,
18 DGSS anchors, 1193 positive steps, three mutation controls and finite
geometry control. Both producer archive tests and 10 unit tests PASS.
With `--native`, strict sight deliberately returns 1 (18 side identities,
two shared rooms, all LOS/points/spheres equal); lineage mode returns 0,
player returns 0, and 19 native synthetic negative controls pass.
No raw outputs or geometry belong in the repository. See
[I5 evidence, limits and source pins](../../docs/file-formats/D1_I5_NESTED_OBSERVATIONS.md).

### I6 boundary comparison review

Use Python 3.12 (review: 3.12.16), the ten private `Descent-Win64-DOS-I6-*.zip` packets and the four earlier ZIPs (`I1-I2`, `I4-Door`, `I4-Reactor`, `I4-Boss`). Supply a separate Win64 checkout at `4b028a1043459f6028e64f5a22d1a9e62a171fb8`. Keep directories and private assets outside Git. Only offline operations are performed:

```sh
python3 -B modern/tools/verify_d1_i6_boundaries.py \
  --i6 /private/i6 --prior /private/prior --win64 /checkout/Descent-Win64
```

The wrapper validates the 72 producer Python Git blob IDs in
`d1_i6_producer_pins.json`, bounds and reads archives without extraction,
compares repeats/blind controls, independently reads DGSS output
projections and selected raw fields, checks the LCG and mixer extents,
then executes every pinned producer previous-pair checker and archive
mutation test. All ten previous-pair checks (189 common files) and 234
negative controls passed. Expect
`I6 INDEPENDENT PASS 6194 manifest payloads {'ref': 270, 'retail': 264} 544 DGSS output projections`.
The ten container SHA-256 digests and evidence scope are listed in
[the report](../../docs/file-formats/D1_I6_BOUNDARY_COMPARISONS.md).
Predecessor ZIP digests: I1-I2
`cca98a5fb2bee1bb4549216db73e723147c4ee84c3e6f05964a93d3f7f5fae3e`;
I4-Door `b94bbdc8a0178cfbd363ab816cce333d745e54cee0612bedb9788cb91c7c8240`;
I4-Reactor `b7ef6199a36cb9a7877c47ea68c40c2e44789b4b2d55a3abc5f90b4788e19c66`;
I4-Boss `33a02a23dbbf1ad397568066a6b867cc392744cab38d9ee1275d1661f92c79ef`.
Optional `--pig /private/game/DESCENT.PIG` also invokes the Sound and
Random producer source checks; not run in this review. Producer native
replays and raw PIG decoding are not re-executed by this wrapper.
No emulation, executable, private asset or waveform export.

### D1 R/I completion-matrix structural check

From the repository root with Python 3.12.16 (standard library only):

```sh
python3 modern/tools/verify_d1_runtime_completion.py --self-test
# Optional: also check a separate Win64 checkout at the reviewed commit.
python3 modern/tools/verify_d1_runtime_completion.py --win64 /path/to/Win64-checkout --self-test
```

[Matrix](../../docs/file-formats/D1_RUNTIME_COMPLETION_MATRIX.md);
[pins](d1_runtime_completion_pins.json). The verifier checks 34 required
evidence rows with their tiers, nine DOS/Win64 crosswalks, 15 witness
families, ten #301 checklist groups, relative link destinations and
20 exact research source blob IDs (plus four Win64 documentary blobs
with the optional argument). Blob IDs use Git's SHA-1 blob framing; the
pinned commit IDs identify a historical review snapshot. For a later
changed checkout, supply the matching reviewed document versions to
recheck the snapshot, rather than silently updating a mismatch.
Seven negative controls (removed/duplicate row, wrong tier, missing
family, missing audit, broken link, incorrect pin) are required to fail
their corresponding checks. Actual verification at the review cutoff:
`MATRIX PASS 34 evidence rows, 9 defects, 15 witness families, 10 backlog groups, 20 relative links, 20 research blobs; 4 Win64 blobs`
and seven unit tests OK. No private inputs, guest/native execution or
gameplay conclusions are tested by this structural checker. GitHub CI is
separate. The explanatory SVG can be visually checked with
Inkscape, e.g.
`inkscape docs/research/figures/d1-runtime-completion.svg --export-filename=/tmp/d1-runtime-completion.png`.

### D1 1.5a and native DIFF acceptance catalog check

Python 3.12.16 standard library; from repository root:

```sh
python3 modern/tools/verify_d1_acceptance.py --self-test
# Optional: include pinned independent source snapshots:
python3 modern/tools/verify_d1_acceptance.py --win64 /path/to/Win64-checkout --dos /path/to/patch15a-checkout --self-test
```

[Patch catalog](../../docs/file-formats/D1_PATCH15A_ACCEPTANCE.md),
[native catalog](../../docs/file-formats/D1_NATIVE_DIFF_ACCEPTANCE.md),
[issue snapshot](../../docs/file-formats/D1_PATCH15A_ISSUE_INVENTORY.tsv),
[source pins](d1_acceptance_pins.json). The snapshot was obtained by
listing DOS issues with state=all, per_page=100, pages 1 and 2, omitting
pull requests and issues without the bug label, and recording only number,
state, routing group and title. It is not a live synchronization tool.
The checker reuses the completion-matrix table and pin helpers, verifies
exact issue membership and group counts, ten patch cases, five file
cases, eleven disk gates, all 15 W families, five disk lanes, local links
and documentary source Git blob identities. Optional checkouts must
match the pinned historical versions. Actual local result:
`ACCEPTANCE CATALOG PASS 121 issues / 12 groups, 10 patch cases, 5 file cases, 11 disk gates, 15 witness families, 5 disk lanes, 7 relative links, 10 research blobs; Win64 blobs: 4; DOS blobs: 1`.
Eight negative tests OK (omitted/duplicate issue, wrong group/count/link,
missing gate/family/lane). No DOS build, native disk I/O, game run,
resource scan or compatibility proof is performed by this checker.
The SVG visual check uses
`inkscape docs/research/figures/d1-acceptance-gates.svg --export-filename=/tmp/d1-acceptance-gates.png`.
