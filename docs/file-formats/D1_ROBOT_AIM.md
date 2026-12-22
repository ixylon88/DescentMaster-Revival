# D1 Registered: robot aim, difficulty scatter and unreachable leading

Research increment for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
Scope: published Registered D1 source at
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; read-only analysis of a
reached aiming calculation, not an engine simulation or editor write
authorization. No original executable or port was run.

## Pinned evidence

| Source | Relevant lines |
|---|---|
| [AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1285-L1400) | 1285–1318 early guards; 1340–1374 scatter and nominal lead; 1381–1400 shot attempt and subsequent effects; 2634–2693 firing decisions; 2805–2814 gun-point selection |
| [ROBOT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.C#L169-L214) | Animated gun origin |
| [LASER.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L419-L449) | Launch segment/obstruction check |
| [GAME.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.H#L248) | NDL=5; line 289 difficulty indices 0 (easiest) through 4 (hardest) |
| [GAME.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2164) | Source comment documents 15-bit rand range |
| [VECMAT.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L568-L581) | 262–272 vector subtraction; 568–581 direction; 631–657 quick normalization |
| FIX.H, FIX.INC | 16.16 arithmetic |

The witness verifies all eight exact Git blobs and working file hashes.
Assume bounded, representable intermediate values and supplied draws
in 0..32767. No RNG distribution, seed, implementation or global draw
sequence is claimed.

## Reached calculation

Let Q=65536, B the shared believed player position (not necessarily
actual player position; see [cloak history](D1_CLOAK_BELIEF_HISTORY.md)),
G the supplied fire point, D the difficulty index and k=4−D.

Three draws independently specified as r_x, r_y, r_z define the raw
target T_i = B_i + 4k(r_i−16384). The fourth draw selects the nominal
direct branch if greater than 16384, otherwise the intended lead
branch. In that branch the original vector subtraction uses T as
both operands: T−T=(0,0,0). Further, the component checks apply abs
to the Boolean comparison, not to the signed component. All three
comparisons 0 < Q are true, so the fallback always executes.

Consequently the reached aim in either path is exactly the same
quick-normalized T−G. The code containing weapon speed times FrameTime
is unreachable on this path. This is stronger than a statement of
imprecise prediction: no velocity-based leading is reached at all.
This does not say that weapons cannot home after creation, that actual
player movement cannot change B before a later call, or that overall
robot combat is frame-rate independent.

The fourth draw is still consumed, even when difficulty eliminates
scatter. There are 16383 direct labels and 16385 fallback labels in
the set of 32768 possible fourth draw values; zero reach leading.
These are cardinalities, not empirical frequencies.

Quick normalization uses the existing, previously qualified magnitude
approximation, not Euclidean norm: sort absolute components x≥y≥z,
m=x+floor(3(floor(y/4)+floor(z/8))/2); divide signed components by m
in 16.16, truncating towards zero, if m>0. For coincident target and
gun the vector remains zero; no conclusion about creating a valid
projectile from it follows.

![Reached and unreachable aim paths](../research/figures/d1-robot-aim-branches.svg)

### Explicit defect classification (follow-up PR #267)

The self-subtraction is a logic defect relative to the documented
intention to lead a moving player. The absolute-value call on the
Boolean comparison is a distinct, latent logic defect: for a
hypothetical component of −Q, the actual test is true and the
intended symmetric magnitude test is false. The first defect masks
the second because it forces all components to zero. The
unreachable branch is the consequence, while the fourth RNG draw
is compatibility-relevant original behavior, not a defect to remove.
See the [subsequent bounded witnesses and firing-clock analysis](D1_ROBOT_FIRE_CLOCK.md)
and [Descent-Win64 #150](https://github.com/ixylon88/Descent-Win64/issues/150).
No original behavior is changed and no executable-wide claim is made.

## Scatter is a spatial offset, not a fixed cone

| D | k | Minimum raw | Maximum raw | Mean raw if r uniform |
|---:|---:|---:|---:|---:|
| 0 | 4 | -262144 | 262128 | -8 |
| 1 | 3 | -196608 | 196596 | -6 |
| 2 | 2 | -131072 | 131064 | -4 |
| 3 | 1 | -65536 | 65532 | -2 |
| 4 | 0 | 0 | 0 | 0 |

For k>0 each component has 32768 distinct offsets with step 4k.
The maximum is k(Q−4), not +kQ. The uniform-draw mean is −2k raw.
A continuous symmetric interval or conical angular noise would not
be an exact replacement. The support lies in an axis-aligned box;
no assumption of independence or realized uniform distribution of
the original generator is required for these bounds.

For a deliberately ideal planar example, G=(0,0,0), B=(L,0,0),
D=0 and draws (16384,0,16384), the target becomes (L,−4,0)
in world units. The geometric angular deviation is
atan2(−4,L): at L=10, 40, 100, approximately −21.8014°,
−5.7106°, −2.2906°. Raw quick-normalized vectors differ slightly
from ideal direction because of quantized division. These are
geometric witnesses, not measured weapon accuracy or a firing
eligibility range.

## Why gun position matters

The selected gun may sit off-center and move with animated submodels.
`calc_gun_point` begins with the gun's local point and submodel ID,
then walks to root 0. For each non-root submodel, it rotates by the
transposed animation matrix and adds the submodel offset. Finally it
rotates by the transposed object orientation and adds object position.
This is the actual world-space G in the ordinary selected-gun path,
not a ray parallel to the object's forward vector.

For an abstract example with body center (0,0,0), G=(0,2,0),
B=(10,0,0), D=4 and centered draws, aiming from center gives
raw (65536,0,0), whereas from G the quick-normalized direction is
(60963,−12192,0). A parallel forward line from G would pass
two units to the side of B; the reached direction points toward B,
up to integer quantization. No animation matrix is evaluated in
the witness itself.

![Gun origin and distance dependence](../research/figures/d1-robot-aim-geometry.svg)

## Shot attempt versus successful creation

The suffix is reached only after the firing dispatcher and the
routine's own guards. On the ordinary gun selection at AI.C:2806,
next_fire ≤ 0, distance < 200Q, nonzero gun count and non-melee
attack type are required; otherwise visibility starts at center
and gun_point is zeroed. The direct visible firing branch has
additional tests (including dot ≥ 7Q/8); the homing alternative
has a distinct eligibility contract. They are not modeled here.

The calculated vector is passed to the launch helper. The helper
casts from parent center to supplied G, starting in the parent's
segment, with zero radius and transparent-wall/object flags.
If the intersection is not HIT_NONE or the reported segment is
−1, it returns −1; otherwise the returned hit point and segment
are passed to weapon creation. This checks the muzzle path, not
the entire line to T. The caller does not test the returned
object index before raising an awareness event and setting its
next-fire clock (and, for bosses, advancing teleport eligibility).
Therefore a reached aim or consumed shot opportunity is not proof
of a created weapon or a hit. Those downstream timing/state
transitions warrant a separate research increment.

## Snapshot relevance and limits

Aiming depends on resources (gun geometry and weapon/robot types),
pose, current selected gun, current belief and reached random
draws. A save is a state snapshot, not an execution trace.
The earlier study of the shared cloak table distinguishes the
serialized slot data from transient B; neither this witness nor
a defensible editor validity check can infer a unique future aim
from the table alone. Do not repair the self-subtraction, remove
the redundant RNG draw, or change scatter semantics under cover
of save validation. No editor or port behavior is changed.

## Reproduction

PR [#266](https://github.com/ixylon88/DescentMaster-Revival/pull/266).
From the repository root, with a separately obtained pinned source
checkout:

```sh
B=$(mktemp -d)
src=/path/to/pinned/descent-source
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
python3 modern/tools/verify_d1_robot_aim.py --source "$src"
python3 modern/tools/verify_d1_robot_aim.py --source "$src" --library "$B/math.so"
```

Local tools Python 3.12.16 and GCC 14.2.0. Both runs pass:
8 pinned source blobs and working files; 163840 component offsets;
32768 fourth-draw cases; 7160 additional bounded comparisons
with independent reduced integer equation; exact geometric
witnesses and 279549 arithmetic operations (second run checked
against the existing C89 helpers under UBSan). This is a bounded
model supported by source inspection, not execution of the
original AI, collision queries, random generator or executable.
