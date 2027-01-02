# D1 research archive: independent absolute C89 candidate

[Typed delta gate](D1_RESEARCH_DELTA_C89.md) ·
[Revision-1 wire contract](D1_THREE_ROOM_RESEARCH_DISK.md) ·
[Typed field contract](D1_THREE_ROOM_FIELD_CONTRACT.md) ·
[Codec comparison](D1_THREE_ROOM_CODEC_INTEROP.md) ·
[86-group integration matrix](D1_INTEGRATION_MATRIX.md) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

## Candidate construction and isolation

`dms_research_build_candidate(archive, basis, &candidate)` reconstructs
the complete **logical authority of the two registered synthetic A/P
profiles** at the narrow revision-1 cut. It is not a native flight or
production editor file admission. The opaque candidate is owned by the
caller on `DMS_DELTA_CANDIDATE_ONLY`; every failure leaves the caller's
pointer unchanged and releases prospective allocations. A successful
caller can inspect the immutable typed strings through the row visitor
and release the object. No file writes or editor UI are involved.

Let B be the filtered authority of the exact registered unplayed
basis, R the set of whole collection owners replaced by the file, and
S the scalar overrides. The candidate is

```text
C = (B without R's old groups, with S overriding matching scalars)
    disjoint-union the complete replacement leaves for R.
```

The previous #389 field gate consumes and hashes the very same bytes
through its internal collector. No second unauthenticated input read,
general JSON tree, reconstruction from a previously played state or
guess from a hash. Parse replacement owners before consuming the
basis body: mark their owner bits, record the new leaves, omit precisely
their old basis rows. The sorted scalar merge-join emits untouched basis
leaves or explicit overrides. Excluded recipe, gate, observation/cache,
derived and selection-mirror rows stay excluded. In particular, the
pilot-radius cache is not restored.

Both emitted sequences are lexicographically sorted. A checked,
linear disjoint merge produces the complete canonical field map; it
rejects duplicate or non-increasing names. Native sequence indices
are still the numeric indices in the keys. Never infer free-slot order
from occupied slots or reorder the underlying collection by value.
The read-only row callback is invoked only on a successfully published
candidate. Provisional rows are unreachable to the external caller.
Physical identity failures take precedence over provisional grammar
or row-collection errors; a failure to allocate the initial candidate
object itself returns MEMORY before any parsing.

## Absolute-state domains

The absolute checks are independently implemented in ANSI C89, based
on the registered recipe and the previously reviewed field oracle
(`verify_d1_three_room_projection.py`, Git blob
`bc6f2c064ca5cb1dd09b5123fce2b66574b1eab8`). The earlier Python
reader/oracle is used only in the reproducibility harness, not linked
to or called by the C module. B's digest binds omitted immutable
recipe data and other non-authority projections; no derived views are
serialized into the candidate.

| Domain | Checked relations after reconstructing the actual values |
| --- | --- |
| Pilot / gates | Entry remains B; living pilot, permitted weapons/ammo, fixed/inactive owner constraints, local bounded timers and target fields. |
| Geometry | Ship and robot motion; every live bolt; only active path points and active muzzle lights require valid containing rooms. Inactive stored tails are preserved, not repaired. Orientation length/orthogonality and active cursor bounds are checked. |
| Projectiles / identity | Exact unsigned-decimal shot frontier; strict increasing positive shot identities, warning and danger references <= frontier; valid flare attachment and portal exclusion. |
| Pool | Used and free slots are unique and disjoint, union exactly 0..255, counts total 256. Ordered lists retain their numeric indices. |
| Alert and render | Distinct strictly increasing alert rooms, pending/extent agreement; rendered candidates prefix of drawn (at most one registered robot). |
| P pickup | Exact blue-key tombstone (ID 4, slot 0), corresponding pilot ownership, other placement untouched, presence/mixed palette, exact private RNG/time progression, pending/consumed cue, HUD message and selection phases. |
| A pickup | No placed/removal state and no key flag. A is not constrained by P's pickup feedback itinerary. |

The decimal representation of an unsigned 64-bit shot identity is
compared by length and then lexicographic value. The orientation check
uses exact signed radix-65536 arithmetic: let ONE=65536, and represent
each sum as signed high word times ONE plus normalized low word.
Products of the two low halves fit 32 unsigned bits, and the bounded
cross products and high sum fit signed long. No native 64-bit integer,
floating conversion, or signed overflow is required. The exact squared
norm interval is [ceil(9 ONE² / 10), floor(11 ONE² / 10)], with absolute
dot product <= floor(ONE² / 10). The harness independently constructs
inside/outside thresholds and both signs. The P palette recurrence
uses explicitly modulo-2^32 unsigned arithmetic with the recipe's
integer tick times; the original other-profile RNG is not inferred.

## Storage and scope

Fixed 4096-row maximum; each prospective row owns only its header and
three NUL-terminated strings. Avoid a single large contiguous table:
each allocation is small, and a checked merge relinks rather than
duplicates rows. The Linux x64 build's successful calls requested
43,583–55,211 bytes in aggregate for candidate and row objects.
This is **not** whole-process peak memory, allocator overhead, stack
size, a DOS conventional-memory budget, or verified 16-bit binary
compatibility. The earlier allocation-free envelope/field APIs remain
separate. Neither the builder nor the development probe is integrated
into the editor's production paths. Native runtime reconstruction and
next-tick identity are not newly executed here.

## Executed independent tests

Frozen #375 exchange SHA-256
`ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`;
verify all 419 inventory entries. The retained neutral, decoded C++,
readback Python and native-external authority series were byte-identical
per profile. Execute the current previously independent Python reader
as an additional oracle, rather than treating an archive hash as the
expected state. Both writer archive series yielded the exact retained
canonical authority row bytes:

| Profile | Anchors per writer | Rows per writer |
| --- | ---: | ---: |
| A | 41 | 37,671 |
| P | 42 | 38,896 |
| Both | 83 | 76,567 |

Two independently read writer series: 166 candidates and **153,134**
exact field-row comparisons. Round-trip equality to intended played
authority is a different claim than merely satisfying shape/domain
predicates. Six earlier valid differing values and 33 newly constructed
legal differing states are accepted and compared with the separate
Python oracle, not simply matched to a known played snapshot.

| Test class | Count per candidate run | Result |
| --- | ---: | --- |
| Positive archives (Python and C++) | 83 + 83 | exact canonical authority |
| Prior invalid files | 120 | all refused, including two bolt frontiers and missing pending P cue |
| Prior valid differing states | 6 | exact independent logical value |
| New valid differing states | 33 | exact independent logical value |
| New negative domains, geometry, extent, relations and precedence/cleanup | 79 | correct targeted refusal |
| Injected allocation failures | 10 | MEMORY, unchanged caller pointer, zero live tracked allocations |
| Allocation success controls | 2 | exact candidate, all tracked allocations released |
| Total | 416 | exact expected stage and unchanged input bytes |

Negative cases with matching physical hashes recomputed include pool
holes/cross-owner slot overlap, reversed or duplicate shots, portal
attachment, active vs inactive paths/lights, exact orientation bounds,
invalid pilot/target domains, missing tombstone/flag/cue, wrong P RNG,
palette and timers. Test-only allocator interception deliberately fails
the initial object, first/early/middle/final row allocations and verifies
cleanup, including extent failure and a digest failure which overrides
a row allocation error. On all refusal cases the probe verifies that
its candidate output pointer remains unchanged.

GCC 14.2 strict ANSI C89 normal and ASan/UBSan: 416 cases each.
The 438 field and 353 envelope cases were each rerun both normally
and with ASan/UBSan. No diagnostics; LeakSanitizer disabled because of
tracing (no general leak-test claim). No Windows/DOS execution.
See [reproduction](../../modern/tools/D1_RESEARCH_CANDIDATE_C89.md).
The tests are strong targeted coverage, not exhaustive equivalence
proof for arbitrary archives or all 86 groups.

## Next gate

Expose only eligible values from an immutable, successfully validated
candidate to an independent read-only inspection / edit-planning layer.
Explicitly distinguish immutable recipe and entry values, mutable
authoritative fields, ordered owner replacements, and derived
non-authority. Then validate proposed changes on a separate candidate
before serializing any file. Original-resource whole HOG/PIG identity,
all supported owners and the full transaction/write admission remain
separate requirements. No new historical DOS bug or production
save/editor functionality is established.
