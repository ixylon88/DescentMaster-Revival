# Native radial recipient observer: EXP-02 damage, force and delayed death

## Evidence and fixture

Continue [#324](D1_NATIVE_PROJECTILE_CONTACT_OBSERVER.md) and
[the historical radial exposure audit](D1_RADIAL_EXPLOSION_EXPOSURE.md).
DMR base `4484f2c1aaa0dad86aba86e1a204628923870dbd`; #324 merged,
both public workflows passed. Win64 source
[`8309129d015ae51b42f73cb651f504e14bbfeeee`](https://github.com/ixylon88/Descent-Win64/commit/8309129d015ae51b42f73cb651f504e14bbfeeee)
(#230 fusion checkpoint, identical to dev when checked). Five changed
blobs (CMake and fusion/launcher/checkpoint declarations/implementation),
84 exact blobs, 45 compiled implementations. Explosion, projectile,
robot movement/damage and FVI implementations unchanged from #324.
The [manifest](D1_NATIVE_TICK_EVIDENCE.json) pins the compiled graph.

Data-free Linux execution of the actual portable native source. No
original resources, real DOS/Windows gameplay, checkpoint capture or
restore, production patch or private workflow. Four 38-tick cases, same
initial shield/position/slot layout. Two artificial adjacent rooms,
plane z=20, either ordinary opaque wall or unbound open portal;
not a changing door. Ship centre (0,0,13), collision radius 5,
mass 3, initial shields 100. Robot source slot 0 at (0,0,-1),
type 1, skill difficulty 4, starts a single actual shot in tick 1,
speed 2Q, life 1091, muzzle z=1, launch centre z=1.5, where
Q=65536. Life becomes −1 after debit 1092, before movement.
Radial peak damage and force 12Q, radius 24Q. Case Nonradial
sets radius 0; NoClip retains radius 24Q but sets impact clip −1.
Otherwise radial impact clip 4, muzzle clip 3 and robot death clip 5.
Other recipients start with no AI steering, no gun and
artificial strengths; movable slots have mass 2 and drag Q/16.

### Fixed initial recipients (world units)

| Slot | Robot type | Position (x, y, z) | Shields | Movable | Purpose |
| --- | ---: | --- | ---: | --- | --- |
| 0 | 1 | (0,0,−1) | 100 | yes | source |
| 1 | 1 | (4,0,1.5) | 100 | yes | same type, distinct robot |
| 2 | 2 | (−4,0,1.5) | 100 | yes | durable recipient |
| 3 | 2 | (8,0,1.5) | 8 | no | zero after first |
| 4 | 2 | (−8,0,1.5) | 4 | yes | negative after first |
| 5 | 2 | (18,0,−14.5) | 100 | no | exact quick-distance boundary |
| 6 | 2 | (0,0,22.5) | 100 | no | within range, other room |
| 7 | 2 | (12,0,1.5) | 12 | no | zero after second |

For the axial targets the quick distance equals the axis offset. Slot 5
has largest component 18, middle 16, smallest 0 so quick distance
18+3×16/8=24 exactly (Euclidean distance is not used).
Strict distance gate d<R. For an eligible recipient, in raw integer
arithmetic D(d)=12Q−floor(d·12Q/(24Q)). For the ship d=11.5Q,
D=6.25Q=409600. Its axial force has the same magnitude and
positive z direction, so the velocity increment per invocation is
floor(409600·floor(Q/3)/Q)=136531. Movable axial recipients 2
and 4 have force −10Q and −8Q and mass 2, respectively: velocities
change by −5Q and −4Q per invocation. These are independent
integer/geometry checks, not calling the native damage calculation
as the oracle. The separate ObjectVisible query confirms slot 6's
fixed portal qualification; no claim to instrument interior FVI calls.

## Synchronous observations, before tick completion

The observer copies actual callback values after the native recipient
loop, at each Impact invocation, before the next dispatch. This
distinguishes intermediate exact zero from the subsequent terminal
negative shield value.

| Recipient | Start | After first | After second | Notes |
| --- | ---: | ---: | ---: | --- |
| Player | 100 | 93.75 | 87.5 | same tick both hits, raw velocity 136531 then 273062 |
| Owner 0 | 100 | 100 | 100 | same-type filter |
| Same-type 1 | 100 | 100 | 100 | distinct slot, not just self-protection |
| Durable 2 | 100 | 90 | 80 | vx −5Q then −10Q |
| Robot 3 | 8 | 0 | −8 | killed on second dispatch |
| Robot 4 | 4 | −4 | −4 | killed on first dispatch; vx −4Q then −8Q |
| Boundary 5 | 100 | 100 | 100 | exactly d=R |
| Other room 6, opaque | 100 | 100 | 100 | visibility rejects |
| Other room 6, open | 100 | 98.5 | 97 | actual damage through portal |
| Robot 7 | 12 | 6 | 0 | remains alive at exact zero |

Both real radial callbacks have identical bolt (owner slot 0,
life −1, location raw z=98304, storage slot same), ImpactSurface::None.
The player shield values are 6553600→6144000→5734400. No direct
OnPlayerHit callback occurs; this is radial damage. Ship position
unchanged in the birth tick but velocity already updated. The
closed-wall case observes damage callbacks in order 2,3,4,7 / 2,3,7;
open portal: 2,3,4,6,7 / 2,3,6,7. Slot 4 receives the second push
despite its negative shields, but no second damage callback, no
second death for that slot. Kill totals at the two callback boundaries
are 1 and 2, with no pilot score credited (enemy ownership).
Nonradial expiry: no impact dispatch, shield or robot damage, only
muzzle flash.

### Lethal damage, stored effects and removal differ

Both killed robots still have visible bodies at both synchronous
callbacks and tick 1; tick 14 still not exploding. At tick 15, after
the quarter-second delay including the killing tick, both enter
exploding state and each gets a new death clip with age zero.
At tick 29 both bodies remain visible; at tick 30 they become
non-visible (exploding remains set); the independently coasting
effects remain in storage. Slot 7 remains visible, nonexploding
with exactly zero shields throughout the 38-tick run. The movable
slot 4 has x=−524288 at tick 1, x=−600243 at tick 15 and
x=−630525 at tick 30; death does not immediately freeze/remove
its physical representation.

NoClip: actual radial callbacks still occur twice, with the same
player/robot damage and push, callback order and lethal/retirement
sequence. Only the muzzle effect exists at tick 1 (versus 3 stored
effects with valid impact clip). At tick 15 two death clip entries
are added (3 vs 5 total). All 38 projected endpoints match the
closed-wall case when the ordered effect vector is deliberately
excluded; distinct effect allocations/slot identities are not lost
from the full per-case comparisons. This is native clip suppression,
**not an injected allocation failure or capacity exhaustion**.
In historical FIREBALL.C, the radial loop follows successful
fireball allocation; failure returns before damage/force, whereas
native Impact dispatches logical damage before AddImpact, and
AddImpact skips a negative clip or evicts the oldest entry at its
bounded visual capacity. The allocation-failure contrast was already
identified in the historical exposure audit; actual exhaustion in
either target remains untested. Do not equate suppressed presentation
with failed DOS allocation.

## Historical and native evidence

Historical source revision
[`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1),
five blob IDs checked against local bytes:
FIREBALL.C 8dcc41ebacbeb04e8ae41509917326d725779b84;
COLLIDE.C a1f69c859ffda308c8f0b5a688f857d7c70c600c;
OBJECT.C abecf7abceb472073d56a69375a301185520a731;
LASER.C 4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647;
PHYSICS.C 604b1fbc8448004ef84a8854af2d1d0951a66397.
[FIREBALL.C 147–260](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L147-L260)
shows allocation, type, distance and visibility filters and force
before nonnegative shield gates. [LASER.C 911–920](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L911-L920)
and [OBJECT.C 1988–1996](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1988-L1996)
confirm EXP-02's two dispatch owners. The native witness confirms
concrete double damage and force for eligible recipients, not retail
DOS behavior.
Native [Impact and projectiles](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/d1_laser.cpp#L675-L825),
[Explosion](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/d1_explosion.cpp),
[BlastRobot](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/d1_robot_contact.cpp#L179-L195)
and [AddImpact, RecordKill, DamageRobot, AdvanceRobots](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/d1_robot_hits.cpp#L164-L263).
Existing [DOS #48](https://github.com/ixylon88/Descent/issues/48)
and [Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183)
track EXP-02. Existing historical parent risks
[DOS #45](https://github.com/ixylon88/Descent/issues/45),
[#59](https://github.com/ixylon88/Descent/issues/59) remain distinct;
the fixture uses a live, stable owner, not a null or recycled parent.
No new independent historical defect or production correction.

## Reproduction

[External observer](../../modern/tools/d1_native_tick_observer.cpp)
and [verifier](../../modern/tools/verify_d1_native_tick_observer.py):
```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```
Local Linux x86-64, GCC 14.2.0, optimized C++17 and fail-fast
UBSan. Four cases × 38 ticks: 304 new state, 152 report prefix
comparisons, 24 mutations, four reset controls; 38 cross-case
NoClip comparisons counted separately. All prior test cases rerun.
Cumulative 46276 state / 22958 report prefix comparisons and
131 local mutations per build; prior 2520 geometric sets separate.
Observe actual public tick and callback boundaries, not private
whole-state equality. Callback storage bounded, reads only;
prefixes compare fresh bound and unbound runs including actual
robot motion, shields, awareness/joints, visibility/death, pilot
shields and palette, kills and score, ordered projectile/effect/light
state. No queue consumption or production mutation. W08/W11 and
W02/W03 limited extension. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141)
and above issues stay open. Next: radial effects against pilot
invulnerability/zero/death, actual owner-attribution variants or
bounded effect-capacity behavior, separated from save/restore.
