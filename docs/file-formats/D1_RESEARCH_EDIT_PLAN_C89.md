# D1 research candidate: independent ANSI C89 inspection and edit planning

[Absolute candidate](D1_RESEARCH_CANDIDATE_C89.md) ·
[Typed delta gate](D1_RESEARCH_DELTA_C89.md) ·
[Revision-1 wire contract](D1_THREE_ROOM_RESEARCH_DISK.md) ·
[Field contract](D1_THREE_ROOM_FIELD_CONTRACT.md) ·
[Disk acceptance criteria](D1_NATIVE_DIFF_ACCEPTANCE.md) ·
[86-group integration matrix](D1_INTEGRATION_MATRIX.md) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

## Inspection is not admission to edit a file

A successfully constructed, opaque CANDIDATE_ONLY object from #390
is the only input to this experimental layer. It does not open a
file, interpret an unvalidated map, reconstruct the game runtime,
or modify the production editor. It has no write or serialization
capability. The original source candidate is immutable; only its
single-threaded ownership bookkeeping changes when a plan retains it.

`dms_research_inspect_rows` visits every actual typed authority row
in canonical key order; `dms_research_inspect_field` returns the same
field, type, value and planning policy by exact name. The strings
are borrowed from the source or static policy. No allocation or
conversion into display floats is required. Failed exact lookup
leaves the caller's output unchanged. An excluded namespace reports
NON_AUTHORITY, not a claim that the requested name occurs in B.
An unknown/absent name yields NOT_FIELD, not a fallback or default.

The inspector uses the existing parser's role rules, after checking
actual candidate membership, rather than a second independently
maintained field catalog:

| Role | Meaning at this stage |
| --- | --- |
| ENTRY | Unchanged registered mine-entry pilot values. |
| ANCHOR | Mandatory time, random, frame and other absolute anchors. |
| ORDERED_OWNER | Actual indexed rows and extents of the eleven whole replacement owners; exposed without renumbering. |
| LOCKED_SCALAR | Other authoritative scalars, including inventory, flags, identities and motion; inspect only. |
| PLAN_RESOURCE | Precisely two explicitly permitted live pilot resources, below. |
| Non-authority (no row) | Recipe, gate, derived, observation/cache and launcher selection mirrors; not displayed as authoritative/alterable leaves. |

Only the actual keys `flight.pilot.energy` and
`flight.pilot.shields` with the exact `i32` type are allowlisted for
**planning**. Their existing bounded research domains are 0..100
16.16 units, represented by raw integers 0..6553600. The inspector
returns exact raw bounds and the unit `fix16.16` only for these two
leaves. A raw value of 1 is 1/65536, not a percentage or an integer
unit. Zero and fractional fixed-point values are explicit. There is
no rounding, clipping, implicit type conversion, wildcard like
`flight.pilot.*`, or permission to change the entry baseline.
Zero shields is within this bounded logical oracle; no new native
continuation is claimed for a modified value.

## Independent prospective plan

Let C be the checked source authority; the prospective view C′
is C with the exact values of one or two distinct allowed scalars
replaced (not increased by a relative amount). P is the small ordered
list of requested absolute edits:

```text
C'[k] = P[k].new   if k is in P
        C[k]      otherwise
```

Every request supplies the exact full name, type, **expected old**
value and canonical new decimal value. This compares to the actual
immutable source, not a previously planned preview or the registered
entry. Validate all requests before allocation and refuse unknown,
excluded, locked, mis-typed, stale, out-of-range, noncanonical,
redundant/no-op, duplicate, empty and oversized requests.
If a later request fails, no earlier request becomes active.

Sort two valid edits canonically by full key. Allocate one small
plan, copy the new strings into its own storage; old strings are
owned by the retained immutable source. The candidate validator is
now shared through a read-only view over the source and overrides.
The absolute candidate validation is run on C′ before publication,
including the exact resource ranges, fixed pilot state, geometry,
pool/shot relationships and pickup constraints. Authentication and
unchanged field/phase grammar were already established for C;
only the two same-type bounded scalars can change. Explicitly
invalid internal prospective overlays are tested, including
missing or duplicate keys, extent, bad resource, geometry, frontier
and P cue; no policy bypass is published. There is no public API
which converts the view into an independently authenticated
CANDIDATE_ONLY, chains from a plan, or writes it.

The successful API status is PLAN_ONLY. The caller owns an opaque
plan, which retains a checked reference to the source. It can visit
canonical prospective rows and inspect the old/new change list,
including after releasing the caller's original candidate reference
and after another plan over that candidate is released. The plan
owns its new values independently of request lifetime; invalid
requests, reference saturation, allocation failure or absolute
validation failure leave the output pointer unchanged. Two plans
over C are independent alternatives, not successive patches. No
concurrent use or ownership operations are claimed.

The source metadata returned by the plan describes the ORIGINAL
archive (basis/delta digest and declared profile/phase), not the
prospective bytes, a signature, an on-disk freshness certificate or
permission to write. A subsequent encoder must build D_B(C′) from
the independently verified **initial** basis, not patch the previous
delta blindly: reverting a non-anchor leaf to B must omit that leaf
from a new canonical delta. It is not implemented in the plan itself;
see the subsequent [independent encoder](D1_RESEARCH_ENCODE_C89.md).

## Storage

The checked source remains shared instead of cloning ~43–55 KB of
row storage in the measured Linux x64 build from #390. Only the
bounded two-value plan is newly allocated (128 requested bytes on
Linux x64 for every measured successful plan, excluding allocator
overhead and the retained source). This is an ownership/data-structure
measurement, not whole-process peak, 16-bit binary/heap behavior,
or a claim about all 86 production groups. The earlier candidate and
allocation-free field/envelope APIs remain independent.

## Executed independent tests

Frozen synthetic #375 codec exchange, SHA-256
`ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`.
419 verified inventory entries. The prior neutral, decoded C++,
readback Python and native-external authority files match per profile.
The current independent Python reader validates each source and
independently constructs each proposed map, verifies its exact
changed-key set and reruns the established Python semantic oracle.

| Per strict run | Cases | Result |
| --- | ---: | --- |
| Retained A/P writer archive inspections | 166 | exact canonical field values and independently calculated roles |
| Corresponding two-field plans | 166 | exact prospective rows, source unchanged |
| Prior legal differing source inspections/plans | 6 + 6 | independent logical values preserved/edited |
| Prior invalid sources through both endpoints | 120 × 2 | refused before any inspection or plan, no prospective rows |
| Exact lookup cases | 38 | 16 valid, 22 excluded or absent |
| New single/dual plans | 22 | raw boundaries, fractional units and independent alternatives |
| Negative requests | 110 | locked/absent, stale, type, syntax, range, duplicate, no-op, extent and late-failure controls |
| Tracked allocator successful/failed plans | 4 + 4 | exact views or refusal with unchanged output and tracked cleanup |
| API / invalid prospective view controls | 2 | includes second-plan allocation failure while first plan remains alive |
| **Total** | **764** | expected stage and exact source/preview comparisons |

172 bulk inspections classify **157,991 rows**: 72,240 locked scalars,
77,323 ordered owner rows, 4,816 entry rows, 3,268 anchors and
344 plan-resource rows (exactly two per candidate). 198 successful
plan invocations visit two independent plans apiece: **358,076 exact
prospective row comparisons**. 272,940 source rows are compared after
successful or refused requests and API controls. Test code overwrites
the request strings after successful planning, releases the original
source reference, frees the first plan, and reads the second; the
source hash metadata and canonical preview ordering remain independent.
The allocator-intercepted probe tracks both candidate and plan
allocations, including second-plan failure, and requires full cleanup.
Preserve all original archive/basis bytes. These are targeted
synthetic logical comparisons, not evidence that an edited native
flight continues or proof of arbitrary schema parity.

GCC 14.2 strict ANSI C89 normal and ASan/UBSan: 764 cases each.
The 416 candidate, 438 field and 353 envelope suites also run in
both variants with identical expected decisions and row/hash
comparisons. LeakSanitizer disabled under environmental tracing;
no general leak-test claim. See [reproduction](../../modern/tools/D1_RESEARCH_EDIT_PLAN_C89.md).

## Next gate

Independently encode the successfully planned logical values as a
canonical delta against B (including omission when a non-anchor
returns to B), then read those bytes with the independent decoder
and compare the complete prospective authority. Do not write to
a real player slot, claim stock-mine authority, or change production
editor permissions. Whole HOG/PIG identity, all supported owners,
native continuation and validated transaction/admission remain
separate. No new historical DOS bug or new native flight is established.
