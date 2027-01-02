# Reproduce the independent C89 typed-delta check

Development-only, read-only probe; see the [contract](../../docs/file-formats/D1_RESEARCH_DELTA_C89.md).
Use the retained synthetic #375 interoperability handoff
`DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip` (SHA-256
`ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`).
No proprietary resource is needed. The standard-library Python runner
checks the entire input archive, all 419 hashes, and exact A/P basis
owner shapes. It independently generates corrupt/alternative typed
fields with new valid CRC/digests and tests the actual executable.

```sh
EVIDENCE=/path/to/DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip
python3 modern/tools/verify_d1_research_delta.py --evidence "$EVIDENCE" --report delta-results.json
ASAN_OPTIONS=detect_leaks=0 python3 modern/tools/verify_d1_research_delta.py --evidence "$EVIDENCE" --sanitize --report delta-sanitized-results.json
python3 modern/tools/verify_d1_research_envelope.py --evidence "$EVIDENCE" --report envelope-regression.json
ASAN_OPTIONS=detect_leaks=0 python3 modern/tools/verify_d1_research_envelope.py --evidence "$EVIDENCE" --sanitize --report envelope-sanitized-results.json
```

GCC 14.2.0, strict C89, Python 3.12.16; optional ASan/UBSan on Linux.
Leak detection disabled due to traced environment. Expect 438 cases per
delta run and 353 per envelope run. Compare stage decisions and source
hashes, not only exit counts. The three explicitly deferred invalid
cases must remain visibly categorized as such. The runner verifies
independent successful metadata and unchanged source bytes, as well as
sentinel output after failures.

Single invocation:
```sh
cc -std=c89 -pedantic-errors -Wall -Wextra -Werror -O2 \
  modern/core/dms_research_envelope.c modern/core/dms_research_delta.c \
  modern/tools/d1_research_delta_probe.c -o /tmp/d1_research_delta_probe
/tmp/d1_research_delta_probe /path/to/first.d1research.zip /path/to/basis.tsv
```

Exit 0 prints `FIELDS_ONLY profile anchor scalars owners leaves bytes basis_sha256 delta_sha256`.
Exit 1 prints `REFUSE stage`; exit 2 denotes a usage or probe contract
failure. The status never authorizes gameplay restoration or editing.
