# D1 Registered: robot fire opportunities, burst clocks and gun rotation

Research follow-up to [#266](https://github.com/ixylon88/DescentMaster-Revival/pull/266)
and [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
Source pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. No original
game executable, private resources, save edits or port changes.
The supplied-input model isolates one reached ranged firing dispatcher,
its called routine, and an independently reached AI tail. It is not
a whole AI visit, an animation/collision simulation or a firing trace.

## Pinned evidence

| Source | Relevant lines |
|---|---|
| [AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C) | 331, 357–360 cloak/teleport constants; 1237–1247 burst reset; 1252–1277 contact attack; 1285–1400 ranged routine; 2358–2396 teleport; 2480–2515 boss conditions; 2634–2700 dispatcher; 2721–2731 early skip/flinch; 2780–2814 clock, cloak flag, muzzle selection; 2982–3003 boss processing; 3207–3218 bomb drop; 3423–3435 state forcing; 3490–3533 dispatcher and tail; 3771–3811 save/restore |
| [AISTRUCT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L195-L247) | Selected gun, skip count, per-object signed burst counter, timer and animation states |
| [ROBOT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.H#L138-L175) | Gun count and difficulty-specific waits and signed burst limit; MAX_GUNS=8 at line 109 |
| [LASER.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L419-L449) | Launch helper can return failure |
| [STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C) | 710, 752, 937, 1033: object table and AI save/restore |
| GAME.H, OBJECT.H, WEAPON.H, INCLUDES/TYPES.H, FIX.H | Difficulty count, object/weapon definitions, signed byte and 16.16 unit |

Ten blobs and working files are verified by the witness. The bounded
model excludes negative resource waits, signed counter overflow,
invalid indices and arithmetic overflow; it does not establish that
all resource rows have these bounds or that other states are corrupt.

## Erratum / explicit defect classification for #266

The [earlier aim report](D1_ROBOT_AIM.md) already derives unreachable
motion leading. The self-subtraction of the perturbed position is a
**logic defect** relative to the adjacent source comment. The use of
absolute value on the Boolean less-than result is a separate **latent
logic defect**. For a hypothetical component of −Q, the actual
Boolean test returns true while the symmetric magnitude test returns
false. The zero produced by the first defect masks the second.
Seven signed component boundary witnesses qualify that discrepancy.
The fourth RNG draw remains compatibility-relevant original behavior.
Do not interpret correcting these two lines as a validated intercept
algorithm. This is a source defect classification, not a diagnosis of
every historical executable. Optional port research is tracked
separately in [Descent-Win64 #150](https://github.com/ixylon88/Descent-Win64/issues/150);
default behavior is to be preserved.

## Relative fire clock and bursts

Let Q=65536, C the saved local signed burst counter, R the effective
difficulty-specific burst limit, W the effective firing wait in raw
16.16 seconds, and N the relative next-fire timer. On each reached
`set_next_fire_time`, C increases by one. If C<R afterward,
the timer is overwritten by S=min(Q/8,floor(W/2)); otherwise
C=0 and N=W. This is a reset rather than an additive deadline.
For a fresh C=0, bounded R>=1 and W>=0, the nominal sequence is
R−1 short intervals and a long interval W; R=0 behaves like R=1
for this recurrence. Lunacy changes the effective difficulty and
rows (see [Lunacy profile](D1_LUNACY_PROFILE.md)); ordinary player
rapid-fire magic is a different field.

On the reached initial clock update, if N>−8Q, subtract the current
FrameTime; otherwise leave N unchanged. This is a pre-test, not
a saturation clamp: −8Q+1 becoming −8Q−1091 at F=1092 is legal
under this arithmetic. The early SKIP_AI_COUNT return precedes the
clock update; it decrements the skip byte instead. Other later
AI early returns need not hold the already-decremented timer.
The unflinch test at entry uses N<0 before the subtraction,
and the later fire-state forcing also uses strict N<0; the
ordinary muzzle calculation instead uses N<=0. Zero and −1
are not interchangeable.

For an idealized continuously eligible sequence with R=3 and
W=Q/2, the nominal three-opportunity cycle has gaps
0.125, 0.125, 0.5 seconds (0.75 seconds total).
If each visit has constant integer F=floor(Q/h) and the next
opportunity occurs at the first N<=0, then an interval w takes
ceil(w/F) visits, or F*ceil(w/F) raw time. The residual negative
N is discarded instead of carried into the next reset.

| Nominal visit Hz | Raw F | Visits per gap | Raw cycle | Seconds |
|---:|---:|---|---:|---:|
| 30 | 2184 | 4, 4, 16 | 52416 | 0.799805 |
| 60 | 1092 | 8, 8, 31 | 51324 | 0.783142 |
| 120 | 546 | 16, 16, 61 | 50778 | 0.774811 |

Even 15*2184=32760 (eight raw units below half a second)
requires another visit for the 30 Hz long gap. The ideal recurrence
does not measure actual game FPS or predict cadence in a level:
animation, visibility, vetoes, skips, special attacks and actual
FrameTime sequence are not simulated.

![Short and long firing windows](../research/figures/d1-robot-fire-cadence.svg)

## Dispatcher, effects and separate selected-gun updates

Ranged robot only, valid current gun, visibility in 0..2,
a reached call with inputs already evaluated, no AI-state simulation.
With full visibility (2), either animation is inactive or N<=0;
dot must be >=7Q/8. The commented-out achieved-gun-state
restriction is not used in that branch. If gun_point is the zero
sentinel, the routine does not call ranged firing but nevertheless
sets recoil and rotates the gun, subject to prior guards.
If the point is nonzero, multiplayer permission gates that call.
The alternate homing branch is reached only when visibility !=2;
it checks (not animating or achieved gun state is FIRE), N<=0 and
quick distance to Hit_pos >40Q. It does not repeat the visible
branch's zero-point check. A failed eligibility test still advances
the gun; a permission denial after eligibility returns before this
advance. When a call returns normally, the caller sets recoil and
advances gun, regardless of the called routine's outcome.

The reached ranged routine has several different outcomes. In the
following table a timer reset means the burst recurrence, not proof
of a shot. Awareness means an attempted call, not proof an event
was enqueued (the previous awareness study covers queue conditions).

| Ranged call outcome | Timer reset | Awareness call | Boss last-teleport adjustment | Weapon created |
|---|---|---|---|---|
| Early guard return (firing disabled, morph, exploded player) | no | no | no | no |
| Reached cloak veto | yes | no | no | no |
| Launch helper fails | yes | yes | yes, if boss | no |
| Launch helper succeeds | yes | yes | yes, if boss | yes |

The separate contact-attack routine also uses the burst reset, even
if the cloaked player is not damaged; its own early guards still
apply (1252–1277). Run-from proximity bombing resets N=5Q
after the launch attempt independently of the burst recurrence
(3207–3218). Neither is included in the ranged decision oracle.
A global successful-projectile count is not recoverable from C.

The end of the AI frame at 3528–3533 advances CURRENT_GUN
whenever visibility is zero, independently of the dispatcher.
For one reached invisible homing dispatch with its own advance
and a reached tail, the resulting gun index is (g+2) mod n.
With n=2 it is unchanged, with n=4 the sequence from 0 is
0,2,0,2; with n=3 it is 0,2,1. More generally the period of
the repeated conditional step is n/gcd(n,2). Even when the
homing timer is not ready the alternate branch may advance
without a shot. These are bounded sequences with both increments
reached on every visit; no claim that a real robot permanently
uses only one gun or that all visits reach the tail.
With visibility 1, the tail does not advance, and with visibility
2 no alternate homing branch is selected.

![Clock, launch outcome and separate gun advances](../research/figures/d1-robot-fire-transitions.svg)

## Boss feedback loop

Initial Boss_teleport_interval is 8Q. After a reached launch
attempt the boss's saved Last_teleport_time is decreased by
half of the current interval I (including failure), equivalent
to increasing the elapsed age by I/2. Teleport eligibility still
requires not dying, cloaked, strict middle-window tests and strict
elapsed age > I, plus the multiplayer permission. In the cloaked
branch whose timing condition fails, a hit can advance the clock
by I/4. The boss routine also clamps a future last-teleport
clock back to the current game time. The actual teleport sets
Last_teleport_time=GameTime and the boss's local next_fire=0
without resetting its local burst count in that routine.
Thus shooting and teleport readiness can influence one another;
neither an age threshold nor a reset guarantees an actual shot
or teleport. In the ordinary reached boss processing phase,
boss handling precedes the later dispatcher. No full boss
schedule is simulated.

Synthetic example: now=14Q, Last_teleport_time=10Q, I=8Q.
Blocked boss launch advances the last time to 6Q; age is exactly
8Q, which fails the strict greater-than test. At now+1 raw tick
the age passes it, conditional on all other requirements.

## Snapshot relevance

AI.C 3775 and 3798 write/read the full ai_local array. The earlier
184-byte packed candidate layout puts rapidfire_count at local
+5 and relative next_fire at +20. The current gun/skip flag is
part of the typed object controller (object table saved/restored
in STATE.C). Boss clocks are explicitly written/read at
AI.C 3780–3781 and 3803–3804. These fields depend on separate
reached events, not on total projectiles. An overdue negative timer,
an index advanced without a shot, or a zero timer after teleport
is not by itself corruption. Do not equate rapidfire_count with a
projectile count, derive gun from it, or canonicalize the clock.
No new validation rule or write authorization is introduced.

## Reproduction

[PR #267](https://github.com/ixylon88/DescentMaster-Revival/pull/267).
Use the exact original source checkout separately, from the
repository root.

```sh
B=$(mktemp -d)
src=/path/to/pinned/descent-source
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
python3 modern/tools/verify_d1_robot_fire.py --source "$src"
python3 modern/tools/verify_d1_robot_fire.py --source "$src" --library "$B/math.so"
```

Local Python 3.12.16 and GCC 14.2.0. Both pass: 10 pinned source
blobs, 7 signed component cases, 146304 timer reset cases, 81
burst cycles, 42 tick cases, three constant-F cadence examples,
2592 dispatcher cases, eight called-routine outcomes, 432
single-dispatch/reached-tail gun cases and eight repetition traces.
184 shared raw additions compared with existing C89 helpers in
the second run (UBSan). No original AI, executable, animation,
FVI, RNG, private resources or actual boss teleport tested.
