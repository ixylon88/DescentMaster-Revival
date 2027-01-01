# Reproduce the native A/P inverse

See [technical result](../../docs/file-formats/D1_THREE_ROOM_NATIVE_RECONSTRUCTION.md)
and [previous projection guide](D1_THREE_ROOM_PICKUP_PROJECTION.md).
Requires Python 3 (3.12.16 tested), Linux g++ (14.2.0 tested),
authorized Win64 source at commit
`9e5f9c170830d58f0566a850b975109b0a899019`, and the research checkout.
The manifest pins 121 native sources and six research input documents.
No game assets, Windows runtime or DOS installation are needed.
Use a new private output directory outside both source trees.

```sh
python3 modern/tools/run_d1_three_room_native.py \
    --win64 /path/to/pinned-Win64 --output /tmp/d1-native-inverse \
    --jobs 4 --profile both --reconstruct
python3 modern/tools/verify_d1_three_room_reconstruction.py \
    --profile A /tmp/d1-native-inverse/native-projection.tsv \
    /tmp/d1-native-inverse/restored-A.tsv
python3 modern/tools/verify_d1_three_room_reconstruction.py \
    --profile P /tmp/d1-native-inverse/pickup-projection.tsv \
    /tmp/d1-native-inverse/restored-P.tsv
```

The runner compiles the inverse into the isolated native harness,
runs the existing tests and both forward projections, executes the
independent validation and preparation for each profile, then invokes
the inverse with only the prepared logical maps. It records compiler
flags, pin and output SHA256 values in run.json. It does not by itself
run the final independent readback verifier.

Expected native results:

```text
NATIVE TRANSACTION NEGATIVE PASS: 13 rejected reconstructed states; active identity and fields unchanged
NATIVE OVERLAY RESTORE PASS: 41 anchors, 41 complete suffixes, 861 actual field comparisons
NATIVE TRANSACTION NEGATIVE PASS: 16 rejected reconstructed states; active identity and fields unchanged
NATIVE OVERLAY RESTORE PASS: 42 anchors, 42 complete suffixes, 903 actual field comparisons
INDEPENDENT NATIVE READBACK A PASS: 41 immediate + 41 suffix endpoints; 3 negative comparisons
INDEPENDENT NATIVE READBACK P PASS: 42 immediate + 42 suffix endpoints; 3 negative comparisons
```

To repeat the independent preparation without compiling:

```sh
python3 modern/tools/prepare_d1_three_room_reconstruction.py \
    --profile A /tmp/d1-native-inverse/native-projection.tsv /tmp/authority-A.tsv
python3 modern/tools/prepare_d1_three_room_reconstruction.py \
    --profile P /tmp/d1-native-inverse/pickup-projection.tsv /tmp/authority-P.tsv
cmp /tmp/authority-A.tsv /tmp/d1-native-inverse/authority-A.tsv
cmp /tmp/authority-P.tsv /tmp/d1-native-inverse/authority-P.tsv
```

Expect 37671 and 38896 expanded authority rows, respectively.
The original two projection streams can be compared with the
retained #372 evidence using cmp; both were byte-identical.
The historical field-contract self-test remains pinned to its original
Win64 inputs (not the inverse manifest).

Render the diagram:

```sh
inkscape docs/research/figures/d1-three-room-native-reconstruction.svg \
    --export-filename=/tmp/native-inverse.png
```

For private evidence retention redirect the two independent readback
commands into readback-A.log and readback-P.log respectively, in
the output directory. With the optional historical field-contract.log:

```sh
cd /tmp/d1-native-inverse
python3 -m zipfile -c /tmp/Native-Reconstruction-Evidence.zip \
    run.json build.log existing-tests.log projection.log pickup-projection.log \
    native-projection.tsv pickup-projection.tsv validation-A.log validation-P.log \
    prepare-A.log prepare-P.log authority-A.tsv authority-P.tsv \
    restore-A.log restore-P.log restored-A.tsv restored-P.tsv \
    readback-A.log readback-P.log field-contract.log
python3 -m zipfile -t /tmp/Native-Reconstruction-Evidence.zip
```

Omit field-contract.log if not reproduced with its historical pins.
Do not commit the private archive, traces or external source.

Follow-up: [persistent research disk format and independent reader](D1_THREE_ROOM_RESEARCH_DISK.md).
