# D1 research archive: independent C89 envelope gate

[Integration matrix](D1_INTEGRATION_MATRIX.md) ·
[Revision-1 wire contract](D1_THREE_ROOM_RESEARCH_DISK.md) ·
[Independent Python/C++ codec comparison](D1_THREE_ROOM_CODEC_INTEROP.md) ·
[Win64 native candidate PR #315](https://github.com/ixylon88/Descent-Win64/pull/315) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

The next independent editor step is a deliberately **partial read-only**
transport check. It recognizes the already registered synthetic A and P
archives; it neither reconstructs the logical authority nor displays or
modifies a pilot value. It is not a new disk format or an editor feature.

## Result contract

`dms_research_check_envelope(archive, basis, &info)` accepts distinct,
seekable binary read streams over stable input bytes. On success
`DMS_RESEARCH_ENVELOPE_ONLY` publishes profile, declared anchor, exact
delta size and the verified basis/delta SHA-256 hexadecimal strings.
Failure leaves the output object unchanged. There are no disk writes,
archive extraction, allocations or dependencies on Win64 or Python in
the C89 module. The stream positions after the call are unspecified.

| Gate | Exact authority |
| --- | --- |
| ZIP | Two contiguous local records, names and order as revision 1, each <= 256 KiB, total <= 512 KiB, stored bytes only, exact fixed flags/time/date/version, CRC32; matching two central records and final end record, no extras/comments/attributes beyond contract, other members, gaps or trailing bytes. |
| Manifest | Small fixed canonical ASCII grammar (<= 512 bytes, all legal revision-1 manifests fit); exact seven keys and order, exact version/rule identifiers, profile A/P, allowed anchor label, lowercase 64-digit hash fields. Reject unknown, duplicate and reordered fields, wrong type, embedded NUL or additional bytes. |
| Delta integrity | Stream SHA-256 of exact stored delta bytes must equal manifest; does **not** parse delta JSON. |
| Independent basis | SHA-256 of the separately supplied bounded basis bytes must match its registered profile's built-in digest and the manifest. A self-asserted hash of another basis fails. |
| Result | Metadata about the checked envelope only. No semantic, gameplay or editor activation or write permission. |

Bounds are checked before reading each declared member. Offsets and
lengths use wide bounded unsigned arithmetic, and byte order is decoded
explicitly. Processing uses fixed 512-byte chunks; no member-sized
buffer or general archive extraction. The SHA-256 implementation uses
an exact 32-bit unsigned type (int or long depending on platform) and
the bounded input length allows the high length word to be zero.
CRC32 and SHA-256 check consistency, not authenticity.

No lock, stable-file snapshot, filesystem atomicity, 16-bit binary
build, Windows build or production latency/peak stack claim is made.
The metadata is a property of the checked input, not a certificate
for future reads from a possibly modified file. A later semantic pass
must validate the actual bytes it consumes, including digest/identity.

## What this does not establish

The declared anchor may be legal but differ from the actual phase.
A short arbitrary binary delta with correct CRC and SHA may pass.
The later reader must independently parse canonical typed JSON,
validate names, scalar widths, ordered owner extents and absolute
anchors, apply the delta against B, check full A/P fixture semantics,
and compare the resulting typed authority with the prior independent
oracles. It must not infer the result from filename, archived hash or
this status. No unsafe output or gameplay data is published by this
probe, even for those cases.

Only the research basis is required here; no original HOG/PIG is
involved. In a future stock-mine write/edit path both whole-file HOG
and PIG SHA-256 values must match exactly in addition to the logical
identity, rules, complete candidate and transaction checks. A read-only
envelope status, equivalent effective resource inputs, or matching
CRC is not permission to modify a slot. The existing editor's DGSS
read/write paths and the 86-group product blockade remain unchanged.

## Executed independent tests

The frozen #375 initial codec-interoperability handoff (not a newly
executed native flight) was used as an authorized test interchange.
Its SHA-256 is
`ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`;
all 419 inventory entries were checked against its SHA256SUMS.
The A and P bases were checked against the registered digests. Both
writer archives of each pair were independently read, even though
the 83 pairs are byte identical. Metadata is compared against a
separate Python standard-library ZIP/JSON/hash calculation.

| Cases | Number per run | Result |
| --- | ---: | --- |
| Python and C++ archives | 83 + 83 | ENVELOPE_ONLY, exact metadata |
| Prior invalid archive cases | 46 | refused by transport, manifest, basis or digest |
| Prior invalid delta/phase cases | 74 | ENVELOPE_ONLY, **not admitted**; must be refused by later logical stage |
| Prior legal differing authority | 6 | ENVELOPE_ONLY; not proof of authority equality |
| New independent bounded SHA/CRC probes | 22 | ENVELOPE_ONLY; binary bytes generated independently, including 0, SHA padding thresholds, 512-byte streaming boundaries and 256 KiB |
| New bad basis/manifest/header/digest/size cases | 39 | refused; output remains unchanged |
| Total | 353 | exact expected stage and unchanged input bytes |

Each case on refusal also checks a sentinel output object. This checks
read-only semantics of the probe, not concurrent file safety.
Strict GCC 14.2.0 ANSI C89 and Python 3.12.16 were run twice:
normal and AddressSanitizer/UndefinedBehaviorSanitizer. All 353 cases
passed in each run, with no ASan/UBSan diagnostics. LeakSanitizer could
not run under this execution environment's tracing; the successful
sanitized run uses `ASAN_OPTIONS=detect_leaks=0`. No leak-test claim.
The module has no explicit dynamic allocation, but this is not a
general OS-resource or leak test.

See [reproduction](../../modern/tools/D1_RESEARCH_ENVELOPE_C89.md).
Next: strict independent typed-delta syntax, widths, names and
collection grammar, before reconstruction or any editor admission.
No historical DOS bug or new Win64 defect is established.
