# D1 spatial geometry — first research increment

Refs #54. This increment measures geometry and adds an exact, independently
written C89 arithmetic primitive. **It does not add a production geometry
rejection rule.** In particular, mathematical convexity must not be assumed
to be a universal invariant of the original runtime.

## Original engine behavior

The DOS compiled mine stores each vertex as three signed little-endian
32-bit 16.16 fixed-point coordinates. Its segment sides and derived normals
are not stored as a full independent collision representation. The loader
reconstructs side types and normals; see
[GAMEMINE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMEMINE.C)
and [GAMESEG.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESEG.C).

In GAMESEG.C, get_verts_for_normal sorts the global vertex indices and
uses the lowest three for the canonical normal; the orientation is
adjusted separately. create_walls_on_side tests the fourth vertex's
distance from this plane against PLANE_DIST_TOLERANCE = 250 raw fixed
units (250 / 65536 world units). For a nonplanar side, add_side_as_2_triangles
chooses a diagonal: on an internal connection it uses the lowest global
vertex ID, so both segments agree; on an unconnected side it uses a
normal/direction dot-product test. The engine may subsequently revert
a triangulated side to a quad according to the signed distance tests.
Its fixed-point rounding, including asymmetric sign thresholds, matters.

validate_segment recomputes side geometry; check_for_degenerate_segment is
called under EDITOR, not unconditionally in the normal game build.
[SEGMENT.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/SEGMENT.C)
contains the editor's additional orientation and side checks. Neither
strict mathematical convexity nor bit-exact equivalence of a modern
floating-point normal calculation follows from this source.

## Exact arithmetic probe

The Python tool reuses the existing research mine walk, exposes the
eight vertex indices per segment, decodes the original coordinates and
uses arbitrary-precision integer dot/cross products. The plane-distance
comparison is squared, with no rounding or square root. For each side,
it measures the canonical triangle and the two triangles of the
candidate diagonal described above. It also measures whether an average
corner position has nonpositive signed orientation, and whether any
segment corner is outside a candidate triangle's inward halfspace by
more than 250 raw units.

This is an independent mathematical diagnostic: it does not reproduce
the original fixed-point normal normalization, rounding, final
de-triangulation, collision masks or point-in-segment algorithm.
An outside-corner finding is **not** a determination that a level is
invalid, or even a proof about the exact collision volume chosen by
the engine. Never reject a save just because of these diagnostic counts.

| Observation | 17 reference occurrences | 11 distinct RDL contents |
|---|---:|---:|
| Segment occurrences | 6713 | 5003 |
| Side occurrences | 40278 | 30018 |
| Within mathematical plane tolerance | 29073 | 20979 |
| Beyond mathematical plane tolerance | 11205 | 9039 |
| Segments with coincident corner coordinates | 0 | 0 |
| Sides with zero canonical normal | 0 | 0 |
| Sides with a zero-area candidate triangle | 0 | 0 |
| Sides with nonpositive center orientation for a candidate triangle | 7 | 7 |
| Sides with at least one corner outside a candidate halfspace | 2106 | 1842 |
| Segments with at least one such outside-corner finding | 1312 | 1120 |

The corpus includes repeated levels; the distinct-content column is
deduplicated by SHA-256. The outside-corner findings are present in
both built-in and custom levels. A blanket convexity rule would
therefore reject substantial parts of this known reference corpus.
The center-orientation findings are in Cavern 1.1 and Sechrist.
No game execution was performed here.

## C89 primitive

dms_d1_spatial_collinear compares primitive integer directions after
dividing their component magnitudes by the greatest common divisor.
It uses unsigned ordered representations of the signed coordinates
and separate sign bits. All differences fit in an unsigned 32-bit
integer, including opposite endpoints of the signed 32-bit range;
no cross-product multiplication, signed overflow, 64-bit integer or
floating-point calculation is needed. Coincident points count as
collinear. The function does not compute a normal or decide the
engine's rounded normal magnitude.

Local GCC 14.2.0 strict C89, -pedantic -Wall -Wextra -Werror, with
ASan/UBSan: 13/13 focused tests. The independently written Python
3.13.5 diagnostic agrees with the compiled C89 primitive on 20,000
deterministic generated triples (mixed random and deliberately
collinear cases) and 120,834 triangle candidates from the 17 reference
RDL occurrences. Its own cube, collapsed, collinear, warped and
tolerance tests pass; Python compilation passes. The input RDL hashes
were unchanged. The local host is not a 16-bit or 32-bit DOS compiler
test; both Windows build profiles and Linux strict C89 CI are configured
to run the focused suite, with the generated comparison in Linux CI.

The five changed source/test/tool files were compared against the
locally tested Git blob IDs:

- dms_d1_spatial.c: 84377183e9408fb4dae0c5c6feab6d204a91c1a1
- dms_d1_spatial.h: e8ce419f6642f2b0ac7cd11011b179e8b629b248
- test_d1_spatial.c: 32bf6e80f667f3a0cec04ba09a0914383dd172e8
- inspect_d1_side_textures.py: 8e73a6bd12a2b50d9228e45b3973ed014338ea96
- inspect_d1_spatial.py: c4121d3ca3e17e98fccf733baa2f01f225a01d4f

As a check on the optional vertex-index extension, the already
compiled local #71 full shared library and its unchanged batch script
were rerun with the modified Python mine-walk helper: 17/17 originals,
10 AI and 44 center mutations rejected, prior geometry/texture totals
unchanged. This is a regression check of the Python helper against
the local #71 work, not a full new production validation test.
No private data are committed.

## Next steps

First establish a bounded coordinate-reading strategy suitable for DOS
and Win16. A dense 3600-by-12-byte vertex table alone would require
43,200 bytes, in addition to the current topology tables. Do not simply
add it to the existing peak allocation without measurement (#68).
Then investigate fixed-point normal construction, near-zero cases,
side-type selection and de-triangulation with actual original-game
reference behavior before implementing stricter spatial rules.
Use the resulting collision representation for object and AI-point
coordinate checks; do not infer validity solely from ideal convexity.
The new primitive is currently standalone; no GUI, writer or
production geometry check is changed.
