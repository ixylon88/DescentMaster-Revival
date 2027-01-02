# D1 research edit plan: independent canonical C89 delta generation

[Immutable plan](D1_RESEARCH_EDIT_PLAN_C89.md) ·
[Absolute candidate](D1_RESEARCH_CANDIDATE_C89.md) ·
[Revision-1 wire contract](D1_THREE_ROOM_RESEARCH_DISK.md) ·
[Codec interoperability](D1_THREE_ROOM_CODEC_INTEROP.md) ·
[86-group integration matrix](D1_INTEGRATION_MATRIX.md) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

## Contract and scope

The new development API `dms_research_encode_plan` accepts only an opaque
validated PLAN_ONLY from #391, the original source archive and independently
registered A/P basis as distinct stable binary read streams, and a private
staging sink. It generates exactly the revision-1 **delta.json member**.
It does not generate a manifest, CRC, a ZIP, an active save slot or a native
runtime. No production editor integration or permission is introduced.

Compare C′, the immutable plan's prospective absolute map, against initial
B, not against current source C, not against a chain of previous deltas,
and not by substituting text in the source JSON. If K is the required
entry/anchor key set and G is the set of whole collection owners, then:

- scalar set: every non-owner authoritative key in K or with C′[k] ≠ B[k];
  the entry keys must still equal B;
- replacement map: every g in G for which the **entire typed relative
  leaf map** C′|g differs from B|g, emitted in full, including its extent;
- all other fields are omitted. Excluded/cache/mirror fields are not
  serialized. Numeric owner indices are retained, never sorted by value.

Consequently, a plan changing C[k] to B[k] removes the former scalar
operation from the delta unless k is a mandatory anchor. Changing an
unchanged resource inserts a scalar; changing a previously different
resource to a third value replaces its scalar. The current two-key plan
policy changes neither owners nor entry or anchor fields.

## Authenticated comparison and bounded output

The encoder reuses the bounded envelope visitor and its existing
independently registered basis checks. The delta member of the original
source is drained and hashed by the envelope even though the encoder
does not consume its JSON. Profile, phase, basis hash, original delta hash
and original delta extent must equal the plan's source provenance.
A valid but different archive is not a valid source for this plan.
No result or sink invocation precedes successful envelope/identity
checks. This proves identity of the consumed logical source bytes, not
that a destination path is unchanged after the read, or that a hash is
a signature.

The basis row cursor reuses the exact TSV parser and authority filter;
owner names and anchor policy reuse the existing field descriptors.
Merge C′'s sorted immutable row traversal with the authenticated B cursor.
A missing old owner leaf, additional new owner leaf or different typed
leaf marks the whole owner; a missing scalar/type mismatch is refused.
An equal non-owner leaf is suppressed unless mandatory. This uses a
512-byte selection bitset (4096 rows), an owner bit mask and bounded
cursor state; no extra map, DOM or heap allocation in the encoder.
This is structural storage, not a measured total process peak, a
16-bit compiler/stack result or a statement about all 86 groups.

The immutable selection is traversed twice to emit canonical JSON:
first replacement maps with relative keys, then scalar set with full
keys. Both maps' members keep canonical lexicographic order; decimal
tokens are emitted without numeric conversion, booleans unquoted,
and restricted symbols quoted. A counting pass over both maps checks
the entire member bound (262144 bytes) before any publication. A second
pass streams the same fragments to the sink. Exact counts and extent
must agree. All source/plan strings are borrowed for the synchronous
call only; the sink must not reenter, release or change inputs.

`DELTA_ONLY` means a successfully generated canonical member and
committed count metadata. On any failure the output metadata is unchanged.
An invalid source or plan does not reach the sink. An interrupted sink
can have consumed a prefix; discard the **entire staging output** before
any retry. The core itself never writes a file. Its return value is not
a fresh authenticated CANDIDATE_ONLY or a save write right. The test
probe stages into a private temporary stream solely to test the sink.
The member limit is enforced in code; no supported A/P edit in the
corpus reaches that limit, so no oversized candidate is claimed tested
at the encoder boundary.

## Independent readback

The reproduction program implements a separate Python dictionary
difference against the full registered basis and compares the emitted
member **byte for byte**, not merely JSON decoded equality. It checks
that the exact requested resource changes are the only changed scalar
operations and every replacement owner is unchanged from the source.
It then independently creates a manifest with the new member SHA-256
and wraps the member in the existing standard-library STORED ZIP test
writer. This is a **test-only Python transport**, not a C89 container
writer. Two separate readers (Python semantic oracle and a fresh C89
candidate probe) consume the complete archive and compare every
absolute typed row to intended C′. Both input and readback bytes are
checked unchanged. A plan's original source and prospective rows are
also compared after emission, including after releasing the caller's
source reference.

For each of the 83 retained cuts from each writer, an inverse plan
on the newly decoded archive restores both original resource values.
The independently wrapped inverse archive is byte-identical to the
entire original archive (all 166 cases), including manifest/member
headers and both raw members. This is not a gameplay flight test.

## Executed independent tests

Frozen #375 exchange SHA-256
`ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`;
419 verified inventory entries and identical retained authority streams.

| Per strict run | Cases | Result |
| --- | ---: | --- |
| Retained writer plans (different request orders) | 166 | exact member and full readback |
| Independent inverse plans | 166 | exact original archive |
| Prior legal differing sources | 6 | exact edited authority |
| Prior invalid sources | 120 | candidate refusal before any encoding |
| Invalid edit plans | 8 | plan refusal before any encoding |
| Source mismatch/corruption followed by retry | 12 | no callback, output metadata unchanged, successful original retry |
| Sink interruption and retry | 8 | discarded prefix, metadata unchanged, successful fresh retry |
| API / reversed-order controls | 2 + 2 | exact output and full readback |
| Total | 490 | all expected outcomes |

362 successful emitted members (including retries), 330,553 typed
row comparisons **each** in the independent Python reader, C89 reader,
unchanged source, and plan preview. 29,859 scalar, 2,124 whole-owner
and 158,917 owner-leaf emissions; 356 inserted, 356 omitted-on-return
and six replaced scalar operations across the emitted members.
Member sizes 9,536–16,464 bytes in these tests. The 12 source controls
include a different valid phase, different valid delta with the same
phase, wrong registered basis, damaged basis, truncation and damaged
source. The eight sink controls fail at 0, 1, half and final-minus-one
bytes in both profiles. Every control keeps the plan usable for retry
and checks metadata remains unmodified on failed emission.

Both GCC strict ANSI C89 normal and ASan/UBSan runs pass, with identical
case decisions, member/archive digests and complete row comparison
hashes; LeakSanitizer disabled in the traced environment. Regressions:
764 edit-plan, 416 candidate, 438 typed-field and 353 envelope cases
in each variant. See [reproduction](../../modern/tools/D1_RESEARCH_ENCODE_C89.md).

Subsequent [independent C89 manifest/ZIP staging](D1_RESEARCH_STAGE_C89.md)
computes checksums from the
actual emitted bytes and completely rereads the private stage before
any activation. File transaction/identity policy remains separate. Whole HOG/PIG identity, resource-aware
validation, schema/rules, production ownership, native continuation
and safe activation remain separate gates. No original game resources,
new native flight, Windows/DOS runtime, product write admission or
new historical DOS bug established here.
