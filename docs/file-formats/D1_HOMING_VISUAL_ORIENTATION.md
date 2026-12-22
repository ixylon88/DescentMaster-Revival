# D1 Homing: speed-scaled facing matrix and cadence

[PR #256](https://github.com/ixylon88/DescentMaster-Revival/pull/256)
continues #54, [PR #255](D1_HOMING_DIRECTION_CADENCE.md),
[PR #254](D1_HOMING_RETENTION_WINDOW.md) and the existing
[orientation-normalization prerequisites](D1_PLAYER_ORIENTATION_NORMALIZATION.md).
Research only: bounded conditional arithmetic; no new write gate or
original-game/port implementation.

## Source and an important distinction

DOS revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.

| Source | Git blob | Evidence |
|---|---|---|
| [LASER.C 967–1008](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L967-L1008) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Velocity scaled at 986, stored at 987, same temporary passed at 1007 |
| [LASER.C 889–906](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L889-L906) | same | 8*FrameTime scale, blend, quick norm, forward-only basis |
| [LASER.C 514–524](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L514-L524) | same | Retention uses orientation, not velocity |
| [VECMAT.ASM 585–626, 631–657](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L585-L657) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Ordinary and quick normalization |
| [VECMAT.ASM 988–1000, 1079–1133](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L1079-L1133) | same | Forward-only basis, zero input, vertical case |
| [FIX.ASM 928–945, 1163–1323](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L1163-L1323) | `b7d5498fdd115669902d87ad84b7833f72abf0ac` | DOS integer root model |

The variable name and call-site comment suggest a normalized velocity
direction, but the code passes the **already speed-scaled** velocity
from the steering update of #255 (before the later cap and physics).
There is no intervening normalization. This distinction matters.
The orientation call is reached only for the polygon weapon resource
in the already-selected-target steering branch. It does not depend
on the saved actual renderer alone.

Let Q=65536, F be the ordinary raw frame time, f the saved/current
forward column, and v the already scaled velocity. With checked
signed multiply/shift M(a,b)=floor(a*b/Q), the intermediate vector is

    b_i = f_i + M(v_i, 8F).

The code quick-normalizes b, then supplies only that result to the
ordinary vector-to-matrix constructor. Both f and the direction of
v matter, and so does the magnitude of v. Under Euclidean unit
forward and velocity idealizations, with angle theta between them,
the angular turn from old forward toward v is
atan2(w*sin(theta), 1+w*cos(theta)), w=8*dt*speed.
The raw quick-normalized/scaled velocity is not generally an
exact Euclidean unit direction times a Euclidean speed, so this
formula is intuition, not the fixed-point recurrence. A port
that feeds a unit direction instead of the scaled vector would
compute a different blend.

## One visit, equal directions of flight, different speed

Use synthetic f=(0,0,Q), v=(sQ,0,0), F=1092 (~60 Hz).
The velocities are provided inputs, not resource claims.
s=1 illustrates the unit-direction interpretation (no assertion
that such a slow weapon would survive the controller).

| s | Intermediate bx, bz raw | Final facing fx, fz raw | Measured turn in model |
|---:|---|---|---:|
| 1 | 8736, 65536 | 8659, 64961 | 7.592506° |
| 8 | 69888, 65536 | 47805, 44828 | 46.840714° |
| 20 | 174720, 65536 | 61361, 23015 | 69.440169° |

Because the current forward column also participates in the next
retention test, this is not just a rendering concern. A modified
orientation could change the next angular target-eligibility result.
The actual trajectory/retention interaction is not simulated here.

## Equal-time fixed-direction and coupled witnesses

For the isolated orientation recurrence keep the supplied v fixed.
For the coupled recurrence reuse #255's one-addition steering
witness in the x/z plane: start v=(0,0,8Q), f=(0,0,Q);
target offset=(Q,0,0), resource max speed 8Q. At each visit feed the
returned scaled velocity into the orientation blend, then use the
new basis forward in the next visit. The target offset remains fixed;
no acquisition/retention, geometry, target motion, later cap,
physics, ordinary aging or death is modeled. These are not a full
controller replay. T=4369 raw time units (~0.067 s) is exactly
partitioned as in #255. Nominal Hz are comparison labels.

| Hz | Visits | s=1 fixed: fx,fz | s=8 fixed: fx,fz | s=20 fixed: fx,fz |
|---:|---:|---|---|---|
| 15 | 1 | 30839,57826 | 63807,14954 | 65249,6116 |
| 30 | 2 | 31255,57602 | 64906,9064 | 65507,1910 |
| 60 | 4 | 31570,57430 | 65298,5572 | 65533,472 |
| 120 | 8 | 31757,57327 | 65432,3692 | 65536,110 |
| 150 | 10 | 31798,57304 | 65452,3312 | 65536,70 |

| Hz | Coupled velocity vx,vz raw | Coupled forward fx,fz raw | Velocity error | Facing error |
|---:|---|---|---:|---:|
| 15 | 381296,381296 | 39530,52270 | 45.000000° | 52.901039° |
| 30 | 452786,190645 | 53935,37226 | 22.833467° | 34.613483° |
| 60 | 506404,47654 | 62883,18457 | 5.375858° | 16.357668° |
| 120 | 523142,2967 | 65148,7116 | 0.324950° | 6.233604° |
| 150 | 523966,735 | 65310,5430 | 0.080372° | 4.752751° |

Angles are display-only atan2(vz,vx) calculations. The coupled model
shows facing lag and distinct results at equal elapsed time. Even
the fixed-direction path, which uses FrameTime directly, does not
give identical output with different partitions: normalization
and blend repetition change the recurrence. No universal monotonic
claim for actual gameplay.

![Speed-scaled blend, facing lag and basis edge cases](../research/figures/d1-homing-visual-orientation.svg)

## Basis reconstruction and arithmetic holds

The no-up/no-right entry normalizes the quick output q using the
ordinary integer root path, giving z. Old right/up are not inputs:
the running roll is not preserved by this path. If z.x=z.z=0 and
z is nonzero, right=(Q,0,0) and up=(0,0,-sign(z.y)*Q).
Otherwise normalize right=(z.z,0,-z.x); up=z cross right, with a
wide difference and one floor shift per component. No independent
normalization of the last up column.

Two exact synthetic boundary witnesses:

- Opposing axes f=(0,0,Q), v=(0,0,-8Q): b.z=Q-64F.
  At F=1023, 1024, 1025 it is +64, 0, -64 respectively.
  The nonzero cases reconstruct opposite forward directions.
  Zero reaches the zero-length branch before the forward-only
  matrix writes; the arithmetic model reports no reconstructed
  matrix. Debug handling and actual reachability are not inferred.
- Direct forward-only input q=(1,Q,1): ordinary root rounds to Q
  and z=(1,Q,1). The horizontal projection right seed=(1,0,-1)
  has integer rounded length 1; therefore reconstructed
  right=(Q,0,-Q), up=(-Q,2,-Q). Its right vector has squared
  length 2Q^2, not Q^2. The exactly vertical special branch
  instead yields exact unit axes. This is a fixed-point
  near-pole conditioning effect, not proof of corruption,
  rendering damage or a reachable live-weapon state.

Future snapshot qualification must establish which state can
reach the blend, checked addition/scaling, nonzero forward and
root domains. Do not equate any current orientation deviation
with malformed data. None of the prior write/recovery holds is
relaxed in this PR.

## Executed evidence and reproduction

Python 3.12.16; GCC 14.2 strict C89/UBSan. Reuse prior C89
arithmetic and root model; ordinary root compared with nearest
integer sqrt (not a C root differential), cross components
expressed as wide two-term dot comparisons against the existing
C plane-distance helper. No original executable or private inputs.

    B=out/homing-orientation
    mkdir -p "$B"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
    python3 modern/tools/verify_d1_homing_visual_orientation.py --library "$B/math.so" --source <original-source-checkout>
    python3 modern/tools/verify_d1_homing_visual_orientation.py
    python3 modern/tools/verify_d1_orientation_normalization.py
    inkscape docs/research/figures/d1-homing-visual-orientation.svg --export-width=1040 --export-filename="$B/homing-orientation.png"

Executed 15 exact fixed-velocity cadence outcomes, five coupled
outcomes, three one-visit examples, three opposing-axis times,
two vertical axes, zero and near-pole input, 5000 bounded
signed-vector cases. 112529 primitive C89 comparisons: 15405
multiply, 15418 add, 5181 quick magnitude, 61182 division,
15343 dot. Separate 15214 root-model comparisons, 14 pinned
original source blobs and working files. Python-only run and
existing normalization oracle (165906 root, 12022 basis
models) passed. No original-game/save replay, production
change or write authorization; CI reported separately.
