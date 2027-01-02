# Reproduce the independent C89 absolute candidate

[Contract and results](../../docs/file-formats/D1_RESEARCH_CANDIDATE_C89.md).
Use the frozen synthetic #375
`DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip`, SHA-256
`ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`.
No original game resources or private pilot data are required. The
runner verifies all 419 hashes, the exact independent basis and four
retained authority representations per profile. It also invokes the
existing independent Python reader; the C89 implementation does not
use that decoder.

```sh
EVIDENCE=/path/to/DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip
python3 modern/tools/verify_d1_research_candidate.py --evidence "$EVIDENCE" --report candidate-results.json
ASAN_OPTIONS=detect_leaks=0 python3 modern/tools/verify_d1_research_candidate.py --evidence "$EVIDENCE" --sanitize --report candidate-sanitized-results.json
python3 modern/tools/verify_d1_research_delta.py --evidence "$EVIDENCE" --report fields-regression.json
ASAN_OPTIONS=detect_leaks=0 python3 modern/tools/verify_d1_research_delta.py --evidence "$EVIDENCE" --sanitize --report fields-regression-sanitized.json
python3 modern/tools/verify_d1_research_envelope.py --evidence "$EVIDENCE" --report envelope-regression.json
ASAN_OPTIONS=detect_leaks=0 python3 modern/tools/verify_d1_research_envelope.py --evidence "$EVIDENCE" --sanitize --report envelope-regression-sanitized.json
```

GCC 14.2.0, strict C89; Python 3.12.16 standard library.
416 candidate, 438 field, 353 envelope cases per variant.
ASan/UBSan Linux runs disable LeakSanitizer under tracing only.
Compare actual case decisions, row hashes, row counts, source hashes and
unchanged input files rather than only counts. The candidate runner
compiles an additional test-only allocator-intercepted binary; it
asserts zero outstanding tracked allocations on success or refusal.

Single archive read-only development probe:

```sh
cc -std=c89 -pedantic-errors -Wall -Wextra -Werror -O2 \
  modern/core/dms_research_envelope.c modern/core/dms_research_delta.c \
  modern/core/dms_research_candidate.c modern/tools/d1_research_candidate_probe.c \
  -o /tmp/d1_research_candidate_probe
/tmp/d1_research_candidate_probe /path/to/first.d1research.zip /path/to/basis.tsv
```

On success exit 0 prints `CANDIDATE_ONLY profile anchor rows allocated_bytes`,
then canonical F-rows and END. Development testing only; candidate
strings are immutable, and the printed data is not a production save.
Exit 1 prints only `REFUSE stage` (no prospective authority); exit 2
indicates usage or probe contract failure. The reported byte total is
requested candidate heap storage, not peak process memory. No Windows,
DOS, native flight execution or editor transaction is performed.
