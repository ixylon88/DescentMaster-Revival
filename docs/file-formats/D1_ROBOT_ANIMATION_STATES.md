# D1 Registered: joint animation, completion latches and cloak timing

Follow-up to [#267](https://github.com/ixylon88/DescentMaster-Revival/pull/267)
and [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
Published Registered D1 source pin
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. Read-only source
analysis and bounded, synthetic controller witnesses. No game,
resource rows, renderer, full AI frames or actual saves executed.
No production validation, editor write policy or port change.

## Pinned evidence

| Source | Relevant lines |
|---|---|
| [AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C) | 311–317 scales/pose translation; 668–671 cloak init; 1039–1166 target setup/completion; 1173–1234 joint step; 2638–2684 firing branches; 2721–2731 early skip; 2780–2814 timer/flag/gun selection; 2958–2973 animation distance; 3423–3435 goal/forced state; 3771–3811 save/restore |
| [ROBOT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.C#L218-L317) | Animation-row access, group construction (274–317); 169–214 earlier gun transform |
| [ROBOT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.H#L109-L131) | Eight possible guns, five pose states, cloak types 0/1/2; 175 animation row table |
| [AISTRUCT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L162-L247) | AI state domains, static controller flags, local target/rate/state arrays |
| [OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L661-L669) | Nonzero robot cloak flag selects cloaked renderer |
| POLYOBJ.H, OBJECT.H, STATE.C, VECMAT.H, FIX.H, FIX.INC | Ten submodels; current angles in object; object and AI serialization; signed 16-bit angles and signed fixed multiply |

The witness verifies 11 exact source blobs and working file hashes.
It assumes bounded valid indices, rooted synthetic hierarchies,
the historical signed 16-bit wrapping interpretation and
representable 32-bit intermediates. It does not evaluate arbitrary
or corrupt robot data or compiler-specific behavior of malformed
states.

## Pose ownership and logical labels

Each non-root submodel belongs by default to the body/remainder
group n (n = gun count). The resource construction helper walks
each gun's submodel and its ancestors up to root (exclusive).
The later gun index wins on a shared ancestor. For a synthetic
tree with parent indices (0,0,1,1,0) and gun submodels (2,3),
owners are (−1,1,0,1,2). The root is not part of any animation
group. These are construction rules from ROBOT.C; actual loaded
joint lists are supplied resources, not reconstructed from a
save. See the existing saved-model joint-compatibility check
in [Registered validation, PR #110](D1_REGISTERED_VALIDATION.md#saved-active-robot-model-joint-compatibility-pr-110).

A separate AI/controller goal state selects one resource pose
for **all** gun groups and remainder, explicitly translated by
the source table (AI.C:317, 1060–1061):

| AI goal | Pose row |
|---|---|
| NONE, REST, ERR | REST |
| SEARCH, LOCK | ALERT |
| FLINCH | FLINCH |
| FIRE | FIRE |
| RECOIL | RECOIL |

The per-group goal_state labels do not select separate pose rows
in this routine; a comment calls the global selection a hack.
The source returns 0 immediately when the robot has no guns;
with nonzero guns it returns 1 even if every joint already
matches. Thus object_animates does not mean that a joint actually
changed its angle this visit.

The setup phase compares each current component against the
requested pose. When different, it writes a target and a rate.
A single at_goal latch is initialized true; **only a mismatch
in gun group zero clears it**. Each subsequent group sees that
same latch, including the remainder group. If true, achieved_state
for that group becomes its local goal_state; local RECOIL then
changes to FIRE, local FLINCH to LOCK. The global CURRENT_STATE
takes GOAL_STATE if the latch remains true.

Hence a synthetic two-gun case [group 0 matches, group 1 and
body have pending angles] reports the three local labels and
global state attained before motion of the pending joints.
If group 0 is pending, no group label is updated by this
phase, even if all other groups already match. An empty group
zero also leaves the latch true. This is a **state/pose
inconsistency** if the labels are interpreted as physical
completion. The code explicitly restricts the latch to gun zero;
its intentional legacy shortcut versus unintended whole-robot
completion semantics is not settled by source inspection alone.

![Joint ownership and shared completion latch](../research/figures/d1-robot-animation-states.svg)

## Signed angle controller and quantization

Use Q=65536 angle units per full turn (16-bit ring), signed
representatives −32768..32767. All three components p,b,h
use the same rule independently. For a requested component g
and current c, setup chooses the shorter direction using the
signed raw subtraction d=g−c, storing the target g and signed
scaled rate v. The two exact half-turn cases d=±32768 both
select the negative direction in setup. During stepping,
the residual representation differs at the ties: +32768
becomes −32768, −32768 becomes +32768. Magnitudes are equal;
movement uses the **stored** rate sign rather than the
residual sign. Root 0 is skipped by ai_frame_animation.

The base rate in raw angle units per second is Q/16=4096
(22.5 degrees/s). Resource attack type nonzero uses scale 24
for every pose; otherwise FLINCH and RECOIL use scale 4,
all others 1 (the two globals' initial values, no debug
modifications). The stored rate has been divided by 16,
so its magnitude is 256, 1024 or 6144.

With raw FrameTime F, the original signed product uses the
high/truncated-low 16 bits (arithmetic floor for signed
products, FIX.H:108–110). The angle increment is

    u = 16 * floor(v F / Q).

This is not equivalent to multiplying the unscaled rate;
rounding precedes rescaling. If the residual is nonzero,
add u in the 16-bit ring, snapping to the stored goal if
the absolute residual is strictly smaller than |u|.
Exact equality lands at the goal without the snap assignment.

At F=1092 (nominal 60 Hz), ordinary positive and negative
rates +256 and −256 produce +64 and −80 raw angle units per
visit. With constant F and a fixed synthetic target ±90°
from zero, no new state changes, the positive direction
and negative direction therefore take different times:

| Nominal visit Hz | F | Raw step + / − | Visits + / − | Elapsed seconds + / − |
|---:|---:|---:|---:|---:|
| 30 | 2184 | 128 / −144 | 128 / 114 | 4.265625 / 3.799072 |
| 60 | 1092 | 64 / −80 | 256 / 205 | 4.265625 / 3.415833 |
| 120 | 546 | 32 / −48 | 512 / 342 | 4.265625 / 2.849304 |
| 150 | 436 | 16 / −32 | 1024 / 512 | 6.812500 / 3.406250 |

These are deterministic single-joint, constant-F model results,
not measured render FPS or actual motion of a named robot.
Classify the direction/rate dependence as a **signed quantization
artifact**, not a proven deliberate difficulty setting or an
overflow. Do not silently symmetrize it in validation.

![Signed angular step and stale target witness](../research/figures/d1-robot-animation-quantization.svg)

## Equal pose component does not refresh its controller

When c equals the newly requested g, setup leaves the old
stored target and rate untouched. A changed requested row can
therefore coincide with the current angle but differ from the
old stored target. In a bounded synthetic sequence at F=1092:
start c=0, old target=8192, rate=+256. A step reaches c=64.
Change the desired row to 64. Setup sees equality and leaves
(8192,+256); the following step moves to 128, **away from the
newly requested pose**. At the next setup the mismatch updates
the stored target to 64 and rate to −256; the step snaps to 64.
This is a stale-controller hazard relative to the requested row,
not a documented instance in a particular DOS robot. The source
condition can mark the group goal attained before that step.

## Animation distance, phase order and fire clock

The normal near-animation phase requires quick believed
distance strictly below 100Q; at exactly 100Q the far branch
copies global GOAL_STATE to CURRENT_STATE and marks
object_animates false without moving joints or assigning local
completion labels. Near with zero guns returns false without
that far-branch copy. Debug/test and earlier-return paths are
separate. Initial muzzle position is computed earlier in the
visit (2806–2814), before this animation setup and step (2963–2973);
the later reached dispatcher receives that stored point, while
the object's pose may already have advanced. Not a recomputation
of the gun origin after every angle change. This is phase-order
evidence, not a measured weapon-origin discrepancy.

The later FIRE global-goal loop sets per-gun labels (not the
remainder label) and the strict N<0 test can force CURRENT_STATE
to FIRE independent of the joints. The full-visibility firing
branch does not test the achieved FIRE label; the homing
alternative tests it only if object_animates. See the earlier
[firing-clock study](D1_ROBOT_FIRE_CLOCK.md). A reached state
label is not proof of a physical pose or produced shot.

## Cloak type 2: comment/condition contradiction

Robot type 2 is named RI_CLOAKED_EXCEPT_FIRING. Initialization
makes only type 1 cloaked by default (668–671). But on the
reached phase just after the relative fire countdown, AI.C
2787–2791 sets the type-2 flag to 1 precisely when N<Q/2,
else 0. OBJECT.C 663–669 verifies that nonzero selects the
cloaked renderer, not its inverse. Thus an ordinary non-boss
type-2 robot is flagged cloaked when the timer is below half
a second, including zero and overdue values, and visible at
and above the threshold. A later shot reset does not update
the flag at this earlier phase. A skipped AI visit holds the
prior value. The classification is a **logic/comment
contradiction** relative to the name and comment; a reversed
intended condition is plausible but not proven for any
actual resource row/release. Neither presence of such a type
in a particular installation nor measured rendering is claimed.
Type 1 and boss-specific behavior are separate.

![Reached type-2 cloak flag versus relative clock](../research/figures/d1-robot-animation-cloak.svg)

## Saved-state context

The packed 184-byte ai_local profile already established in
Registered validation has goal_angles at +44 (10 triples of
signed shorts), delta_angles at +104 (10 triples), goal_state
at +164 and achieved_state at +174 (10 bytes each). Current
joint angles are in the typed object's polyobj_info; global
CURRENT_STATE, GOAL_STATE and CLOAKED are static AI flags.
The object table and entire ai_local array are written/read
by STATE.C and AI.C. Logical achieved state can differ from
actual pose, and the active target can differ from the
currently requested row due to reached phase order.
Validation must not require all joints to match because a
label says FIRE/RECOIL, force pose angles or regenerate
the stored rates. The existing active model-joint bound is
separate. No new rejection rule or write authorization.

## Reproduction

[PR #268](https://github.com/ixylon88/DescentMaster-Revival/pull/268).
From the repository root with a separately obtained pinned source:

```sh
B=$(mktemp -d)
src=/path/to/pinned/descent-source
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
python3 modern/tools/verify_d1_robot_animation.py --source "$src"
python3 modern/tools/verify_d1_robot_animation.py --source "$src" --library "$B/math.so"
```

Local Python 3.12.16 and GCC 14.2.0. Both passes: 11 exact
source blobs, 131071 raw signed angle differences, 1500
single-component step cases, 16 scale cases, four paired
constant-F traces, stale-target witness, 447 synthetic group
assignments, 1020 completion masks, 12 distance/zero-gun
boundary cases, 60 cloak cases; 4484 arithmetic checks
(4454 multiply, 30 add, second run compared to existing
C89 helpers under UBSan). No full AI frame, original game
executable, private resource or actual save was used.
