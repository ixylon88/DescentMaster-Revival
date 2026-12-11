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
| `audit_d1_assets.py` | Inventory EXEs, PIGs, HOGs, pilots and saves with SHA-256; check HOG directory boundaries |
| `verify_d1_side_textures.py` | Batch check of actual C89 geometry helper against matched private save/RDL pairs, including negative texture cases |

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
  modern/core/dms_d1_geometry.c -o /tmp/d1-geometry.so
python modern/tools/verify_d1_side_textures.py /tmp/d1-geometry.so /private/saves /private/levels --textures 584
```

The batch harness checks every side and all reciprocal internal connections, compares outliers against original level records, rejects two boundary-texture mutations per sample and one deliberately broken return link in a temporary RDL copy, and checks that the input hashes remain unchanged. It expects unchanged wall indices and original outlier values for this reference corpus; it is not a general save validator.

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
segment-geometry document. The shared-library command above is unchanged.
