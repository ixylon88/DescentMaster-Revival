# D1 native ordinary tick: route creation, retention and reacquisition

Continuation of [#321](D1_NATIVE_AI_ALERT_SLOT_OBSERVER.md). This
step reaches actual pursuit path creation and the subsequent ordinary
AI decisions, rather than calling a private planner or testing a
second planning implementation. No production modification.

## Evidence pins and scope

DMR dev at start: merged [#321](https://github.com/ixylon88/DescentMaster-Revival/pull/321),
`9cbd7ead7915c0894aa98928800af405185c77f1` (both public CI runs
successful). Win64 dev still
[2ae0d927d90aabe1115544387496e0088be4687f](https://github.com/ixylon88/Descent-Win64/tree/2ae0d927d90aabe1115544387496e0088be4687f)
(0.0.116 package 34, #227); unchanged
[evidence manifest](D1_NATIVE_TICK_EVIDENCE.json), 83 blobs / 44
implementations. The checkpoint supports moving doors but not active
AI targets or pending alerts. No checkpoint capture/restore here.

Historical source pin [f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1),
exact local Git blobs verified against the pinned file metadata:
MAIN/AI.C `85a092e4844ff0f3ff17405438052a91883ce876`,
MAIN/AIPATH.C `1ebce952cdc89715a76c9d689d4a3dbf346c93cf`.
The historical comparison is static, not evidence of executing the DOS
game or of identical exact controller states.

- [AI.C:3089–3108](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3089-L3108):
  in chase mode, prior sight 2 becoming less than 2 requests a safe
  route of depth 8, conditioned on multiplayer awareness.
- [AI.C:3230–3273](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3230-L3273):
  follow path first; visibility 2 may return to chase, while a blocked
  ordinary normal pursuer may become still and clear the logical
  path reference/length. Station is not that normal-only branch.
- [AIPATH.C:247–446](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L247-L446):
  graph discovery, bounded depth and fallback to last discovered room;
  no-neighbour / empty discovery is the previously documented KI-10.
- [AIPATH.C:192–235](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L192-L235):
  insert an intermediate waypoint on the destination side, at the
  shared-face centre minus one sixteenth of the source-centre offset.
- [AIPATH.C:588–644](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L588-L644):
  target segment, time last seen, cursor, shared pool frontier, direction,
  submode and awareness reset. The historical pool differs structurally
  from Win64 per-robot arrays; KI-06 is not a request to recreate it.

## Four actual native fixtures

Reuse the artificial four-room corridor, ordinary automatic doors
A/B/C, mixed durations (A/C twice B), ABC activation before tick 1.
Centres z=0,40,80,120, portal faces z=20,60,100. One live robot in
slot 0, Normal or Station behavior (station set to its initial room),
non-melee, no guns or animation resources, positive turn time 1s,
max speed zero, field threshold Q/2, radius 2, pilot radius 5. All
positions remain fixed; actual heading can change. Zero translational
speed isolates controller/route state from physical path traversal.
The pilot is alive, uncloaked, no real game assets or rendering.

Route cases: robot room 1, pilot room 2. B blocks sight at tick 331,
but A still permits planning from room 1 to room 0. Room 2 is not
reachable. Isolated cases: robot room 0, pilot room 1. A blocks sight
at tick 361; no eligible neighbour. For both, explicit Contact
through public alert ingress before tick 100, identical between
behaviors; no actual collision. Public door Trigger before tick 352
(B) or 404 (A), after verifying retired Closed, not a private wall
mutation. Common diagnostic door sound clear before tick 330 as before.

Actual [Win64 planner](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_path.cpp#L22-L104)
uses door permission/robot capability, independent pursuit random
stream side ordering, parent vector and explicit start fallback.
For Normal/Station, the blocked ordinary door is not plannable.
Only the start and optionally room 0 are reachable, so no ambiguity
from side shuffle in these fixtures. No RNG state projection or
general branching/shortest-path equivalence established.
[StartPursuitPath / FollowPursuit](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_path.cpp#L141-L199)
create state and notify the public RobotActionObserver, or advance
the cursor on an ordinary following visit. [UpdateRobot](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_ai.cpp#L449-L516)
handles lost visibility, following, acquisition and mode transition.

The external observer counts actual OnPursuitPath callbacks, in
addition to reading public RobotAwareness/RobotMotion. Direct
RobotSight at endpoints is independent of the stored sight class.
The fixture is near enough to visit every tick (slot 0 reset clock 0).
Neither observer nor test assigns modes, route entries or cursor.

## Exact observations

| Case | First sight 2 | Loss / sole path callback | Next tick | Sight 2 again | Direct pursuit again |
| --- | ---: | ---: | --- | ---: | ---: |
| Normal, route | 40 | 331, count 3 cursor 0 | 332 Still, count 0 | 391 | 392 |
| Station, route | 40 | 331, count 3 cursor 0 | 332 Follow, count 3 cursor 1 | 391 | 391 |
| Normal, isolated | 80 | 361, count 1 cursor 0 | 362 Still, count 0 | 483 | 484 |
| Station, isolated | 80 | 361, count 1 cursor 0 | 362 Still, count 0 | 483 | 484 |

In the route case, both types receive exactly one actual plan
callback at loss, and the same three points, direction +1, submode 0:

| Cursor | Room | z (units) | raw z (Q=65536) |
| --- | ---: | ---: | ---: |
| 0 | 1 | 40 | 2621440 |
| 1 | 0 | 18.75 | 1228800 |
| 2 | 0 | 0 | 0 |

All x/y values zero. The portal point is
`20 - (40-20)/16 = 18.75`; it belongs to room 0. This is a
**fallback**, not a path to the player. At loss, mode Follow,
pursuing=true, stimulus reset to None and memory rearmed to 8Q
(524288) even with blocked sight. The last seen position is unchanged.
The next tick decays memory to 523196. In Normal, the logical
route is discarded (count/index zero, Still, pursuing=false)
after the first following step; underlying arrays, direction and
submode have not been zeroed. No physical displacement or
waypoint crossing occurs.

Station maintains the logical route and cursor 1, even after A
also becomes blocked at tick 361. Through 390 both outgoing
edges are blocked. No automatic route replacement in this span.
At 391 B is clear and sight 2, memory renews to 524288, stimulus
Shot, mode Direct, pursuing true; **count 3/cursor 1/contents
remain unchanged through tick 500**, no further plan callback.
A nonempty path is therefore not a sufficient predicate for
active following. In Normal, sight 2 at 391 while Still sets
Contact, then urgency changes to Direct at 392. Both have a
refreshed sight memory, but their states need not be identical.

When isolated, Win64 returns the one-point start path (room 0,
z=0); it does not require discovery of a neighbour. Both
behaviors switch to Still and logically clear the path at 362
without invalid cursor use or an actual movement. On the first
reopened sight at 483 they remain Still, then return to
Direct at 484. Exactly one plan event in each case.

This is a runtime witness for the already known historical
[KI-10 / DOS #19](https://github.com/ixylon88/Descent/issues/19)
comparison: this particular no-neighbour case is structurally
handled in Win64, including its subsequent ordinary follower
step. It does not cover start==goal, arbitrary graphs, depth-limit
fallback, malformed cursors, distant random advances, physical
movement, or historical executable behavior. No new historical defect,
port bug or fix for the other path issues is asserted.

## Continuation and persistence implications

The path owner needs the distinction between no logical path,
active following, and retained-but-inactive path. A path's valid
prefix contains segment, fixed point, cursor, direction and
submode; current pursuit mode, pursuit flag, awareness and memory
belong to the same causal state. Do not select active traversal
from count alone, regenerate a route from current geometry on
load, or infer the DOS pool frontier from nonzero bytes. The
station example has a previously planned edge that is now
closed but remains a valid retained logical route. Whether
inactive entries (or entirely inactive suffix slots) can be
omitted in a logical differential format requires a future
consumer/restore equivalence proof; the conservative observer
compares full arrays. No format decision or production change.

## Reproduction and limits

[Observer](../../modern/tools/d1_native_tick_observer.cpp),
[compiler verifier](../../modern/tools/verify_d1_native_tick_observer.py),
same supplied pinned Win64 tree:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Four cases × 500 endpoints, independent bound and unbound fresh
prefixes at every tick (4,000 state / 2,000 report comparisons),
repeat reads, one planner callback per full case and matching
bound-prefix callback count, four reset epochs; no unrelated
action callbacks (movement notification is not counted).
Oracle: explicit portal histories, expected unique reachable
prefix, closed-form point coordinates, clock, mode and cursor
intervals. Six local comparator mutations (count, waypoint,
segment, direction, cursor, pursuit mode). Initial exploratory
run selected anchors; final assertions use fixed expected
intervals and compare every endpoint. Local Linux x86-64, GCC
14.2.0, C++17 -O2 and fail-fast UBSan; both native builds passed
with byte-identical stdout. The check-only manifest verification
passed and all earlier observer cases were rerun in both builds.
The German SVG was rasterized with Inkscape and visually checked.
Cumulative per build: 43,932 state / 21,786 report comparisons,
87 mutations; previous separate 2,520 geometric query sets.

W11 actual ordinary AI path/visibility decision coverage extended.
W09 door timing, W02/W03 projected read/tick coverage retained.
No family closed, real physical contact, translational path
traversal, shots, retail DOS/Windows gameplay, render observation,
capture/restore or private workflow. Follow-ups:
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156),
[#177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[DOS #19](https://github.com/ixylon88/Descent/issues/19).
Next: actual firing/shot creation with accepted and blocked
visibility/muzzle, then projectile advancement and consequences;
physical route traversal, path replacement and random/distant
branches remain separate open witnesses.
