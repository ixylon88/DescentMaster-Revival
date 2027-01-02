# Reproduce the C89 research-envelope check

This is a development-only transport probe, separately compiled from
the editor. It never writes an input or validates a complete save.
See the [contract and results](../../docs/file-formats/D1_RESEARCH_ENVELOPE_C89.md).

Use GCC 14.2.0 (strict ANSI C89) and Python 3.12.16 (standard library).
Supply the retained synthetic #375 interoperability handoff
`DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip`
(SHA-256 `ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`).
It is a separate private evidence input; no game data is needed.
The runner checks the full archive and its 419-entry SHA256SUMS
inventory and materializes only explicitly named test inputs in a
temporary directory. All inputs are read-only to the C89 probe.

```sh
python3 modern/tools/verify_d1_research_envelope.py \
  --evidence /path/to/DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip \
  --report /path/to/envelope-results.json
ASAN_OPTIONS=detect_leaks=0 python3 modern/tools/verify_d1_research_envelope.py \
  --evidence /path/to/DescentMaster-PR375-Win64-PR311-Codec-Interop-Evidence.zip \
  --sanitize --report /path/to/envelope-sanitized-results.json
```

The optional ASan/UBSan build is GCC/Linux. Leak detection is disabled
in the traced environment because LeakSanitizer cannot operate under
ptrace; it is not an implicit disable of ASan or UBSan checks.
The report includes source hashes, individual test archive hashes,
stage decisions and counts. Expect 353 cases per run:
83 Python, 83 C++, 46 inherited transport refusals, 74 inherited
invalid logical cases with checked envelope only, 6 legal differing
authority, 22 hash boundary controls, 39 new refusals.
The 74 must **not** be reported as valid saves. Output metadata on all
envelope-only outcomes is verified independently, and rejected calls
must preserve the sentinel output. All input bytes remain unchanged.

For one archive and its exact independent basis:

```sh
cc -std=c89 -pedantic-errors -Wall -Wextra -Werror -O2 \
  modern/core/dms_research_envelope.c modern/tools/d1_research_envelope_probe.c \
  -o /tmp/d1_research_envelope_probe
/tmp/d1_research_envelope_probe /path/to/first.d1research.zip /path/to/basis.tsv
```

Exit 0 prints `ENVELOPE_ONLY profile anchor bytes basis_sha256 delta_sha256`.
Exit 1 prints `REFUSE stage`; exit 2 is a usage or probe contract failure.
Output is only structural metadata, not pilot data or a write capability.
No native flight, Windows/DOS build or product editor menu execution.
