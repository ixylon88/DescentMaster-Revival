# D1 Registered: path construction, door policy and physics retries

[PR #275](https://github.com/ixylon88/DescentMaster-Revival/pull/275)
continues the [movement modes](D1_ROBOT_MOVEMENT_MODES.md),
[cursor lifecycle](D1_PATH_CURSOR_LIFECYCLE.md) and
[far jump](D1_ROBOT_FAR_JUMPS.md) research of #54.
Historical source revision f6fb1c30a06725b403dfa7db4b251ecea1c3efc1.
Read-only research, not a validator or port modification.

## Segment-graph construction

[AIPATH.C:169–186,247–446](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L247-L446).
Each segment has six child slots; -1 is no child, -2 external.
Assume valid reciprocal level connectivity, bounded segment IDs
and pool space. The builder marks the start visited and uses a
FIFO discovery queue of parent/child pairs with hop depths.
A valid directed traversal is permitted by WID_FLY_FLAG **or**
ai_door_is_openable. There is no geometric edge-distance cost,
robot radius test or FVI here. It chooses minimum-hop parents
on discovery, not necessarily a route to the requested target.
It backtracks through parent edges, then reverses the list.
The first point is the start segment center, not the current
object position. At queue exhaustion with a nonempty queue
the **last discovered segment** replaces an unreachable
target; it need not be closest in space or even toward the
desired target.

- max_depth=-1 means MAX_PATH_LENGTH=30, not unlimited.
  Depth is edge count; successful d-edge path gives d+1 points.
- end_seg=-2 is the search-without-a-specific-target sentinel,
  not a valid waypoint. It is distinct from the external child.
- Avoid segment is premarked visited unless it equals start or
  requested target. For a robot with AIB_RUN_FROM, randomization
  is forced and avoidance overwritten with ConsoleObject->segnum.
- One permutation of six side indexes is generated (six draws)
  and reused at **every** expanded segment of that construction.
  This changes discovery order, not the edge cost.

The shuffle swaps position i with independently selected
j=floor(6r/32768) in [0,5] for each i=0..5, assuming the
historical 15-bit RNG domain (GAME.C:2161–2166). This is not
Fisher–Yates. A weighted enumeration of all 6^6 index sequences
uses bucket sizes ceil((j+1)*32768/6)-ceil(j*32768/6).
All 720 permutations are reachable, but assuming independent
uniform draws their probabilities range from 0.0685871% to
0.3407914% (equal would be 0.1388889%); identity 0.1628944%.
Exact min/max weights 849067263362854266156160 and
4218793131256430005429067 divided by 32768^6.
This is a distribution property, not evidence that uniform
shuffling was a design requirement or that an actual CRT has
independent uniform draws.

## KI-10, KI-11 and KI-12: distinct historical defects

| ID | Classification | Reached condition and consequence |
|---|---|---|
| KI-10 | Empty queue / unsafe read | start==end skips expansion then reads seg_queue[--qtail] at -1; no admissible discovery from start reads seg_queue[qtail-1] at -1 on exhaustion. The apparent negative-index guard is after the first read. |
| KI-11 | Missing wall sentinel guard | ai_door_is_openable's ConsoleObject branch indexes Walls[wall_num] without checking -1. A solid side with no wall record (or an external side) can reach it because WID_FLY_FLAG is false. Direct and complete search witnesses are isolated; documented player path creator and callers are EDITOR-only (AIPATH.C:1299–1591, GAME.C:3918–3922,3960–3963), not a proven retail robot crash. |
| KI-12 | Requested target overwritten by depth fallback | On discovering a child at the maximum hop depth, end_seg is replaced **even if the requested goal was already discovered at smaller depth**. The goto goes to the bottom of the while loop, re-entering expansion at the same cur_seg, not immediately ending the search. Later discoveries at the limit can replace the goal again. |

KI-12 witness: reciprocal edges 0–1, 0–2, 1–3, side
order from 0 is 1 then 2, request segment 2. At limit 2,
queue already contains 2 when 1 discovers 3; result is
0–1–3, success code 0. At limit 3, 0–2 is returned.
Even with a reachable goal within the supplied budget,
successful return need not mean goal attainment. Distinguish
this logic mismatch from an intentional partial result for an
unreachable or depth-exceeding target. No author-intent or
current Win64 defect claim.

![Depth fallback can override a queued target](../research/figures/d1-path-depth-fallback.svg)

## Safety points and allocation

[AIPATH.C:192–217,389–413](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L192-L217).
For previous segment center A and shared side center C,
the inserted point P=C-trunc((A-C)/16) componentwise in
signed raw values. In ideal real arithmetic this equals
C+(C-A)/16, slightly beyond the side away from A.
It is labelled with the destination segment. For d edges
the safe list has 2d+1 points, with duplicate segment
labels at the inserted point and destination center.
See #195 for actual reconstruction evidence; the current
test uses synthetic center coordinates. No swept sphere
check or guarantee P lies in arbitrary valid geometry.
For no reciprocal side the release fallback uses side 0;
the tested graphs are reciprocal.

At this late stage, after writing n=d+1 base records,
the capacity test is offset+2n+2>2500, not simply the final
length 2n-1. Equality is allowed; if the test fails the
function calls ai_reset_all_paths and returns -1, rather
than the loosely described "unsafe path" success. It does
not preflight the base writes. The player/station/generic
wrappers at AIPATH.C:547–693 ignore the function's status;
they assign cursor and span and check reserve afterwards.
The random-length wrapper 698–734 handles -1 by decreasing
depth and retrying with avoid=-1, but RUN_FROM overrides
avoidance again within the builder. The wrapper's loop
does not make the empty-queue UB safe. No new wrapper
runtime/allocator simulation here; lifetime concerns from
KI-05/06 remain independent. create_n_segment_path_to_door
(737–740) is only a call to create_n_segment_path, not a
search for a door endpoint.

![Path centers and inserted transition waypoint](../research/figures/d1-path-safety-points.svg)

## Door logic: passability, planning permission, activation

[WALL.H:111–161,211](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L111-L161),
[WALL.C:203–260](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L203-L260),
[AI.C:1983–2034](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1983-L2034),
[COLLIDE.C:479–492](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L479-L492).

Three distinct questions:

| Door/link (valid child) | Already flyable | Extra robot planning permission | Robot collision opens currently closed door |
|---|---|---|---|
| No wall / WALL_OPEN | Yes | Not needed | No |
| Illusion / blasted blastable | Yes | Not needed | No |
| Door with WALL_DOOR_OPENED bit | Yes | Not needed | Only with eligible robot and CLOSED state |
| Door without opened bit, unlocked, KEY_NONE (exact 1) | No | Brain (ID 7) or RUN_FROM | Same roles, only state CLOSED |
| Door without opened bit, locked or key required | No | No | No |
| Intact blastable or transparent solid wall (normal flags) | No | No | No |

The table describes ordinary consistent wall states; the actual
macro tests child sentinels first and the classifier checks
WALL_OPEN, ILLUSION, BLASTABLE, then the OPENED bit (including
on inconsistent non-door records), then OPENING and rendering
transparency. Visibility is not flyability. The planning helper
does not test the door's animation state; collision activation
also requires exact CLOSED, not OPENING/WAITING/CLOSING.
It invokes wall_open_door, not immediate traversal. No check
for possessing a key: key enum must equal KEY_NONE; a zero or
combined key mask is not equivalent. ConsoleObject's historical
planning exception accepts any WALL_DOOR without key/lock
checks, subject to KI-11 above. The local scan is independent
of the role, returns the first eligible side in 0..5, requires
CLOSED, and is used by the brain's special dispatch.
AI.C:3051–3082,3362–3375: brain selects local door/GOALSIDE
or random path, and steers toward the side center in OPEN_DOOR
mode; actual opening is via eligible robot wall collision.
Full door animation and special brain behavior are separate.

## Physics feedback and reached retry clock

[PHYSICS.C:687–710,749–756,1018–1025](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L1018-L1025)
increments count for nonzero displacement before a retry cap
(nonplayer stops at >3; player >8), subtracts a count for
proximity-weapon collisions, and if CT_AI and count>0 writes
retry_count=count-1. It is an assignment, not accumulation.
If count=0 the previous value is retained. The movement dispatch
(OBJECT.C:1943–1949,1998–2003) orders AI before its physics
for a surviving moving object.

[AI.C:2835–2887](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2835-L2887)
consumes nonzero R in a reached single-player branch:
C'=C+R, R'=0; if C'>3 dispatch recovery and reset C'=0.
Otherwise (zero R or GM_MULTI mask 38) halve C using integer
division, leaving R untouched. The nested multiplayer branch
in FOLLOW_PATH is unreachable as noted in #270.
The retry gate is **before** the distance-based visit slice
in #274 and before the materializer return; earlier returns
(e.g. SKIP_AI_COUNT or agitation path creation) can bypass it.
It is a reached-call clock, neither render FPS nor the
later sliced follower cadence. Starting at C=3 with no new
retries, C goes 3→1→0 in two reached visits. Under a synthetic
one-visit-per-tick schedule, that is 2/30, 2/60 or 2/120 s
(approximately 66.7, 33.3, 16.7 ms); not a measured game
decay rate. Keep this dependence distinct from far jumps.
Both fields are signed bytes; the proof uses ordinary R,C
0..3, not overflow or arbitrary restored signed values.

Dispatch details: CHASE player path 4+agitation/8+difficulty;
STILL resume except STILL/STATION behavior; FOLLOW_PATH
resume; RUN_FROM center, zero velocity, random depth 5 and
restore mode; HIDE same center/zero, if agitation>50-4*difficulty
player path 4+agitation/8, else random depth 5; OPEN_DOOR
random door-wrapper depth 5; other release modes no action.

[AIPATH.C:1256–1293](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L1256-L1293):
attempt_to_resume_path for station behavior draws once; r>8192
sets hide_segment to current segment, mode STILL **before**
the cursor recovery. With uniform 15-bit draws exactly
24575/32768 (~74.997%) qualify. Next i'=i-PATH_DIR if in span;
otherwise move toward center and request station path depth 15
even for nonstation behavior. A later successful station builder
can change mode again; no promise that STILL or old home remains.
Cursor test and call trace verified, geometry/replan effects stubs.

## Snapshot/port implications and evidence

A saved route describes a past construction, not a proof of
current route optimality, current doors being passable, target
attainment or a fixed historical station. Keep topology,
bounded ownership/cursor and resource constraints separate
from mutable door state, randomized graph order and recovery
history. Do not reject a path just because a door has closed
since construction. Do not accept corrupt wall/child indexes
or derive RNG history from a snapshot. No new edit gate.

[Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156)
is the historical-defect audit, [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
the separate cadence audit. Preserve defined original behavior
where supported; avoiding out-of-bounds access is a safety
requirement, behavior-changing route/clock policy is an
explicit separate decision. No assertion of current port bugs.

[Tool instructions](../../modern/tools/README.md#d1-path-construction-and-door-policy).
15 pinned blobs; Python 3.12.16 and GCC 14.2.0, strict C89,
release branches and UBSan/bounds. 207,360 wall predicate
cases (including synthetic inconsistent states), 96 integrated
path/door cases and first-side witness; 46,656 shuffle traces,
36 upper bucket edges; 5,932 seeded reciprocal graphs and seven
explicit depth/pool witnesses (68 empty queues excluded);
115,200 bounded retry dispatch cases, 40 feedback cases,
96 resume boundaries and 32,768 station draws; four isolated
expected sanitizer failures. Compiled original fragments
with synthetic struct subsets, midpoint/center/transparency,
move, reset and replan stubs; independent Python oracle and
weighted index enumeration. No original CRT, actual map
geometry, full physics or controller, real saves or gameplay
execution; no production code/validator changes.
