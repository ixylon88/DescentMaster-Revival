# Reproduce the independent C89 field inspection and prospective edit plan

[Contract and results](../../docs/file-formats/D1_RESEARCH_EDIT_PLAN_C89.md).
Use the frozen synthetic #375
`DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip`, SHA-256
`ce56e915d27c566486dc087d8e7a576b381cd6b0a5dd355adf79f2a35da614`.
No original game assets or private pilots are required. The runner
checks all 419 hashes, the registered basis, previous retained
authority series, and executes the previously independent Python
decoder and semantic oracle. The C89 planner does not use Python.

```sh
EVIDENCE=/path/to/DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip
python3 modern/tools/verify_d1_research_edit.py --evidence "$EVIDENCE" --report edit-results.json
ASAN_OPTIONS=detect_leaks=0 python3 modern/tools/verify_d1_research_edit.py --evidence "$EVIDENCE" --sanitize --report edit-sanitized-results.json
python3 modern/tools/verify_d1_research_candidate.py --evidence "$EVIDENCE" --report candidate-regression.json
ASAN_OPTIONS=detect_leaks=0 python3 modern/tools/verify_d1_research_candidate.py --evidence "$EVIDENCE" --sanitize --report candidate-regression-sanitized.json
python3 modern/tools/verify_d1_research_delta.py --evidence "$EVIDENCE" --report fields-regression.json
ASAN_OPTIONS=detect_leaks=0 python3 modern/tools/verify_d1_research_delta.py --evidence "$EVIDENCE" --sanitize --report fields-regression-sanitized.json
python3 modern/tools/verify_d1_research_envelope.py --evidence "$EVIDENCE" --report envelope-regression.json
ASAN_OPTIONS=detect_leaks=0 python3 modern/tools/verify_d1_research_envelope.py --evidence "$EVIDENCE" --sanitize --report envelope-regression-sanitized.json
```

GCC 14.2.0 strict C89, Python 3.12.16 standard library.
764 edit/inspection, 416 candidate, 438 field and 353 envelope cases
per variant; LeakSanitizer disabled under tracing. Compare stages,
all row hashes and source hashes. The additional executable with
test-only malloc/free interception tracks both candidate and plan
allocations and verifies cleanup after releasing multiple owners.
No Windows/DOS build or native gameplay execution.

Single archive development probe:
```sh
cc -std=c89 -pedantic-errors -Wall -Wextra -Werror -O2 \
  modern/core/dms_research_envelope.c modern/core/dms_research_delta.c \
  modern/core/dms_research_candidate.c modern/core/dms_research_edit.c \
  modern/tools/d1_research_edit_probe.c -o /tmp/d1_research_edit_probe
/tmp/d1_research_edit_probe /path/to/first.d1research.zip /path/to/basis.tsv inspect
/tmp/d1_research_edit_probe /path/to/first.d1research.zip /path/to/basis.tsv lookup flight.pilot.energy
# Example only: use the actual old raw value from lookup, not an assumed default.
/tmp/d1_research_edit_probe /path/to/first.d1research.zip /path/to/basis.tsv plan \
    flight.pilot.energy i32 6422528 3276800
```

The example old value is 98 × 65536; the new value is 50 × 65536.
A mismatch is deliberately refused as STALE. There is no output file.

Exit 0 prints INSPECTED or PLAN_ONLY with the actual permitted
field values and roles, original basis/delta digest and plan
changes. The development planner prints original source and two
prospective row maps for exact comparison (a repeat with reversed
request order, or separate alternatives in dual mode).
Exit 1 prints REFUSE_SOURCE (invalid candidate, nothing exposed)
or REFUSE (no prospective rows; verified original may be printed by
the test probe to prove it is unchanged). Exit 2 is probe/usage
failure. The API does not expose a failed prospective state.
Only the plan's requested heap bytes are measured; it retains the
immutable source rather than cloning it. No serialization or
production editor write admission.
