# D1 Registered v7: ordinary finite-radius face contacts

[PR #247](https://github.com/ixylon88/DescentMaster-Revival/pull/247),
follow-up to [PR #245](https://github.com/ixylon88/DescentMaster-Revival/pull/245),
[first wall-mask prerequisites](D1_PLAYER_FIRST_FVI_MASKS.md), and
[issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
This increment models an **ordinary** line-to-face call in the initial
segment at the exact maximum ordinary frame, not full FVI or all-frame
contact safety. The previous all-frame mask certificate remains intact.

## Source evidence and scope

Pinned DOS source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
The optional test probe checks the actual working files as well as blobs.

| Source / lines | Exact Git blob | Evidence |
|---|---|---|
| [FVI.C 239–314](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L239-L314), [334–515](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L334-L515) | `b80747581e13ce2c2af220b410a66d2cd896d925` | Offset plane, rational displacement, projected polygon, first outside edge, endpoint-only suppression |
| [FVI.C 565–595](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L565-L595), [895–918](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L895-L918), [1094–1146](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1094-L1146) | same | Initial entry sentinel -2, start/end individual face bits, distinct special branch |
| [GAMESEG.C 427–472](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C#L427-L472) | `8d58e7ec4decb4ea60e936fcca00799379361b96` | Exact cyclic order of faces; common split-diagonal anchor |
| [VECMAT.ASM 355–421](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L355-L421), [519–564](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L519-L564) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Signed shifted scale/add, rational IDIV, distance, exact normalized edge |
| [FIX.ASM 928–946](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L928-L946), [1163–1323](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L1163-L1323) | `b7d5498fdd115669902d87ad84b7833f72abf0ac` | Newton initial guess, 16-/32-bit unsigned division and remainder-aware termination |
| [FIX.INC](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.INC) | `3a3517d114e8f76c163c2bf08857df04e57abf3d` | Fixed multiply/shift and division macros |

## Offset plane and polygon

![Sphere, offset plane, projected face and edge/vertex cases](../research/figures/d1-player-ordinary-contact.svg)

Reuse [the existing line-plane and projected-edge primitives](D1_EXPLOSION_TARGET_UNION.md#plane-and-projected-edge-arithmetic-diagnostics-pr-175).
With Q=65536, inward normal n, plane anchor q, raw centers A and B,
nonnegative radius r and displacement D=B-A:

    N = dot(n,A-q) - r
    K = -dot(n,D)
    k = trunc(Q*N/K)
    P_i = A_i + trunc(D_i*N/K)
    C_i = P_i + floor(-n_i*r/Q)

The original guards reject parallel motion, a fraction above one and
certain unsafe large quotients/products. A negative fraction is **not**
a generic rejection. P is the returned sphere center at the offset
plane, C the sampled point on the actual polygon plane. Preserve the
exact rational step, not `fixmul(D,k)`. The signed projection is also
important: `floor(-n_i*r/Q)` may be one raw unit below
`-floor(n_i*r/Q)`. No real-valued normal/plane substitution.

Using the existing dominant-axis projection, compute each directed
edge determinant as two independently shifted products followed by
checked subtraction. If no outside bit is set, the ordinary call
returns FACE. Otherwise the **first** set bit determines the edge;
no search for a nearer alternative. The original face lists (indices
into the side's local four vertices) are:

| Side | Face 0 | Face 1 | Plane anchor |
|---|---|---|---|
| QUAD | 0,1,2,3 | — | smallest global vertex ID |
| TRI02 | 0,1,2 | 2,3,0 | smaller global ID of 0,2 |
| TRI13 | 3,0,1 | 1,2,3 | smaller global ID of 1,3 |

Even a cyclic rotation of the same triangle can change the first
outside edge. Reuse the canonical side/normal reconstruction and
anchor selector, but keep the precise polygon winding for contact.

## First outside edge and rounded length

For the selected directed edge from V0 to V1, let L be the original
rounded length of E=V1−V0, T_i=trunc(Q*E_i/L) (zero edge retains
zero), and d=dot(T,C−V0). Check the two signed expressions in source
order: d+r < 0 returns NONE; otherwise d−r > L returns NONE.
For d<0 or d>L select V0 or V1 respectively, otherwise calculate
X_i=V0_i+floor(T_i*d/Q). Thus equality at either endpoint projection
is still considered EDGE. The Euclidean length of C−X is compared
in the original raw precision, including equality at the radius.
A closest point outside the edge interval is treated as POINT in
the source and **explicitly discarded**, even if its distance is
within r. The distance computation still executes in that case.
Do not replace it with a universal mathematical swept-sphere test.

For both edge length and distance the new C89 primitive uses the
conservative domain S=sum(component_i²) <= MAX32², with checked signed
coordinate differences. Three signed-32 squares fit the unsigned
64-bit accumulator. The original signed quad radical and normalization
are safe on this domain; no claim outside it. Let s=floor(sqrt(S)).
The integer Newton iteration computes floor((g+floor(S/g))/2).
After the first iteration g>=s (arithmetic/geometric mean bound and
integer floors); for g>s+1 it decreases. At g=s or s+1, the exact
quotient, next-guess comparison and remainder yield s if S<=s(s+1),
else s+1. The source initial table is the floor square root of the
leading byte (zero entry one); the exceptional 32-bit path with zero
high word uses that entry. Bounding the first quotient over all 1721
leading-byte interval/width pairs and bounding later quotients by s+2
establishes that unsigned division fits the original width on this
profile. RCR averages with the carry, so the sum does not truncate.
Bisection with explicit limbs gives the same nearest root without a
compiler-specific wide integer or copied assembly. The prior bounded
cross-normal length calculation uses the same bisection. The exact
source-path model is separately checked at 175229 root-boundary
arguments; this is not an executable DOS comparison.

## Integration, diagnostic and deliberate limits

The new `dms_d1_first_ordinary_contacts` evaluates endpoint face bits
with start bits clear, skips external children (-2, equal to the first
`entry_seg` sentinel), and uses both quad and actual split face orders.
A start face bit set belongs to `special_check_line_to_face`, which is
not qualified by this increment, even when it would fall back to the
ordinary call. Real children remain geometric candidates. Input masks
have already been evaluated at the same exact A,B,r.

On the active referenced player at F=13107 with nonzero exact first
displacement, after the previous center and all-frame mask checks,
this helper returns tested, FACE and EDGE bitsets or clears the report
on any unsupported calculation. The separate snapshot gate emits
`player FVI ordinary contact profile` (UNSUPPORTED) when it cannot
qualify the arithmetic; passing or computing a hit is **not** a new
compatibility decision. A failure is conditional on the original
reaching the ordinary face calculation; earlier object testing or
recursive calls have not been qualified. Smaller frames, a zero
maximum-frame displacement despite possible shorter motion, already
marked starting faces, and external children are not claimed covered.
No bytes, radius, saved orientation or velocity are changed.

### Exact large-cube witness

A synthetic cube of side length 100Q; A=(99.5,50,50)Q,
v=(8,16000,0)Q, drag zero, radius Q/8. At F=13107,
D=(104856,209712000,0), x-wall normal (-Q,0,0), N=24576,
K=104856. The center at x=99.875Q has y=800Q. C projects to
x=100Q and retains y=800Q. On its first directed edge the
projected difference is 700Q and the z edge component is -100Q;
thus the shifted product is -70000Q=-4587520000, below MIN32.
All prior mask arithmetic fits. The unsafe product is refused,
not wrapped. A stationary transverse axis, smaller transverse speed,
or external x side are controls. A radius already crossing the start
face intentionally selects the still-open special path. Radius zero
also demonstrates the unchecked-product risk. These are generated
coordinates, not assets or an actual save from the game.

## Verification

See [reproduction](../../modern/tools/README.md#d1-ordinary-finite-radius-face-contacts).
GCC 14.2.0 strict C89 + UBSan: 445/445 structure, 72/72 arithmetic
(10 new), 77/77 point (7 new). Python 3.12.16: 24294 ordinary contact
comparisons (17385 NONE, 1825 FACE, 3035 EDGE, 2049 holds), including
280 negative contact fractions and 2123 signed projection differences;
6000 initial-segment comparisons, all three side layouts, 9600 tested
ordinary bits in successful reports, 6988 FACE and 1006 EDGE bits,
1131 held profiles. 1721 initial-division intervals, 175229 root
boundary arguments and nine pinned source blobs/working files;
wide-cube witness and external control. 7 new streaming cases and
210 installation observations (2 new holds, 3 incomplete controls).
Prior streaming, review, recovery-pair, stage, 20000 normal/40000
distance, 40000 face-point, 60612 side-mask, 8000 box/101008 inner
point, and five exact-plane checks pass. Native V2/V3 preparation,
activation and coherent V3 recovery add held ordinary-contact
profiles; native results are separate from Linux evidence.
The accompanying PR records the CI runs and results. The figure
was rendered and inspected. No new real save inspection, original
executable or productive write authorization. Next: the special
start-overlap/closest-lines path, all-ordinary-frame coverage,
object spheres, traversal, impacts and subsequent frames.
