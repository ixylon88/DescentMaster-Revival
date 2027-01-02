# D1 research archive: independent canonical C89 ZIP staging and readback

[Canonical delta member](D1_RESEARCH_ENCODE_C89.md) ·
[Immutable edit plan](D1_RESEARCH_EDIT_PLAN_C89.md) ·
[Revision-1 wire contract](D1_THREE_ROOM_RESEARCH_DISK.md) ·
[Native acceptance gates](D1_NATIVE_DIFF_ACCEPTANCE.md) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

## Research-only API

`dms_research_stage_plan` accepts a validated immutable PLAN_ONLY,
distinct stable source/basis binary read streams, and a private
binary output sink. It produces the **complete deterministic
revision-1 A/P ZIP32 archive**, not only the member. It does not choose
paths, open a save slot, grant permission, replace, lock, sync, or
activate any file. The caller must guarantee a fresh private staging
destination distinct from both inputs, including aliases. The sink may
not mutate inputs, release the plan, or reenter. This is intentionally
not a general ZIP writer, native save implementation, filesystem
transaction, or editor feature.

The original plan source is reauthenticated by the encoder in both
passes. The first pass hashes the emitted canonical delta fragments
and counts their exact bytes. Use CRC32 and SHA-256 from the existing
C89 reader primitives, shared via a small internal hash interface,
with 32-bit unsigned arithmetic and member-size bounds. Determine the
manifest from the plan's registered basis/profile/phase and the **new**
delta hash, not the original source delta hash. The fixed manifest
has seven sorted fields and no additional whitespace. Measure its CRC
independently. No complete member buffer or JSON DOM; no extra heap
allocation in the writer, only bounded local state and manifest buffer.

Write the local manifest header/member, then the local delta header,
then run the encoder again into the private sink while measuring the
emitted delta a second time. Before emitting the central directory,
the two passes must agree on all logical counts, length, CRC32 and
SHA-256. A failure at any point, including changed source before the
second pass or partial sink consumption, does not commit output
metadata; discard all staged bytes. Even a successful STAGED_ONLY
result remains provisional until successful flush and close by the caller.

## Exact ZIP layout

Explicit little-endian writes, never serialized native C structs.
All members STORED, fixed filenames, version 20 (DOS host), flags/method
zero, time zero, DOS date 33, no extras/comments/descriptors, archive
attribute 0x20, no ZIP64. Local and central headers carry identical
member lengths and CRCs. The central directory contains exactly two
records. Let m and d be the measured member lengths; then:

| Record | Offset | Extent |
| --- | ---: | ---: |
| manifest local header + name | 0 | 30 + 13 |
| manifest bytes | 43 | m |
| delta local header + name | 43 + m | 30 + 10 |
| delta bytes | 83 + m | d |
| manifest central header + name | 83 + m + d | 46 + 13 |
| delta central header + name | 142 + m + d | 46 + 10 |
| EOCD | 198 + m + d | 22 |
| archive | 0 | 220 + m + d |

Check the 256 KiB member and 512 KiB archive limits before emission.
All offset and size arithmetic stays in bounded unsigned long
values. The actual corpus uses smaller members; no artificial
oversized valid A/P plan is claimed tested at this API. The receipt
contains delta counts, delta length, archive extent and new delta
SHA-256. It is an informational cross-check, not authority to write.

## Reopen and verify actual bytes

The caller must check flush/close, then reopen the actual staged file
read-only and call `dms_research_verify_stage`. It builds a *fresh*
candidate from these streams using the existing independent envelope,
typed grammar and absolute-state validators (including identity,
geometry, pool and P-specific conditions). It compares actual
profile/phase/basis with source provenance and actual lengths, counts
and delta hash with the staging receipt. It then performs an exact
linear row-by-row comparison with the immutable plan's C′ (keys,
types and values, all rows, full extent). A valid but different
archive, even one whose receipt is recomputed from its actual bytes,
is not the intended plan. No equality based on checksums alone.
Free the independently built candidate on every path. The writer
requires no extra heap map, but full verification **does** temporarily
allocate the fresh absolute candidate while the plan retains the
original. No measured 16-bit memory/stack compatibility or whole
process peak is claimed.

VERIFIED_STAGE is solely a successful comparison of the consumed
private stage bytes to the plan under the registered A/P rules.
The matched row output changes only on success. A changed path,
concurrent writer, held destination identity, flush durability,
atomic activation, backup/restore and whole HOG/PIG identity are
separate future gates. Even a valid receipt and VERIFIED_STAGE
do not enable an active slot.

## Executed independent tests

Frozen synthetic #375 exchange SHA-256
`ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`,
419 verified inventory entries; retained authorities match.
The Linux development runner exclusively creates a fresh private
stage file and redirects the C writer's binary stdout to it. The
child checks flush and close; the parent closes its handle and
reopens the actual bytes in a separate C process. The independent
Python standard-library serializer and semantic decoder also
compare the entire physical archive and every recovered row.
No substituting reference Python ZIP bytes during positive readback.
Readback refusal controls retry with the previous actual C-written,
closed verified bytes. The writer/reader do not link Python or Win64.

| Per strict run | Cases | Result |
| --- | ---: | --- |
| Retained writer plans | 166 | exact full ZIP vs independent Python |
| Inverse plans | 166 | exact original full ZIP |
| Prior valid differing sources | 6 | exact edited ZIP and authority |
| Prior invalid sources | 120 | refused before staging |
| Invalid edit plans | 8 | refused before staging |
| Source mismatch/corruption before output | 12 | no bytes, successful same-plan retry |
| Deliberate source change between passes | 2 | refuse after private headers, restore test copy and retry |
| Partial sink interruption (12 boundaries/profile) | 24 | discard prefix, receipt unchanged, retry |
| API / reversed-order controls | 2 + 2 | exact output |
| Prior invalid archives as staged input | 120 | fresh verifier rejects |
| New malformed / mismatched actual stages or receipts | 38 | refused; verified C-written retry |
| Injected early/late candidate allocation failure | 4 | no leaked tracked allocations; same-plan retry |
| Total | 670 | all expected outcomes |

**380** successful C-produced archives, each byte-identical to the
independent reference archive; **166** inverse archives byte-identical
to the original full files. 345,124 exact field comparisons in each
of source, plan, C89 full reopened readback and independent Python
readback. 158 rejected staged inputs/receipts and successful C89
readback retries (127,923 additional rows), plus four tracked
allocation retry controls (3,238 rows). Archives 10,052–16,978 bytes.

The 24 sink tests cover local header/name, manifest, second local
header, delta member, both central records and final EOCD byte.
The intentionally unstable-source test is a controlled violation of
the normal stable-input contract, not a concurrency-safety guarantee.
The readback controls include truncation, trailing data, CRC, central
offset, EOCD, new hash for invalid JSON, wrong/mutated basis, all six
receipt components and **valid** alternative resource, valid changed
free-slot order, different phase and original archive with recomputed
matching receipts. This verifies that canonical physical validity
is not sufficient to authorize a different prospective state.

Strict GCC ANSI C89 normal plus ASan/UBSan, with previous 490 encoder,
764 edit, 416 candidate, 438 field and 353 envelope cases in each
variant. LeakSanitizer enabled was attempted; this environment aborts
with its explicit ptrace incompatibility diagnostic. Therefore
ASan/UBSan pass with detect_leaks=0, plus tracked allocation-failure
controls; no independent LeakSanitizer pass. See
[reproduction](../../modern/tools/D1_RESEARCH_STAGE_C89.md).

No Windows/DOS/Win16 execution of this research module, no native flight
from an edited archive, no original resources, no historical DOS bug
and no production write admission. Next: held destination/source
identity, safe private staging creation, backup and recoverable
activation policies, whole-file resource identity and explicit
admission, before any production save operation.
