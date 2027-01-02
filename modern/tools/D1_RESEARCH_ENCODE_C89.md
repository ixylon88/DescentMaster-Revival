# Reproduce canonical C89 logical-delta generation and readback

[Format contract](../../docs/file-formats/D1_RESEARCH_ENCODE_C89.md).

Use the frozen synthetic #375
`DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip`, SHA-256
`ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`.
No original game assets or private pilots. The runner verifies all 419
inventory entries, exact registered basis and retained authority
streams, then uses the separate Python reader/oracle and test ZIP writer.
The C89 module does not invoke or link Python or Win64.

From the repository root with GCC 14.2.0, Python 3.12.16 standard library:

```sh
EVIDENCE=/path/to/DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip
mkdir -p evidence
for suite in encode edit candidate delta envelope; do
  python3 "modern/tools/verify_d1_research_${suite}.py" --evidence "$EVIDENCE" --report "evidence/${suite}.json" > "evidence/${suite}.log" || exit 1
  ASAN_OPTIONS=detect_leaks=0 python3 "modern/tools/verify_d1_research_${suite}.py" --sanitize --evidence "$EVIDENCE" --report "evidence/${suite}-sanitized.json" > "evidence/${suite}-sanitized.log" || exit 1
done
```

490 encoding/readback, 764 inspection/planning, 416 candidate, 438
field and 353 envelope cases per variant. LeakSanitizer is disabled
under tracing. Compare exact cases and source SHA-256 values across
both variants. The Python wrapper stages the independently encoded
member in a private test ZIP and gives it to a new C89 candidate reader;
the independent Python semantic decoder also reads the output.
No C89 ZIP writer, Windows/DOS execution or native replay.

Single development probe:

```sh
cc -std=c89 -pedantic-errors -Wall -Wextra -Werror -O2 \
  modern/core/dms_research_envelope.c modern/core/dms_research_delta.c \
  modern/core/dms_research_candidate.c modern/core/dms_research_edit.c \
  modern/core/dms_research_encode.c modern/tools/d1_research_encode_probe.c \
  -o /tmp/d1_research_encode_probe
A=/path/to/first.d1research.zip
B=/path/to/basis.tsv
# Example only: use the actual old raw value from the field inspector.
/tmp/d1_research_encode_probe "$A" "$B" "$A" "$B" - \
  flight.pilot.energy i32 6422528 3276800
```

The first two paths construct the plan; the second two are the streams
to reauthenticate for emission. The fifth argument is '-' (no sink
fault), 'api' (null/alias controls), or the maximum accepted sink bytes
(to inject a failure). One or two exact edit requests follow. On
SOURCE or SINK failure, the probe checks unchanged sentinel metadata,
discards staging, and retries with the original input streams.
An invalid source or plan prints one refusal line and exits 1.
Probe/usage errors exit 2. A successful output/retry exits 0 and prints
first status and failed prefix byte/callback counts, successful delta
length, scalar/owner/leaf counts, exact JSON line (the diagnostic
newline is NOT part of the member), source and plan row sections.
The probe stages only to a private C-runtime temporary stream.

For evidence packaging, verify the actual input and report source
SHA-256 values, compare normal/sanitized case dictionaries and check
Git blob IDs against the published PR tree (using `git hash-object`
on local paths and the corresponding GitHub blobs). Save reports
and logs privately, with the PR commit and input checksum. Example
from the repository root after copying verified metadata to evidence:

```sh
(cd evidence && sha256sum *.json *.log > SHA256SUMS.txt &&
 sha256sum -c SHA256SUMS.txt &&
 zip -q -9 ../DescentMaster-PR392-C89-Delta-Encode-Evidence.zip *.json *.log SHA256SUMS.txt)
unzip -t DescentMaster-PR392-C89-Delta-Encode-Evidence.zip
inkscape docs/research/figures/d1-research-encode-c89.svg --export-filename=/tmp/d1-research-encode-c89.png
```

No protected game files or original pilots in the repository or
evidence output. The private checks are not part of a public CI claim.
