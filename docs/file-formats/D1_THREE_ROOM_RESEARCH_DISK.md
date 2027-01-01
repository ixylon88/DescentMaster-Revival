# D1 three-room research disk format, revision 1

This is the first persisted logical-delta experiment after
[the native inverse in #373](D1_THREE_ROOM_NATIVE_RECONSTRUCTION.md).
It follows the ZIP/JSON direction of [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
not the production schema. It is intentionally incompatible with
DGSS, other profiles, original resources, and future unregistered rules.
The format is restricted to the two synthetic A/P recipes (tick 1
through 40, including the zero-tick phases). The research reader is
not the editor's ANSI C89 core and does not grant editor write permission.

## 1. Independent basis and identity

The writer projects the unplayed registered basis B from the pinned
native fixture, separately from any admitted played state S. The
canonical external basis is ASCII with header
`D1-RESEARCH-BASIS<TAB>1<TAB>A|P<LF>`, the sorted typed F rows of the
unplayed projection, then `END<LF>`. The existing independent field
oracle checks it. The reader requires the exact registered SHA-256
of that canonical basis, not simply arbitrary bytes agreeing with a
file's claimed digest. Its diagnostic rows include recipe and gate
assertions, hence the fingerprint is deliberately conservative and
representation-specific. B is **not** contained in each save. The
external basis is a test stand-in for an independently constructed
game-resource/mine-entry recipe.
Only this exact pin of the synthetic engine and rule profile is
admitted; compatibility across different builds is not inferred.

## 2. Bounded physical envelope

File suffix: `.d1research.zip` (research-only). Exactly two ZIP32
STORED members, in this order:

1. `manifest.json`
2. `delta.json`

No compression, encryption, descriptor, ZIP64, extra fields, comments,
subdirectories, additional entries, gaps or trailing data. The local
headers, central headers and end record must agree on contiguous
offsets, names, sizes and CRC32. Fixed DOS date = 1980-01-01 at 00:00,
version needed/made = 20 (DOS host), external attribute 0x20, no
internal attributes and flags zero. Top-level physical extent at most
512 KiB; each member at most 256 KiB. Decoder reads bounded bytes and
does not extract an archive into the filesystem. General ZIP
interoperability is deliberately not the contract of revision 1.

Both JSON documents use canonical ASCII (sorted object keys, no
insignificant whitespace, no duplicate members, no trailing newline,
no fractions/non-finite values, explicit boolean type). Depth at
most eight structural levels; integer token length at most 21
characters before fixed-width checks. The manifest has exactly:

| Member | Required value |
|---|---|
| format | `d1-three-room-research` |
| version | integer 1 (not boolean) |
| rules | Win64 commit `9e5f9c170830d58f0566a850b975109b0a899019` |
| profile | A or P |
| basis_sha256 | registered basis digest, also matching provided basis |
| anchor | first / buffered / tick2..tick40; P additionally cue-consumed |
| delta_sha256 | exact SHA-256 of delta.json bytes |

CRC/SHA checks detect corruption and inconsistency; they are not
signatures or authority to accept arbitrary edited gameplay data.

## 3. Logical operations

The delta object has exactly two maps: `set` (typed scalar
replacements indexed by full field name) and `replace` (whole ordered
collection replacements indexed by owner). A field value is a JSON
array [type, value], using the exact integers/booleans/symbolic
reference domains from the preceding field contract. Integer width,
type and name are checked without coercion. Collection leaves use
relative field names; numerical indices explicitly determine
native order, not JSON object-member order. The complete owner
record including count (or palette presence) is needed, including
an explicit empty extent when replacing with an empty collection.
This is a simple first flat wire model, not the eventual compact
array schema. In particular, free slots are not sorted or inferred
from occupied slots; numbered leaves preserve the native order.

Only existing known scalar names and the eleven enumerated sequence
owners are admitted. Unknown, redundant, split, incomplete, duplicate
and conflicting operations fail. Absolute required anchors (clock,
input history, random streams, entry fields, etc.) occur even if
equal to B; entry values must equal the registered recipe. Other
unchanged scalar values and unchanged collections are omitted.
Placement removal is the explicit P tombstone with ID and slot,
not omission from an index. New live bolt identities, references,
pending cues and ordered pool state are retained. The physical radius
is part of B; the transient pilot-radius cache is not an allowed
field. No chain of saves or relative arithmetic updates.

Example illustrative operation (not a complete admitted file):

```json
{"replace":{"items.removed":{"0.id":["u32",4],"0.kind":["enum","Powerup"],"0.slot":["u32",0],"count":["u32",1]}},"set":{"flight.pilot.flags":["u32",2]}}
```

The reader implements the envelope and application independently of
the writer (manual bounded ZIP parser versus standard ZIP writer;
independent map application versus previous make_delta model). It
shares the earlier independent field-domain oracle, not the writer's
delta construction code. It reconstructs the diagnostic read-only
views needed by that oracle from the basis and recovered authority,
including separate P membership and cue state. Fixture phase,
clock remainder, frame, pending appearance and buffered press
are checked. A structurally legal differing energy or pool order
can still be readable; equality to the intended state is a separate
native continuation requirement.

## 4. Transactions and limits

Writer checks the proposed bytes using the independent decoder before
touching the slot, validates any previous file, writes a same-directory
temporary file, flushes and fsyncs, closes, reads and independently
validates actual temporary bytes, checks that the destination has
not changed, then replaces it using os.replace. Abort removes staged
file. This is a single-writer research procedure; the stale check is
not a lock, there is no directory fsync, no claim of power-failure or
concurrent-writer safety. A previously corrupted slot is not silently
overwritten. The reader process receives only the committed files
and registered unplayed basis; a separate native process receives
only its rebuilt typed authority, never the played reference
checkpoint. The #373 native transaction rejects before replacing
the simulated outgoing active flight and checks every suffix phase.
No Win64 ZIP parser or integrated live menu/capture path exists here:
the on-disk producer works from previously captured projections.

## 5. Executed measurements

Input: Win64 #309 at the exact rules pin above, 121 pinned native
sources; merged DescentMaster #373 at
`44c04898791ee49aff6c20cf4321bc31b505360d`, seven research inputs.
Python 3.12.16 and Linux g++ 14.2.0. See the
[reproduction guide](../../modern/tools/D1_THREE_ROOM_RESEARCH_DISK.md).

| Check | A | P | Total |
|---|---:|---:|---:|
| Canonically written and staged ZIPs | 41 | 42 | 83 |
| Independent committed-file reads (two per ZIP) | 82 | 84 | 166 |
| Native restores and complete suffixes from disk-derived authority | 41 | 42 | 83 |
| Native complete-state comparisons | 861 | 903 | 1764 |
| Independent immediate/endpoint native readbacks | 82 | 84 | 166 |
| Rejected container/JSON/semantic cases | 43 | 46 | 89 |
| Wrong/altered external basis rejected | 2 | 2 | 4 |
| Legal but unequal values detected | 2 | 2 | 4 |
| Simulated staged failures preserving previous bytes | 5 | 5 | 10 |
| Invalid old slot refused; good retry | 1 | 1 | 2 |
| Inherited native transaction rejection cases | 13 | 16 | 29 |

Archive byte sizes (ZIP STORED, same manifest and member overhead for
a measurement-only full logical authority map; neither includes B):

| Profile | DIFF ZIP min–max (bytes) | Full map ZIP min–max (bytes) | Sum DIFF | Sum full | Reduction |
|---|---:|---:|---:|---:|---:|
| A | 10057–16629 | 35879–45062 | 566174 | 1683184 | 66.36% |
| P | 10448–16978 | 36242–45425 | 593509 | 1734502 | 65.78% |
| Both | — | — | 1159683 | 3417686 | 66.07% |

The full-map comparator uses identical canonical JSON typed field
values and STORED ZIP envelope; the `full` member form is explicitly
not supported by the reader. These measurements therefore show
logical omission before any compression, not a measured ratio for
arbitrary original mines, nor a production memory/latency ceiling.
The separately supplied basis costs 38215 / 39481 bytes in this
diagnostic representation, once per registered recipe, not per slot.
The explicit delta row ranges are A 403–618 and P 418–632.
The previously measured authority maps, native projections and restored streams were
all byte-identical to #373 (six exact comparisons).

Negative checks include truncated/oversize archives, unsafe and
duplicate members, mismatched header/central offset, wrong compression
or flags, CRC and digest failure, duplicate/extra JSON keys, invalid
integer and depth, wrong version/profile/basis/phase, illegal
operations, implicit cache and mirror, missing anchors, wrong clock,
pool and P tombstone/cue. Valid-but-different energy and free-slot
order are detected against expected authority. Injected file failure
points: open, partial write, after close, actual truncation before
staged validation, before replace; all preserve old bytes, remove
staging and permit a valid retry. This is targeted negative coverage,
not an exhaustive adversarial ZIP corpus or OS interruption campaign.

## Next gate

[D01–D06](D1_NATIVE_DIFF_ACCEPTANCE.md) now have a first narrow
persistent witness, not full product acceptance. Independent native
Win64 disk decoding/encoding (different implementation), cross-reader
fixtures and failure/identity checks should precede production
schema changes. Next retain separately the editor read-only
admission and later controlled Full Map modification, actual
game/menu capture and real-campaign coverage, including complex owners.
Measure compression, peak memory, execution time, untouched/dense
original mine cases and platform-specific durability separately.
No new historic DOS bug or port gameplay defect is established.
