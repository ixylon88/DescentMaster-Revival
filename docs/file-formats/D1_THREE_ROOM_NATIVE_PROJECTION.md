# Three-room A: native field projection and independent logical verification

Follows [#370](https://github.com/ixylon88/DescentMaster-Revival/pull/370),
the [field contract](D1_THREE_ROOM_FIELD_CONTRACT.md),
[86-group classification](D1_LOGICAL_DIFF_CLASSIFICATION.md) and
[acceptance gates](D1_NATIVE_DIFF_ACCEPTANCE.md).
Related: [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177);
[Win64 #307](https://github.com/ixylon88/Descent-Win64/issues/307) remains an
open, separate wall-material scope audit.

**Status:** actual native in-memory extraction and independent logical
validation for synthetic profile A; no disk save or editor write admission.

## Execution evidence (2027-01-01)

- Native source revision: `f5be91e9302cc7b711e10be7facfbd93a47e1446`.
- Research basis: `89e59927d180be714e3609a039bb886406eaed9f`.
- 121 native code/test/build files and four research documents pinned by
  Git blob identity in the [manifest](../../modern/tools/d1_three_room_native_inputs.json).
- Local Linux g++ 14.2.0, C++20, 50 core compilation units plus the probe.
  Compilation, link, existing flight-continuation fixture (including
  palette-history and observer controls), and extraction passed.
- A temporary source copy grants five explicit friend declarations in
  four headers. No regular Win64 checkout modifications, simulation
  changes, commercial assets, disk codec, or manual CI dispatch.
  Native source and raw measurement output are not included here.

The probe includes the original native synthetic fixture, not a second
implementation of its geometry or flight. It reads private members
through the explicit research friendship, captures checkpoint owners
at ordinary dispatch boundaries, and reports derived observations
separately. For the unplayed reference, it reads the fresh owners:
native capture rejects tick zero, and this reference is never restored
as a checkpoint. Snapshots after play are each extracted twice and
compared. Existing observer controls and a separate untouched flight
guard against destructive extraction.

| Lane | Snapshot count | Role |
|---|---:|---|
| Fresh baseline | 1 | Unplayed recipe and owners |
| Outgoing history | 1 | Different warm recipient before restore |
| Control | 41 | Tick 1, buffered tap, each tick 2–40 |
| Cold | 41 | New recipient from destroyed source |
| Warm | 41 | Restore over unrelated history |
| Repeat | 41 | Restore repeatedly, including buffered input |
| Reload | 39 | Immediate state after fresh restore at every tick 2–40 |
| Untouched | 1 | End state without intermediate projection |
| Reused | 1 | Original checkpoint reused after tick 40 |
| **Total** | **207** | **243,710 typed field rows** |

## Independent validation

The Python reader is independent of the C++ owner validators and uses
no native executable, layout offsets, checkpoint headers or object bytes.
The diagnostic format is strict, typed, uniquely named TSV: explicit
snapshot boundaries, integer widths, booleans, enum vocabulary and
qualified references. A missing, extra, duplicate, malformed or
out-of-domain field fails; a missing/extra snapshot also fails. It is
not the eventual disk schema.

The checker evaluates the synthetic recipe, entry invariants, owner
presence and excluded phases, three-room containment, orientation
basis bounds, actual ordered projectile allocation partition, typed
owner and target identity, active path domains and draw prefix,
private warning/palette/appearance fields, clocks, mirrored selection
and reconstructed hull observations. Unused fixed array tails are
preserved as observed, not interpreted as active entries.
Independent exact integer time is `floor(ticks * 65536 / 60)`;
the nanosecond remainder is computed without floating point.
All 164 continuation comparisons pass, including the derived clock,
hulls and occupied pool count. The only unequal field is the observed
pilot-radius cache, in 46 comparisons.

| Anchor | Independently checked value |
|---|---|
| Tick 1 | Remainder 200,000,000; 98 energy; two bolts; one rendered candidate; pending appearance cue |
| Buffered | Tick remains 1; remainder 999,999,980; secondary tap latched; cue consumed |
| Tick 2 | Remainder 40; three bolts, Homing goal placed:1; one Homing remaining; side port 1 |
| Tick 12 | Third bolt tracks placed:1 |
| Tick 14 | Fourth bolt is Flare |
| Tick 31 | Side port still 1 |
| Tick 40 | Energy 94; zero Homing remaining; eight bolts; side port 2 |

The quiet warning timer is not an output-only value: its native
elapsed value increases from 1,092 at tick 1 to 43,690 at tick 40,
even with distance -1 and no pending warning. It is retained exactly.
The per-tick launch report is not checkpoint authority: the original
report can still be consumed after capture, but is not replayed after
restore. Likewise the appearance cue is consumed before the buffered
checkpoint and not replayed. A placed target reference is independent
of a pilot-shot identity and pool slot.

### Cache qualification

The untouched running path reports pilot radius 65,536. Immediately
after restore the cache is zero (including after a zero-tick input
return); the next ordinary tick sets it again before later consumers.
The cache is deliberately **not** a logical replacement. The verifier
checks the precise restore phase, not a general ignore-list for
differences. This is a qualified derived-value observation for A,
not permission to discard other private fields or proof for other
profiles. Wall material is absent; the lava RNG is 1 and hiss clock 0,
not evidence that #307 is resolved.

## Abstract logical delta from actual values

For each of 41 control anchors the Python model compares the logical
authority projection with the actual fresh baseline. It always carries
entry, tick/remainder, launcher sequence/phase and RNG anchors; replaces
changed typed scalar leaves; replaces entire changed variable sequences
(including the ordered free list, projectiles and optional mixed
palette record); excludes basis assertions, observed caches and derived
views; and does not duplicate the inventory's selection authority.
This is the deliberately simple abstract overlay—not the optimized
record-operation grammar or a wire encoding.

Every overlay reconstructs the exact authority map twice from a fresh
baseline (403–618 explicit field rows per overlay, **not byte sizes**
or an efficiency benchmark). Twelve mutations of actual field values
are rejected: unknown/missing fields, wrong types, out-of-range clock
remainder, invalid target and owner reference, duplicate pool slot,
wrong derived time, non-admitted lava history, changed recipe, missing
quiet-warning timer and absent mandatory overlay anchor. A structurally
valid free-slot permutation and a valid but different silent-warning
timer are distinguished and preserved, not accepted as equal to the
reference. This is independent logical reconstruction, not native
restore from a decoded overlay.

## Remaining gate

Implement the isolated pickup profile P with actual contact and
tombstone validation; then qualify field-to-native construction and
its transactional failure paths, followed by the independent disk
lanes and editor check. No real-mine, campaign, DOS patch, generalized
reader or game-save write permission follows from this result.
No new DOS defect or Win64 audit was confirmed in this narrow run.
