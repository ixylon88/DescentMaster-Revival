# Native A/P projection reproduction

Follow-up to [the A guide](D1_THREE_ROOM_NATIVE_PROJECTION.md) and
[technical P result](../../docs/file-formats/D1_THREE_ROOM_PICKUP_PROJECTION.md).
Requires Python 3 (tested 3.12.16), Linux g++ (14.2.0 tested) and
authorized source files from Win64 commit
`4600b1a88740188acb4e1b3e795329be4f097592`.
The updated manifest pins 121 native and five research input blobs.
The older #371 A source and manifest remain reproducible from
DescentMaster commit `b7df2f6f047f40def0849285d2a2e3193e03f323`.

From repository root:

```sh
python3 modern/tools/run_d1_three_room_native.py \
    --win64 /path/to/pinned-Win64 --output /tmp/d1-native-AP --jobs 4 --profile both
python3 modern/tools/verify_d1_three_room_projection.py \
    /tmp/d1-native-AP/native-projection.tsv
python3 modern/tools/verify_d1_three_room_projection.py \
    /tmp/d1-native-AP/pickup-projection.tsv --profile P \
    --control-a /tmp/d1-native-AP/native-projection.tsv
```

Optional: append `--previous-a /path/to/PR371/native-projection.tsv` to
the A command to independently check byte identity with the prior
private measurement. The P verifier requires the paired A file.
The output directory must be new and outside both source trees.

The runner's guarded test-constructor parameterization introduces
only synthetic pickup definitions and invented cue IDs (no audio
assets). Each C++ snapshot is projected twice; all original tests
still execute. A restore uses a freshly constructed recipient and
the actual native FlightCheckpoint; the independent checker does not
link native code. Run outputs and raw source are private.
The runner emits per-profile projection hashes in run.json; the
previous single-profile metadata scalar is superseded by a map.

Observed P native output (stderr):

```text
P CONTACT GATE PASS: zero ticks, both keys present; capture refused
P NATIVE NEGATIVE PASS: five malformed tombstones/extents and incompatible A recipe
P NATIVE CONTACT PASS: blue removed; red remained active through tick 40; cue phase restored
```

Independent P output:

```text
NEGATIVE/SENSITIVITY PASS: 12 rejected mutations; 2 legal but unequal states
P NEGATIVE PASS: 17 field/phase mutations; 6 overlay mutations
A/P ISOLATION PASS: 207 paired snapshots, all non-pickup fields equal
P MEMBERSHIP/PALETTE/CUE PASS: 212 snapshots; 42 reconstructed placed-identity views
NATIVE FIELD VALIDATION PASS: 212 snapshots, 258772 typed field rows
CONTINUATION PASS: 168 comparisons; 50 pilot-radius cache-only differences
LOGICAL DIFF MODEL PASS: 42 control anchors; 418..632 explicit field rows per overlay
No native restore from overlay, disk codec, editor write path, or actual game assets tested.
```

A rerun: 207 snapshots, 243710 rows, 164 comparisons, 46 qualified
cache differences, 41 logical overlays, byte-identical with #371.
The inherited field-table checker still refers to its original source
pins; use its historical inputs for that review, not the updated
native projection manifest.

Render the explanatory drawing:

```sh
inkscape docs/research/figures/d1-three-room-pickup-projection.svg \
    --export-filename=/tmp/d1-three-room-pickup-projection.png
```

For private retention, the output directory can be packaged using
Python's standard ZIP module, then tested before upload:

```sh
cd /tmp/d1-native-AP
python3 -m zipfile -c /tmp/Native-AP-Evidence.zip \
    run.json build.log existing-tests.log projection.log pickup-projection.log \
    native-projection.tsv pickup-projection.tsv validation-a.log validation-p.log
python3 -m zipfile -t /tmp/Native-AP-Evidence.zip
```

Redirect the independent verifier output to the named validation logs
if retaining the archive. Optionally retain the historical field-table
checker output as field-contract.log. Do not commit the ZIP.

Follow-up: [actual native inverse from independently reconstructed authority](D1_THREE_ROOM_NATIVE_RECONSTRUCTION.md).
