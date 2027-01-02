# Public D1 research sanitizer checks

The separate Linux workflow runs on relevant PRs against `dev` and
manual dispatch. It uses Ubuntu 24.04, GCC and Python 3 standard library.
All inputs are newly generated in temporary directories. No original
game files, secondary checkouts or external test-input downloads.

```sh
python3 modern/tools/verify_d1_research_public.py --cc gcc
python3 modern/tools/verify_d1_sanitizer_runtime.py --cc gcc
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
LSAN_OPTIONS=exitcode=23 \
python3 modern/tools/verify_d1_research_public.py --cc gcc --sanitize
```

The public tool uses a newly written, deliberately unregistered basis,
fabricated fields and generated ZIP mutations; the SHA-256 and CRC32
expectations are from Python standard library. The strict-C89 probe
links the six codec implementation units, without modifying their
source.

| Public cases | Count |
| --- | ---: |
| Physical ZIP refusals (truncations, headers, limits) | 577 |
| Manifest refusals | 8 |
| Delta digest refusal | 1 |
| Basis refusals | 11 |
| Hash/CRC/extent checks across padding and chunk boundaries | 39 |
| Total | 636 |

For each container refusal, the envelope, delta and candidate API
must agree; inputs and output metadata must remain unchanged.
The edit/encode/stage/verify APIs refuse missing candidates/plans,
without callbacks or modified output. A temporary candidate must
be freed on refusal. A provisional logical visitor may parse the
input, but the transport gate must refuse the unregistered basis.
The suite does not establish positive registered candidate
construction, successful staging or filesystem activation.

The separate test-only runtime control checks a deliberate heap
out-of-bounds write, signed overflow, clean allocation/free and
an eight-byte leak. Bad cases require their expected diagnostic
and nonzero exit (23 for the leak); the clean case must exit 0
without diagnostics. A missing, disabled or environment-blocked leak
detector fails CI rather than skipping. The control never links to
the codec. The actual probe uses strict C89, ASan/UBSan and
nonrecovering checks; LSan is enabled for every sanitized CI child.

Local GCC 14.2.0 / Python 3.12.16: 636 cases passed in strict C89 and
636 in ASan/UBSan. The intentional bounds and overflow controls
passed. Locally the clean runtime control fails with a fatal LSan
error under ptrace. The local sanitized codec run explicitly used
`ASAN_OPTIONS=detect_leaks=0:halt_on_error=1`; this is not a local
leak-detection result. The Linux workflow result must be checked
separately. No production write authorization or game compatibility
claim follows.

### First Linux CI result

[PR #394 Linux run](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/53302792615)
passed on GCC 13.3.0 / Python 3.12.3. All four runtime controls
(bounds, overflow, clean, leak) passed with detect_leaks=1; each of the
two public runs passed all 636 cases. This establishes that LSan
was active for that CI matrix, not for the local ptrace environment.
The [native file preparation lane](../../docs/file-formats/D1_RESEARCH_FILE_PREPARATION.md)
extends CI with actual exclusive staging and identity checks.
