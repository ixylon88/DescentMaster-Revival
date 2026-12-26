# D1 Registered — transparent-point collision and UV provenance

Continuation of [the DOS witness preparation](../research/D1_DOS_AI_MESSZEUGE_VORBEREITUNG.md), independent of the deferred real DOS run.
Historical defect **FVI-08**: [DOS #51](https://github.com/ixylon88/Descent/issues/51),
[Win64 audit #178](https://github.com/ixylon88/Descent-Win64/issues/178).
The proposed correction is for a separate patch15a PR, not the reference build.

## Source and reachability

All DOS line numbers refer to the unmodified Registered source
[`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The port is pinned to [`ecbecb5f7fa62600ed499ff85d038469b17f6f37`](https://github.com/ixylon88/Descent-Win64/tree/ecbecb5f7fa62600ed499ff85d038469b17f6f37).
The verifier checks 13 exact Git blob IDs, including CRLF.

| Producer / condition | Source |
|---|---|
| Weapon sizes are not universally zero (blob/vclip resource size, no-render radius one, polygon radius/ratio). Weapon creation has MT_PHYSICS. | LASER.C:213–243, 283–287 |
| Movement query radius = object size; weapons add FQ_TRANSPOINT to FQ_CHECK_OBJS. | PHYSICS.C:728–740 |
| Wall/weapon pair set to RESULT_CHECK in both directions. | COLLIDE.C:1970–1987 |
| Radius reset only for RESULT_NOTHING; start/end face masks observed before face test. | FVI.C:1094–1104 |
| Ordinary planar quad face admitted when distance minus radius < -250 raw; must be end-only to select ordinary path. | GAMESEG.C:224, 587–615; FVI.C:1134–1149 |
| Radius-offset plane intersection produces moving center; independent projected point used for interior face test. | FVI.C:261–308, 387–413, 502–513 |
| If wall is not directly flyable, WID_TRANSPARENT_WALL (6) and FQ_TRANSPOINT enable texel test unless FQ_TRANSWALL is set. | FVI.H:100–101; FVI.C:1154–1175 |
| UV chart discards dominant normal axis, solves affine coordinates using first three vertices of selected face (also for quad); interpolates corresponding side UVs. | FVI.C:1365–1425 |
| Primary/merged bitmap lookup, RLE expansion, wrapped texel and index-255 predicate. | FVI.C:1432–1462 |

The fixture assumes a reciprocal adjoining segment, a closed wall classified
as transparent by its flagged primary texture, one planar face in the end
mask but not the start mask, no intervening objects or entry-side exclusion,
and no fly/cheat bypass. These conditions can coexist (the two planar convex
volumes may extend on either side of the quad). No particular shipped level
or resource is asserted to instantiate them. The algebra does not depend on
an edge hit or an invalid vertex list.

## Two points, two decisions

Let A be a point on the face, n its inward unit normal, P the starting
center, D the movement vector and r the radius. In exact geometry:

    t = (n · (P - A) - r) / (-n · D)
    C = P + tD
    H = C - rn

The returned center C and the temporary face-membership point H have
different jobs. The UV function chooses a coordinate chart Q dropping
the largest-magnitude component of n (first axis wins ties); it does not
perform the normal projection. For non-degenerate face chart with an
affine UV map U, the error is

    Q(C) - Q(H) = r Q(n)
    U(Q(C)) - U(Q(H)) = r L Q(n)

where L is the linear part of U. An axis-aligned face or zero radius
eliminates this particular discrepancy; a tilted face with a nonconstant
UV along the retained normal component need not. Even if UV differs,
the resulting palette index can be equal. The error concerns ordinary
IT_FACE, not the special edge solver (FVI-03) or the public hit position.

### Independent fixed-point fixture

A=(0,0,0), B=(4,0,-3), C_vertex=(4,4,-3), D_vertex=(0,4,0).
Inward normal = (39321,0,52428) raw, the truncated normalized 3:4
direction. UV at A,B,C_vertex,D_vertex = (0,0),(1,0),(1,1),(0,1).
Start=(2,2,2), end=(2,2,-5), radius=16384 raw (=1/4).

The model uses signed 16.16 products rounded down by the 64-bit right shift,
signed division truncated toward zero, accumulated dot products, and
single multiply/divide for the movement scale (FIX/FIX.H:107–118;
VECMAT/VECMAT.ASM:370–394, 660–694, 1490–1500). All tested operations
are bounded. The start and end distance-minus-radius values are
167114 and -199882 raw; the contact projects strictly inside all four
edges and its plane residual is within four raw units.

| Quantity | Existing center input C | Normal-projected contact H |
|---|---:|---:|
| x raw | 131072 | 121241 |
| y raw | 131072 | 131072 |
| z raw | -77823 | -90930 |
| u raw | 32768 | 30311 |
| v raw | 32768 | 32768 |
| Texel at 64x64 | (32,32) | (29,32) |

The independent model constructs two 4096-byte bitmaps with palette
index 42 everywhere except a single index-255 hole. If the hole
is (32,32) the historical rule admits the sweep while the contact rule
rejects it; putting the hole at (29,32) reverses the outcomes. This
demonstrates both possible local passage errors, not an actual in-game
whole-query return: recursion and nearer objects can still determine
the ultimate result.

## Material provenance and separate gates

WALL.C:175–188 classifies eligibility by the primary bitmap transparent
flag when the masked secondary ID is zero, otherwise by the secondary
super-transparent flag. WALL.C:238–259 also permits opening doors in
the transparent-wall category independently of this bitmap flag.
This categorization is not an individual-pixel test.

FVI.C:1443–1451 chooses the primary bitmap and pages it in if the raw
secondary word is zero; otherwise it obtains a merged bitmap.
TEXMERGE.C:155–175, 221–274 uses 64×64 cache entries keyed by primary,
secondary and orientation (two high bits). It pages in both bitmaps if
paging is compiled in. A normal merge calls the four gr_merge_textures
assembly variants (277–337); the super-transparent branch (339–409)
first expands RLE and then, at the selected orientation, treats top
index 255 as revealing the base and top index 254 as a hole (255).
2D/RLE.C:432–442, 456–519 describes the separate 64×64 expansion cache
and 64 row decodes. These are source observations, not executed decoder
or merge tests. The ordinary assembly variants were not independently
re-executed or verified here.

FVI.C:1453–1462 uses floor-like f2i of u*width, v*height (positive v),
casts to unsigned and takes remainder; the resulting dense row offset
is y*width+x. For 64-wide data and representable signed products,
this is floor(u_raw/1024) modulo 64, including negative UVs.
A non-power-of-two width does not in general preserve the same
negative-UV wrap under unsigned modulo; out-of-range signed products,
bad strides and malformed data are outside this bounded fixture.
The raw-secondary vs masked-secondary predicates differ for orientation-only
zero-ID words; validity and shipped occurrence of such a word are not
established here, so no additional bug is claimed from that case.

Neither FQ_TRANSWALL alone nor a direct fly permission needs to
resolve a texel. AI visibility and weapon passability are distinct.

## Actual Win64 source comparison

- [d1_collision.cpp:349–362](https://github.com/ixylon88/Descent-Win64/blob/ecbecb5f7fa62600ed499ff85d038469b17f6f37/src/core/d1_collision.cpp#L349-L362):
  FaceHit stores the radius-offset center in hit, using the normal-shifted
  point only in SphereFace.
- [d1_collision.cpp:410–431](https://github.com/ixylon88/Descent-Win64/blob/ecbecb5f7fa62600ed499ff85d038469b17f6f37/src/core/d1_collision.cpp#L410-L431):
  Visit passes that center unchanged to Allows when the transparent-pixel
  branch is selected; SweepProjectile passes radius through (559–564).
- [projectile_walls.cpp:196–242](https://github.com/ixylon88/Descent-Win64/blob/ecbecb5f7fa62600ed499ff85d038469b17f6f37/src/scene/projectile_walls.cpp#L196-L242):
  Allows forwards the point, gates on portal and doorway, then invokes
  HitUV and tests the composed material for index 255; no normal shift.
  Texel (125–129) uses a defined unsigned bit shift/mask.
- [d1_collision.cpp:108–145](https://github.com/ixylon88/Descent-Win64/blob/ecbecb5f7fa62600ed499ff85d038469b17f6f37/src/core/d1_collision.cpp#L108-L145):
  HitUV has the same dominant-axis chart and guards degeneracy/overflow.

This is an inherited geometric dataflow, now confirmed in the inspected
port sources; no Win64 engine execution or complete port regression was
performed. A change to contact sampling is an explicit behaviour decision,
not a reason to throw away compatible center positions. Do not silently
change edge contacts; qualify them separately.

## Reproduction and limits

From a clean research checkout, with a byte-identical checkout of the
historical and Win64 revisions (no line-ending conversion):

```sh
python3 modern/tools/verify_d1_fvi_transpoint.py \
    --dos-root /path/to/Descent-historical \
    --win64-root /path/to/Descent-Win64
```

Python 3.12.16; no packages, network, Watcom, original game files other
than source, or GitHub Actions required. Expected: 13 verified blobs;
tilted witness, two hole arrangements, three radius/axis controls,
13 bounded wrap values PASS. The script is an independent bounded
arithmetic model, not an emulator or copy of the complete FVI.
No actual shipped texture, game-level reachability, DOS/Win64 target
execution, paging failure, crash, or frequency of visible consequences
is established. Actual runtime work remains deferred under DOS #50.
