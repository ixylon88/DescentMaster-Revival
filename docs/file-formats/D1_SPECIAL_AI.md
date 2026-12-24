# D1 Registered: Brain AI and boss special behavior

[PR #276](https://github.com/ixylon88/DescentMaster-Revival/pull/276)
continues #54, [path construction](D1_PATH_CONSTRUCTION.md),
[far jumps](D1_ROBOT_FAR_JUMPS.md) and
[fire clock](D1_ROBOT_FIRE_CLOCK.md). Historical source revision
f6fb1c30a06725b403dfa7db4b251ecea1c3efc1.
Read-only semantic research; no new editor write gate.

## Dispatch and Brain

[AI.C:2982–3085](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2982-L3085).
Boss classification is resource boss_flag (0 ordinary,
1 boss, 2 registered super boss), not a hardcoded model ID.
Both bosses change goal/current FLIN to FIRE. Flag 1 divides
the current distance by 4, calls the boss routine and
multiplies by 4; the latter drops up to three raw units for
nonnegative input. Flag 2 supplies a separate distance/4
and computed visibility to super boss. With cloaked player,
visibility is forced zero and the distance is recalculated
from the actual player position, not the cloak belief.
Consequently the super-boss gate threshold of 150 in the
helper corresponds to 600 quick-distance units in this
caller (strictly less; visibility or multiplayer can override).
No general reduction of the ordinary mode's distance by four.
Boss dispatch is **before** the later distance time slice;
Brain dispatch is **after** it. Earlier returns can skip both.

Brain is specifically object ID 7, not a boss flag. At a
reached visit:

| Condition, in order | Action |
|---|---|
| Player in same segment | Request ownership 97, compute visibility/vector, move away, send position. Does not itself reset current mode. |
| Different segment and mode not STILL, local eligible closed door | Set OPEN_DOOR and GOALSIDE to first eligible side. |
| Different segment, not STILL, no door and not FOLLOW_PATH | Request ownership 50, random door-wrapper path of depth 8+difficulty, send position. |
| Different segment, FOLLOW_PATH and no door | Keep following. |
| STILL in different segment | Compute visibility; if nonzero request ownership 50 and random door-wrapper path of depth 8+difficulty. |

Denied ownership returns from the enclosing AI routine.
Nonzero visibility includes partial visibility (1); the still
case does not scan for a local door first. After successful
special dispatch the ordinary mode switch still runs. In
OPEN_DOOR (AI.C:3362–3375), request ownership 62; turn toward
and move toward the center of GOALSIDE in the current segment.
Actual opening comes from the robot/wall collision predicate
in #275, not the steering routine. No search for a door
endpoint in the random wrapper.

## Boss destination lists: topology and occupancy differ

[AI.C:2237–2355](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2237-L2355),
[AI.H:150–154](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.H#L150-L154).
Level initialization calls the same graph traversal twice:
teleport candidates with size_check=1, gate candidates
with size_check=0 (registered). Scan objects for resource
boss flag; no boss yields empty lists. More than one boss
is an asserted condition, not tested as a supported layout.
A circular queue of 256 explores WID_FLY_FLAG links; no
door-opening permission or geometric cost. Unfit children
are still enqueued and can lead to fit segments elsewhere.
The initial segment is inserted unconditionally. For fit
tests the object's temporary radius is 3/4 of its true
radius. Try the segment center, then eight midpoint positions
between center and each corner, relinking and asking
object_intersects_wall at each; first success accepts the
segment. Restore original size, position and segment at end.

Three further historical findings, distinct from #275:

| ID | Classification | Evidence and limits |
|---|---|---|
| KI-13 | Duplicate discovery / biased list | Original segment seeded in queue/list but not marked visited after clearing. A reciprocal reachable neighbor can discover it again; gate list and teleport list if fit accepted can contain the start twice. |
| KI-14 | Logical capacity overrun | Both destination arrays have 100 entries. At count >=100 the code sets tail=head but continues the six-side loop. A further qualifying child writes an additional entry past capacity. The isolated test allocates 106 physical slots with canaries to demonstrate the logical 101st write on a synthetic 100-node graph; it does not execute an out-of-allocation write. |
| KI-15 | Fit/placement contract mismatch | List acceptance allows reduced radius and any of nine positions, but actual teleport uses the destination center and true radius, without a new wall or occupancy test. Membership therefore cannot certify actual placed-object fit. The supplied synthetic predicate witnesses acceptance at a midpoint and center rejection; no real level collision or player observation claimed. |

KI-13 makes the origin roughly twice as likely as a singly
listed destination under uniform supplied 15-bit draws;
actual discrete bucket cardinalities differ by at most one.
On graph 0–1–2, if 1 fails the fit test, 0 fits and 2 fits
only off-center, the size-checked list is [0,0,2].
This is not a uniform choice over unique segments.
KI-14 on a chain 0..97 with two last children 98 and 99:
start duplicated, first last child brings count to 100;
second is appended at slot 100 (zero-based), count 101.
Cannot treat historical invalid memory access as compatibility
behavior. The separate circular FIFO overflow diagnostic was
read but not validated under wide frontier pressure.

![List construction and actual landing](../research/figures/d1-boss-destinations.svg)

[AI.C:2358–2396](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2358-L2396).
Teleport draws one r, index=floor(r*N/32768), assumes a
positive N and valid destination. Positions directly at
the chosen center, relinks, saves Last_teleport_time=GameTime,
orients toward actual player position and resets next_fire=0.
No velocity reset; sound link changes documented from source,
not rendered or played. Index mapping tested exhaustively for
N=1,2,3,21,99,100 with supplied draws. Selection on an empty
list and unsafe actual memory aren't executed.

## Cloak and teleport clock

[AI.C:331–364,2480–2528](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2480-L2528).
Q=65536, defaults duration 7Q, cloak interval 10Q,
teleport interval 8Q. At each reached boss call future
Last_teleport_time and Last_gate_time are clamped to
GameTime, even during death. This is not a general
signed-wrap repair. In the non-dying branch:

- CLOAKED exactly 1: teleport only if elapsed since cloak
  start > floor(7Q/3), remaining cloak time > floor(7Q/3),
  time since teleport > saved teleport interval and
  ownership 98 granted. If the time predicate is false
  and hit latch nonzero, clear latch and subtract I/4
  from Last_teleport_time. If time predicate is true but
  ownership denied, no hit adjustment in that call.
  Uncloak only at GameTime > end (not equality).
- Otherwise start cloak if time since end > saved cloak
  interval or hit latch, and ownership 95 granted.
  Clear latch, store start=current time, end=start+saved
  duration, cloak byte=1. Ordinary hits can therefore
  advance cloak/teleport, subject to ownership/other gates.
- The two inner-window tests use the **constant** 7Q/3,
  not the saved duration. A different duration does not
  automatically scale the thirds. With default 7Q, raw
  elapsed 152918..305834 permits the middle window only;
  time and authority checks still apply. The actual
  teleport interval is usually longer than the small
  window, but hit/fire adjustments can bring it forward.
  The ranged launch adjustment of I/2 is covered in the prior
  fire clock study; not every launch attempt creates
  a weapon.

![Boss cloak and death timing](../research/figures/d1-boss-clock.svg)

COLLIDE.C:1277–1303 sets Boss_hit_this_frame before the
persistent same-hit and own-signature early returns.
Boss_been_hit is set in apply_damage_to_robot (1242–1243);
in this pinned code it is initialized, saved and restored,
but no active gating predicate reads it. Neither latch is
proof of a particular last damage event. Not every frame
clears the hit latch. Render code OBJECT.C:661–667 interprets
boss cloak using the shared start/end and the object cloak
byte; actual drawing/visual transitions not tested here.

## Super boss gate scheduler (creation deferred)

[AI.C:2536–2592](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2536-L2592).
After common boss routine, a non-master multiplayer client
returns; the scheduler continues if supplied distance <150Q,
nonzero visibility or multiplayer. Restart gate effect after
elapsed>G/2, otherwise stop it. At elapsed>G and ownership 99
choose a type by floor(21r/32768) in the 21-slot list of 13
distinct IDs; repeated types are weighted. Call gate_in_robot
with -1 (random gate segment). Default level init G=5Q−dQ/2
(for d=0..4, 5 to 3 seconds); saved G can differ.
There is no Boss_dying check after the common routine:
gate scheduling can run during death and even after the
terminal explosion callback within the same invocation.
This is source ordering, not a conclusion that reinforcements
must be prohibited during death. Outside the distance/
visibility gate no restart or stop request is issued.
Effect network state is static and not saved in AI tail.
Only scheduler, supplied type draw and callbacks are tested;
the gate-in creation stub on success writes current time;
on failure leaves it unchanged to isolate the caller. The
actual create_gated_robot failure cooldown, count/placement,
morph and ordinary materializers are next research.

## Death and frame-related random effects

[AI.C:2399–2438](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2399-L2438).
Death starts with global dying=1 and start=GameTime for any
resource-defined boss. The sound flag is not reset here.
For elapsed E the routine calls three fix_sincos operations,
but all three resulting angular velocities are overwritten
by trunc(E/9), trunc(E/5), trunc(E/7). The fixed-point
intermediate arithmetic still executes; existing death
arithmetic guard does not fully establish every intermediate.
Tests stay in bounded representable arithmetic; numerical
sine/cosine implementation not simulated.

The death sound starts once strictly after E >
6Q−0x2ae14 (about 3.32 s). The first reached sound-start
call draws no fireball probability. Before/equal to this edge,
one supplied draw r<8F creates a small explosion with size
(Q/2+r2)*8 and sound flag 1. Later after sound starts,
r<16F creates one with size (Q+r2)*8 and sound flag 0.
The extra draw r2 is only consumed after a successful test.
At E>6Q trigger reactor destruction(NULL), explode_object
with Q/4 delay and link terminal sound. No equality trigger;
the function itself does not clear Boss_dying. FIREBALL.C
sets control_type=CT_NONE for an exploding object, so the
normal controller does not repeatedly visit the same boss.
Full lifecycle/render/audio not executed.

For uniform supplied 15-bit draws the exact per reached
call probabilities are min(1,8F/32768) and min(1,16F/32768).
In a fixed-F model with one reached visit per tick, away
from state edges, rates are:

| Nominal Hz | F raw | early p | late p | early opportunities/s | late opportunities/s |
|---:|---:|---:|---:|---:|---:|
| 30 | 2184 | 53.3203125% | 100% | 16 | 30.007326 |
| 60 | 1092 | 26.66015625% | 53.3203125% | 16 | 32 |
| 120 | 546 | 13.330078125% | 26.66015625% | 16 | 32 |

The late rate saturates below 32 reached calls/s; early
below 16. These are expected **fireball helper requests**,
not actual explosions or measured FPS. No independence
needed for a sum of expectations of uniform marginal draws;
the historical CRT distribution is not established. The
rates exclude sound-start call and terminal branch.
This is an additional timing witness for #141, separate
from retry and far-jump visit clocks.

## Persistence boundaries and evidence

[AI.C:3771–3815](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3771-L3815).
The 52-byte boss tail (nine fix and four int fields) is
already documented in #100 and the registered validator.
Neither destination list nor count is serialized there.
STATE.C:898–937,998–1033 calls StartNewLevelSub before saved
objects, wall, texture and AI overwrite. GAMESEQ.C:1483–1487
initializes AI and list construction in that level-load
context. A restored list thus reflects initial level
state rather than newly reconstructing a graph from
the snapshot walls/position; no check that current saved
boss position belongs to the freshly constructed list.
Do not infer historical list order from the saved wall state,
require saved cloak/teleport times to equal default constants
or reject a legitimate inactive stale death flag. Existing
resource, structural and arithmetic checks remain; no new
validator or write release in this PR. No new private saves
or level-27 geometry tested.

[Tool instructions](../../modern/tools/README.md#d1-brain-and-boss-special-ai).
16 pinned blobs and working file hashes; Python 3.12.16,
GCC 14.2.0 strict C89, release fragments with NETWORK
compiled and explicit single-/multi ownership/master stubs,
UBSan/bounds. 2,880 Brain special-dispatch, 4,536 boss
dispatcher cases, 3,000 bounded random reciprocal graph
cases plus four explicit witnesses, ten fit/jump cases,
196,608 supplied teleport index draws, 27,968 bounded
timing/control cases, six death-start cases and 196,608
exhaustive explosion-probability draws across three tick
sizes; all passed. Synthetic graph and collision predicate,
movement, visibility, audio/effect, gate creation and network
stubs; fixed arithmetic host positive multiplication/division;
no original CRT, actual map, full AI loop or gameplay.
Two SVGs rendered and inspected.
Port audit [#156](https://github.com/ixylon88/Descent-Win64/issues/156)
and timing [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
remain separate; no claim of current port defects.
