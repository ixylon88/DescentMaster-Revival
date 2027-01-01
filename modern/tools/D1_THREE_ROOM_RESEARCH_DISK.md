# Reproduce the first persistent A/P logical delta

See [revision-1 specification](../../docs/file-formats/D1_THREE_ROOM_RESEARCH_DISK.md)
and [prior native inverse](D1_THREE_ROOM_NATIVE_RECONSTRUCTION.md).
Requires Python 3.12.16 (tested), Linux g++ 14.2.0 (tested) and
authorized source files from Win64 commit
`9e5f9c170830d58f0566a850b975109b0a899019`.
The manifest pins 121 native sources and seven research inputs.
Use a new private output directory outside both source trees.

```sh
python3 modern/tools/run_d1_three_room_native.py \
    --win64 /path/to/pinned-Win64 --output /tmp/d1-research-disk \
    --jobs 4 --profile both --reconstruct --disk
```

The runner validates the pinned input files, compiles the very
same native extractor and inverse from #373, runs existing native
tests, creates the two forward projections, and invokes the
writer and reader in separate processes. The writer stages and
validates real persisted ZIPs; the independently written reader
reads twice and outputs reconstructed authority, with no played
reference input. The native inverse reconstructs and executes
every suffix. The final separate verifier compares actual
immediate and endpoint readback to control. run.json records
input/output hashes and tool hashes; private logs contain detailed
results. Expected summaries (per profile):

```text
BASIS NEGATIVE PASS A: wrong profile and changed basis rejected
DISK WRITE PASS A: 41 deterministic staged ZIP files
DISK NEGATIVE PASS A: 43 rejected archive/JSON/semantic cases; 2 legal differences detected; 5 failed replacements preserve old bytes; damaged-slot overwrite refused; valid retry
INDEPENDENT DISK READ PASS A: 41 archives; two independent reads each; 37671 authority rows
NATIVE OVERLAY RESTORE PASS: 41 anchors, 41 complete suffixes, 861 actual field comparisons
INDEPENDENT NATIVE READBACK A PASS: 41 immediate + 41 suffix endpoints; 3 negative comparisons
```

P: 42 ZIPs, 46 rejected archive/JSON/semantic cases, two basis
rejections, two legal differences, five failed replacements plus
damaged-slot refusal and valid retry, 38896 authority rows, 903
native comparisons, 42+42 independently compared readbacks.
The standard ZIP writer may warn about the intentionally generated
duplicate-member negative case; it is expected.

Independent read-only single-file inspection:
```sh
python3 modern/tools/read_d1_research_save.py --profile P \
    --basis /tmp/d1-research-disk/disk-P/basis.tsv \
    --file /tmp/d1-research-disk/disk-P/first.d1research.zip
```

Independent series read, output must not already exist:
```sh
python3 modern/tools/read_d1_research_save.py --profile A \
    --basis /tmp/d1-research-disk/disk-A/basis.tsv \
    --directory /tmp/d1-research-disk/disk-A --output /tmp/authority-A.tsv
cmp /tmp/authority-A.tsv /tmp/d1-research-disk/authority-A.tsv
```

Repeat the writer using a previous authorized native projection
without rebuilding:
```sh
python3 modern/tools/write_d1_research_save.py --profile A \
    --projection /tmp/d1-research-disk/native-projection.tsv \
    --output /tmp/d1-research-repeat-A
cmp /tmp/d1-research-repeat-A/measurements.json /tmp/d1-research-disk/disk-A/measurements.json
```

The two profiles' projection, authority, and restored streams can
be compared with the private #373 evidence using cmp (six comparisons).
The stored ZIPs are deterministic for the same captured states and
canonical basis, not a promise about unrelated native inputs.
`measurements.json` contains per-anchor actual byte sizes,
measurement-only full-map sizes, explicit rows and SHA-256.

Render:
```sh
inkscape docs/research/figures/d1-three-room-research-disk.svg \
    --export-filename=/tmp/research-disk.png
```

Private evidence retention (no raw projections, archive fixtures or
external sources in Git):
```sh
cd /tmp/d1-research-disk
python3 -m zipfile -c /tmp/Native-Research-Disk-Evidence.zip \
    run.json build.log existing-tests.log projection.log pickup-projection.log \
    native-projection.tsv pickup-projection.tsv validation-A.log validation-P.log \
    disk-write-A.log disk-write-P.log disk-read-A.log disk-read-P.log \
    disk-A disk-P authority-A.tsv authority-P.tsv restore-A.log restore-P.log \
    restored-A.tsv restored-P.tsv readback-A.log readback-P.log
python3 -m zipfile -t /tmp/Native-Research-Disk-Evidence.zip
```

Follow-up: [independent C++ and Python codec interoperability](D1_THREE_ROOM_CODEC_INTEROP.md).
