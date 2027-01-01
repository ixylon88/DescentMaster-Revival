# Reproduce the native A field projection

See the [technical result](../../docs/file-formats/D1_THREE_ROOM_NATIVE_PROJECTION.md)
and [field contract](D1_THREE_ROOM_FIELD_CONTRACT.md).

Requirements: Python 3 standard library (tested 3.12.16), Linux g++
(tested 14.2.0), authorized Win64 source tree at the revision specified
in `d1_three_room_native_inputs.json`. The source and research input
pins are checked without network access. No commercial game assets,
DOSBox, WSL installation, or CI dispatch is required for this local
Linux experiment.

From repository root:

```sh
python3 modern/tools/run_d1_three_room_native.py \
    --win64 /path/to/pinned-Win64 --output /tmp/d1-native-A --jobs 4
python3 modern/tools/verify_d1_three_room_projection.py \
    /tmp/d1-native-A/native-projection.tsv
```

The output path must be new and outside both source trees. The build
uses only pinned files and an automatically removed temporary source
copy. It grants the projection class private read access expressly for
this experiment, runs the existing continuation fixture, and then
extracts the native state. The original source pins are rechecked
after extraction. Do not copy raw output, private code or local build
logs into the public repository. The diagnostic TSV is not a game
file, and may not be passed to any native Restore function.

Observed independent output:

```text
NEGATIVE/SENSITIVITY PASS: 12 rejected mutations; 2 legal but unequal states
NATIVE FIELD VALIDATION PASS: 207 snapshots, 243710 typed field rows
CONTINUATION PASS: 164 comparisons; 46 pilot-radius cache-only differences
LOGICAL DIFF MODEL PASS: 41 control anchors; 403..618 explicit field rows per overlay
No native restore from overlay, disk codec, editor write path, or profile P tested.
```

The checker has no dependence on the native validator. It verifies
all expected rows and anchors, then compares the actual typed
values, not hashes or a packed memory image. Its negative controls
use the extracted native values. The abstract overlay must not be
treated as a production codec or storage-size measurement.

## Later A/P reproduction

The output above records #371 at its original source pin. For the
updated native manifest and runner (including the A rerun, P pickup
fixture and the optional exact comparison to the prior A trace), use
[the A/P reproduction guide](D1_THREE_ROOM_PICKUP_PROJECTION.md).
The #371 version remains available at its merged commit.
