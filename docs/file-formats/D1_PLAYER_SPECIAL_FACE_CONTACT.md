# D1 Registered v7: player starting-overlap face contacts

[PR #248](https://github.com/ixylon88/DescentMaster-Revival/pull/248),
follow-up to [PR #247](D1_PLAYER_ORDINARY_FACE_CONTACT.md) and
[issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).

The previous increment covered ordinary first-segment face candidates.
This increment qualifies the distinct player special-contact arithmetic
at the exact maximum ordinary FrameTime (13107 raw). It is not a full
FVI run, a wall/portal decision or a certificate for every frame.

## Source and branch selection

Pinned DOS source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
The [previous contract](D1_PLAYER_ORDINARY_FACE_CONTACT.md#source-evidence-and-scope)
records exact Git blobs, fixed-point definitions and the rounded root proof.
Additional relevant locations in the same pinned revision:

- [PHYSICS.C 597](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L597):
  enables the special path for player physics, not other object types.
- [FVI.C 239–253](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L239-L253):
  original overflow guard; [517–656](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L517-L656):
  determinant, closest-line parameters, special branch.
- [FVI.C 895–918](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L895-L918): initial center and entry sentinel;
  [1094–1146](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1094-L1146): end-mask selection, then start-mask choice.
- [VECMAT.ASM 519–624](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L519-L624),
  [660–773](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L660-L773):
  normalized vectors, dot and cross.

Both start and end individual face bits must be set. Respect the
initial entry sentinel -2 (skip external children), the exact cyclic
triangle/quad winding and shared anchor. Project the **start center**
A, not the ordinary plane-contact point. An empty projected outside
mask takes the existing ordinary fallback. Otherwise only the first
marked edge V0,V1 is considered.

![Special closest-distance, failed parameters and returned point](../research/figures/d1-player-special-contact.svg)

## Raw arithmetic

Let Q=65536, D=B-A, E=rounded length(V1-V0), M=rounded length(D),
e=normalize(V1-V0), m=normalize(D), w=A-V0. The normalized components
use truncation toward zero; a zero vector stays zero. All geometric
subtractions, lengths and fixed operations must fit the established
32-bit prerequisite domain; do not rely on wrap.

    c_i = floor((e_j*m_k - e_k*m_j)/Q)   (cyclic i,j,k)
    C   = floor(sum(c_i*c_i)/Q)

The six determinant terms for u=m or u=e are evaluated in this order:

    det(w,u,c) =
        F(w.x,F(u.y,c.z)) - F(w.x,F(u.z,c.y))
      - F(w.y,F(u.x,c.z)) + F(w.y,F(u.z,c.x))
      + F(w.z,F(u.x,c.y)) - F(w.z,F(u.y,c.x))

where F(x,y)=floor(x*y/Q). The two fixed floors per term and signed
left-to-right accumulators are material. Do not substitute a single
wide real determinant. For C>0, the historical guard on each determinant
d checks abs(d)*C >= 2^47 (within the non-MIN signed32 domain).
It is not the true quotient bound. When it passes, the divided parameter
is trunc(d*Q/C); it must itself fit signed32.

The historical helper returns failure when C=0 or either guard fires,
before assigning one or both output parameters. **The caller at FVI.C
611 does not check that return value** before consuming move_t at 615.
A nonzero c can still have C=0. For example, e=(Q,0,0), m=(Q,1,0)
gives c=(0,0,1), C=0. This is a source-level unassigned-parameter
defect on the reached branch, not evidence that a particular executable
crashes, or that all parallel motion reaches that branch. The editor
neither invents a parameter nor silently turns failure into NONE.

On successful parameters t=edge_t, s=move_t:

1. If s<0, return NONE before evaluating M+r; otherwise check the
   signed sum M+r and return NONE if s>M+r.
2. Sample X=V0+F(e,clamp(t,0,E)), Y=A+F(m,min(s,M)).
3. Calculate the rounded distance d=length(X-Y).
4. The raw signed product 15*r must fit before division by 20; the
   reached radius limit is floor(MAX32/15)=143165576, not a global
   object-size bound. Return NONE if d>=floor(15*r/20).
5. Otherwise return EDGE with P=A+F(m,s-r). Use the **unclamped** s.
   P may lie behind the start, or differ from the clamped sample Y.

No vertex-only suppression from the ordinary branch is added to this
special path. The ordinary fallback retains ordinary semantics.

## Implementation and evidence

The C89 primitive uses the existing limb/product, signed-add, rational
division and rounded-length routines. No floating point, 64-bit C
type, original game code or assets added. The shared first-segment
adapter selects `end & ~start` for ordinary, `end & start` for special.
The exact-maximum diagnostic runs after all prior mask and ordinary
contact gates; both reports are conditional arithmetic prerequisites.
It returns UNSUPPORTED with distinct sections:

- `player FVI special undefined parameters`: the original helper would
  return failure before assigning all parameters.
- `player FVI special contact profile`: safe arithmetic could not be
  established (including the signed radius product or division).

Neither diagnosis proves file corruption. Earlier diagnostics and
structure-only/non-coordinate preview remain unchanged. No new gate
is applied solely to a shorter possible frame.

Synthetic witnesses: for Q-square in z=0 with A=(Q/2,-Q/4,z),
B=(Q/2,Q/4,z), r=Q/2, z=24575 returns EDGE at (Q/2,-Q/2,z);
z=24576 or 24577 returns NONE. With parallel movement or +1 raw
lateral displacement, the same selected edge produces INDETERMINATE.
The tiny triangle (0,0,0),(1,1,0),(0,2,0) separately exercises the
first and second determinant guards (oracle and C tests).
The synthetic unit-cube snapshot A=(Q/2,-1,Q/8), velocity=(Q,0,0)
and r=Q/4 produces an undefined-parameter hold at 13107; vy=6
also holds (raw displacement 1), vy=Q resolves the parameters.
External side 4 skips the candidate; zero radius or inactive state
controls do not reach the new hold. The wide-cube r=Q former ordinary
control no longer passes: it bypasses that ordinary candidate but the
new special arithmetic profile holds. Six MAX32-1 mask boundary
controls likewise pass the mask subtraction but hold later at the
special contact prerequisite. This is new coverage, not a change to
the prior mask arithmetic.

See [reproduction](../../modern/tools/README.md#d1-player-starting-overlap-face-contacts).
Local GCC 14.2.0 strict C89/UBSan: 84 arithmetic, 81 point and 445 structure
checks; Python 3.12.16: 24,013 primitive comparisons (12,822 NONE, 581 FACE,
1,538 EDGE, 8,430 arithmetic holds, 642 indeterminate), 6,004 actual
mask/segment comparisons (4,853 checked, 1,149 arithmetic holds,
2 indeterminate); all three layouts. 7 new streaming and 6 new
installation observations, including input byte preservation and
unchanged preview. Native Windows preflight and coherent V3 recovery
receive added cases through existing CI steps; the new standalone
Python oracle was run locally. CI workflow unchanged; CI status is
recorded separately in the PR.
No private reference save or original-game execution in this increment.

Remaining: actual shorter-frame contact arithmetic, objects, recursive
segment traversal, portal/door semantics, hit selection and collision
response, later frames and controls. No production write authorization.
