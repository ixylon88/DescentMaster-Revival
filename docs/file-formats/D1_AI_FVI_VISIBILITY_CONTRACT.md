# Registered D1: geometric prerequisites and FVI result provenance for AI sight

Research: [PR #286](https://github.com/ixylon88/DescentMaster-Revival/pull/286),
Refs #54. Pinned [historical Registered revision](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1)
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. Continue the
[dispatch qualification](D1_DISPATCH_REACHABILITY.md) **after** a fresh
local query is reached. This is a read-only source contract and exact
synthetic diagnostic, not a reconstruction of game simulation.

Reuse the previous [segment geometry](D1_SEGMENT_GEOMETRY.md),
[mask/portal traversal](D1_EXPLOSION_TARGET_UNION.md#ordered-portal-traversal-audit-and-the-visited-list-boundary-pr-176),
[ordinary face](D1_PLAYER_ORDINARY_FACE_CONTACT.md),
[special face](D1_PLAYER_SPECIAL_FACE_CONTACT.md),
[object sphere](D1_PLAYER_OBJECT_SPHERE_CONTACT.md), and
[weapon relationship](D1_PLAYER_WEAPON_RELATION.md) contracts.
Their general geometry and C89 arithmetic helpers are not replaced here.

## 1. Identify the actual query

Let Q=65536. MAIN/AI.C:993–1035 submits p0 as the selected
center/gun position, startseg as the object's segment or a segment
found for the gun, p1 as the **shared** Believed_player_pos, radius Q/4,
thisobjnum as the robot's live slot, no explicit ignore list, flags
FQ_CHECK_OBJS | FQ_TRANSWALL (1|2). A separate direction vector may come
from the per-slot cloak estimate (1831–1861; see
[cloak history](D1_CLOAK_BELIEF_HISTORY.md)). On gun segment search
failure the origin is overwritten with the robot's prior center and
the robot moves toward the segment center (KI-19, [DOS #33](https://github.com/ixylon88/Descent/issues/33)).
Center, gun, effective origin, shared believed endpoint, direction
target and actual player identity are distinct values. Even a fresh
query does not prove that the endpoints are the same as the player's
position or the gun's later firing position.

| Consumer | Origin / end | Nominal radius | Flags and acceptance |
| --- | --- | --- | --- |
| AI.C:993–1035 robot sight | Selected origin / shared belief | Q/4 | CHECK_OBJS, TRANSWALL; HIT_NONE or HIT_OBJECT whose slot equals actual player; then strict FOV. |
| LASER.C:458–483 object visibility | Source center / target center | 16 | trans_type supplied; homing/earlier explosion paths use TRANSWALL without CHECK_OBJS. Only HIT_NONE accepted. |
| LASER.C:419–447 robot muzzle validation | Parent center / requested gun | 0 | CHECK_OBJS, TRANSWALL; HIT_NONE **and** resolved hit_seg. |
| PHYSICS.C:728–740 | Object center / movement target | object size | CHECK_OBJS, weapon adds TRANSPOINT, player adds GET_SEGLIST. Not the AI sight query. |

The robot collision matrix's wall pair is enabled (COLLIDE.C:1985);
the nominal Q/4 persists in the ordinary wall branch. A different
mover lacking the wall pair can have radius reset to zero **after**
object checks (FVI.C:1055–1095). Do not apply a global zero-radius LOS
assumption to robot sight.

## 2. Segment location, face and portal qualification

- GAMESEG.C:915–1020: find_point_seg first traces neighboring segments
  by negative side distances and then may search the whole level.
  Connectivity in this location search does not establish a passable
  doorway. The stack-low return can even supply the current segment
  without verifying the point there. A nonnegative result is not an
  independent containment proof.
- FVI.C:895–908: start center is rechecked with radius zero in its
  claimed segment; a nonzero center mask gives HIT_BAD_P0 before
  traversing. This is not a radius clearance check.
- FVI.C:1097–1146: for inward face normal and signed distance d,
  a center bit uses d < -250 and a finite-radius face bit uses
  d-r < -250 in raw units. For Q/4 = 16384, the latter condition is
  d < 16134, with equality unmarked. It selects a candidate, not a
  final collision. Only end mask face bits are considered; a start bit
  changes the contact routine. The original entry-segment exclusion
  precedes geometry (including the root -2/external-side alias,
  already documented in PR #176).
- FVI.C:559–616 and PHYSICS.C:597: the special-edge selector is a
  mutable global initialized to enabled; a reached physics step assigns
  it from the mover type (non-player disables the special routine).
  The AI sight query does not assign it. Thus the examined callers can
  inherit the state from earlier physics; the selected routine falls
  back to ordinary if disabled or the projected start lies inside.
  This is source-level state coupling, not a measured FPS dependency
  or a new defect assertion. The actual preceding producer must be
  qualified, not inferred from the current AI control type.
- FVI.C:1149–1187, WALL.H:149–161,211, WALL.C:175–260: only a reached
  geometric contact plus a passable doorway admits recursion. For
  ordinary non-cheat contact, WID_FLY admits regardless of other bits;
  exact WID=6 (transparent wall) admits if TRANSWALL, else if
  TRANSPOINT and the checked texel is transparent. WID=2 and 8 do not
  admit; WID=3/5/7 have FLY. A transparent bitmap classification is
  not a particular visible pixel. WALL.C uses primary transparency or
  secondary super-transparency according to texture state, and an
  opening door can return 6. TRANSPOINT may require merged/paged/RLE
  texture and UV computation (FVI.C:1432–1462); AI sight selects
  TRANSWALL, so the exact pixel is not tested along that branch.
- Recursive calls retain the original endpoints, and the 100-entry
  shared visited array is not a segment-path proof. Existing conditional
  cap issue [DOS #7](https://github.com/ixylon88/Descent/issues/7)
  remains unresolved with respect to actual geometric reachability.

## 3. Object candidates are not all visible objects

In FVI.C:1055–1092, when CHECK_OBJS is set, the current segment's
live object chain is traversed before wall tests. Qualify linked
indices, current types, sizes, flags, resources and signatures. Pending
death, self, ignore-list entries and laser-related objects are skipped;
a pair excluded in both collision-matrix directions is skipped.
LASER.C:143–175 supplies the ordered relationship test; earlier
parent-signature and time qualifications remain applicable.
The initialized robot row (COLLIDE.C:1978–2033) includes wall, robot,
player, weapon and control center; it does not imply that every robot
blocks robot sight. On a robot/robot pair the sphere test is reached
only if **both** resources have nonzero contact attack_type. A ranged
robot's query therefore skips another robot here, even if it is visibly
between source and target. This is historical filtering, not a new
bug. A reached eligible weapon or reactor candidate may be considered;
no candidate type alone establishes a collision.

Radius: FVI.C:1067–1082 reduces the query radius to 3/4 for a contact
robot source; 835–849 reduces a contact robot candidate's size to 3/4.
These are separate operands. For the ordinary AI robot query the player
pair's player-vs-player and cooperative weapon adjustments are not
applicable. The checked effective size is the sum of the adjusted
candidate size and query radius, not of both stored object radii.
Representability of products and sums remains a separate prerequisite.

The routine reports a numeric distance and writes a point, but the
caller accepts only nonzero values strictly less than the best so far.
A tie retains the first candidate in the current chain; the later wall
and portal stage can still replace the object. Save loading rebuilds
object chains as documented earlier; do not infer original pre-save
ordering from slot identity or rendering.

### Exact finite segment witnesses

For these deliberately narrow, asset-free cases, use whole-unit axial
movement from A=(0,0) to B=(M,0), a sphere centered at (s,h), effective
radius R, all nonnegative. Let h<R and choose a perfect-square
half-chord k^2=R^2-h^2. The broad phase admits s<=M+R; the
entry distance is t=s-k. On the fixed-point path with whole-unit exact
k, the scaled square-root operand is k^2 Q; FIX.ASM:1327–1330
returns kQ exactly. Independently, the closest point on the finite
segment has squared distance h^2+max(0,s-M)^2 to the center.
Use exact squares, not a general historical FVI emulator.

| Case | Values (world units) | Independent geometry / historical numeric branch |
| --- | --- | --- |
| FVI-01 start contact | M=2, s=1, h=0, R=1 | Entry t=0, movement goes strictly inside. Original returns zero although point is written; object-loop nonzero test rejects it. |
| Positive control | M=2, s=2, h=0, R=1 | Entry t=1, ordinary positive return. |
| FVI-02 after end | M=2, s=6, h=4, R=5 | Broad phase admits 6<=7; k=3 and t=3>2. Closest squared distance 32>25. Original groups this with negative entry, writes A and returns raw 1. |
| Endpoint control | M=3, s=6, h=4, R=5 | t=3=M, valid boundary root on the closed segment. |

PR #249 already documented the zero-return and past-end branches.
This step demonstrates exact inward-start and no-intersection
witnesses and records separate maintenance issues. The aim is not to
alter historical tangent/moving-away policy silently. No concrete
level, candidate resource size, or released DOS run is asserted.

## 4. Interpret the returned record, not only its label

AI.C:1016–1035 copies hit_pnt/seg. Acceptability is
HIT_NONE or HIT_OBJECT with the actual player slot; the AI does not
test hit_seg for a resolved target or verify target identity for
HIT_NONE. The normalized direction and forward vector then yield
2 if dot > field_of_view - (Overall_agitation << 9), else 1;
other result types yield 0. Equality belongs to 1. A conditional
homing fire path can later consume the distance from Hit_pos
(AI.C:2679–2684). In contrast the robot muzzle validator additionally
requires resolved hit_seg. No general inference about visible pixels,
target position, or firing success follows from AI's visibility label.

FVI.C:1276–1293 can return HIT_NONE with no resolved end segment; the
outer wrapper tries locating the hit point and may retry with radius
zero. Retained type, point, segment, side, side segment, normal,
object index, segment list and visited history are different fields.
Treat each result field by its source and prerequisites. A hit-side
segment is not necessarily the segment containing the hit point.

## 5. Separate historical defects and their scope

| ID | Source finding | DOS tracker |
| --- | --- | --- |
| FVI-01 | FVI.C:676–724,1082–1092: exact entering start contact has zero numeric return, indistinguishable from no hit to consumer. Earlier #249, now exact sight witnesses. | [#34](https://github.com/ixylon88/Descent/issues/34) |
| FVI-02 | FVI.C:682–720: t>M can be wholly outside finite segment but returns raw 1 at start. Earlier #249, now exact counterexample to the inside-sphere comment. | [#35](https://github.com/ixylon88/Descent/issues/35) |
| FVI-03 | FVI.C:530–557,568–616: failed special closest-line solver may not set both parameters; caller ignores result. Prior #248, extended to shared selector. Synthetic rectangular face x=0, y/z in [0,4], start (Q/8,-1 raw,Q), end (Q/8,-1 raw,2Q); inward x mask set at both endpoints for Q/4, center accepted by tolerance, projected start outside edge y=0 parallel to movement. Qualified line solver cross product zero; no execution of indeterminate values or claim of shipped geometry. | [#38](https://github.com/ixylon88/Descent/issues/38) |
| FVI-04 | FVI.C:1166–1212,1228–1260,988–1001: losing recursive wall restores normal and object index but not side/side-segment globals. Supplied distinct contacts A retained, B rejected: point/normal A, side identity B. Actual geometric witness still open. Physics consumes side and normal (PHYSICS.C:780–799,903–918). | [#36](https://github.com/ixylon88/Descent/issues/36) |
| FVI-05 | FVI.C:918–944,988–1001: radius-zero retry can replace point/segment while exporting initial kind and mutable global fields; visited not reset. Earlier #174 noted retained type; here full record lineage tracked. Distinct from existing visited cap issue. Supplied first/retry divergence only; real geometric reachability open. | [#39](https://github.com/ixylon88/Descent/issues/39) |
| FVI-06 | FVI.C:895–908, PHYSICS.C:553–565,728–773: bad-start early return does not write requested count/list; player physics continues to list consumption after debug-only diagnostic. First call may be indeterminate, retry may retain earlier fields. Existing containment repair may mitigate; no actual fault claimed. | [#37](https://github.com/ixylon88/Descent/issues/37) |

All six have separate DOS bug issues for patch15a qualification and
a reciprocal [Win64 FVI audit #178](https://github.com/ixylon88/Descent-Win64/issues/178#issuecomment-8072735335).
Earlier [DOS #7](https://github.com/ixylon88/Descent/issues/7) and
[#33](https://github.com/ixylon88/Descent/issues/33) remain separate.
None are observations of a real DOS crash, nor assertions of a current
Win64 defect. No repair is included in this PR.

## 6. Reproduction and limits

`python3 modern/tools/verify_d1_fvi_visibility_contract.py` runs the
narrow exact axial families and independent closed-segment distance
comparisons, result labels, portal labels and abstract lineage witnesses.
`--source-files PATH` also verifies the eleven exact source blobs and
30 ordered source regions, initialized robot row and selected early
or partial write sets. `--source PATH` additionally checks historical
Git HEAD (not run in this step). The existing generalized C89 and Python
geometry tools remain authoritative for their prior scope.

Python 3.12.16: 4,745 finite checks: 16 exact root, 4,099 controls,
136 start-contact and 389 after-end cases, 2 explicit examples, 45 AI
label, 48 doorway label, 4 robot pair, 3 parallel-edge, 3 provenance
checks. Detached source and standalone modes PASS. The provenance labels
are deliberately abstract supplied records, not reachability proofs;
no historical source execution, DOS/Win64 runtime, private saves,
or local full C89 regression rerun in this step. No production changes,
no new write admission, no comprehensive FVI or engine simulation.

Next: connect a qualified sight trace to the current object identity,
live resources/door state, reconstructed chains and relevant saved
references, distinguishing unknown runtime history from an actually
invalid reference. Keep collision response and render/AI transitions
separate.
