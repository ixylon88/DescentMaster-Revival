# D1 Registered: robot behavior, movement modes and path boundary states

Research continuation of [#269](https://github.com/ixylon88/DescentMaster-Revival/pull/269)
and [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54), PR #270.
Pinned historical source: `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
Read-only analysis; no engine patch, validator change or write authorization.

## Three different classifications

[AI state transitions](D1_ROBOT_STATE_TRANSITIONS.md) described AIS
(current/goal animation-controller labels). The higher-level
behavior AIB is a persistent byte, the dynamic movement mode AIM
another byte, stored in the packed object at +158 and in its
ai_local record at +3, respectively. Neither determines the other
after initialization. AISTRUCT.H:135–175, 195–248 defines their
distinct domains.

| Behavior (hex) | Initial movement mode (decimal) |
|---|---|
| 80 STILL | 0 STILL |
| 81 NORMAL | 3 CHASE_OBJECT |
| 82 HIDE | 5 HIDE |
| 83 RUN_FROM | 4 RUN_FROM_OBJECT |
| 84 FOLLOW_PATH | 2 FOLLOW_PATH |
| 85 STATION | 0 STILL |

Eight declared AIM values include 1 WANDER and 6 FOLLOW_PATH_2.
Neither has a dedicated case in the main movement switch; both
fall through to CHASE_OBJECT if that default is reached, and
FOLLOW_PATH_2 is a debug trap in retry handling. The other six
have active dispatcher cases, including 7 OPEN_DOOR. The fallback
does not run CHASE_OBJECT's case in the same switch visit.

![Behavior/initial mode distinction and hit-handler mismatch](../research/figures/d1-robot-mode-layers.svg)

Initialization map: [AI.C:584–599](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L584-L599).
The init routine translates explicit behavior argument zero to
NORMAL, then initializes mode to STILL and maps any explicit
non-minus-one behavior. Argument −1 instead preserves valid
behavior or repairs an invalid existing behavior to NORMAL,
but **always resets the mode to STILL**. The header comment
about leaving mode unchanged is stale. No ordinary caller
with −1 was established in this increment. Later frame
normalization similarly repairs an invalid behavior byte to
NORMAL without remapping mode (AI.C:2766–2770). Initial labels
are C=REST and G=SRCH, both awareness values zero.
For explicit HIDE, FOLLOW_PATH, STATION or RUN_FROM, the
hide/goal segments are initialized and allocation set to
hide_index=−1, cursor=0; not a promise of an existing path.
[AI.C:609–676](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L609-L676).

## Movement mode writes and their order

Example selected phase order, before the later AIS lookup:

- Agitation >70, distance <200Q, eligible behavior (not STILL
  or RUN_FROM), single-player, two random tests: call player
  path builder with depth 4+agitation/8+difficulty, return
  before awareness aging (AI.C:2817–2828).
- Physics retries feed the AI on the next visit. Nonzero retry
  count in single-player adds into consecutive_retries, clears
  retry count; >3 invokes mode-dependent recovery and clears
  the accumulator. Other visits halve consecutive_retries.
  CHASE requests player path; STILL may resume (not STILL or
  STATION behavior); FOLLOW_PATH resumes; RUN_FROM centers,
  zeroes velocity and builds random path then restores flee mode;
  HIDE centers and zeroes velocity, requests player path if
  agitation >50−4*difficulty, random five-segment path otherwise.
  OPEN_DOOR requests a door path. The inner multiplayer test
  of the FOLLOW_PATH retry case cannot be true because the
  enclosing block excludes GM_MULTI. The bounded statement
  here does not model signed byte overflow for retry counts.
- Single-player materializer interior calls the follower with
  supplied visibility 1, then returns (before aging; source
  explicitly acknowledges visibility can be artificial).
- After aging (#269), A>=3 sets mode CHASE_OBJECT for
  NORMAL/HIDE/STATION behavior, except brain; does not change
  their behavior. Later distance time slice may return.
  [AI.C:2830–2955](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2830-L2955).
- Brain pre-dispatch special: in player's segment move away
  (subject to authority); elsewhere non-STILL brain checks
  openable door, sets OPEN_DOOR and GOALSIDE, otherwise requests
  a door path if not already FOLLOW_PATH. STILL brain seeing
  player requests door path. The same movement switch is entered
  afterward if no early return. OPEN_DOOR moves toward chosen
  side; debug assertion expects brain id.
  [AI.C:3050–3088,3362–3382](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3050-L3088).
- Actual firing dispatcher reached inner branch can select
  CHASE from STILL/FOLLOW_PATH for NORMAL/HIDE/STATION, without
  requiring a successfully allocated shot (e.g. zero gun point);
  prior authority/contact returns still matter (AI.C:2635–2677).

![Selected movement-mode transitions](../research/figures/d1-robot-mode-transitions.svg)

Here Q=65536, V=visibility (0 obstructed, 1 outside field of
view but line clear, 2 visible), d=supplied raw fixed distance.
Mode selection is conditional on actual execution reaching it.

| Selected case | Rule |
|---|---|
| CHASE, previous V=2 and now V<2 | Request player path depth 8, authority permitting. Falls through to later tests in this case, not an immediate switch redispatch. |
| CHASE, otherwise V=0 and d>80Q, single-player | Station returns toward hide segment (depth 15); others request random path depth 5, then break. |
| CHASE, reached elapsed time >8Q since time_player_seen | In multiplayer, V=0 and d>70Q selects STILL and returns; otherwise request player path depth 10 if permitted. |
| CHASE, timeout not reached, C and G both not REST | Relative movement (approach/retreat/circle or evasion), then firing request. BOTH must be non-REST. |
| FOLLOW_PATH, after helper, V=2 | If not patrol/run-from behavior, not brain, and attack_type=0, set CHASE. Applies even if helper changed mode. |
| FOLLOW_PATH, after helper, V=0 | If NORMAL and mode still FOLLOW_PATH, set STILL, hide_index=−1 and path_length=0. |
| HIDE | Follow path subject to authority, select LOCK except G=FLIN and C≠FLIN. |
| RUN_FROM | Follow path (single-player or any visibility in multiplayer with authority), select LOCK with same exception; separate proximity-mine request at N<=0 and V≠0, resets N to 5Q. |
| STILL | Near guard d < (120+20*difficulty)Q or A>=3. Can turn and request fire; sighted attack_type=1 **changes behavior** to NORMAL and requests relative movement, without directly changing mode. Other attack type requests evasion-only movement. Unseen station away from home, d>80Q, single-player, can request station path. |
| OPEN_DOOR | Move/turn toward selected side; requires authority. |

In FOLLOW_PATH the station endpoint test reduces multiplayer
authority threshold from 65 to 64 if final segment equals
hide_segment; MODEM/SERIAL with V=0 and d>70Q can stop early.
FOLLOW_PATH and RUN_FROM/HIDE may set G=LOCK after the follower,
so mode and pose are not synchronized. Full CHASE movement
mathematics, random draws, waypoint FVI and multiplayer
authority/sends are not simulated here. Source:
[AI.C:3088–3382](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3088-L3382).
The path builders refresh time_player_seen (even before a path
attempt), so the later timeout input need not be the age at
frame entry. The chase test supplies age at that later point.

## A path request is not just a mode change

On ordinary reached completion (not pool exhaustion or a
missing goal), player and station builders set mode FOLLOW_PATH,
direction +1, cursor 0 and awareness type 0 **without clearing
the awareness timer**. Both set time_player_seen to GameTime;
player sets goal_segment and SUBMODE=GOHIDE, station uses
hide_segment and leaves SUBMODE unchanged. Random-segment
builder writes FOLLOW_PATH and SUBMODE=−1, direction +1,
cursor 0, without these awareness/time writes. Callers restoring
flee mode after this helper are not redundant. The generic
create_path with valid goal sets SUBMODE=HIDING and direction +1
but leaves mode as is. With no goal it calls random path builder
depth 3. The door path helper simply delegates to random path
construction; no door-reaching guarantee.
[AIPATH.C:547–740](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L547-L740).

The station return target is not immutable: attempt_to_resume_path
with STATION behavior and rand()>8192 sets hide_segment to the
current segment and mode STILL, then still tries to step backward
on the old path or request a new station path if outside it.
[AIPATH.C:1256–1291](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L1256-L1291).
This does not guarantee that the final mode remains STILL.


On follower entry, missing index or zero length requests path;
flee restores its mode. If path length <2, flee requests
depth 7 (avoid player segment unless shared), other modes
become STILL; then return. With valid path and HIDE behavior
plus SUBMODE=HIDING, return before movement. Far branch
d>200Q single-player advances by quantized jumps; if mode
is HIDE it sets STILL even if no jump occurred, despite the
comment implying it waits until arriving (AIPATH.C:847–912).
This branch precedes ordinary flee processing.

**Refinement of #269:** a visible fleeing robot can first
promote A=0 to 4, but the normal reached path follower then
writes **A=1 and T=Q** when V≠0, even if a different strong
awareness was present. A short-path, far-path, hidden-submode,
or skipped follower can bypass this write. Thus the earlier
isolated A=4 → FLIN table witness is valid only if A=4 actually
survives to the table; it is not the normal complete flee-visit
prediction. With V=0 and A=0 in the ordinary branch, velocity
is scaled by max(Q−F/2,Q/2) and the follower returns.
Otherwise it checks path entries from the current cursor up
to the end, irrespective of PATH_DIR; when player segment
occurs, it requests a replacement path and restores flee mode.
[AIPATH.C:918–950](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L918-L950).

### Station and patrol endpoint handling

In the ordinary near-goal loop, the raw cursor advances by
direction if distance to waypoint <2*fixmul(speed,F)+2Q.
If it passes either endpoint, the ordered cases are:

1. Mode HIDE: set STILL, return (cursor already advanced).
2. STATION behavior: request path to station; if resulting
   last segment does not match hide_segment, set STILL; return.
3. Mode FOLLOW_PATH and behavior not FOLLOW_PATH: request
   player path depth 10.
4. Mode RUN_FROM: random avoidance path depth 7, restore flee.
5. Remaining case (e.g. ordinary patrol): try opposite endpoint
   using FVI. Any returned fate other than HIT_WALL selects that
   endpoint with unchanged direction; HIT_WALL reverses direction
   but **does not restore cursor to the endpoint**. Break loop.
   A surviving old goal point is subsequently used for velocity.
[AIPATH.C:963–1051](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L963-L1051).

![Patrol boundary and next visit](../research/figures/d1-robot-path-end.svg)

At length L>=2, forward from L−1 yields cursor L and reverse
from 0 yields −1. A wall reversal leaves (L,−1) or (−1,+1).
This is a **source-proven transient out-of-owner-span value**,
not a valid array index. The subsequent visit reads
Point_segs[hide_index+cur_path_index] at lines 878–879 **before**
the clamp/replacement at 952–959; even though the path range itself
is allocated, those reads can refer to adjacent/unowned capacity
or outside the entire pool (e.g. hide_index=0, cursor=−1).
The ordinary HIDE end branch also advances before returning,
without cursor restoration. Far jump helper uses a different
clamp/reversal rule at 783–801; do not infer identical behavior.
The writer dumps the object records (STATE.C:709–712); the
source can leave these out-of-range values at a return boundary.
No actual historical saved instance or full reload verified.

**Validation consequence:** existing C89 validator rejects an
allocated path cursor >= length, including signed −1 encoding.
The model and compiled endpoint fragment demonstrate a potential
original-engine-generated rejection, not a basis for accepting
unsafe array reads or relaxing the gate. Retain the current
conservative check. Investigate actual snapshot/reload witnesses,
mode/branch-specific path ownership and read-before-clamp in
the next increment. Do not repair a save by silently clamping.

## Defect: wrong enum in the direct hit handler

[AI.C:1791–1806](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1791-L1806):
the switch expression is the **behavior** byte but its two case
labels are AIM_HIDE=5 and AIM_STILL=0. All six legitimate values
are 128–133; neither case can ever match them. Specifically the
intended hide-submode reset and still-to-chase direct writes are
dead for legitimate behavior, regardless of current mode.
The routine is called by local player/robot contact and local
player-weapon collision (COLLIDE.C:1052–1057,1308–1314);
global awareness transport remains a different mechanism, so
this does NOT imply robots never react to hits. Whether a future
optional correction should switch on mode or use AIB constants
would have different semantics; no choice is made here.

Compiled extracted original handler against isolated minimal stubs
with all 256 behavior bytes, 8 mode values, three submodes, five
event values and CT_AI/non-AI: 61,440 calls; all 1,440 valid-behavior
cases unchanged, actual changes confined to invalid behavior 0/5
(74 changes in enumerated cases, excluding idempotent writes).
This is a demonstrated enum-domain defect, not merely misleading
commentary. The initialization stale comment, inner unreachable
multiplayer test and far HIDE comment are separate findings.

## Reproduction and limits

The [explicit historical defect classification](D1_PATH_CURSOR_LIFECYCLE.md#explicit-historical-defect-classification-prs-270271)
in PR #271 groups the direct-hit enum mismatch (KI-01) and cursor
invariant defect (KI-02) with the subsequent read-order, stale-distance,
station endpoint and persistence findings (KI-03–06). The associated
[Descent-Win64 issue #156](https://github.com/ixylon88/Descent-Win64/issues/156)
is an audit request, not an observed port failure. Historical comments,
unused mode labels and endpoint asymmetry are not interchangeable with
confirmed runtime defects.

[Tool instructions](../../modern/tools/README.md#d1-robot-behavior-and-movement-modes).
Seven pinned source blobs, working-file IDs; compiled extracted
mapper/init/hit/endpoint/flee fragments in temporary C89 stubs with
UBSan. Additional bounded predicates for reached mode phases.
Optional differential execution against existing C89 validator:
256 behavior encodings, 3072 local mode active/inactive cases,
116 path-cursor records. All 48 declared behavior/mode pairs are
accepted by today's domain checks, not a proof of runtime
reachability. No actual historical 3D geometry, AI simulation,
path search, RNG, collision, original save, load or port run.
