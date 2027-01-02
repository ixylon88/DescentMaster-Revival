# D1 research archive: independent typed C89 delta gate

[Envelope gate](D1_RESEARCH_ENVELOPE_C89.md) ·
[Revision-1 wire contract](D1_THREE_ROOM_RESEARCH_DISK.md) ·
[Typed field contract](D1_THREE_ROOM_FIELD_CONTRACT.md) ·
[Codec interoperability](D1_THREE_ROOM_CODEC_INTEROP.md) ·
[Integration matrix](D1_INTEGRATION_MATRIX.md) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

## Boundary

The separate C89 development probe checks the canonical **logical
difference**, not a complete reconstructed state. The accepted result is
`DMS_DELTA_FIELDS_ONLY`, not a load, edit, save, or reconstruction verdict.
The two inputs are distinct stable, seekable binary read streams as in
the previous envelope API. Output contains only envelope metadata and
scalar, owner and replacement-leaf counts; no gameplay values are published.
Failures leave the output unchanged. The production editor is unchanged.

The envelope owns both bounded streams. The private visitor reads the
same bytes that are covered by the CRC and SHA-256 computations, not a
second independent read that could disagree with the authenticated bytes.
On early rejection the envelope drains and verifies both streams;
physical failures take precedence over a provisional logical verdict.
No result is committed until the envelope, grammar and limited phase
checks all succeed. The earlier envelope-only API remains available.

## Implemented grammar and checks

| Layer | Requirement |
| --- | --- |
| Syntax | Exact canonical ASCII JSON root `{"replace":{...},"set":{...}}`, no whitespace, escape spellings, trailing bytes, unknown root keys, duplicates or reordered keys. Typed pairs only; no generic JSON DOM. |
| Scalar widths | Exact decimal comparisons (including signed/unsigned 64-bit bounds and values beyond 2^53); reject noncanonical minus zero, leading zeros, fractions, exponents, mismatched JSON token kinds and type names. No float, native 64-bit arithmetic or narrowing needed for this comparison. |
| Scalar authority | Merge-join strictly sorted `set` keys against the separately verified basis, omitting recipe, gate, derived, observation, selection mirrors and collection members; require the explicit entry, clock and random anchors, preserve immutable entry values, refuse non-anchor scalar changes identical to B. |
| Ordered owners | Eleven exact owner descriptors, canonical decimal index names, complete typed record leaves, explicit counts, per-owner capacity and local domains; no individual collection leaves in `set`. |
| Presence / redundancy | Absent palette or empty owner must not redundantly replace the baseline; free-slot identity sequence must not be redundant. P's removed placement is limited to the exact ID 4 / slot 0 powerup record; A cannot contain it. |
| Local values | Per-owner enums, reference domains, small field ranges and duplicate free/bolt slots in their respective collections; selected scalar constraints, not all semantic predicates. |
| Bounded phase | Anchor, tick, frame and exact remainder agree; the buffered secondary and pending appearance flags distinguish first, buffered, ordinary and cue-consumed boundaries. |
| Extent | Key and value tokens are bounded (128 and 48 characters), total replacement leaves and resulting authority size at most 4096 rows, plus the existing physical limits. |

Canonical sorting is lexicographic, not numeric. E.g. indices 0, 1, 10, 2
appear in lexicographic order. Each index forms a contiguous group of
unique field names. For declared count n, exactly n distinct indices,
all < n, with every required leaf once, proves the complete index set
0..n-1 without reordering or indexing into a variable-sized object pool.
For normal tick n, the remainder is (60 − (40n mod 60)) mod 60:
1,000,000,000 mod 60 = 40. Special first/buffered/cue-consumed cuts
are checked separately. No gameplay continuation is inferred.

Only the registered A/P bases support the known initial owner shapes:
empty collections, absent mixed palette, and free-slot indices 0..255
with identity values. These shapes and phase defaults are separately
verified in the corpus runner. B's pinned digest is necessary; a hash
supplied by an arbitrary archive cannot substitute another basis.
Exact bytes, not hashes alone, are used for scalar type/value checks.

## Executed independent tests

Same retained #375 exchange as #388, SHA-256
`ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614`;
all 419 inventory entries verified. Both 83-archive series were evaluated
separately. Python standard-library fixture generation and metadata
calculation do not call the C89 implementation or Win64 codec.

| Class | Number per run | Result |
| --- | ---: | --- |
| Python / C++ writer archives | 83 + 83 | FIELDS_ONLY; counts, profile, anchor, size and hashes match independently |
| Prior physical refusals | 46 | refused as before |
| Prior logical refusals now detected | 71 | refused after valid envelope |
| Prior invalid cross-owner cases still deferred | 3 | FIELDS_ONLY, **not valid candidates** |
| Prior legal differing values | 6 | FIELDS_ONLY, not proof of full validity or equality |
| New width / grammar / extent and precedence controls | 146 | 32 FIELDS_ONLY, 114 refused |
| Total | 438 | exact expected stage, unchanged inputs |

The three deferred negative files are deliberately retained: two
invalid bolt-frontier cases (A/P C++ cases) and one missing pending
cue (P). Correctly shaped records and local clocks do not establish the
relationships between live bolts and their frontier or between the cue
queue and its owning state. Their acceptance at this narrow gate is
not save admission. No regression in the 353-case envelope series.
The new isolated width and capacity positives are not played states.

Strict GCC ANSI C89 normal and ASan/UBSan runs were performed for both
suites. LeakSanitizer is disabled in this traced environment; no leak
test claim. See [reproduction](../../modern/tools/D1_RESEARCH_DELTA_C89.md).

## Next independent stage

Reconstruct the full canonical authority A = B ⊕ Δ in a private bounded
candidate, including omitted values, exact numeric ordering of records
and empty/present owner semantics. Compare field-for-field with the
prior independent Python/C++ authorities, cover the three remaining
negative files, and validate cross-owner pool partition, frontier, cue
relations, references, geometry and other applicable candidate conditions.
Reject malformed or incomplete candidates before publishing any result.
This slice is not the complete set of 86 groups or a production editor gate.

Original resource HOG/PIG whole-file SHA-256 requirements, identity,
rules, full candidate and transaction gates remain unchanged.
No native flight, original mine, Windows/DOS execution, historical bug,
production feature or write permission is established by this PR.
