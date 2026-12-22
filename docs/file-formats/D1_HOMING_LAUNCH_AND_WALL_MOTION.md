# D1 Homing: launch provenance and reflected versus final velocity

[PR #258](https://github.com/ixylon88/DescentMaster-Revival/pull/258)
continues #54 and the [branch reachability work](D1_HOMING_BRANCH_REACHABILITY.md)
in #254–257. This is a read-only source-conditioned arithmetic witness,
not a new validator, engine, actual game replay or write gate.

## Pinned sources

DOS revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.

| Source | Git blob | Evidence |
|---|---|---|
| [OBJECT.C 1417–1475](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1417-L1475) | `abecf7abceb472073d56a69375a301185520a731` | Zero initial physics/rotation/flags, resource persistence and creation time |
| [LASER.C 278–325, 373–400](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L373-L400) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Bounce, immediate parent up hint, speed/thrust production |
| [LASER.C 801–808, 824–853, 1405–1407](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L801-L853) | same | Player launch direction and initial target |
| [LASER.C 1235–1265, 945–956](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1235-L1265) | same | Smart-child direction with noise, assigned goal; bounce removal after straight interval |
| [AI.C 1693–1700](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1693-L1700) | `85a092e4844ff0f3ff17405438052a91883ce876` | Quick-normalized random vector |
| [OBJECT.H 309–316](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L309-L316) | `8eba158be8a009a3813251c8ef04caabeb542788` | Physics flag bits |
| [VECMAT.ASM 984–1088](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L984-L1088) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Up-hint matrix and fallback; source notes near-vertical precision |
| [PHYSICS.C 641–680, 838–891, 903–957, 1027–1050](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L1027-L1050) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | Drag/flag gate, remaining time, reflection, final velocity from actual movement |
| [COLLIDE.C 753–755, 862–881, 928–971](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L862-L881) | `a1f69c859ffda308c8f0b5a688f857d7c70c600c` | Bounce early return; nonbounce nonflare wall collision marks death on ordinary path |
| [FIX.H 107–123](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L107-L123) | `3cca4c8960b76939d38432c3f37b9b36dadb03eb` | Multiply floor shift, fixed division and multiply-divide truncation |

## Launch is not the final physical state

Let Q=65536, M(a,b)=floor(a*b/Q), D(a,b)=trunc(a*Q/b).
The local player Homing call uses zero spread, hence passes the
player forward column as its direction d; it is not normalized
again by the velocity producer. Level geometry, spawn
success, resources, target assignment and non-player producers are
separate. Polygon or Homing resources build an orientation via
the direction and the **immediate** parent's up column. Even when
owner attribution follows a weapon-parent chain, this up hint
still refers to the immediate parent. The constructor ordinarily
normalizes forward and up, normalizes their perpendicular, and
recomputes up; degeneracy can fall back to the forward-only path
from #256. The assembly's own comment at 986–987 already notes
loss of precision near vertical. This supports, but is not a
runtime observation of, our earlier arithmetic findings.

Only the Proximity ID inherits a scalar parent speed. This is
quick magnitude with its sign selected by the dot against the
parent forward (strictly negative reverses sign), not the dot
projection itself: even transverse parent motion can add the full
quick magnitude. Other weapons use parent_speed=0.

For nonnegative declared speed S and bounded positive denominator
where required, the launch scalar is reduced by 4 for either
Smart-child ID, then by 2 if resource thrust T is nonzero.
Add the Proximity-only signed scalar; velocity is M(d, scalar),
componentwise. If T is nonzero, stored thrust is calculated
from this velocity times D(T, scalar). Do not combine the
two fixed operations or infer a unit direction from velocity.

| Synthetic S=32Q, d=+z | Launch speed | Stored thrust magnitude along +z |
|---|---:|---:|
| Ordinary, T=0 | 32 | 0 |
| Ordinary, T=3Q | 16 | 3 |
| Smart child, T=0 | 8 | 0 |
| Smart child, T=3Q | 4 | 3 |

These are hypothetical resource values, not stock PIG measurements.
For declared boolean persistence and bounce, physics flags start
at zero; creation sets persistence, bounce, or the Flare stick
flag as reached. Nonzero resource thrust does **not** set
PF_USES_THRUST in the inspected launch path. Thus nonzero
stored thrust does not prove linear acceleration; resource thrust
also independently selects launch-halving and controller cap.
This clarifies the conditional thrust example in #253, which
supplied the flag independently. We do not extrapolate to
arbitrary saved states or unknown nonboolean resource bytes.

With synthetic v=16Q, mass Q, drag Q/8, stored thrust 3Q,
F=1024, the existing [linear witness](D1_WEAPON_SPEED_LINEAR_PROFILE.md)
gives post-drag velocity 14Q with flag clear, versus 16.625Q
if flag set (raw 917504/1089536). The former is a launch-path
flag example, the latter a supplied counterfactual, not a claim
of a live missile accelerating like this.

## Smart-child axial producer witness

The child with a selected goal quick-normalizes the target
offset, adds one quarter of a separately quick-normalized
random vector, then quick-normalizes again. It assigns the
supplied goal after successful creation. With target offset
(0,0,32Q) and supplied RNG return values (16384,16384,32704),
the raw seed from AI.C is (1,0,16320), normalized to (4,0,Q).
The sum (1,0,81920) quick-normalizes exactly to (0,0,Q).
With an axial immediate parent up=(0,Q,0), the up-hint path
gives exact identity basis, and synthetic S=32Q, T=0,
persistent=0, resource bounce=0 gives v=(0,0,8Q), thrust=0,
PF_BOUNCE set (0x04), rotvel/rotthrust zero.

This is a local producer witness: the RNG values, target,
resource and successful spawn are supplied, not a proven real
RNG sequence or target selection. For a supplied first/straight
visit with age <=8192, life sufficient and no prior changes:
quick speed 8Q passes the slow guard; Homing does not steer.
At age >8192, if preceding guards pass, the controller clears
the Smart-child bounce bit **before** choosing the target.
This occurs irrespective of whether it finds one. Age equality
remains in the straight interval. The bound is 1/8 s, not the
stale half-second source comment. Non-Smart resource bounce
is distinct. With other resources and phases, don't extrapolate.

## One supplied wall hit: reflected speed is not final speed

Take the axial launch witness above at the initial movement
slice, F=1024 (1/64 s), positive life after aging, zero drag,
resource/stored thrust zero, no rotation or levelling.
No cap or steering in this slice. Let local z start at zero,
v=8Q, intended raw displacement A=M(v,F)=8192. Supply one
valid wall contact center at raw distance h strictly between
0 and A, with inward normal (0,0,-Q). Assume the reflected
retry is unobstructed, with accepted segments and final point;
no other side effects. These are imposed FVI results, not
FVI calculations or original geometry.

The ordinary axial distance is exactly h. The remaining
time is R=trunc(F*(A-h)/A)=floor((8192-h)/8). For positive
moved time, the hit-speed is positive; the ordinary weapon
wall callback returns immediately when PF_BOUNCE is set.
With the supplied live object, reflection is taken. In
general (real unit normal idealization) v'=v-2(v dot n)n;
here the fixed operations give exactly v'=-8Q. No orientation
is written by that response. The retry moves back M(v',R).
After the retry loop, if not marked stopped, PHYSICS.C
1027–1030 sets velocity from the **entire** frame's realized
displacement using the fixed reciprocal of the original F,
not its residual time and not the reflected velocity.

    net = h - 8R = 2h - 8192 + ((8192-h) mod 8)
    final_v = M(net,D(Q,F)) = 64*net.

| h raw | R raw | Reflected v (raw) | Net raw | Final v raw |
|---:|---:|---:|---:|---:|
| 2048 | 768 | -524288 | -4096 | -262144 |
| 4095 | 512 | -524288 | -1 | -64 |
| 4096 | 512 | -524288 | 0 | 0 |
| 4097 | 511 | -524288 | 9 | 576 |
| 6144 | 256 | -524288 | 4096 | 262144 |

Both reflection and final velocity remain axis-aligned,
but orientation remains +z. Sweeping all 8191 discrete
interior supplied centers gives 4095 negative, one zero
and 4095 positive final velocities for this input. These
are countable hypothetical inputs, not probabilities or
a distribution of actual hits. The one-unit asymmetry at
4095/4097 is due to the truncated remaining time.

![Launch scaling and three axial wall-contact cases](../research/figures/d1-homing-launch-wall-motion.svg)

With no hit and the same v, F=1092 or 1093 also yields
an end-of-visit v=524287 rather than 524288: two fixed
operations round differently. At F=1024 they are exact.
Do not generalize the live bounce example to nonbounce
Homing: wall callback ordinarily marks nonflare weapons
dead rather than performing a live reflection. A scrape
also routes a weapon to the callback. Stopping, death,
other collisions and position/segment fallbacks are separate;
nothing here proves a particular stock polygon Homing can
reverse or reach #257's supplied near-pole pair.

## Consequence for snapshots and fixed-rate port

A launch-direction/velocity relationship is not an invariant
over subsequent physics. A post-collision velocity need not
equal the instantaneous reflection result, may be zero despite
a nonzero reflecting speed, and can even point in its old
direction. This gives a concrete local-producer route for
Smart children to enter the zero/low/backward-velocity
conditions studied in #257. The next controller may apply
the phase-dependent slow guard; this is not executed here.
The polygon one-addition cancellation case from #257 is still
conditional: Smart identity and polygon resource type must not
be conflated. Preserve different stages in diagnostics,
and avoid inventing a speed/direction/flag invariant at save.
For a port comparison, examine transient reflection versus
final whole-visit velocity separately. No production changes,
no new write authorization and no real snapshot claim.

## Reproduction and executed tests

Python 3.12.16; GCC 14.2 strict C89/UBSan. Repository root:

    B=out/homing-launch-wall
    mkdir -p "$B"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
    python3 modern/tools/verify_d1_homing_launch_wall_motion.py --library "$B/math.so" --source <original-source-checkout>
    python3 modern/tools/verify_d1_homing_launch_wall_motion.py
    python3 modern/tools/verify_d1_homing_branch_reachability.py --library "$B/math.so" --source <original-source-checkout>
    inkscape docs/research/figures/d1-homing-launch-wall-motion.svg --export-width=1080 --export-filename="$B/launch-wall.png"

Executed 73980 comparisons of reached primitive operations with
existing C89 helpers (16427 add, 41116 multiply, 16424 fixed division,
7 quick magnitude, 6 dot), three ordinary root-model comparisons,
8191 supplied contact centers (including exact boundary cases),
four launch reductions, four Proximity/ordinary parent comparisons,
16 boolean launch flag combinations, two applied/ignored thrust
cases, one selected-child direction and three no-contact durations.
The ordinary axial length and positive multiply-divide reduction
are separate mathematical checks, not a C FVI/physics differential.
15 pinned source blobs and working files checked. Python-only
run and earlier branch witness (577138 primitive comparisons,
24278 root-model checks and 12672 F values) passed. CI separately.
No original game, assets, private save or actual RNG/FVI history.
