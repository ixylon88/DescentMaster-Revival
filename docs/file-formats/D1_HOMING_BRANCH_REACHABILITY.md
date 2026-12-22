# D1 Homing: conditional branch reachability

[PR #257](https://github.com/ixylon88/DescentMaster-Revival/pull/257)
continues #54 and the [retention](D1_HOMING_RETENTION_WINDOW.md),
[steering](D1_HOMING_DIRECTION_CADENCE.md) and
[orientation](D1_HOMING_VISUAL_ORIENTATION.md) witnesses from #254–256.
It combines their arithmetic and the surrounding local branch predicates.
It does **not** establish history reachability from a real game launch,
execute original gameplay, classify a real save or relax any write hold.

## Pinned source and scope

DOS revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.

| Source | Git blob | Evidence |
|---|---|---|
| [OBJECT.C 1901–1952, 1988–2005](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1901-L2005) | `abecf7abceb472073d56a69375a301185520a731` | Ordinary aging before controller, second negative-life check before movement |
| [LASER.C 911–1008](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L911-L1008) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Early death, slow-retirement, straight interval, target, steering, lifetime deduction, orientation |
| [LASER.C 491–528, 650–668, 681–734](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L491-L528) | same | Retention and search angular conditions; phase on slot |
| [LASER.H 218–224](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.H#L218-L224) | `a45d375468243db7f18c52c2623d6f363fea4e14` | Strict age gate with Q/8 |
| [PHYSICS.C 455–468, 548, 586–591, 938–946](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L455-L468) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | Rotation early exit before matrix fix, physics calls rotation, wall response changes velocity |
| [VECMAT.ASM 428–468, 631–678, 1084–1133](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L1084-L1133) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Quick norm, dot, basis |
| [FIX.ASM 1163–1323](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L1163-L1323) | `b7d5498fdd115669902d87ad84b7833f72abf0ac` | Integer root |

Scope is a supplied occupied, unflagged, finite-lifetime nonflare
polygon Homing weapon with positive synthetic resource max speed
8Q, Q=65536, ordinary raw F in [436,13107], bounded arithmetic,
single-player, supplied valid eligible and visible target (or
hypothetical supplied eligible search candidate), no clock wrap,
no side effects from other objects. A later cap, actual physics,
geometry/visibility query, explosion, resource availability and
launch/save history are **not executed**. The test only checks local
branches and arithmetic, not these external assumptions. Distinct
phase predicates use signature for slow retirement and slot for
re-search. Retention does not need the re-search phase.

## Opposite flight is not opposite facing

For f=(0,0,Q), old v=(0,0,-8Q), target offset (0,0,32Q),
ordinary F=1092, age=8193, pre-aging life L=Q:
the angular retention dot is Q, even though the velocity-target
dot is -Q. The speed is above the slow-retirement guard.
Conditionally retaining this target yields u+t=(0,0,0) in the
polygon steering addition. Its quick norm stays zero. The
subsequent scaled velocity is zero, the extra life deduction is
4F, and the orientation sum is the **old nonzero forward**.
The new matrix is the exact original axial basis.

For a nonpolygon steering weight of two, the same arithmetic
instead gives +8Q on z; that resource does not take this
orientation call. Conversely, an opposite target offset with
the same old forward fails the angular retention and complete
search tests even if the old velocity is aligned to that target.

This sharpens #256: the direct orientation input (0,0,-8Q)
is **not** the output from this opposing-flight example. More
generally for the restricted f=t=(0,0,Q) angular geometry,
the normalized old velocity has z>=-Q; hence the summed
steering z is nonnegative. Further quick division and
nonnegative speed scaling preserve that sign, and the blend
has b.z>=Q. The zero-matrix-input example cannot arise under
that restricted geometry. This is not a global impossibility
proof for oblique target/facing vectors or arbitrary saved state.

If a subsequent visit hypothetically still has zero velocity,
positive speed and a matching signature phase, slow retirement
occurs before steering. With the other three residues and
the eligible forward target, a still-live, old-enough object
takes the acceleration branch and has pre-cap scaled velocity
(0,0,4368) at F=1092; subsequent physics can change it.
Wall response can alter velocity separately from facing
([PHYSICS.C 938–946](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L938-L946));
this observation is not evidence that a specific stock polygon
Homing resource really bounces or reaches the supplied state.

## Lifetime is checked twice in the object visit

In the finite-lifetime example, ordinary aging subtracts F
before the weapon controller, then the turn deducts at most
4F. The strict initial negative check may preempt steering.
If life first becomes negative during steering, the subsequent
orientation call still executes before control returns; the
outer object visit then marks death and skips normal physics.
Do not infer the number of actual explosion calls from this
arithmetic (both sites may call the explosion helper; side
effects are not modeled). Equality at zero is not expired.

| L before ordinary aging (F=1092) | Result | Remaining |
|---:|---|---:|
| 1091 | pre-expired; no steering | -1 |
| 1092 | steering + orientation, then expired | -4368 |
| 5459 | steering + orientation, then expired | -1 |
| 5460 | reaches the movement check with zero | 0 |
| 5461 | reaches the movement check | 1 |

The straight-age comparison at age 8192 does not yet enter
tracking; age 8193 does if earlier prerequisites pass. This
is the actual 1/8 s threshold rather than the stale comment.

## Near-pole basis can be reached by the chained local arithmetic

Choose an exact old basis with right=(Q,0,0), up=(0,0,-Q),
forward=(0,Q,0). Set v0=(24,8Q,24), target offset
(96,32Q,96), age=8193, L=Q. The supplied nonangular
prerequisites remain assumptions. Across all ordinary F,
the angular retention dot is 65534 (above the entire threshold
range); the velocity-target dot is 65532, so no extra lifetime
deduction. The steering output is (16,524292,16).
This is before the optional cap, with magnitude close to 8Q.

| F | Blend b raw | Forward raw | Right length |
|---:|---|---|---:|
| 1023 | (1,131008,1) | (0,Q,0) | 1 |
| 1024 | (2,131072,2) | (1,Q,1) | sqrt(2) |
| 1025 | (2,131136,2) | (0,Q,0) | 1 |
| 1092 | (2,135424,2) | (0,Q,0) | 1 |
| 1093 | (2,135488,2) | (0,Q,0) | 1 |

The quick-normalized horizontal components are exactly 1
at F=1024 and 0 at either adjacent F. The following usual
integer-root normalization preserves them in these cases.
At F=1024 the constructor gives right=(Q,0,-Q), up=(-Q,2,-Q),
forward=(1,Q,1). This is #256's near-pole direct input, now
obtained **after** the checked angular gate and correct steering
and blend, starting at an exact basis. The right squared
length is 2Q^2 despite minute forward tilt.

Exhaustive scan of the 12,672 ordinary integer F values for
this single input pair (not all possible inputs):

| Raw F intervals (inclusive) | Count | Forward | Right length |
|---|---:|---|---:|
| 436–1023 | 588 | (0,Q,0) | 1 |
| 1024 | 1 | (1,Q,1) | sqrt(2) |
| 1025–1535 | 511 | (0,Q,0) | 1 |
| 1536–13107 | 11572 | (1,Q,1) | sqrt(2) |

For a second supplied pair v0=(32,8Q,32), target offset
(128,32Q,128), the angular retention dot is 65533 and
both F=1092 and F=1093 yield that same pathological basis
after steering output (24,524297,24). Thus the effect is
not excluded by fixed 60-Hz-sized increments.

![Conditional branch witnesses and near-pole threshold](../research/figures/d1-homing-branch-reachability.svg)

In [PHYSICS.C 455–468](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L455-L468)
the rotational routine returns early when both rotational
velocity and thrust are zero, before
[the matrix repair at line 548](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L548).
A matrix repair therefore cannot be assumed on every visit.
Whether this matrix survives all later operations, is rendered
or is saved in actual gameplay is still unproven.

## Consequence for snapshot qualification

The proof levels are distinct: direct arithmetic input (#256),
local checked-branch conditional witness (this PR), and full
history/real-save reachability (not established). A globally
required near-unit length for every matrix column or forward
parallel to velocity would exclude these conditional outcomes
without modeling producers. Keep qualifications resource- and
path-specific; no positive/negative write decision from the
witness alone. No production C89 changes, no change to Win64
and no private data.

## Reproduction and executed tests

Python 3.12.16; GCC 14.2 strict C89/UBSan. Repository root:

    B=out/homing-branch
    mkdir -p "$B"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_object.c -o "$B/object.so"
    python3 modern/tools/verify_d1_homing_branch_reachability.py --library "$B/math.so" --source <original-source-checkout>
    python3 modern/tools/verify_d1_homing_branch_reachability.py
    python3 modern/tools/verify_d1_homing_cadence.py --library "$B/object.so" --source <original-source-checkout>
    python3 modern/tools/verify_d1_homing_visual_orientation.py --library "$B/math.so" --source <original-source-checkout>
    inkscape docs/research/figures/d1-homing-branch-reachability.svg --export-width=1080 --export-filename="$B/reachability.png"

New witness passed: 577138 arithmetic comparisons with existing
C89 primitive helpers (263160 div, 60143 dot, 114220 add,
63460 quick magnitude, 76155 multiply), 24278 root-model checks
against independent integer square root (not a C root differential),
12,672 raw F values, exact opposition/phase/age/lifetime cases,
five first-pair and two second-pair near-pole outcomes. Fourteen
pinned source blobs and working files. Python-only run matched.
Previous retention witness 12,672 exact C89 thresholds and
six invalid calls passed; previous orientation witness 112529
C89 primitive comparisons, 15214 root-model comparisons passed.
CI separately; new Python witness is run locally. No original-game
or real save replay.
