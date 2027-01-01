# D1 Registered stock-placement research fragment, revision 1

Continuation of [the independent A/P disk codecs](D1_THREE_ROOM_CODEC_INTEROP.md)
and [the logical group contract](D1_LOGICAL_DIFF_CONTRACT.md). Cross-project
reference: [Win64 #315](https://github.com/ixylon88/Descent-Win64/pull/315)
(candidate construction), [#316](https://github.com/ixylon88/Descent-Win64/pull/316)
(stock placement checkpoint), [#177](https://github.com/ixylon88/Descent-Win64/issues/177).
The historical source reference is
[Descent at f6fb1c30](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1)
(`MAIN/GAMESAVE.C`, `MAIN/OBJECT.H`, `MAIN/PIGGY.C`, `2D/RLE.C`).
This is a **research-only projection**, not a new game save format, not a
Win64 disk codec and not DGSS admission.

## Independently resolved basis

The user-supplied Registered 1.5 HOG/PIG match the native probe's exact
whole-file hashes. Read the HOG directory with bounded lengths; require
unique nonempty entries for all 27 regular and 3 secret canonical names.
Read each LVLP v1/game-info v25 RDL and walk variable-length object
records using their movement, control and render discriminants. The
object directory's in-memory size is not the serialized record stride.
The independent compiled-mine side walker must reach the game section.
Extract only aggregate counts, original zero-based object ordinals and
type/ID/flags used by the projection; do not export original level geometry
or texture bytes.

The six basis members are name and five lower-case SHA-256 strings:

- `level_sha256`: exact selected RDL bytes.
- `mission_sha256`: SHA-256 of ASCII `D1-stock-v1 LF` followed by
  `name SP level_digest LF` in signed level order -3,-2,-1,1,...,27.
- `gameplay_sha256`: SHA-256 of ASCII `D1-gameplay-v1 LF`, then
  SHA-256 of PIG bytes before the directory and LF; then one line per
  64x64 bitmap in increasing one-based ID: decimal ID, space, decimal
  flags & 3, space, 4096 characters and LF. Byte 255 maps to T; byte
  254 maps to H only with flag 2; everything else maps to dot.
  Decode raw and row-RLE bitmaps independently; a run operand is a
  pixel, not the end marker. The pre-directory block is hashed
  conservatively, not field-normalized.
- `hog_sha256`, `pig_sha256`: exact whole resource files.

This initial fragment requires **all six members** to match a caller-selected,
independently resolved basis. This is intentionally more restrictive than
Win64's semantic-equivalence policy for whole-file provenance. Renamed or
repacked resources, alternate editions, custom levels and partial missions
are not admitted. No file path or caller-supplied digest is authority.

## Fixed placement projection

Let the prefix P be the original powerup records (type 7) in original
file order, followed by hostage records (type 3) in original file order.
Include initially absent records in this numbering. Each original ordinal
maps to exactly one runtime prefix slot; slot positions are not persistent
identities. Define the initial presence flag b(o) as the negation of
OF_SHOULD_BE_DEAD. The admitted set E consists only of initially present
energy (powerup ID 1), shield (ID 2) with render type 5 and hostages
with render type 4. The strictly increasing set D is a subset of E.

Reconstruction is p(o) = b(o) AND (o not in D) for every prefix entry.
Encoding rejects revival of any initially absent entry and any disappearance
outside E. Absence of a tombstone means baseline presence, not necessarily
true. No coordinate matching, ID-only matching, runtime-slot persistence,
or implicit normalization of powerup IDs. Other owners, including
pilot rewards, dynamic drops, weapons, robots, clocks, walls and random
state, are **not represented**. A fixed-placement fragment cannot be
activated as a complete candidate.

## Byte grammar

ASCII JSON, sorted keys recursively, separators comma and colon without
spaces, one final LF, exact key set, maximum 16,384 bytes. Root keys:
`basis` (object), `format` (literal `d1-stock-placement-research`),
`removed` (array of integers, no Boolean or duplicates, strictly increasing),
`revision` (integer 1). Basis must have precisely the six members above and
must equal the independently resolved basis. A detached presence tuple
is returned only after admission; no state is mutated. This grammar is
separate from the synthetic A/P ZIP grammar and not a production proposal.

## Executed evidence

Win64 #316 native probe log from test commit
`45a5a03980aa57874f06428018ab26e07ea25711`;
SHA-256 `58d9773875d5168aa34f22a74b4a04c69fab7dd8ffb62c6d69cb8539c1201084`.
This pinned prior run is **not** a new run by this independent tool.
All five digests and four counts match for all 30 mines: 2,227 robots,
118 hostages and 1,701 powerups (1,819 combined prefix entries); 998
wall-sized bitmap masks contribute to the gameplay digest. Level 1 has
77 original object records, 26 prefix slots (24 powerups, 2 hostages).
The three earlier native controlled contacts agree:

| Projection | Original ordinals | Native prefix slots | Fragment bytes |
|---|---|---|---:|
| Unchanged Level 1 | empty | empty | 509 |
| Shield | 13 | 5 | 511 |
| Hostage | 34 | 24 | 511 |
| Shield + energy | 2, 6 | 0, 3 | 512 |

The identity strings dominate this uncompressed size; the occupancy
payload is only the ordinal array. Four persisted fragments round-trip
to the independently checked expected presence vectors, with byte
canonicality, 25 rejection/valid-retry controls and synthetic RLE checks.
The first secret mine's old probe reports one removal but no ordinal;
do not infer its identity or produce a fragment for it.

See the [reproduction guide](../../modern/tools/D1_STOCK_PLACEMENT_RESEARCH.md)
and [German research addendum](../research/appendices/D1_STOCK_PLACEMENT_RESEARCH.md).
No new DOS/Win64 gameplay test, general original-mine state capture,
native file load, editor integration, file transaction or patch qualification.
No new independent historical DOS defect established. Next: combine
fixed-placement and pilot value authority under one verified mine-entry
basis and staged candidate, then qualify actual native disk continuation.
