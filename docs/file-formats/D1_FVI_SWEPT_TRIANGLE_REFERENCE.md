# Finite swept-ball / closed-triangle reference for D1 FVI research

[PR #300](https://github.com/ixylon88/DescentMaster-Revival/pull/300),
continuation of [FVI-09](D1_FVI_FOLDED_FACE_CONTACT.md), [FVI-08](D1_FVI_TRANSPOINT_UV.md),
and the prior [ordinary](D1_PLAYER_ORDINARY_FACE_CONTACT.md) and
[special](D1_PLAYER_SPECIAL_FACE_CONTACT.md) historical contact contracts.
Tracking: [DOS #52](https://github.com/ixylon88/Descent/issues/52),
[Win64 audit #178](https://github.com/ixylon88/Descent-Win64/issues/178).
The independent model does not add a new defect ID or change a game/editor
runtime. It supplies geometric acceptance criteria for a future fix.

## Scope and input contract

Consider a closed Euclidean ball with nonnegative radius r and moving center

    P(t) = P0 + tD,   D = P1-P0,   0 <= t <= 1.

The wall is a finite union of nondegenerate **closed, two-sided triangles**,
with exact rational vertices. All input coordinates, radius and parameters
are integers or rational numbers; interpret an original 16.16 raw value x
as the exact rational x/65536, not a decimal approximation. We do not
quantize any result back to 16.16. Negative radius and degenerate triangles
are refused. Zero motion and zero radius are legitimate. No motion beyond
the given end; no inflation, fudge factors, one-sided wall policy, portal
traversal, object motion, collision response, material/texel or FVI result
lineage is introduced by this model.

A contact exists iff the distance from P(t) to at least one triangle is
<= r. Equality is included, also for an isolated tangency. At t=0 distinguish
strict initial overlap from exact initial touch, even when moving away;
neither is automatically a new impact. This is a geometric predicate,
not a decision to stop or damage the ship. Triangle winding does not
change it. Actual engine policy may intentionally differ.

## Closed feature domains

For triangle A,B,C let e=B-A, f=C-A, and G be the 2x2 Gram matrix

    G = [e·e  e·f; e·f  f·f].

The positive determinant rejects degenerate triangles. Orthogonal plane
projection is X(t)=A+u(t)e+v(t)f, where

    G [u(t),v(t)]^T = [(P(t)-A)·e, (P(t)-A)·f]^T.

u and v are affine in t. Keep this face candidate only on the intersection
of [0,1] with u>=0, v>=0, 1-u-v>=0. Every constraint is linear, so its
solution is a closed rational interval (possibly empty or a single point).
For each edge E0->E1, let g=E1-E0,

    s(t) = (P(t)-E0)·g / (g·g),
    X(t) = E0+s(t)g.

Keep it only where 0<=s<=1. All three vertices are constant candidates
over the entire interval. Endpoint equality is not discarded. The
resulting admissible feature set consists of at most seven intervals
per triangle, with affine foot points X(t)=X0+tV. Their point locations
are always in the closed triangle. This deliberately does not choose
only the first violated edge or use the projected plane point's
distance to an edge.

**Completeness:** a closest point exists on a compact triangle. It is
unique for a fixed center (strict convexity of squared Euclidean distance
on the triangle). It lies in the relative interior of one of the
triangle's face, edges or vertices. In the first two cases, a minimizer
must be orthogonal to that feature's affine span, because sufficiently
small motion in either span direction is feasible there. Thus it is
among the admissible candidates above; in a vertex case the point is
explicitly listed. Conversely every admissible candidate belongs to the
triangle. Consequently, the union of candidate contacts is exactly the
contact set of the finite triangle (and taking the union over triangles
preserves the result). No extra Voronoi-region or winding assumptions
are needed for this existential union.

## Exact time test and earliest event

For an admissible affine foot, squared distance minus squared radius is
the convex quadratic

    g(t) = |P(t)-X(t)|²-r² = a t²+b t+c,
    W=P0-X0, U=D-V,
    a=U·U, b=2 W·U, c=W·W-r².

On each admissible closed interval intersected with [0,T], compute the
minimum exactly: use t=-b/(2a) clamped to the interval for a>0, and a
constant/linear endpoint test otherwise. The prefix predicate

    B(T) = exists t in [0,T], exists admissible feature: g(t)<=0

is monotone even if the ball arrives and departs **between** the motion
endpoints. A point-sampled overlap predicate at T is not monotone.

For any hit feature, if g(lo)<=0 its earliest event is lo. Otherwise it
has a positive quadratic coefficient and its earliest event is the smaller
root (-b-sqrt(b²-4ac))/(2a) on the admissible interval. The root is rational
iff the exact nonnegative rational discriminant has both a square numerator
and a square denominator in lowest terms; use integer isqrt for this test.
A zero discriminant is a rational tangency. A rational earliest candidate
wins globally if no irrational candidate has a hit in its prefix; an
irrational time cannot tie a rational time.

If the globally earliest time is irrational, bisect the prefix predicate
over [0,1]. With k iterations the returned exact rational enclosure satisfies

    B(lo) = false, B(hi) = true, hi-lo = 2^(-k).

Default k=48; randomized tests use 32; supported range 1..128. These are
enclosures of the first **time**, not a fabricated sampled contact at hi.
Even the center at hi need not be overlapping in an arbitrary prefix
predicate. No exact center, UV, contact point or normal is returned for
unresolved nonrational time. Report a conservative set of primitive/triangle
candidates that have a contact in the upper prefix; ties and near-equal
times are not resolved by arbitrary ordering. For rational time, the
exact center and nearest point of each contacting triangle can be
evaluated; barycentric zero weights classify geometric vertex/edge/face
rather than the candidate primitive name. For positive-radius exact
boundary contact, (P-X)/r is the unit direction from surface to center,
not necessarily the engine's wall normal or response direction.
A zero radius or strict initial overlap has no such defined direction.

When several triangles touch at one time, retain **all** touching triangle
records, even when the geometric point is shared; separate triangle
identity, local feature key, barycentric coordinates, point, squared
distance and optional normal. A corner can yield two distinct points
and directions at the same earliest time. Do not select one solely
because its array index is lower. The material policy may later require
different information from the physical feature.

## Separate exact verification by distance minimization

The prefix predicate is independently checked by a second formulation:

    min |P0+t(TD) - (A+ue+vf)|²,
    0<=t<=1, u>=0, v>=0, u+v<=1.

The parameter domain is a compact triangular prism. Enumerate the three
movement strata (start, end, closed segment) crossed with seven triangle
strata (vertices, edges, face). For each pair, the displacement is
W+Mx for zero to three free parameters. Solve the normal equations
M^T M x = -M^T W by exact rational elimination. Retain the solution
only when it belongs to its closed parameter domain. This is separate
from the feature-time interval and quadratic-root computation.

If the Gram matrix is singular, a nonzero null direction of M preserves
the displacement. A minimizing point in the relative interior can be
moved along this direction to a boundary of its compact stratum without
changing the objective. Repeating on lower-dimensional strata yields a
nonsingular represented minimizer (possibly a vertex). Thus skipping a
singular affine solve does not lose the minimum on this bounded prism.
This handles stationary motion and parallel direction without substitutes
or comparing near-zero floats. The minimum over retained candidates is
the true squared distance of the finite center segment to the triangle,
so the independent prefix decision is minimum<=r². This verifier does not
need an actual DOS or Win64 engine result as its geometric truth source.

## Witnesses

The tested geometry of FVI-09 from #299 uses ABC and CDA with
A=(0,0,0), B=(4,0,0), C=(4,4,0), D=(0,4,-1) and movement
(3/2,2,2) to (3/2,2,7/16), radius 1/2. The new union oracle is clear,
and the prism formulation independently gives minimum squared distance
81/256 for ABC and at least 9/32 for CDA. Both are greater than 1/4.
This is the same historical defect as #52; not a new DOS bug. A longer
motion down to z=0 with the same radius does have a later geometric
impact; the bounded prefix before the bracket is clear for both faces.
The previously executed port-core witness remains in #299 and is not
re-executed in this increment.

A different **genuine** edge contact with exactly representable 16.16
inputs makes clear why rejecting all historic EDGEs would be wrong.
Use triangle A=(0,0,0), B=(4,0,0), C=(0,4,0), center at
(2,-3/8,2) moving to (2,-3/8,0) and radius 5/8. The closest point at first
contact is (2,0,0) on AB, with in-plane distance 3/8. Its center height
satisfies z²+(3/8)²=(5/8)², so z=1/2, t=3/4. The previously qualified
ordinary fixed-point model instead returns EDGE at z=5/8, t=11/16.
Difference in normalized movement time is 1/16; the finite sweep does
really hit later. This is a local primitive comparison, not a complete
valid original-mine trace or a distinct defect from FVI-09.

An isolated tangent against vertex A has center
(-3/10,-2/5,1-3t) and r=1/2. Squared distance difference is
(1-3t)², which vanishes exactly at t=1/3 only.
Both endpoint balls are clear; sampling a finite time grid need
not find t=1/3. The closed-interval minimum and rational root do.
This mathematical fixture uses arbitrary rationals, not an asserted
16.16 engine input. A separate irrational edge fixture with gap 1/4,
radius 1/2 and z moving from 2 to 0 gives z=sqrt(3)/4 and
t=1-sqrt(3)/8; its first time is certified by a 48-step bracket.

Additional controls cover a face, an actual vertex impact, endpoint
touch, a zero-radius point ray, parallel entry, start contact moving
inward/outward, initial overlap, stationary touch/clear, empty mesh,
shared diagonal, simultaneous distinct points/directions, competing
rational/irrational time candidates, invalid radius and degenerate face.

## Reproduction, CI and future use

```sh
python3 modern/tools/verify_d1_swept_triangle_reference.py --self-test
python3 modern/tools/verify_d1_fvi_folded_face.py --self-test
```

Python 3.12.16; standard library only. The first command includes the
historical ordinary local comparison by importing the prior bounded
model; the new oracle and its independent prism verifier do not use
its arithmetic. No source download or asset required. Both commands
were executed locally. New checks: 240 deterministic randomized sweeps,
960 exact prefix comparisons between distinct formulations, plus exact
time/bracket checks and winding reversal for every sweep. Results:
157 clear, 29 initial overlap, 54 impacts (one exact rational, 53
irrational enclosures); 30 exact events including initial overlap.
All named controls above pass. No random initial touch in the 240
cases (named controls cover it). Public research Linux/C89 workflow
adds the new data-free command; public CI is reported separately.
No private workflow, game execution, shipped-level sampling,
new production validation gate or fixed-point arithmetic profile.

Future runtime observation should preserve, independently of this model:
source identity and exact effective query radius/start/end, segment/side/
triangle identity and split winding, individual start/end masks, branch,
selected geometric feature and validity, native candidate center,
projected membership point and closest edge sample (if actually valid),
material/UV input, final FVI result and lineage. Feed these into the
reference offline with explicit topology/material/one-sided policy.
The oracle is not designed for real-time C89/Watcom integration;
precision reduction, bounded arithmetic, conservative error policy,
finite contact response and game compatibility require their own work.
The actual instrumented DOS run stays deferred in [#50](https://github.com/ixylon88/Descent/issues/50).
