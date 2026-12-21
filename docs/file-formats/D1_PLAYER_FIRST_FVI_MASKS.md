# D1 Registered v7: first player FVI wall-mask prerequisites

[PR #245](https://github.com/ixylon88/DescentMaster-Revival/pull/245), follow-up to [ordinary linear integration](D1_PLAYER_LINEAR_INTEGRATION.md)
and the existing [visibility/mask research](D1_EXPLOSION_TARGET_UNION.md#exact-visibility-prerequisites-fvi-masks-and-wall-traversal-pr-174)
for [issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
This is a conditional, read-only qualification of arithmetic in the
first **declared segment**, not a collision engine or a promise of
collision-free travel.

## Source and query order

Pinned original DOS revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
the source probe also checks the actual working file blobs.

| Source / lines | Exact Git blob | Evidence |
|---|---|---|
| [PHYSICS.C 687–749](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L687-L749) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | Skip all-zero displacement, first FVI query starts at saved center and uses object size |
| [FVI.C 895–943, 1047–1146](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L895-L943), [first segment](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1047-L1146) | `b80747581e13ce2c2af220b410a66d2cd896d925` | Radius-zero start center early return; object loop before finite-radius wall masks, then endpoint-face candidates and special/ordinary face tests; possible zero-radius retry later |
| [GAMESEG.C 483–621](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C#L483-L621) | `8d58e7ec4decb4ea60e936fcca00799379361b96` | Two triangle distances, fold aggregation, strict tolerance and separate radius subtraction |
| [COLLIDE.C 1970–1987](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1970-L1987) | `a1f69c859ffda308c8f0b5a688f857d7c70c600c` | Symmetric player/wall collision enabled, unlike fireball/wall |
| [OBJECT.H 402–429](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L402-L429) | `8eba158be8a009a3813251c8ef04caabeb542788` | Object size used as collision radius |
| [STATE.C 930–970](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L930-L970) | `49acde87f394f336ab9167b3970d701ad7494204` | Ordinary in-level object record restore and segment relinking |
| [VECMAT.ASM 660–695, 1490–1501](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L660-L695), [plane distance](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L1490-L1501) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Vector subtraction; wide dot, shift once and asymmetric negative saturation |

The first PHYSICS.C query uses the current position p0, desired
destination p1, saved segment, local object index, radius = object.size
(signed 32-bit 16.16 word at +66 in the 264-byte record), an initially
empty ignore list, FQ_CHECK_OBJS and FQ_GET_SEGLIST. All-zero displacement
skips that query. The original FVI first checks the center of p0 with
radius zero; nonzero centermask returns HIT_BAD_P0 before fvi_sub.
The ordinary player/wall pair is enabled, so the first recursive
call retains the supplied radius for its wall masks (not the fireball
visibility path's effective zero radius). Before the wall masks there
is a separate object-collision loop. This contract does not certify
that loop or any later query/repair.

The existing coordinate-aware position policy is retained: if the
declared center is outside, the existing report and hold decide the
result; finite-radius checks do not replace that diagnostic. The new
predicate runs only for the referenced local OBJ_PLAYER, MT_PHYSICS,
without pending removal, with a possible nonzero first displacement,
center accepted in its declared segment, and actual coordinate
resources available. Structure-only, resource-only and non-coordinate
geometry previews keep their previous meaning. Inactive movement,
zero displacement (even if stored thrust is ignored), other objects
and pending removal do not activate the new check. If a box overestimates
possible movement, a held profile is conservative, not a proof of
corruption. Zero radius is admissible in this contract. Negative
radius is outside the nonnegative profile, not silently clamped.

## Plane masks, not collision contacts

For each source-derived face, let Q=65536, inward normal n, plane
anchor a and center p. In the already supported arithmetic domain,
each component of p-a must be signed 32-bit. The wide sum is
shifted once; define

    h(p) = floor(sum(n_i*(p_i-a_i))/Q)
    d(p) = h(p)                 if MIN <= h(p) <= MAX
           -MAX                  if h(p) < MIN
            MAX                  if h(p) > MAX
    center predicate = [d(p) < -250]
    face predicate   = [d(p)-r < -250]

with MIN=-2147483648, MAX=2147483647. The subtraction d-r must
also be representable. Existing C89 reconstruction and mask
functions preserve the exact triangle/quad anchor, fold, strict
comparison and dot behavior. A quad uses only the even face bit,
a split side two bits. Aggregate side/center bits do **not** substitute
for individual face bits: an AND-fold may accept the center even
with one set triangle bit. A sphere extending into a wall's
halfspace may be normal and is not by itself a corruption finding;
a destination outside the initial segment can also be normal.
FVI uses its endpoint face bits only to select further tests; the
start face bit selects the special edge branch, not an automatic hit.

![Initial wall-mask checks and the radius-one negative saturation exception](../research/figures/d1-player-first-fvi-masks.svg)

## An all-ordinary-frame arithmetic certificate

Reuse PR #244's proved intervals L_i <= delta_i(F) <= H_i and
exact maximum-frame displacement (F=13107). Their endpoints already
include zero. Let box coordinates

    b_low_i  = p0_i + L_i
    b_high_i = p0_i + H_i

where L/H here are **displacement** bounds, M(velocity bound,13107).
Both signed additions were checked by the previous predicate. Thus
every possible desired endpoint, and the saved start, belong to the
same axis-aligned box. The existing position vertex cache reconstructs
only the declared segment on demand; no new entire-level scan or
unbounded memory. Invoke the existing point-mask routine at up to
eight corners. Each coordinate difference and the real pre-shift
dot projection achieve both extrema at corners; floor is monotone.
For ordinary r=0, or r>=2, checking d-r at every corner proves
representability throughout the box. In the saturated negative tail
r>=2 already underflows (-MAX-r < MIN); r=0 cannot underflow.
If successful, the new helper returns the OR and AND of all
individual face bits at the corners, equal to the exact per-face
union and intersection over this **box**. These are possible/certain
wall candidates within the box, not actual frame outcomes or
aggregate side bounds. In particular bits cannot directly certify
free travel or contacts in another segment.

### Exception: radius one and an isolated saturation dip

The original dot does **not** use a mathematically monotone clamp at
the negative extreme. The overflow result is -MAX, but a representable
MIN is returned exactly. For r=1:

| h before saturation | d | Mathematical d-r |
|---:|---:|---:|
| MIN-1 | -MAX | MIN (fits) |
| MIN | MIN | MIN-1 (overflow) |
| MIN+1 | -MAX | MIN (fits) |

Thus both extreme projections can pass while a strictly interior
point fails. The non-singleton radius-one box additionally checks
arithmetic at radius two, whose underflow predicate includes the
entire negative saturated tail. This is a conservative certificate,
not a new collision radius. Face bits are still computed at radius
one; a singleton uses exactly the requested radius. Floor/saturation
does not break monotonicity of the **face predicate**, because all
three values in this exceptional tail are already below its threshold.
The independent skew-cube test constructs two real integer corners
which both pass at r=1 around an actual interior dot result MIN:
the extra guard prevents erroneous certification.

## Witnessed overflow versus profile hold

After earlier rotation, linear and position diagnostics, at most
the following new outcomes are produced:

| Diagnostic | Structure status | Condition |
|---|---|---|
| player FVI radius profile | UNSUPPORTED | negative radius on possibly active first query |
| player FVI start mask arithmetic | REFERENCE | exact F_max displacement nonzero, finite-radius start mask calculation fails after r=0 accepted |
| player FVI destination mask arithmetic | REFERENCE | exact F_max displacement nonzero, start finite mask passes, actual desired endpoint mask arithmetic fails |
| player FVI mask profile | UNSUPPORTED | all-frame box certificate fails (including the conservative radius-one guard); no exact F_max witness |
| player FVI geometry read | POSITION | repeated bounded coordinate access fails |

REFERENCE here is conditional on reaching that first wall-mask
arithmetic with the saved snapshot and the chosen F; it does not
claim an actual game crash or that earlier object tests succeeded.
If F_max gives zero displacement, it provides no wall-mask witness;
a possible shorter displacement still needs the box certificate.
Full damping gives a useful example: at mass Q, flag clear,
radius MAX-1000000, velocity +1000Q on a unit cube, all actual
ordinary frame mask subtractions fit, but the conservative box fails.
With radius MAX-100000, some intermediate frames really would exceed
the signed lower bound, still no F_max witness. Both are held as
UNSUPPORTED. No new position/size changes.

## Reproduction and limits

See [tool instructions](../../modern/tools/README.md#d1-first-player-fvi-wall-masks).
GCC 14.2.0 strict C89/UBSan: 445/445 structure, 70/70 point
(11 new box tests), 62/62 shared arithmetic; 20000 normals and
40000 distances. All previous streaming tests and 72 new first
FVI snapshot tests passed, including structure/non-coordinate
geometry preview controls and unchanged save/PIG/RDL bytes.
205 installation observations (4 new holds, 4 new incomplete controls);
earlier review, recovery-pair and stage tests passed. Python 3.12.16:
8000 independent analytic projection-box comparisons (1687 held),
101008 interior point comparisons, exact radius-one saturation
witness and singleton/zero-radius controls. Seven pinned original
source blobs and working files match. Prior 40000 face/point,
60612 side-mask and five exact-plane checks also passed.
The public box model is in Linux CI; native V2/V3
preparation/activation and coherent V3 recovery extend the shared
hold matrices for active negative radius and destination-mask failure.

CI of implementation commit `5f7f02d925200153a1219948a441365e9f2ca050`:
[modern GCC/Linux and MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50790666043)
and [legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50790666091)
passed. The [Linux job log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50790666043/job/156739810763)
confirms 445/445 structure, 70/70 point, 62/62 arithmetic,
72 FVI snapshot cases, 205 installation observations, 8000
box and 101008 interior comparisons. The
[MSVC job log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50790666043/job/156739810161)
confirms 445/445 structure, 70/70 point, 119/175 preparation
and 123/200 activation observations (V2/V3, six additional
holds in each), and 275 coherent V3 recovery observations
(twelve additional holds).

This does not qualify exact face/edge intersections with finite radius,
object spheres, portal traversal/door state/retries, actual collision
response, control updates or subsequent frames. No original executable
run or new private reference inspection; no productive write authorization.
