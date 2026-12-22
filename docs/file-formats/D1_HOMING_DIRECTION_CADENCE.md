# D1 homing conditional steering and lifetime cadence

[PR #255](https://github.com/ixylon88/DescentMaster-Revival/pull/255)
continues #54, [PR #253](D1_WEAPON_SPEED_LINEAR_PROFILE.md#equal-time-cadence-witness-pr-253)
and [PR #254](D1_HOMING_RETENTION_WINDOW.md).
This increment is a research-only mathematical witness, not a homing
simulation, save validator or change to the original game/port.

## Original source and conditional arithmetic

DOS source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.

| Source | Git blob | Evidence |
|---|---|---|
| [LASER.C 967–1008](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L967-L1008) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Selected-target steering, gain, extra lifetime deduction |
| [LASER.C 889–906](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L889-L906) | Same | Separate visual orientation blend |
| [VECMAT.ASM 331–352, 428–468, 631–696](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L631-L696) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Quick magnitude, signed component division, wide dot product, fixed scaling |
| [FIX.INC 74–85](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.INC#L74-L85) | `3a3517d114e8f76c163c2bf08857df04e57abf3d` | Fixed multiply/shift and division |
| [OBJECT.C 1918–2005](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1918-L2005) | `abecf7abceb472073d56a69375a301185520a731` | Ordinary life decrement and subsequent controller/movement order |

Let Q=65536, M(a,b)=floor(a*b/Q), D(a,b)=trunc(a*Q/b) for
positive divisor, and N(v) the quick-normalized vector. With sorted
absolute components a>=b>=c, let q=floor(b/4)+floor(c/8),
m=a+q+floor(q/2); for m>0 the components of N are D(v_j,m),
and for zero the source leaves the in-place zero vector unchanged.
Use checked representable arithmetic only; this study covers
bounded inputs, not machine wrap behavior at arbitrary extremes.

After a target has already been selected, define u=N(v), t=N(target
offset), original quick speed s=m(v). The resource maximum
speed is C; for the reached gain condition s+Q<C the speed becomes
min(C,s+M(C,floor(F/2))). Otherwise s is unchanged. The new
direction is N(u+k*t), where k=1 for the polygon weapon resource and
k=2 for the non-polygon branch. The additions occur **per visit**;
neither k nor t is multiplied by FrameTime. The velocity returned
before subsequent cap/physics is M(N(u+k*t)_j,s') for each component.

In ideal Euclidean geometry (not the fixed-point Quick algorithm),
the unsigned angle between u and the target direction is theta,
and the remaining angle after one blend is
atan2(sin(theta), k+cos(theta)). For k=1 and theta<180 degrees this
is theta/2; for k=2 the convergence near zero is approximately
one third per visit. At the opposite direction and k=1 the sum is
zero and direction is undefined. With k=2 the sum points toward
the target. Actual quick-normalized lengths are not generally
Euclidean unit lengths, so these identities are intuition rather
than an exact recurrence for the original code. Exact zero
cancellation is witnessed for antiparallel equal-axis inputs only;
this does not establish that target selection would reach that case.

## Additional life deduction is also cadence-sensitive

Calculate the raw dot d from u and t **before** the blend using
one wide sum then floor by Q. Let A=abs(Q-d). Additional
turn-related life deduction in one reached visit is

    L = 0                              if A <= Q/8
        M(16*min(A,Q/4),F)              otherwise

The comparison is strict; a single raw unit beyond either side of
Q +/- Q/8 changes the result. At the cap A>=Q/4, the multiplier
is 4Q, so L=4F within the ordinary range, not 2F as the
comment at LASER.C 990 suggests. This is **additional** life loss,
not ordinary life decrement or overall flight lifetime. The
original dot uses quick-normalized vectors, so abs(Q-d) is not
necessarily one minus an exact geometric cosine. The sampled
direction error and its resulting dot change with each visit;
even with explicit FrameTime weighting the accumulated extra
loss need not agree across cadence partitions.

## Equal elapsed-time witness

Initial velocity (0,8Q,0), constant target offset (Q,0,0),
positive max speed 8Q. Both input directions are initially axis
aligned, 90 degrees apart. Supply the target directly, do not
infer acquisition/retention. The target offset is held constant;
do not integrate position, wall/robot contacts, ordinary aging,
orientation updates, thrust, drag, later resource cap or target
motion. Repeatedly supply only the returned velocity to the next
conditional visit. The gain condition does not enter for the
cadence example (separate axis tests exercise it).
Partition T=4369 raw time units (~1/15 s) into n positive ordinary
visits, adding one raw unit to each of the first T mod n visits.

| Nominal Hz | Visits | k=1 final vx, vy (raw) | k=1 extra life (raw) | k=2 final vx, vy (raw) | k=2 extra life (raw) |
|---:|---:|---|---:|---|---:|
| 15 | 1 | 381296, 381296 | 17476 | 441504, 220752 | 17476 |
| 30 | 2 | 452786, 190645 | 17476 | 496686, 73583 | 14257 |
| 60 | 4 | 506404, 47654 | 11122 | 521202, 8167 | 7130 |
| 120 | 8 | 523142, 2967 | 5563 | 524199, 95 | 3567 |
| 150 | 10 | 523966, 735 | 4449 | 524224, 0 | 2852 |

| Nominal Hz | k=1 angular error (degrees) | k=2 angular error (degrees) |
|---:|---:|---:|
| 15 | 45.000000 | 26.565051 |
| 30 | 22.833467 | 8.426956 |
| 60 | 5.375858 | 0.897726 |
| 120 | 0.324950 | 0.010384 |
| 150 | 0.080372 | 0.000000 |

Angles are derived for illustration from the actual raw returned
velocity with atan2(vy,vx); none is used by the integer oracle.
At 60 versus 120 simulation Hz, k=1 extra life loss in this
example is approximately 0.16971 versus 0.08488 s; k=2
approximately 0.10880 versus 0.05443 s. A stronger and/or
more frequent turn reduces the time spent with large error in
this isolated example. This does **not** show overall missile
lifetimes or general monotonic behavior in the moving game.

![Geometric blend, angular error and extra lifetime deduction](../research/figures/d1-homing-direction-cadence.svg)

## Reproduction and limits

The independent bounded wide-integer model checks against the
already existing C89 quick magnitude, fixed signed add, division,
multiply and wide dot (using the plane-distance helper with
zero origin and bounded normalized components). No new production
C89 calculation is introduced; these are cross-checks of the
primitives, not execution of the original DOS controller. Local
GCC 14.2 strict C89/UBSan, Python 3.12.16; optional pinned source
checkout. From the repository root:

    B=out/homing-direction
    mkdir -p "$B"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
    python3 modern/tools/verify_d1_homing_direction.py --library "$B/math.so" --source <original-source-checkout>
    python3 modern/tools/verify_d1_homing_direction.py
    inkscape docs/research/figures/d1-homing-direction-cadence.svg --export-width=1040 --export-filename="$B/homing-direction.png"

Executed: 10 exact raw cadence outcomes, 24 additional life
boundary checks, eight alignment/opposition cases, six gain
boundaries, 5000 bounded signed-vector visits;
118395 C89 primitive comparisons (15242 quick magnitudes,
45570 divisions, 30119 additions, 5064 dots, 22400 multiplications).
13 original source blobs and working files match. The Python-only
run also passed. No original-game, private save or full integrated
controller test. No production change, new snapshot predicate,
workflow change, or write authorization; CI reported separately.
Remaining: target eligibility, visual orientation, relation of the
extra life deduction to aging/death, earlier object visits and
wall/contact effects.
