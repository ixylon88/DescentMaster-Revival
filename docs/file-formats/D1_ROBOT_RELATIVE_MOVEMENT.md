# D1 Registered: relative robot movement and evasion

Research PR [#273](https://github.com/ixylon88/DescentMaster-Revival/pull/273),
continuing [movement modes](D1_ROBOT_MOVEMENT_MODES.md),
[path lifecycle](D1_PATH_CURSOR_LIFECYCLE.md) and
[issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
Historical source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
Read-only research; no new edit permission, port change or full replay.
Let Q=65536, F=FrameTime (raw 16.16), d=difficulty (0..4),
n=object slot, t=FrameCount, v=velocity, g=supplied normalized
or approximately normalized direction toward the player's believed
position, f=robot forward, u=up, r=right. Lowercase physical equations
below describe ideal arithmetic unless raw integer operations are named.
The input direction need not point at the actual uncloaked ship
([cloak belief](D1_CLOAK_BELIEF_HISTORY.md)); no actual visibility or path search
is executed in the harness.

## Decision bands and projectile priority

In the reached CHASE branch, D=resource circle_distance[d]+player.size
+(n mod 16)/2 for ordinary firing robots; the last term is absent
for attack_type=1. The slot spread is 0..7.5 units. The relative
controller uses the supplied D (other callers may pass zero).
After projectile and evade-only guards, ordinary firing robots
retreat for distance <D, circle for D<=distance<2D, otherwise close
in. Equality enters the next band. This is not a continuous
feedback orbit law. See [AI.C:3090–3098](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3090-L3098)
and [AI.C:1610–1689](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1610-L1689).

![Distance decision bands](../research/figures/d1-robot-distance-bands.svg)

For attack_type=1, retreat/circle if
(next_fire > firing_wait[d]/4 AND distance <30Q) OR Player_is_dead;
otherwise approach. On that retreat/circle branch, supplied rand()<8192
selects ordinary circling, otherwise retreat with lateral component.
For a uniform 15-bit draw, 8192 of 32768 values give circling (25%),
24576 retreat (75%); this is a conditional draw fraction, not a measured
time fraction or a test of DOS RNG independence. No draw in other bands.

As documented in [#263 danger references](D1_RENDERED_TARGET_AND_DANGER_CACHES.md),
a matching weapon slot/signature takes precedence. The weapon must be
in robot FOV, its direction (polygon forward or quick-normalized velocity)
must have dot >7Q/8 with quick-normalized weapon-to-robot direction,
and quick distance <80Q. This is a geometric heuristic, not a prediction
of collision or time-to-contact. If reached, sets ai_evaded=1 and calls
circle with resource evade_speed[d]; speed=0 means no velocity update
even though the flag is set. Crucially, a matching weapon returns even
without passing those geometry tests; ordinary relative movement is
suppressed. With no valid match, ordinary firing robot + evade_only also
returns (before clearing the stale reference). Otherwise clear reference
and dispatch normally; attack_type=1 is not stopped by evade_only.
No array access with invalid physical index is performed here. Full
render-fed reference generation/identity lifecycle remains #263.

## Approach and speed reduction

[AI.C:1404–1451](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1404-L1451):
normalize current velocity with quick magnitude; take dot with robot
forward, not target direction. If dot <3Q/4, each component becomes
trunc(v/2)+fixmul(g,32F). Otherwise add
trunc(fixmul(g,64F)*(d+5)/4). In ideal units:

- misaligned: v' = v/2 + 32 dt g;
- aligned: v' = v + 16(d+5) dt g (80..144 acceleration units).

The half-velocity term is **per reached call**, not dt-scaled.
The threshold is a quick-normalized dot, not an exact Euclidean
angle test; quick magnitude is largest+tail+floor(tail/2),
tail=floor(middle/4)+floor(smallest/8). For example raw velocity
(9Q,8Q,0), forward X, has quick dot exactly 49152.
Perturb middle by -64/+16 raw units to reach 49153/49151;
equality takes the aligned branch. See
[VECMAT.ASM:428–463,631–691](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L428-L463).
All tests use bounded inputs without arithmetic overflow.

Post-update speed uses quick magnitude; if strictly >resource limit,
multiply each component by 3/4 using ordinary signed integer
division (truncate toward zero in the chosen x86 arithmetic model).
Approach with attack_type=1 doubles the threshold, not guaranteed
actual speed. Circle and retreat use the ordinary threshold.
This is a soft reduction, **not** a hard clamp to max_speed:
with initial v=-40Q X, g=X, F=1092, retreat limit=10Q, raw final
v=-1,979,184 X (about -30.2) is still over limit. At equal threshold
there is no reduction. Physical integration/drag/collision follow
separately. No velocity-only controller output is asserted to be
the eventual physical speed.

## Circling is a world-axis rotation, not guaranteed tangency

[AI.C:1455–1542](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1455-L1542)
rotates g=(x,y,z) using one of four signed permutations R:

| Phase | Rg | Preserved axis | Ideal dot g·Rg |
|---|---|---|---|
| 0 | (z,y,-x) | Y | y² |
| 1 | (-z,y,x) | Y | y² |
| 2 | (-y,x,z) | Z | z² |
| 3 | (y,-x,z) | Z | z² |

The rotations preserve Euclidean norm (and quick magnitude before
fixed multiplication). In real arithmetic the dot is nonnegative,
zero only if the preserved component is zero. For unit g the
fraction of acceleration in the target direction is y² or z².
Thus turning 90 degrees about a *world axis* is not turning 90
degrees away from an arbitrary target direction. A pure axis input
g=Y in phase 0 even yields Rg=Y, straight toward the target.
For g=(0.6,0.8,0), R0g=(0,0.8,-0.6), radial projection fraction=0.64.
No trajectory or collision outcome inferred. Quantization and prior
velocity make actual velocity/direction differ from this ideal update.

![World-axis rotation and radial projection](../research/figures/d1-robot-circle-projection.svg)

Base increment is componentwise fixmul(Rg,32F). fast_flag=0 returns
before all movement/speed checks; -1 is ordinary circling; positive
values try to boost the increment if g·forward>FOV and the cloak
check allows it. Damage factor = clamp(shields/strength,0,1) from
fixdiv; the scale is fast_flag+damage factor (not multiplication
by health alone). Even at zero shields the nominal fast_flag part
remains; failing the boost gate still leaves the ordinary increment.
Assume positive strength for division; zero-strength/overflow are
outside these bounded tests. For F=1092, g=forward=X, phase 0,
fast_flag=3, half shields: at FOV=Q (equal) raw delta z=-34944,
at FOV=Q-1 delta z=-122304; zero/full-or-higher shields yield
-104832/-139776 with the latter FOV.

### Historical defect KI-07: ineffective cloak bit test

AI.C:1518 tests ConsoleObject->flags & PLAYER_FLAGS_CLOAKED.
[OBJECT.H:406–410](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L406-L410)
declares that flags field as ubyte, whereas
[PLAYER.H:192,218](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L192-L218)
defines the cloak mask as 2048 (0x0800) in the separate player's uint
powerup flags. Every 8-bit object flag is <=255; bit 11 is never
set, so the negated condition is always true. Other AI code uses
Players[Player_num].flags (e.g. AI.C:1268,1310). The intended boost
restriction is ineffective. The 2,560 bounded calls cover all
256 object flag bytes, two independent supplied player-cloak states
(not consumed by the original routine), and five shield levels.
Source establishes the type/mask mismatch, not a whole-game claim
that cloak has no effects; other visibility/target belief and
dispatcher gates still apply. The actual modern port was not tested.

A separate comment contradiction: the comment says evade only when
looking at the player; the gate controls only the multiplier, not
whether the ordinary rotation increment is added. Do not equate
every intentional or unexplained design choice with a defect.

## Retreat, direction phases and cadence

[AI.C:1545–1600](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1545-L1600):
subtract componentwise fixmul(g,16F); attack_type!=0 adds
32dt times one of ±u, ±r, the robot's local orientation axes,
selected by p=(n XOR ((t+3n)>>5)) & 3 (0:+up,1:-up,2:+right,3:-right).
This lateral part is not necessarily perpendicular to g. The
historical expressions -FrameTime << 5 in two cases left-shift
a negative signed value: nonportable/undefined in modern C
for positive FrameTime. We classify this separately as a source
portability/signed-arithmetic defect (KI-08), not evidence of
incorrect x86 DOS output. For the bounded fragment harness only,
rewrite the two expressions to -(FrameTime << 5) with positive,
representable shifts; no change to the original files or port.

Circle direction uses k=3 for F<Q/16, k=2 for Q/16<=F<Q/8,
k=1 for Q/8<=F<Q/4, k=0 otherwise (positive F; the explicit
F<Q/32 fast branch and doubling loop both give k=3 in their
respective subranges). For nonnegative bounded t,n,

phase = floor((t+13(k+1)n)/(16*2^k)) mod 4.

Thus direction changes in blocks of 16*2^k counter increments
with per-slot phase offset. The lower-F branch saturates at
k=3; 30/60/120 nominal Hz all select k=3 and 128 increments
per phase. For one render counter increment per controller visit:

| nominal rate | seconds/phase (circle) | seconds/phase (attack retreat) |
|---:|---:|---:|
| 30 | 4.2667 | 1.0667 |
| 60 | 2.1333 | 0.5333 |
| 120 | 1.0667 | 0.2667 |

The retreat period is 32 increments per phase (XOR permutes labels).
[GAME.H:207–210](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.H#L207-L210)
declares FrameCount as rendered-frame count;
[RENDER.C:1686–1689,1763](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L1756-L1764)
increments it. Actual visits may be skipped, and F and render count
are different variables; the table is a conditional equal-cadence
model, not measured DOS or Win64 timings.

Another direct rate dependence: hold forward=Z, g=X, initial velocity
8Y, no physical integration, fixed orientation and large max_speed.
Dot stays zero, so half-velocity branch always reached. With one
second of raw F values partitioned exactly to Q, final velocity
X raw =139776 at 30 visits, 69888 at 60, 34944 at 120
(2.1328/1.0664/0.5332 units/s). All y,z components decay to zero
by truncation. Repeated soft limit reductions can also vary by visit
count. This is not a measurement of reachable whole-robot motion.
The [timing-audit issue #141](https://github.com/ixylon88/Descent-Win64/issues/141)
in Descent-Win64 is relevant:
vary presentation alone at fixed simulation schedule separately
from varying original simulation visits; no port defect asserted.
The [historical AI audit #156](https://github.com/ixylon88/Descent-Win64/issues/156)
also tracks the distinct KI-07/08 findings for comparison and
qualification; no port source is modified.

## Reproduction and limits

[Tool instructions](../../modern/tools/README.md#d1-relative-robot-movement).
8 verified source blob IDs/working files; Python 3.12.16 and
GCC 14.2.0 strict C89/UBSan with isolated record stubs and verified
raw quick-magnitude/fixed-point primitive model, not actual x86 assembly.
Compile extracted original approach/circle/retreat/relative functions
and CHASE radius fragment, with call trace wrappers and two disclosed
signed-shift translations. Independent Python oracle; synthetic
inputs, supplied RNG, valid physical reference slots, positive strength,
bounded arithmetic. 6,480 movement comparisons, 24,576 phase
comparisons, 288 no-threat dispatcher, 1,536 threat cases,
700 radius cases, 2,560 cloak/strength cases, three strict dot
witnesses, soft limit, 210 equal-time visits, five boost witnesses
and 16 signed-permutation identities passed. No original save,
RNG generator, navigation/firing/collision, resources, full
game or port execution. No validator or save layout changes.
