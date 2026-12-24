# D1 AI awareness, perception timestamps and timer producers

Follow-up to [PR #280](https://github.com/ixylon88/DescentMaster-Revival/pull/280)
and [phase arithmetic](D1_AI_TIME_ARITHMETIC.md), PR #281.
Pinned registered 1.5 source context:
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
This is an isolated arithmetic and ordering study, not a reconstruction
of past/future frames or a production candidate validation rule.
Q=65536, L=-2147483648, H=2147483647; time fields are signed raw 16.16.
Same profile as #280: 0 <= F <= 13107, including the zero boundary
of the enlarged ordinary mathematical domain.

## 1. Serialized local fields and active consumers

The fixed 184-byte record is selected by physical occupied CT_AI
object slot. The time fields and the burst byte have distinct duties.

| Local offset | Field | Reached role in the pinned source |
|---:|---|---|
| +0 | player_awareness_type, signed byte | Existing live domain 0..4; decay and transition table |
| +4 | previous_visibility, signed byte | Uncloaked visibility history; not updated on the cloak branch |
| +5 | rapidfire_count, signed byte | Reached burst reset |
| +8, +12 | last_see_time, last_attack_time | No active member use found in the pinned MAIN tree |
| +16 | wait_time | Commented-out initializer/tick/reset only |
| +20 | next_fire | Relative guarded tick and distinct reset producers |
| +24 | player_awareness_time | Relative decay timer, meaningful according to phase/type |
| +28 | time_player_seen | Absolute perception/path-refresh timestamp |
| +32 | time_player_sound_attacked | Absolute sound-transition timestamp |
| +36 | next_misc_sound_time | Absolute sound deadline |
| +40 | time_since_processed | Guarded accumulator and conditional skewed reset (#280) |

The source contract searches the **committed** MAIN tree for the
three old names; AI.C and AISTRUCT.H are its only matching blobs.
After stripping comments, AI.C has no active member use of them;
AISTRUCT.H declares them. This is a scoped negative finding, not a
claim about other versions or compiler features. They are still in
the saved record. Do not clear, constrain or repurpose them in an
unrelated edit. In particular the historical sound comment for
last_see_time/last_attack_time does not identify the active consumers.

## 2. Awareness decay: type and timer are not one state

The reached decay block in AI.C:2920–2934 runs after earlier
returns (including the non-multiplayer materialization-center path)
and before the later expensive-phase distance/time slicing.
Let A be the already structurally bounded awareness type and T the
relative timer. The independent model returns the type, time, and
whether this block requests GOAL_STATE=REST.

| On entry | Reached update | Goal REST from this block? |
|---|---|---|
| A=0 (any T) | A=0, T unchanged | yes |
| A>0, T>F | A unchanged, T-F | no |
| A>0, 0<T<=F | A-1, T=2Q | no |
| A>0, T<=0 | A-1, T=2Q, without subtraction | no |

For every signed i32 T in the declared F profile this arithmetic is
representable: the subtraction is only reached for positive T,
so T-F >= 1-13107 = -13106 and T-F <= H. Exactly one type level
can be removed on a reached decay; overshoot is discarded rather
than carried into the reset. A type reaching zero still leaves
T=2Q. REST is requested only if the type is already zero on
entry to a subsequent decay block, not immediately on the transition.
Intervening writers can change both facts.

Other reached producers make a rigid A/T relation invalid:

- Initialization sets A=T=0 and the three active absolute timestamps
  to GameTime (AI.C:651–657).
- Global awareness propagation refreshes A and T=3Q only on a
  **strictly stronger** type, not every equal-type event (AI.C:3642–3647).
- Nearby robot firing promotion uses A<=1 and writes A=1,T=3Q
  in the qualifying state branch (AI.C:1767–1774).
- Reached fleeing path follower with nonzero visibility writes A=1,T=Q
  (AIPATH.C:945–948), even if awareness was stronger.
- Later full visibility in the normal AI tail with A=0 writes
  A=PA_PLAYER_COLLISION=3 **without writing T** (AI.C:3385–3389).
  The saved timer can be inherited from an earlier phase.
- A reached type-4 weapon/robot-collision transition consumes the
  original type for its transition table, then sets A=3,T=3Q
  (AI.C:3405–3409), distinct from ordinary decay.

Thus (A=0,T=2Q) is an ordinary decay result, and a later
promotion can reuse that timer. No invariant such as A=0 iff T=0
or T>=0 is inferred for an arbitrary snapshot.

### FPS and isolated expiry

Assume every decay visit is reached, constant integer F>0,
initial A=4,T=3Q, and **no other writers** or transition dispatches.
This is a decay-only trace; in the actual game the type-4 transition
and other events may intervene. The visits to A=0 are
ceil(3Q/F) + 3 ceil(2Q/F), with the REST request on the next
reached zero-type decay.

| Approx. visit frequency | Raw F | Decay visits to zero | Summed raw time / Q |
|---:|---:|---:|---:|
| 30 Hz | 2184 | 274 | 9.131103516 s |
| 60 Hz | 1092 | 544 | 9.064453125 s |
| 120 Hz | 546 | 1084 | 9.031127930 s |

The nominal sum 9 seconds becomes a quantized sequence of visits.
Skipped visits and other producers prevent using this table as a
wall-clock or gameplay prediction.

## 3. Fresh visibility query: sound calls and timestamps

Pin AI.C:1830–1901. Geometry and current visibility V in 0..2
are **supplied** to the independent model; no visibility, AI state
animation or sound backend is simulated. The actual routine is
memoized by the per-visit flag. A memoized call executes none of these
updates again. Let G=GameTime, P=previous_visibility, S=seen,
B=attacked, M=misc deadline. The prior P byte is interpreted signed;
the arithmetic model does not assert plausible history from it.

### Uncloaked query

The transition block is reached only if the player is not exploded,
P differs from V, and V=2:

1. P=0: evaluate S+Q/2 < G. If true, attempt the see sound,
   write B=G, then M=G+Q+4r.
2. Otherwise: evaluate B+Q/4 < G. If true, attempt the transition
   attack sound and write B=G, **without writing M**.

Next in the uncloaked branch, independently of the exploded-player
guard, if V=2 and the **current (possibly replaced)** M < G,
write M=G+floor((Q+r)(7-D)/2) and attempt a periodic attack sound.
Then P=V. Finally, if V!=0, S=G.

Each reached threshold requires its actual signed addition to be
representable: S<=H-Q/2 or B<=H-Q/4 respectively. These are
not unconditional saved-timestamp bounds; a blocked earlier guard
does not evaluate the addition. Equality does not trigger a sound.

The ordering has two consequences:

- A successful reacquisition (P=0) always writes a strictly future
  deadline if the arithmetic is qualified. Therefore the following
  periodic test fails even if the old M was overdue. There is only
  one random draw in that call.
- A qualifying transition attack with P!=0,2 updates B but not M.
  If M was overdue, the same query can also attempt the periodic
  attack sound. Two calls, with one random draw; actual audio
  playback/deduplication is not part of this model.
  The periodic guard is not under the exploded-player transition
  guard; this is source ordering, not a runtime audibility claim.

### Cloaked query

The earlier shared-slot age/vector/FVI steps (#280 and
[cloak belief](D1_CLOAK_BELIEF_HISTORY.md)) precede this phase.
If M<G, next_fire<Q and estimated distance<20Q, write
M=G+(Q+r)(7-D) and attempt a see sound. P and B are not updated.
As in the uncloaked branch, V!=0 writes S=G even when visibility is
relative to the shared estimate. This branch is not subject to
the uncloaked transition's exploded-player guard.
There is no proof of actual player contact from S alone.

### Deadline arithmetic

For supplied effective difficulty D=0..4 and 15-bit r=0..32767:
all delay terms below are positive and individually representable.

| Reached producer | Offset from G (raw) | Range inclusive |
|---|---|---|
| Reacquisition | Q+4r | 65536..196604 |
| Cloak sound | (Q+r)(7-D) | 196608..688121 |
| Periodic attack | floor((Q+r)(7-D)/2) | 98304..344060 |

For a concrete delay J, G<=H-J is necessary and sufficient for
the signed addition. In the reacquisition expression the first
addition G+Q precedes the second; because both offsets are
nonnegative, the final bound implies the intermediate bound.
No overflow detection is inferred by comparing the result after
executing the original expression. The C89 model checks the
reached intermediate(s), leaves output unchanged on unqualified
arithmetic and marks attempted sound calls separately from draw
consumption. It does not impose a new reader rejection rule.
Long-duration GameTime progression and resource/sound validity
remain separate.

## 4. Chase timeout is not the time since actual player sight

AI.C:3136 tests the **strict** signed difference G-S > 8Q
after the CHASE mode's visibility computation (or its memoized
result) and intervening path/return conditions. The difference
must be representable even when the comparison would be false;
negative ages are not rejected by this arithmetic alone.
A nonzero fresh V sets S=G (age zero). In addition, both
create_path_to_player and create_path_to_station write S=G
**before** even checking the target segment sentinel and before
calling the constructor (AIPATH.C:598,659). Their comment
explicitly describes path throttling. Therefore even a path request
without a generated path can refresh the observation clock.
Do not infer a recent actual sighting, successful path or reached
timeout from the saved S field alone.

## 5. Next-fire producers: overwrite, not accumulation

The earlier [fire clock](D1_ROBOT_FIRE_CLOCK.md) establishes the
reset recurrence and its firing-attempt vs launch distinction.
This increment adds the corresponding independent portable C89
calculation for a selected effective resource wait W in [0,H]
and signed-byte resource limit R in [0,127].
Lunacy can select/copy different rows; effective selection and
resource semantic checks remain independent.

After a reached set_next_fire_time, local signed byte C is first
incremented. For C in [-128,126], the increment fits its original
signed-byte destination. If C+1<R, N=min(Q/8,floor(W/2));
otherwise C=0,N=W. The selected resource profile retains nonnegative
W and R. A negative stored C in the arithmetic domain is not
declared semantically valid. The incoming C=127 is outside
this portable proof: promoted integer 128 is representable,
but storing it back in signed char is implementation-defined.
The historical machine behavior is not guessed or executed here.
This is a narrowing boundary, not a signed i32 overflow.
Other reached resets are boss teleport (N=0) and run-from proximity
bomb attempt (N=5Q), without this recurrence in those producers.
The existing source/launch/timing evidence remains unchanged.

## 6. Reproduction and scope

Source runner:
`python3 modern/tools/verify_d1_ai_snapshot_audit.py --source SOURCE --replay`.
The original checkout is pinned; 18 blobs and their working
versions are checked. MAIN/AI.H, GAME.H, ROBOT.H and INCLUDES/TYPES.H
are now included to pin the awareness constant, difficulty count,
resource fields and signed-byte type. The original source is not
executed on unqualified inputs. Strict C89 + UBSan and independent
Python unbounded-integer oracle:
- 24 new AI unit checks (120 total; 15741 C89 checks total).
- 524320 awareness cases covering every raw F in 0..13107 with
  all five types and selected time boundaries; three isolated traces.
- 25920 fresh visibility branch/order cases; 720896 exact deadline
  edge cases at every 15-bit draw, all selected difficulty rows for
  cloak/periodic and the difficulty-independent reacquisition producer.
- 100 chase timestamp pairs; 229376 signed-byte counter/resource
  reset cases (all signed byte counters, all nonnegative signed-byte
  limits, seven waits). C=127 is checked as unqualified, not executed.
- Earlier #280 matrix, previous 21+3+37+51 integrated fixtures
  and all 18 replays passed locally. The separately executed CI-mode
  candidate tests and full streaming-positions suite also passed.

These pure research helpers are not invoked by the production
structure/validation or edit paths. No new holds, no new acceptance,
no private game data, no actual game/port runtime or DOS/Windows
execution locally. See [tool instructions](../../modern/tools/README.md#ai-awareness-and-perception-timestamps-pr-281).

## Sources (pinned revision)

[AISTRUCT.H:228–249](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L228-L249),
[AI.C:650–657](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L650-L657),
[AI.C:1237–1247](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1237-L1247),
[AI.C:1767–1777](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1767-L1777),
[AI.C:1830–1901](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1830-L1901),
[AI.C:2892–2934](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2892-L2934),
[AI.C:3096–3145](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3096-L3145),
[AI.C:3385–3409](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3385-L3409),
[AI.C:3640–3648](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3640-L3648),
[AIPATH.C:588–614](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L588-L614),
[AIPATH.C:650–676](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L650-L676),
[AIPATH.C:934–948](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L934-L948),
[AI.H:147](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.H#L147),
[ROBOT.H:158–165](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.H#L158-L165),
[INCLUDES/TYPES.H:35](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/INCLUDES/TYPES.H#L35).

Next: boss timestamp/interval arithmetic across cloak/teleport/gate/death
and producer feedback; GameTime lifetime, the shared cloak vector step,
and eventually reached-phase integration remain separate.
