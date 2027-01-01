# Three-room P: actual collection, placed identity and independent reconstruction

Follows [#371](https://github.com/ixylon88/DescentMaster-Revival/pull/371),
the [field contract](D1_THREE_ROOM_FIELD_CONTRACT.md),
[86-group classification](D1_LOGICAL_DIFF_CLASSIFICATION.md) and
[acceptance gates](D1_NATIVE_DIFF_ACCEPTANCE.md).
This qualifies the proposed P recipe for the **research projection and
abstract overlay only**. Native construction from a decoded overlay,
disk and editor admission remain separate gates.
Related: [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).

## Native experiment, 2027-01-01

Native source: `4600b1a88740188acb4e1b3e795329be4f097592` (Win64
[PR #308](https://github.com/ixylon88/Descent-Win64/pull/308), 0.0.118-31).
Research input: `b7df2f6f047f40def0849285d2a2e3193e03f323`.
Compared with the #371 native pin, the build input changes are CMake and
the flight checkpoint declaration/implementation: the lava RNG and
hiss clock now belong to native launcher capture/restore. Both A and P
have no wall-material adapter; the live and captured lava values agree
(seed 1, timestamp 0). This does **not** retest damaging wall scrapes
or close [#307](https://github.com/ixylon88/Descent-Win64/issues/307).

The local g++ 14.2.0 C++20 isolated research build pins 121 native files
and five research documents. Six explicit friend declarations in five
temporary headers allow read-only access. An exact, guarded constructor
parameterization in the temporary *test* source permits two placed keys
and synthetic sample metadata; defaults preserve the original A fixture
and its tests. There are no changes to native simulation code or to the
Win64 repository. No original mines, recordings, sounds or assets.

The P recipe uses the same corridor, pilot, ship, target, weapons and
input schedule as A. The additional immutable pickup definitions are:

| Pickup slot | ID / kind | Position (world units) | Room | Radius | Count | Initial active | Synthetic cue ID |
|---:|---|---|---:|---:|---:|---|---:|
| 0 | 4 / Powerup (blue key) | (0,0,0) | 0 | 1 | 1 | yes | 74 |
| 1 | 5 / Powerup (red key) | (0,0,80) | 2 | 1 | 1 | yes | 75 |

The cue IDs are arbitrary fixture values, not verified historical
sound-resource numbers. They make once-only delivery observable without
loading or playing any audio. Drop definitions otherwise remain empty.

### Actual collection and continuation

The first contact is triggered by normal flight dispatch, never by
direct calls to Contact, injected flags, manufactured tombstones or
editing the native checkpoint. At the zero-tick return after 8 ms,
both keys are still present and capture is rejected as intended.
At the first completed tick (after another 12 ms): slot 0 becomes
absent/inactive, the pilot blue flag is 2, the red key retains slot 1
with its original ID, pose, radius and active state, and the checkpoint
contains exactly one tombstone (slot 0, Powerup, ID 4).
A separate control reads the actual cue before and after consuming it,
including a fresh restore of the consumed phase. The source that
produced the checkpoint is reset and destroyed before recipient restore.
The warm outgoing owner has a different tick/weapon/cue history.
All five ongoing flights preserve the key identities through tick 40.
An old immutable checkpoint can be reused with its original *pending*
cue, which is consumed once again for that restored timeline.

![Pickup basis, tombstone, reconstructed identity and independent cue delivery](../research/figures/d1-three-room-pickup-projection.svg)

| Snapshot family | A | P |
|---|---:|---:|
| Fresh baseline and outgoing history | 2 | 2 |
| Control / cold / warm / repeat | 164 | 168 |
| Immediate repeat reload | 39 | 40 |
| Untouched end / reused first | 2 | 2 |
| **Snapshots** | **207** | **212** |
| **Typed field rows** | **243,710** | **258,772** |
| **Continuation comparisons** | **164** | **168** |
| **Qualified radius-cache-only differences** | **46** | **50** |
| **Abstract overlays reconstructed** | **41** | **42** |

All original continuation, palette-history and observer tests passed.
A's entire diagnostic projection is byte-identical to the saved #371
projection at the old native pin. The independent paired comparison of
all 207 shared A/P snapshots found no difference outside the explicitly
qualified pickup recipe, tombstones, membership, pilot key bit,
pickup palette/RNG and feedback fields. Native movement, AI, weapon
state, combat palette and other RNG words therefore agree on the
observed horizon; do not generalize to mines with key-dependent doors.

### Independent logical checks

The Python reader checks actual basis definitions, complete typed
records and current derived pickup placement identity. It makes no
native Contact/Restore calls and does not import a native validator.
The collected set in this recipe is empty before play, then exactly
`{0}`. Each tombstone has a valid stable placed slot, kind and ID
matching the independently registered immutable basis; pickup and robot
indices are different namespaces. Current membership is reconstructed
as initial membership minus that set, without reindexing and without
reapplying collection side effects. The blue key bit is checked as a
separate live-pilot authority, consistent with the admitted P history.
It is not a generally derivable flag in a real mine.

The first blue pickup produces the exact native mixed tint (0,0,15),
with underlying combat RGB (0,0,0), separate pickup RNG seed 1,
one HUD message (ID 4, used, Powerup, value 0) and pending cue 74.
Score added stays zero; score time becomes 131,072 (2 seconds), but is
not decremented while no points are displayed. These values are
independently checked rather than inferred from the visible image.
The first HUD timer is 196,608; later expiry timing is checked against
integer fixed time. At tick 32 the prior blue-key message is still
present, followed by the ordinary weapon selection message.

At each tick the independent recurrence uses
`t_n = floor(65536*n/60)`, `delta_n = t_n - t_(n-1)`,
and, while the mixed tint differs from the base color,

```text
r <- (1103515245*r + 12345) mod 2^32
step = 1 if floor(r/65536) mod 32768 < 8*delta else 0
blue <- max(0,blue-step)
```

If the mixed color equals the base, the optional mixed state clears
without a random draw; this horizon does not reach that branch.
The first frame stores mixed blue 15, at tick 40 it is 8, and the
private pickup random word is 2,577,478,752. Other random streams
are not advanced by this pickup. A cue consumed at exactly the same
time/tick/remainder is distinguishable from a pending cue; the key,
tombstone, tint and message do not change just because the cue was
delivered. At tick 40 the blue key remains absent and red key remains
present.

### Logical overlays and rejection cases

For P, 42 control anchors (including the new post-delivery/pre-buffer
anchor) reconstruct the exact typed authority map and then independently
derive the placed membership/geometry observation from the genuine fresh
base plus tombstones. The abstract overlay replaces the changed
`items.removed` sequence as a unit (count, slot, kind, ID), never a
spurious empty/reindexed live collection. Derived membership and
immutable placement definitions are not delta operations. Each
overlay contains 418–632 explicit logical field rows (not encoded
bytes or a storage-efficiency measurement).

- Six actual native rejection controls: duplicate tombstone, slot out
  of range, wrong ID, wrong kind, wrong extent, and P checkpoint loaded
  against the incompatible A recipe. The five malformed P candidates
  remain unchanged; the active flight remains untouched.
- Twelve inherited logical negative controls and two legal-but-unequal
  controls for each profile passed.
- Seventeen additional P field/phase mutation controls and six overlay
  mutation controls reject wrong identity/extent/recipe, inconsistent
  flags, activity, placement, cue, tint/RNG or HUD data, missing or
  incomplete tombstone, derived/basis edits and missing key flag.
- All same-state comparisons pass except the explicitly expected
  post-restore pilot-radius cache difference. No new historical DOS
  defect or native regression was confirmed by this narrow experiment.

The raw synthetic traces are retained privately. The public reproduction
tools use authorized pinned source inputs from a separate checkout.

## Next gate

Qualify an explicit field-to-native construction adapter on A/P,
using independent typed authority and the correct registered baseline.
Verify both pending and consumed cue phases and transaction failure
rollback **without invoking contact again**. In the later disk trials,
decode independently, construct a new native checkpoint, restore into a
candidate flight, compare actual continuation, then validate the
editor's read-only representation. No disk format, arbitrary edit,
native restore from an independently reconstructed overlay or real-mine
admission is established here.
