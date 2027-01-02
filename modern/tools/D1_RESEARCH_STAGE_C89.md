# Reproduce C89 independent canonical ZIP staging and reopened readback

[Format contract](../../docs/file-formats/D1_RESEARCH_STAGE_C89.md).

Frozen synthetic #375 exchange:
`DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip`, SHA-256
`ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`.
All 419 inventory entries are checked. Neither original game assets
nor private pilots are required. The C89 module does not invoke or
link Python or Win64.

From the repository root, GCC 14.2.0 and Python 3.12.16 standard library:

```sh
EVIDENCE=/path/to/DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip
mkdir -p evidence
for suite in stage encode edit candidate delta envelope; do
  python3 "modern/tools/verify_d1_research_${suite}.py" --evidence "$EVIDENCE" --report "evidence/${suite}.json" > "evidence/${suite}.log" || exit 1
  ASAN_OPTIONS=detect_leaks=0 python3 "modern/tools/verify_d1_research_${suite}.py" --sanitize --evidence "$EVIDENCE" --report "evidence/${suite}-sanitized.json" > "evidence/${suite}-sanitized.log" || exit 1
done
```

670 stage/readback, 490 encoder, 764 inspection/planning, 416 candidate,
438 field and 353 envelope cases per variant. Compare exact case
dictionaries and source digests across both variants. The separate
fault executable intercepts only candidate/plan malloc/free and
verifies early and late readback allocation failures leave ownership
unchanged. The stage harness creates an exclusive new private file
and redirects the C sink directly into it; it does not overwrite a
destination. After the child flushes/closes and the parent closes its
descriptor, a separate process reopens the actual file. A separate
Python oracle independently builds the expected canonical archive
and reads it back. The two readers compare complete typed maps.

LeakSanitizer was also attempted:
```sh
ASAN_OPTIONS=detect_leaks=1 python3 modern/tools/verify_d1_research_stage.py --sanitize --evidence "$EVIDENCE"
```
In this traced environment it fails on the first case, not a leak
verdict. To reproduce the explicit diagnostic with a single private
synthetic probe (Linux only):

```sh
T=$(mktemp -d)
unzip -p "$EVIDENCE" neutral/A/archives/first.d1research.zip > "$T/input.zip"
unzip -p "$EVIDENCE" neutral/A/basis.tsv > "$T/basis.tsv"
cc -std=c89 -pedantic-errors -Wall -Wextra -Werror -O2 \
  -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie \
  modern/core/dms_research_envelope.c modern/core/dms_research_delta.c \
  modern/core/dms_research_candidate.c modern/core/dms_research_edit.c \
  modern/core/dms_research_encode.c modern/core/dms_research_stage.c \
  modern/tools/d1_research_stage_probe.c -o "$T/probe"
OLD=$(PYTHONPATH=modern/tools python3 -c 'import sys;from pathlib import Path;import read_d1_research_save as o; p=Path(sys.argv[1]);b=o.read_basis(p/"basis.tsv","A");_,r=o.decode_bytes((p/"input.zip").read_bytes(),b,"A");print(r["flight.pilot.energy"][1])' "$T")
ASAN_OPTIONS=detect_leaks=1 "$T/probe" stage "$T/input.zip" "$T/basis.tsv" "$T/input.zip" "$T/basis.tsv" - flight.pilot.energy i32 "$OLD" 1 > "$T/stage.zip" 2> "$T/lsan.log"
RC=$?
tail -8 "$T/lsan.log"
printf 'exit=%s\n' "$RC"
rm -rf "$T"
```

Observed: "LeakSanitizer has encountered a fatal error" and
"LeakSanitizer does not work under ptrace (strace, gdb, etc)", exit 1.
Keep detect_leaks=0 for the reported ASan/UBSan runs; rerun with
LeakSanitizer on a suitable untraced host. No Windows/DOS runtime,
16-bit memory measurement or native edited-flight test.

The development probe `stage` takes four input paths (initial plan
archive/basis, then streams to reauthenticate), then '-' / 'api' /
'source' / 'late-source' / maximum accepted sink bytes, followed by
one or two four-token edit requests. 'late-source' **only** operates
on a separate writable synthetic verification copy, deliberately
corrupts its first byte between passes, restores it, and retries.
Never use actual game files with this test-only mode. Binary stdout
must be redirected exclusively to a fresh private temporary file.
Stderr begins with first status, discarded prefix length/calls,
successful archive/delta lengths, scalar/owner/leaf counts and SHA,
then source and plan rows. No output receipt is considered valid
unless the process exits 0 (including successful close).

`verify` takes original archive and basis, closed stage and stage
basis, then six receipt values (archive size, delta size, three
counts, delta SHA-256) and the same edits. It prints VERIFIED_STAGE
and matched rows, or READBACK/MISMATCH refusal. The fault probe
also supports verify-fault and verify-fault-late. Use the runner
rather than manually managing temporary filenames and receipts.

For private evidence, compare reports with local sources, verify
Git blob IDs against the exact published PR commit and record
source/input hashes. From repository root after copying verified
metadata to evidence:
```sh
(cd evidence && sha256sum *.json *.log > SHA256SUMS.txt &&
 sha256sum -c SHA256SUMS.txt &&
 zip -q -9 ../DescentMaster-PR393-C89-ZIP-Stage-Evidence.zip *.json *.log SHA256SUMS.txt)
unzip -t DescentMaster-PR393-C89-ZIP-Stage-Evidence.zip
inkscape docs/research/figures/d1-research-stage-c89.svg --export-filename=/tmp/d1-research-stage-c89.png
```
Private tests and reports are separate from CI. No user save or
original game resources are distributed.
