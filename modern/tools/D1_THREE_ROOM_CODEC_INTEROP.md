# Reproduce independent A/P codec interoperability

See the [technical result](../../docs/file-formats/D1_THREE_ROOM_CODEC_INTEROP.md)
and [revision-1 specification](../../docs/file-formats/D1_THREE_ROOM_RESEARCH_DISK.md).
Tested Python 3.12.16, g++ 14.2.0 and OpenSSL 3.5.10.
For the native continuation use the original pinned 121 Win64
source files at 9e5f9c170830d58f0566a850b975109b0a899019 and
eight pinned research documents. The counterpart codec resides
in Win64's diagnostic tools; compile/run it independently there.

Export neutral synthetic inputs from an already qualified #374
disk run (or recreate it by the previous guide):

```sh
python3 modern/tools/prepare_d1_research_interop.py \
  --source /private/qualified-disk-run --output /private/neutral-inputs
```

This rechecks the supplied Python archives against the typed
authority, repeats actual negative controls and stage failures,
and exports case bytes and expected authority hashes for legal
alternatives. A and P have 41/42 valid ZIPs and 43/46 rejected plus
two legal alternative cases each.

From the separate Win64 checkout at the counterpart PR commit:
```sh
python3 tools/diagnostics/run_research_save_codec.py \
  --fixtures /private/neutral-inputs --output /private/codec-results
```

The Win64 runner uses only neutral data files, not DescentMaster
scripts or checkout. It generates 83 independently encoded ZIPs
and 31 additional rejected cases plus two legal alternatives.

Back in the research checkout:

```sh
python3 modern/tools/verify_d1_research_interop.py \
  --fixtures /private/neutral-inputs --external /private/codec-results \
  --output /private/python-cross-read
python3 modern/tools/run_d1_three_room_native.py \
  --win64 /path/to/authorized-native-pin --output /private/native-external \
  --jobs 4 --profile both --reconstruct --disk --disk-input /private/codec-results
```

Both output paths must be new. The external-input lane copies the
named research files and registered basis without calling the
Python writer, independently decodes them, and checks native
restore/continuation and output. Expected summaries:
```text
PYTHON READ EXTERNAL PASS A: 41 archives; exact authority and bytes; 15 external mutations rejected, 1 legal difference decoded
PYTHON READ EXTERNAL PASS P: 42 archives; exact authority and bytes; 16 external mutations rejected, 1 legal difference decoded
NATIVE OVERLAY RESTORE PASS: 41 anchors, 41 complete suffixes, 861 actual field comparisons
NATIVE OVERLAY RESTORE PASS: 42 anchors, 42 complete suffixes, 903 actual field comparisons
INDEPENDENT NATIVE READBACK A PASS: 41 immediate + 41 suffix endpoints; 3 negative comparisons
INDEPENDENT NATIVE READBACK P PASS: 42 immediate + 42 suffix endpoints; 3 negative comparisons
```

Compare six projection/authority/restored streams with #374
using cmp; compare all 83 final C++ ZIPs to the inputs retained
in the native-external output. See run.json and codec-run.json for
private actual input/source hashes. To retain a private evidence
bundle, include the neutral data, final C++ logs and output
archives/cases, Python cross-reader authority files and the native
output directory (exclude the locally compiled executable). Use
the Win64 write_bundle helper with SHA256SUMS verification as
described in the counterpart documentation. Do not commit the bundle.

Render:
```sh
inkscape docs/research/figures/d1-three-room-codec-interop.svg \
  --export-filename=/tmp/research-codec-interop.png
```
