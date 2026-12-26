# D1 Registered — split-side UVs and finite ordinary edge contacts

Continuation of [FVI-08 / transparent-point UV provenance](D1_FVI_TRANSPOINT_UV.md).
[PR #299](https://github.com/ixylon88/DescentMaster-Revival/pull/299).
New historical **FVI-09**: [DOS #52](https://github.com/ixylon88/Descent/issues/52),
[Win64 audit #178](https://github.com/ixylon88/Descent-Win64/issues/178).
The actual DOS measurement is still deferred ([DOS #50](https://github.com/ixylon88/Descent/issues/50)).
This is source research, not a correction or a save-editor validation gate.

## Exact source context

Historical Registered revision [f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Port revision [ecbecb5f7fa62600ed499ff85d038469b17f6f37](https://github.com/ixylon88/Descent-Win64/tree/ecbecb5f7fa62600ed499ff85d038469b17f6f37).
The new verifier reuses the FVI-08 fixed arithmetic/blob checker, adds
FIX.ASM and the actual Win64 collision-core headers/math sources (22 blobs).

| Source | Meaning |
|---|---|
| GAMESEG.C:374–478 | Local UV corner order, absolute face vertex order |
| GAMESEG.C:1501–1583, 1597–1684 | Connected side chooses diagonal through smallest global vertex; opposite-face signed distance de-triangulation |
| GAMESEG.C:483–621 | Individual face bits, separate center/side aggregation, tolerance 250 raw |
| FVI.C:335–462 | Oriented point projection, first outside edge, ordinary edge distance and endpoint suppression |
| FVI.C:472–515 | Offset-plane center and normal-shifted membership point |
| FVI.C:565–656; PHYSICS.C:597 | Special edge branch, selector shared with player physics |
| FVI.C:1094–1164, 1228–1260, 1295–1308 | Individual face selection, doorway gate, closest wall result |
| FVI.C:1365–1425 | Face-local affine UV chart using matching local corners |
| VECMAT/VECMAT.ASM:370–421, 519–564, 782–887; FIX/FIX.H:107–118; FIX/FIX.ASM:928–946, 1163–1323 | Raw scale, rounded distance, normalization; earlier bounded root proof in [ordinary contacts](D1_PLAYER_ORDINARY_FACE_CONTACT.md) |

## Triangle charts

A side's four UV records belong to its four **local** corner slots,
not global vertex IDs. Both absolute lists and the corresponding UV lists
have the order below (GAMESEG.C:374–478; FVI.C:1421–1425):

| Type | Face 0 | Face 1 | Shared anchor |
|---|---|---|---|
| QUAD | 0,1,2,3 (UV uses first three) | — | lowest global ID |
| TRI_02 | 0,1,2 | 2,3,0 | lower global ID among 0,2 |
| TRI_13 | 3,0,1 | 1,2,3 | lower global ID among 1,3 |

A connected side chooses the diagonal via smallest global vertex ID.
The reversed local winding of its neighbour can therefore select the
other local split identifier while sharing the same geometric diagonal.
The actual port fixture checks that the neighbour is reciprocal and
closed, not a missing or invalid portal. Do not equate equal face numbers
across opposite sides.

For a nondegenerate face, the two retained coordinates determine a
piecewise affine UV map. In exact arithmetic shared diagonal endpoints
have the same UV from either face, and interpolation along that diagonal
agrees. Quantized products/divisions can differ at texel boundaries;
the tests establish equality for the chosen bounded inputs, not all
fixed-point inputs. The membership projection chooses the last axis
on an absolute-magnitude tie; the UV chart chooses the first. On an
exact plane both are valid coordinate charts for nonzero tied normal
components, not evidence by itself of a bug.

The verifier uses the non-globally-affine corner values
(0,0), (1,1/4), (1,1), (1/4,1). It verifies all 12 corner occurrences
and five diagonal points for each split (including endpoints).
Outside a triangle the affine chart extrapolates, without a clamp.
In the witness below the point (1.5,2,0) belongs outside ABC.
Face 0 chart gives raw UV (24576,30720), face 1 chart gives
(26624,32768), corresponding to texels (24,30) and (26,32).
The approximate closest edge point gives UV (28674,28672) in face 0.
Changing the sampled point or chosen face is therefore a behavior
choice. FVI-08's normal-projection proposal for interior FACE must not
be silently extended to EDGE.

## FVI-09: a complete clear sweep yields an ordinary collision

![Folded-side witness and true distances](../research/figures/d1-fvi-folded-edge-clearance.svg)

### Valid geometric construction and engine branch

Use two connected rooms, with the shared vertices in the upper room's
inward order:
A=(0,0,0), B=(4,0,0), C=(4,4,0), D=(0,4,-1).
Assign global IDs 0,1,2,3 respectively. Upper room extends vertically to
z=4, lower room to z=-4, other four planes at x/y=0/4. The shared side
has a closed opaque wall, not an external child or open portal.
The connected split chooses AC (TRI_02 on the upper side).
The sorted initial plane is ABC; deviation of D is one world unit.
Both non-diagonal corners lie strictly on the negative side of the
other triangle's plane, outside the de-triangulation tolerance.
The upper side uses the both-face aggregation for center/side bits,
but each candidate face bit is still set independently.

Inward normal0=(0,0,65536), normal1=(-15447,15447,61788) raw,
computed by the bounded source-derived normal resize/normalization.
Choose start=(1.5,2,2), end=(1.5,2,7/16), r=1/2.
No nearer objects or other collisions; omit FQ_TRANSPOINT and
FQ_TRANSWALL (opaque wall). Both centers are inside, and all other
five sides have clearance greater than r.

The start face bits for this side are zero. At end:

| Face | dist(end)-r raw | face bit |
|---|---:|---|
| ABC | -4096 | set |
| CDA | +1987 | clear |

Thus this is an **ordinary** call on face 0 (not special, no dependence
on disable_new_fvi_stuff). It is reachable even though the side's
aggregate radius mask is clear. The projected point has only its
diagonal edge C->A marked as outside. The historical branch normalizes
this edge, determines a strictly interior along-edge parameter and
tests the shifted plane point against the edge.

| Raw quantity | Value |
|---|---|
| returned moving center | (98304,131072,32768) |
| membership point | (98304,131072,0) |
| approximated closest diagonal point | (114694,114694,0) |
| rounded distance from plane point | 23170 (< 32768) |
| rounded distance from moving center | 40132 (> 32768) |

The ordinary rule returns IT_EDGE, so the opaque-wall path can retain
HIT_WALL. The center is inside the upper room; no radius-zero retry is
needed. This is a source-derived result under these explicit inputs.

### Independent Euclidean proof (not a collision algorithm replacement)

Write z for center height; over this sweep z ranges from 7/16 to 2,
and y-x=1/2. For triangle ABC (z=0, x>=y), the closest feature is its
diagonal; its in-plane closest point is (7/4,7/4,0), strictly interior
on the edge. For all z, the squared distance is

    d_ABC²(z) = z² + (1/2)²/2 = z² + 1/8.

For CDA, the whole plane has equation z+(y-x)/4=0 and squared
normal length 9/8 before normalization. The squared distance to
the finite triangle is at least the squared distance to this plane:

    d_CDA²(z) >= (z+1/8)²/(9/8).

Both expressions increase with z>0. At minimum z=7/16:

    min d_ABC² = 81/256 = (9/16)² > r² = 1/4,
    min d_CDA² >= 9/32 > 1/4.

All other walls are strictly farther than r. Thus the closed swept
sphere does not meet **any** of the walls; a finite collision is
geometrically false, not merely an inaccurate collision time.
At the radius-offset candidate C, the historical membership check
compares the tangential distance d to r although the geometric
distance to the edge is sqrt(r²+d²). A positive d can be accepted by
the former test while the latter is strictly greater than r.

Do not repair this by simply rejecting every ordinary EDGE: a
subsequent part of some sweeps genuinely contacts an edge and needs
an appropriate finite sweep calculation. A scoped correction needs
true face/edge/endpoint timing and an explicit compatibility choice.
This defect is distinct from UV sampling (FVI-08) and the failed
special line solver (FVI-03).

## Distinct special path and vertex semantics

| Branch | Contact predicate | Point used by downstream FVI |
|---|---|---|
| Ordinary, inside face | offset plane intersection and membership | moving center at offset-plane time |
| Ordinary, first outside edge | distance of projected point to selected edge; endpoint-only branch explicitly returns NONE | same offset-plane center, not the closest edge point |
| Special, both masks set, selector enabled, start outside edge | two closest *line* parameters; clamped samples; strict distance < 15r/20 | start + normalized movement*(unclamped move_t-r), not the clamped edge sample |
| Special fallback | disabled selector or empty start outside mask | ordinary semantics |

The explicitly discarded IT_POINT in the ordinary branch is not
a claim that every mathematical vertex contact is handled elsewhere.
The endpoint-only fixture verifies that specific legacy result, not a
new independent bug. The prior [special-contact contract](D1_PLAYER_SPECIAL_FACE_CONTACT.md)
already documents the failed-parameter defect (#38) and unclamped
return position. PHYSICS.C:597 sets disable_new_fvi_stuff for all
non-player physics: a normal weapon movement disables the special
solver, while AI queries can inherit selector state and use wall
category (not texel). The current port's EdgeHit selector does not
expose that shared DOS global; the existing audit already covers
selector qualification. No new special-solver bug claimed here.

For a special accepted edge, simply subtracting r*n from the returned
point is not a valid general method to recover the clamped edge
sample. No new UV semantics for special or endpoint-only contacts
are proposed. Preserve exact feature identity and validity in future
instrumented traces (face type, mask, selected edge, actual point,
closest edge sample, material chart). The model does not execute
the special line solver.

## Actual Win64 core reproduction

[d1_collision.cpp:68–105](https://github.com/ixylon88/Descent-Win64/blob/ecbecb5f7fa62600ed499ff85d038469b17f6f37/src/core/d1_collision.cpp#L68-L105)
constructs the two triangles;
[316–362](https://github.com/ixylon88/Descent-Win64/blob/ecbecb5f7fa62600ed499ff85d038469b17f6f37/src/core/d1_collision.cpp#L316-L362)
passes the normal-shifted point to SphereFace and repeats its
first-edge distance predicate. Visit consumes the boolean and retains
the offset-plane center ([410–424](https://github.com/ixylon88/Descent-Win64/blob/ecbecb5f7fa62600ed499ff85d038469b17f6f37/src/core/d1_collision.cpp#L410-L424),
[452–458](https://github.com/ixylon88/Descent-Win64/blob/ecbecb5f7fa62600ed499ff85d038469b17f6f37/src/core/d1_collision.cpp#L452-L458)).
The independently written C++ fixture constructs two actual CollisionSegments,
verifies side 4 is a closed reciprocal split02 portal, and calls the
unmodified actual Sweep. It returns Wall at (98304,131072,32768),
side 4, side-segment 0, segment 0. Real point-ray (TraceSight),
clear-mask finite-radius and genuine interior-face controls pass.
The port's Sweep does not accept a zero-radius input; TraceSight is the
public point-query API used as the control. This is a local native
host execution of the **collision core**, not a Windows game or DOS run.

## Reproduction and limits

From a clean research checkout:

```sh
python3 modern/tools/verify_d1_fvi_folded_face.py --self-test
python3 modern/tools/verify_d1_fvi_folded_face.py \
    --dos-root /path/to/Descent-historical \
    --win64-root /path/to/Descent-Win64 --run-win64-probe
```

Second command requires exact byte-identical source snapshots (same
pinned Git revisions, no line-ending conversion), GCC-compatible
C++17 with UBSan (override compiler via --cxx). Uses a temporary host
executable, no game assets or private data. Python 3.12.16 and
GCC 14.2.0 tested. Local checks: 22 blobs, folded mask and distances,
ordinary and endpoint controls, 12 UV corner occurrences, 10 shared
diagonal points, off-face UV provenance; 4 actual port sweeps/trace
controls. Public research workflow runs the data-free self-test only
in addition to its preexisting checks; it does not fetch private
source or run private workflows. No DOS execution, shipped-level
reachability, complete collision correction, additional write gate,
or port game run asserted. The older source-only FVI-08 witness is
unchanged.
