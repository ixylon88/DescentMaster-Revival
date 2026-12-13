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


## Bounded coordinate reader — following increment

The standalone C89 reader borrows the already opened read-only stream.
It stores eight direct-mapped pages of eight vertices each, 96 bytes per
page. A miss reads only the selected page (a short final page is bounded
by the vertex count), restores the caller's file position, and makes
the page valid only after both operations succeed. Hits perform no
stream I/O. The caller supplies absolute table/mine bounds, including
any HOG entry offset, and must stop validation on a failed read.
There is no heap allocation and no full-table read; the caller chooses
where to place the reader context. No production integration yet.

The reference trace uses each segment's eight vertex indices in mine
order (17 RDL occurrences, 11 distinct contents, 53,704 requests).
The following figures count requested page data and logical loads,
not physical disk reads or elapsed time:

| Slots | Vertices per page | Payload bytes | Loads | Requested bytes |
|---:|---:|---:|---:|---:|
| 1 | 1 | 12 | 53,583 | 642,996 |
| 4 | 4 | 192 | 16,478 | 790,584 |
| 4 | 8 | 384 | 9,677 | 928,008 |
| 4 | 16 | 768 | 5,691 | 1,089,912 |
| 4 | 32 | 1,536 | 3,494 | 1,335,780 |
| 8 | 8 | 768 | 6,709 | 643,152 |
| 8 | 16 | 1,536 | 3,997 | 765,204 |
| 8 | 32 | 3,072 | 2,134 | 813,984 |
| 16 | 4 | 768 | 9,482 | 454,824 |

Select 8-by-8 as a compromise, not a proven optimal runtime choice.
It reduces logical loads by about 87.5% relative to one uncached
read per request while fetching about the same total coordinate bytes.
A dense table would need up to 43,200 bytes and would fetch only
269,376 bytes in total over this corpus. The cache's fixed payload is
768 bytes; its full context is 824 bytes on the Linux x86-64 test host.
On a 16-bit target, 792-794 bytes are plausible depending on pointer
size/alignment, but actual compiler memory and stack measurements are
still pending (#68). File-stream buffering is additional.

GCC 14.2.0 strict C89 with ASan/UBSan: 26/26 synthetic tests, including
bounds, cache replacement, partial final page, stream position, failed
read and reinitialization. Python 3.13.5 and the compiled C reader
agree on all 53,704 original coordinate requests and selected-cache
load counts; input RDL hashes unchanged. Python compilation passed.
The existing mine walker is reused unchanged from #73.

Locally tested Git blobs:
- dms_d1_vertices.c: 29b4c4b8ef844d14b31268e1037463eb24e701b3
- dms_d1_vertices.h: 458e0a5e7939a041ffe4422709d2af8750729fe0
- test_d1_vertices.c: b7122e6f195de0f1cbd1f294798abc37d85e3c11
- verify_d1_vertices.py: e807177aa0d04715d307ae29efa1c5ebb96ea4a4
- unchanged inspect_d1_side_textures.py: 8e73a6bd12a2b50d9228e45b3973ed014338ea96

See the tool README for the full reproduction commands. Linux and both
Windows test profiles are configured to run the focused C89 tests.
The next increment investigates the original fixed-point normal
arithmetic; the coordinate reader and collinearity primitive are still
standalone. No production validator, original game or write test was
run in this increment.


## Published DOS fixed-point normal arithmetic — reference model

This research increment uses the published x86 assembly, not a modern
floating-point implementation:

- [VECMAT/VECMAT.ASM](https://github.com/videogamepreservation/descent/blob/master/VECMAT/VECMAT.ASM)
  (Git blob 7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4): vm_vec_perp,
  check_vec, vm_vec_crossprod, vm_vec_normal, vm_vec_copy_normalize,
  vm_vec_dotprod and vm_dist_to_plane.
- [FIX/FIX.ASM](https://github.com/videogamepreservation/descent/blob/master/FIX/FIX.ASM)
  (b7d5498fdd115669902d87ad84b7833f72abf0ac): long_sqrt, quad_sqrt and
  their initial guess table.
- [FIX/FIX.INC](https://github.com/videogamepreservation/descent/blob/master/FIX/FIX.INC)
  (3a3517d114e8f76c163c2bf08857df04e57abf3d): fixdiv.
- GAMESEG.C: get_verts_for_normal, create_walls_on_side and sign.

The independently written Python reference model uses the consecutive
edges B-A and C-B, not two vectors from A. Each edge is scaled separately
using the bitwise OR of absolute component magnitudes. For nonzero edges
in the modeled domain, check_vec scales toward magnitudes represented
by an OR in [0x8000, 0x40000), by shifts of two or four bits. The two
different masks and loop orders in the original routine matter. Arithmetic
right shifts round negative values toward minus infinity, unlike signed
IDIV, which truncates toward zero. Cross products and the dot product
shift accumulated products by 16 bits; the dot result saturates on
out-of-range results. The normal divides the rounded cross-product
components by their integer magnitude using 16.16 division.

The model follows the original Newton square-root guess, unchecked
iterations and quotient/remainder termination. An independent comparison
with rounding the mathematical square root to the nearest integer
agreed on 120,000 inputs (0..99,999 and 20,000 deterministic random
integers below 2^62). This is sampled evidence, not a proof for all
64-bit inputs. A synthetic example also shows that a mathematically
noncollinear triple can produce a zero fixed-point normal after edge
scaling. The corresponding negative perpendicular component can survive
the arithmetic right shift. The exact C89 collinearity primitive from
#73 therefore cannot substitute for the actual rounded normal.

The model deliberately rejects unsupported overflow cases rather than
emulating every possible x86 wraparound or fault. It is not a bit-exact
certified implementation: the original DOS executable and assembly
were not executed in this increment. The plane probe uses the three
lowest vertex IDs for the canonical plane, as in GAMESEG.C. It compares
the **initial** absolute plane-distance threshold (250 raw units) with
exact integer geometry. The later triangulation/de-triangulation,
orientation, collision masks and point containment are not modeled here.
The separate signed threshold used later in GAMESEG.C is asymmetric:
positive if greater than 250, negative if less than -251.

### Actual campaign data run (2026-12-12)

Python 3.13.5, libarchive 3.7.4, supplied private Registered installation
archive (SHA-256
3f921d86822a181142773b5111bd6a9d9091c04f76249e4c48156787a87c6d09).
Selected member DESCENT.HOG, 6,856,701 bytes, SHA-256
83d76ff0c46bb2e7348a49bdd287ad764abeda0d851bfb16b42c1ede93b21052.
All 30 embedded RDLs were read, including three secret levels.
This is a new campaign-wide run, not the earlier 17 save/level pairs.

| Observation | Count |
|---|---:|
| RDLs | 30 |
| Segments | 15,333 |
| Side occurrences | 91,998 |
| Zero exact canonical normals | 0 |
| Zero modeled fixed-point canonical normals | 0 |
| Exact absolute plane distance beyond 250 | 16,538 |
| Modeled fixed-point absolute distance beyond 250 | 16,648 |
| Different initial threshold decisions | 394 |
| Exact within / modeled beyond | 252 |
| Exact beyond / modeled within | 142 |

Example, level01.rdl, segment 108, side 3 (zero-based): exact geometry
is within tolerance but the modeled signed distance is +258 raw units.
In levelS3.rdl, segment 51, side 0, exact geometry is beyond tolerance,
while the model gives +201. These are candidate-plane differences,
not a count of final triangulation differences.

The focused script self-test (15 explicit assertions plus the 120,000
square-root comparisons) passed, as did Python compilation. The actual
campaign run completed without zero normals or out-of-domain arithmetic;
archive SHA-256 unchanged. The maintained original asset inventory was
used to identify the exact HOG member. The archive and mine walker were
reused without modification.

Local Git blob IDs (all compared with repository files):
- inspect_d1_normals.py: 31292fa6949399b8a8202e252f4cf05681521ec0
- audit_d1_assets.py: e019bdead8e20869bb6d9076efa18c9e9ec638ba
- inspect_d1_side_textures.py: 8e73a6bd12a2b50d9228e45b3973ed014338ea96

The extracted corpus and prior chat's local build directory were not
assumed available; the archive was opened directly from the supplied
private inputs. No private input was copied into the repository.
See the tool README for reproducible commands. No C89 production
code, write gate or original game was run or changed in this increment.
Next: implement and cross-check bounded portable C89 fixed-point
arithmetic, then model actual side-type selection and de-triangulation.


## Portable C89 normal and plane arithmetic — next increment

The standalone helper in dms_d1_normal.[ch] implements the bounded
arithmetic domain modeled by the preceding Python research. It uses
explicit high/low 32-bit unsigned limbs, 16-bit partial products and
carry propagation, rather than requiring long long or floating point.
Negative arithmetic shifts are implemented with floor division;
normalization division explicitly truncates toward zero. Dot products
accumulate before shifting and saturate according to the modeled rule.
Inputs or differences outside the supported signed coordinate domain
are rejected, while a calculated zero normal is returned successfully
as a result, not interpreted as a geometry validity verdict.

The integer magnitude uses a bounded binary search for the nearest
integer square root instead of reproducing the original Newton loop.
Its agreement with the Python Newton model is tested, not established
as a proof for every possible input. The helper performs no dynamic
allocation. On actual DOS/Win16 compilers, execution speed, stack and
memory use have not yet been measured.

### Verification (2026-12-12)

GCC 14.2.0, strict C89, ASan/UBSan: 21/21 focused checks on the
Linux x86-64 host. The suite contains one extra wider-long input-domain
test on this host; 20 checks apply on 32-bit-long targets. The source
also compiles as an i386 object using GCC -m32; the local 32-bit test
executable cannot be built because 32-bit libc development headers
are unavailable. Windows x86 and legacy build tests have been added
to CI, pending their results.

The compiled C89 helper, compared against the existing Python model
(Python 3.13.5), agrees on 20,000 generated normal calculations and
40,000 generated distances. The same unchanged private Registered
installation archive documented above was opened directly, and all
30 embedded RDLs (including secret levels) were checked: 91,998
canonical normals and 91,998 signed plane distances agree exactly,
component by component and raw unit by raw unit. Archive SHA-256
unchanged. Python compilation of the verification script passed.
The earlier archive, mine and Python reference scripts are unchanged.

Locally tested Git blob IDs:

- dms_d1_normal.c: 36888f11c102ce993783cd0e7a4cb501bf38e8b6
- dms_d1_normal.h: 497ea039f6d683564cbc0017529518ad6d100f5c
- test_d1_normal.c: 2a0d14a532f93c093844e3ab699e54afaab140ee
- verify_d1_normals.py: f3d8732ba441659c64ac157342b76ea55ea91bef
- inspect_d1_normals.py: 31292fa6949399b8a8202e252f4cf05681521ec0
- audit_d1_assets.py: e019bdead8e20869bb6d9076efa18c9e9ec638ba
- inspect_d1_side_textures.py: 8e73a6bd12a2b50d9228e45b3973ed014338ea96

The tool README contains the reproduction commands. No original game
or assembly was executed. Neither the final side-type decisions nor
point containment are implemented by this helper. The existing
production geometry validator and writer are unchanged.


## Final side selection and de-triangulation — research increment

[GAMESEG.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESEG.C)
(Git blob 8d58e7ec4decb4ea60e936fcca00799379361b96) defines more than
the initial plane-distance threshold. The model in inspect_d1_side_types.py
uses the previously tested source-derived fixed-point arithmetic.
After the initial canonical plane exceeds 250 raw units, the internal
connection chooses a diagonal through the smallest global vertex ID;
an exterior side chooses by the signed dot product. The two candidate
triangles are evaluated against one another using the smaller global
vertex ID on their common diagonal as the plane origin. A zero signed
classification (within [-251,250]) or disagreement between signs
causes the side to revert to a quadrilateral.

The source has two relevant compile-time paths. With stored normals,
internal triangle normals are computed from sorted global vertex IDs
and oriented afterward. With COMPACT_SEGS, uncached_get_side_normals
computes triangle normals directly in local vertex order. Rounded
fixed-point arithmetic can therefore produce different normals and
even different final types. The released executable's exact profile
has not yet been independently established. The model assumes fresh
normal calculation; it does not emulate cache history or any later
debug/editor connection repair. This is still a source-derived model,
not a run of the original DOS executable.

Actual Python 3.13.5 run on the same private Registered archive and
all 30 RDLs of DESCENT.HOG (SHA-256
83d76ff0c46bb2e7348a49bdd287ad764abeda0d851bfb16b42c1ede93b21052):

| Observation | Stored normals | COMPACT_SEGS |
|---|---:|---:|
| Side occurrences | 91998 | 91998 |
| Final quad | 75918 | 75919 |
| Final TRI_02 | 8075 | 8074 |
| Final TRI_13 | 8005 | 8005 |
| Reverted candidate triangulations | 568 | 569 |
| Sides with a zero final normal | 0 | 0 |

17 side occurrences differ in final type between the two modeled
profiles; 2704 differ in at least one final normal component. These
are profile comparisons, not proof of engine errors or malformed data.
Ten synthetic assertions pass, including a generated near-threshold
reversion and a profile-dependent case. Python compilation passes.
The input archive hash is unchanged. No production C89 rule is added
and no original game is executed. Next: determine the released build's
profile (and compare with original executable behavior), implement the
bounded C89 side construction and then the actual point-containment
rules. Do not use the diagnostic counts as write rejection criteria.

Locally used script Git blobs:
- inspect_d1_side_types.py: 93eb26f80f0f143f6f0759d41d1a9e1ae9277f20
- inspect_d1_normals.py: 31292fa6949399b8a8202e252f4cf05681521ec0
- audit_d1_assets.py: e019bdead8e20869bb6d9076efa18c9e9ec638ba
- inspect_d1_side_textures.py: 8e73a6bd12a2b50d9228e45b3973ed014338ea96

The new legacy CI artifact includes the three already existing C89
test programs for manual historical Windows runtime checks; no claim
of successful execution under Windows 95 or XP is made yet.

## Released DOS Registered 1.5 profile — binary confirmation

Refs #54. The previous profile uncertainty is resolved for the exact
original DESCENTR.EXE identified by SHA-256
`7940375a9e5ed4d097842290523b14edff984235d43f1f71a6db6e223bcf940e`
(1,132,633 bytes, Registered v1.5 Jan 5, 1996). The earlier private
installation archive was recovered and read locally; it was not uploaded
to the now-public repository. The published [SEGMENT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SEGMENT.H)
and [GAMESEG.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C)
provide the two candidate structures and side-construction algorithms.
The [MAIN/MAKEFILE](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MAKEFILE)
does not define COMPACT_SEGS in CCFLAGS. This is corroborating source
evidence only; the retail binary provides independent evidence.

The bound MZ image begins at file offset 0x352a4 and points to the LE
header at 0x37b5c. The first executable LE object's contiguous physical
pages begin at file offset 0x668a4; its virtual size is 0x9615a.
The diagnostic checks the page map and disassembles only this object,
with addresses relative to its beginning. No relocation or execution
is needed for the observed constant offsets.

| Object-relative evidence | Interpretation |
|---|---|
| 0x182bc / 0x182c8 | Segment and side index multiplied by 520 and 80 respectively |
| 0x182f5 | Packed 16-bit child access following the six sides (the 32-bit load begins two bytes before the selected child) |
| 0x27be2–0x27c15 | Side indexing by 80; planar branch sets quad type and writes 12-byte normal to offsets 56 and 68 (second copy via shared tail at 0x27d39) |
| 0x27c2d–0x27c37 | Segment pointer difference divided by 520 |
| 0x27d12–0x27d3b | De-triangulation sets quad type and copies the same vector into both normal slots |
| 0x27cc4–0x27d10 | Two signed plane classifications with thresholds 250 and -251; zero or differing signs take the reversion path |

The first code object contains 81 linear-sweep IMUL immediate matches
for 520 and 47 for 80; zero for 376 and 56. Such counts alone are
heuristic (linear disassembly can interpret embedded data); the direct
normal writes and correlated structure accesses are decisive. The
released reference uses stored normals, **not COMPACT_SEGS**.

Under the packed non-editor layout a side is 8 bytes of header plus
48 bytes of UVL and 24 bytes of normals, total 80. A segment is six
such sides plus a 40-byte tail, total 520. Compact would give 56 and
376 bytes respectively. Across 900 segment slots, persistent normals
cost 129,600 extra bytes (126.5625 KiB), excluding any cache used in the
alternative build. This is an engine layout calculation, not the editor's
memory budget, nor a claim that the released game stores all 900 active
segments. These are runtime sizes; they are not RDL or DGSS record widths.

Actual local Python 3.13.5 / GNU objdump 2.44: synthetic valid bound
image plus three malformed-layout cases and unknown fingerprint rejection
passed; Python compilation passed; the exact original archive run
reproduced the three targeted disassembly ranges and stride totals,
with unchanged archive SHA-256. The earlier archive helper was reused
without modification. Locally tested blob IDs:

- inspect_d1_normal_profile.py: 59ffce5ff847ac7f33bf5ebd31a2d3b2d1f2810b
- audit_d1_assets.py: e019bdead8e20869bb6d9076efa18c9e9ec638ba

See the tool README for commands. The helper is intentionally scoped
to one exact fingerprint and rejects other executables; it is not a
general LE parser or a production validation gate. No proprietary
executable, raw instruction bytes or extracted code file is committed.
The original game has not been executed, and full runtime normal/side
equivalence remains unverified. The next implementation increment can
select the stored-normal arithmetic path, without replicating the
engine's entire persistent normal array. A bounded local per-side
representation is sufficient for the planned checks.

## Bounded C89 stored-normal side construction

Refs #54. Following the fingerprint-specific result of PR #87, implement
only the stored-normal arithmetic path as a standalone helper. Four
distinct global vertex IDs and twelve signed raw 16.16 coordinates in
local side order are the input; the caller also supplies whether the side
is an internal connection (0 or 1). The output is the candidate type,
final type, and two three-component normals. The helper rejects invalid
IDs, flags, null arguments and unsupported arithmetic domains; on failure
the output is cleared (provided it is non-null). Inputs and output must
not overlap. Zero normals can be a modeled result, not a validity verdict.
The helper does not itself establish level topology or point containment.

Sort global IDs for the initial plane and internal triangle normals;
restore orientation afterward. Test the fourth vertex using the
unoriented canonical normal and an inclusive [-250,250] raw-unit band.
Internal sides choose the diagonal through the smallest global ID;
exterior sides use the original local-order dot-product sign. Compare
the opposite vertices to the two triangle planes using the smaller ID
on the diagonal as the origin. Revert unless both signs are nonzero and
equal under the asymmetric [-251,250] classification. Quad normals are
identical. No heap allocation, floating point, native 64-bit arithmetic
or global normal table; the existing arithmetic helper is unchanged.
No claim about measured DOS/Win16 stack usage is made.

Actual local GCC 14.2.0 strict C89 with ASan and UBSan: 15 checks,
zero failures. The standalone optimized shared library and Python 3.13.5
comparison harness agreed on 40,000 generated side constructions
(20,000 coordinate/ID cases, both internal/exterior settings) and
every side of the 30 RDLs in the original Registered campaign HOG,
including secret levels. Each comparison checks candidate, final type
and all six normal components. Result: 91,998 sides, 75,918 final quads,
8,075 TRI_02, 8,005 TRI_13, 568 reversions, zero zero-normal sides.
The archive hash was unchanged; HOG SHA-256
83d76ff0c46bb2e7348a49bdd287ad764abeda0d851bfb16b42c1ede93b21052.
Python compilation of the new harness passed. Original EXE runtime
behavior and broader custom-level geometry have not been tested in
this increment. Agreement is with the existing source-derived Python
model, not a runtime equivalence proof.

Locally tested blob IDs:

- dms_d1_side.c: 61e060a2c63eeba330b865fe1643b5ec0b4f2fb6
- dms_d1_side.h: 570bc2f2170f8e093bc6cda9897e06051aec4a6d
- test_d1_side.c: b615b7ec6df870519e46565f10127d9e6b5239f7
- verify_d1_sides.py: fe07b1ac08309c1f0f9e61c5def86983b51a17e9
- unchanged dms_d1_normal.c: 36888f11c102ce993783cd0e7a4cb501bf38e8b6
- unchanged dms_d1_normal.h: 497ea039f6d683564cbc0017529518ad6d100f5c
- unchanged inspect_d1_side_types.py: 93eb26f80f0f143f6f0759d41d1a9e1ae9277f20
- unchanged inspect_d1_normals.py: 31292fa6949399b8a8202e252f4cf05681521ec0
- unchanged inspect_d1_side_textures.py: 8e73a6bd12a2b50d9228e45b3973ed014338ea96
- unchanged audit_d1_assets.py: e019bdead8e20869bb6d9076efa18c9e9ec638ba

The Linux C89 workflow and both Windows build scripts now compile and
run the focused suite; Linux additionally runs generated comparisons.
The Legacy D1 CoreTests artifact includes the new test executable.
Those CI/build changes have not been run locally. Next: reconstruct the
actual point classification (including the two triangle-plane rules),
then integrate bounded geometry with object and AI path point validation.
No production geometry validator, GUI or write authorization is changed.

## Radius-zero center mask in portable C89

Refs #54, after #88. The published [GAMESEG.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C)
functions create_abs_vertex_lists, get_seg_masks and get_side_dists
specify the center rule. We model the stored-normal path and radius
zero only, not sphere collision, distance ordering or segment search.
For a quad, choose the lowest global vertex ID as plane origin.
For a split side use the lower ID on the common diagonal as origin;
test the lower ID of the two opposite vertices against the other
triangle's normal. If this fold distance exceeds +250, the side is
outside if either point distance is below -250. Otherwise both
point distances must be below -250. This follows the executable
source branches, not the contradictory prose comment preceding them.
In particular -250 is accepted and -251 is outside for a single
plane. Do not reuse the asymmetric de-triangulation sign band.

The new standalone helper reuses the side constructor for each of
six sides. Its successful output is a six-bit center mask (zero
means accepted); its return value independently indicates whether
classification succeeded. It rejects invalid indices, duplicates,
mask/flag values, null inputs and unsupported arithmetic. Failure
clears the output, so callers must test the return value first.
No heap allocation, floating-point, global array or native 64-bit
arithmetic. No assertion that zero normals or malformed geometry
constitute valid level data. No production or write-gate changes.

Actual GCC 14.2.0 strict C89 with ASan/UBSan: 17 checks, zero
failures. Python 3.13.5: 40,000 generated face-point comparisons,
including both internal and exterior sides, matched. All 30 original
Registered campaign RDLs (15,333 segments) gave identical six-bit
masks for 45,999 queries: arithmetic mean of eight vertices
(componentwise floor), local vertex zero and an x-axis probe one
world unit beyond maximum vertex x, at mean y and z.

| Observation | Count |
|---|---:|
| Triangle sides with outside-OR rule (inside-AND) | 14334 |
| Triangle sides with outside-AND rule (inside-OR) | 1746 |
| Mean points classified outside | 0 |
| Local vertex zero classified outside | 25 |
| X-axis probes classified outside | 15333 |

The 25 corner findings are model observations on genuine level
geometry, not evidence of corrupted levels or saved positions.
They must not be converted into a blanket rejection policy.
No object or AI save coordinates were checked in this increment.
Input archive SHA-256 unchanged; campaign HOG hash as in #88.
Python compilation passed. The original executable was not run;
agreement is with the source-derived model, not runtime equivalence.

Locally tested Git blobs:

- dms_d1_point.c: dc47d8916278fe77c61013ad7c35aada3a3ccd3f
- dms_d1_point.h: 32afca94ee81835edaf30e04c8b6c07e8271ecd0
- test_d1_point.c: 50b824fc9f02d83f66548e39f490418c57347dcd
- verify_d1_points.py: f1a71602c5f1db6c3d547aa8f5bee99bab6dd064
- unchanged side/normal source, headers and four Python dependencies:
  identical to their blob IDs in #88 above.

Linux and both Windows build definitions include the focused test;
Linux also runs generated comparisons, and the legacy core-test
artifact includes the new executable. CI and actual legacy runtimes
are separate. Next: connect the bounded coordinate reader and
topology to saved object and active AI point queries; investigate
real outside findings, runtime relocation/search and legal sentinels
before designing a production rejection policy.

## First saved object and AI center diagnostics

Refs #54, following merged #89. The maintained Python layout probe
must confirm the exact in-level DGSS v7 section lengths with the
independently matched RDL segment count. The packed OBJECT.H object
record stores a signed 16-bit segment at +14 and a signed 16.16 vector
at +18. The AI pool holds a signed 32-bit segment and three signed
32-bit coordinates per 16-byte entry. Include only live object records
(type != 255) and distinct points referenced by live CT_AI objects'
allocated path ranges (hide_index != 65535 and nonzero length). Ignore
unreferenced pool contents. These rules reuse the established layout
and reference semantics, not the native host structure widths.
The new research tool imports the existing layout, mine and point
comparison helpers. It requires explicit save/level pairs; it does
not infer mission identity from a matching count or header.

The tool reconstructs per-segment planes in Python and compares each
actual position against the existing compiled C89 six-bit mask.
For a nonzero declared-segment mask it can search all segment masks,
reporting neighbor/other/no candidate (not a simulation of the original
search order). In the reference run this branch was not reached.
The published [OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C)
can relink live objects and, in fix_object_segs, move a failed object
to its segment center. [GAMESEG.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C)
find_point_seg can trace adjacent segments and fall back to a full
search. This is evidence of repair/search semantics, not proof that
every saved point is relocated on load. AI safety points may lie on
shared sides; do not impose a unique segment or whole-sphere rule.
No original runtime comparison was performed.

Actual run on ten available previously supplied v7 pairs, using the
stored-normal Registered 1.5 model for every pair as a diagnostic.
Six come from earlier Registered/Anniversary installations; the
other four are the earlier v7 save archive (two built-in and two
custom missions with separately matched mission resources). The
custom mission mappings were checked against the supplied MSN and
HOG/RDL contents; the built-in level number against the save header.
The 1.4/1.4a and Anniversary executable normal profiles have not been
independently established by this run. This is not the entire earlier
17-pair corpus.

| Reference occurrence | Live objects | Referenced AI points | Outside originals |
|---|---:|---:|---:|
| Anniversary level01 | 67 | 0 | 0 |
| Anniversary Sechrist | 64 | 0 | 0 |
| Anniversary Observatory | 72 | 3 | 0 |
| Anniversary Serenity | 103 | 15 | 0 |
| Registered 1.4 level01 | 67 | 0 | 0 |
| Registered 1.4a level01 | 67 | 0 | 0 |
| Abyss | 133 | 12 | 0 |
| level02 | 104 | 36 | 0 |
| Caverns of Croix | 107 | 8 | 0 |
| level27 | 138 | 29 | 0 |
| Total | 922 | 103 | 0 |

For the first object and first referenced AI point (if present) of
each pair, mutate only the 12 position bytes in a separate in-memory
save copy, preserving the segment and all other bytes. Reparse the
same record and compare the resulting outside classification in C89
and Python. All ten object and six AI mutations produced nonzero
masks. Original input archive/file hashes were unchanged.
Seven synthetic extraction checks passed, covering stale unreferenced
slots, exact coordinate offsets, truncation, trailing bytes and
invalid active segment/path bounds. Local Python 3.13.5 / GCC 14.2.0
strict C89 optimized shared library; Python compilation passed.
No new C production code, no new game execution, no complete
resource validation. In particular this Python harness loads complete
level arrays for research; the bounded C89 coordinate reader has not
yet been integrated with the streaming save parser. The 17-pair
integrated structure test has not been rerun here.

Locally used Git blobs: verify_d1_saved_points.py
246511b68e52bbf23c027047c3c35c09164d763e;
inspect_d1_layout.py ec82ee55a8139b1bc5586aa263efeacd5a43fc1d;
the six C side/point/normal files and the five Python geometry/model
dependencies match their blob IDs in #89. The synthetic record
test is added to the Linux workflow; no new Windows build steps.
See the tool README for the parameterized archive/loose-file commands.
Next: connect the existing bounded vertex reader and segment
topology to the shared C89 streaming validator in a diagnostic mode,
then settle repair/search and acceptance policy before a write gate.

## Streaming position diagnostic in the shared C89 parser

Refs #54, after #90. This increment adds an opt-in
dms_check_d1_positions entry point, not a new save parser. The existing
structural, reference, PIG and geometry checks must succeed. The
same read-only RDL/HOG stream used to validate the mine is retained
for coordinate reads, with absolute bounds for the selected vertex
table. The checked topology walk can retain its existing segment
vertex-ID index rather than allocate a second copy. The ordinary
geometry entry point retains its previous behavior.

The retained index reserves 900 * 8 unsigned short IDs (14,400 bytes
on the intended targets with 16-bit unsigned short), plus two offsets.
This replaces the temporary topology allocation in position mode; it
is not a dense coordinate array. The optional context uses the existing
eight 96-byte coordinate pages (768 bytes of payload), and reconstructs
one segment's 24 raw coordinate components at a time. No persistent
normal array is allocated. Actual peak memory, stack consumption and
runtime on DOS/Win16 are not measured. The fixed maximum-size index
may reserve more IDs than the previous count-sized temporary allocation
on small levels; revisit this in #68 if needed.

After active object/reference and resource checks, the common parser
classifies object positions; in its existing AI pass it classifies
only the marked pool entries, once each. Coordinates are decoded
explicitly from signed little-endian 32-bit values. The return status
is independent of the result mask: nonzero masks increment diagnostic
counters and record the first coordinate offset/mask for each category;
read/arithmetic failure returns POSITION and clears all diagnostic
counters. Any later parser failure clears the report too. The
existing dms_check_d1_geometry API remains available; its report ABI
is unchanged. No source position is repaired or written.

The synthetic integration harness creates a small RDL and HOG, PIG
metadata and packed v7 save with two active objects, two referenced
AI points and deliberately stale unused slots. It exercises the
loose and HOG path, coordinate-only mutations, trailing truncation,
unsupported arithmetic and missing HOG entry; seven integrated
cases are configured in Linux CI. The existing Windows structure
test executable gains a --check-positions diagnostic command.
The same harness can compare aggregate counts and exact EOF against
the #90 independent model using explicitly identified private pairs.

Actual local check at preparation: Python 3.13.5 compiled the new
harness; its synthetic RDL/HOG and DGSS fixture parsed correctly
through the existing Python model and the previous compiled C89
point library. The four live positions were accepted; the two
coordinate mutations gave mask 0x08. The local fixture script Git
blob 3619da13e33645e608860e82b38ea26097403c9f matches GitHub.
This is fixture/model verification, NOT execution of the new
integrated streaming implementation. The retained local workspace
does not contain the full C source tree and network checkout failed.
The seven end-to-end cases, updated Windows builds and full private
corpus rerun remain pending; do not report them as passing without
actual results. See tool README for exact commands. The existing
original-game execution and runtime equivalence limitations remain.
No new write gate or production GUI integration.

## All campaign corners and segment search semantics

Refs #54, after #91. The final #91 head ccce6b217f4017aa6f1d7b5a692040ad371728ac
passed the GCC/Linux, MSVC/x86 and Open Watcom/x86 jobs. The Linux job
150695343499 (run 48994172368) explicitly reports 258 existing structure
checks without failures and seven integrated synthetic diagnostic cases
with byte preservation. Legacy run 48994172360 succeeded. These are CI
results, not private reference or historical OS runtime tests.

The new inspect_d1_corner_masks.py reuses the stored-normal point model
and C89 mask function. It checks every local vertex occurrence, not
unique global vertices. On a nonzero mask, search the other incident
segments first, then all remaining segments if none accept the point.
This tests existence of an accepting alternative, not the original
search order. Positive alternative masks are cross-checked in C89.
For every violated quad, an exact integer cross product of the three
lowest-ID vertices defines an ideal plane; orient it with the modeled
normal and compare the squared signed numerator against 250 squared
times the squared normal length. No square root or floating point is
needed. The ideal plane is a comparison, not a replacement engine rule.

Actual local Python 3.13.5, previously built GCC 14.2.0 point library,
30 original Registered campaign RDLs, HOG SHA-256
83d76ff0c46bb2e7348a49bdd287ad764abeda0d851bfb16b42c1ede93b21052
unchanged:

| Observation | Count |
|---|---:|
| Local corner occurrences | 122664 |
| Nonzero masks | 326 |
| Nonzero local vertex-zero masks (reproduces #89) | 25 |
| Accepting direct neighbor | 315 |
| Accepting other incident segment, no accepting neighbor | 3 |
| No accepting incident or nonincident segment | 8 |
| Violated side occurrences (all incident to that corner) | 329 |
| Quad violations | 327 |
| Of these, reverted candidate triangulations | 316 |
| Of these, initially selected quads | 11 |
| Quad violations also outside the exact ideal plane tolerance | 188 |
| Quad violations within the exact ideal plane tolerance | 139 |
| Triangle violations (outside-OR rule) | 2 |

The most negative plane distance magnitude among these violated sides
is 6290 raw units. This is not a safe global tolerance recommendation.
All declared-segment masks matched C89 and Python. Five synthetic
exact-plane assertions and Python compilation passed. The non-accepting
alternative search is computed in Python; only positive alternatives
are cross-checked individually in C. The eight no-candidate results
are model findings, not proof of an original runtime lookup failure.
Reverted and initial quads use a single plane even if their fourth
point is noncoplanar; quantization and orientation also matter.
The 139 exact-inside comparisons show that replacing the fixed-point
arithmetic can change decisions. Do not interpret a nonzero mask as
evidence of save corruption or expand tolerances to fit this corpus.

Published source at f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[GAMESEG.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C)
trace_segs recursively visits children of violated sides in descending
negative-distance magnitude. Its stack-space guard can return the
current segment without proving containment. find_point_seg falls
back to a linear all-segment search (except in the lighting special
case). [OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C)
find_object_seg/update_object_seg can relink; fix_object_segs moves
an object to its declared segment center when lookup fails.
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
restores live object links from stored segment IDs; automatic spatial
repair for every restored object has not been established.
[AIPATH.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C)
insert_center_points constructs an intermediate point from a connecting
side center and a 1/16 offset, assigning the destination segment.
Its source comment explicitly does not guarantee collision-free travel.
Do not equate AI path points with object centers or enforce a
whole-sphere/collision rule from the center mask.

Proposed subsequent diagnostic policy: distinguish declared segment
accepted, alternative segment accepted, no candidate, and computation
failure. Retain the original bytes and do not silently relocate or
repair them. Runtime-equivalent recursive lookup is not required for
an existence diagnostic and its stack-exhaustion fallback must not
be copied as a successful validation. Before defining a write gate,
repeat the integrated private saved-position comparison and examine
actual exceptions by record type. No new C code or production policy
in this increment.

Locally tested script blob: inspect_d1_corner_masks.py
8863eb7583f226a0ee0476bee4ca3f4432ec65db; unchanged six C point/side/normal
source and header files and five imported Python model helpers have the
blob IDs recorded in #89. The local network still cannot resolve
github.com; a full local source checkout and new integrated private
run are not available. Linux CI now packages only the independently
built test CLI, point library, commit ID and checksums (no game data,
save files or logs); the new artifact is pending CI and intended to
permit the private reference run without a local checkout/compiler.
The upload is an explicit allowlist, seven-day retention.

### Expanded private archive and completed streaming run

Follow-up to the corner study in PR #92, after the Linux diagnostic
artifact became available. The newly supplied collection description
identifies D1 Shareware 1.0–1.4, Registered 1.0/1.4/1.4a/1.5,
Anniversary, Saturn and Venture, D2 Demo 1.0, D2 Registered 1.0/1.1/1.2,
Infinite Abyss and Vertigo/Venture; Levels of the World is a separate
level collection. The second archive contains seven special v7 saves.
The two 7z archives contain 22 pilot and 34 save occurrences (not a
deduplicated corpus). This is an inventory of headers, not full pilot
or D2 validation.

| Save signature/version | Occurrences |
|---|---:|
| DSSS 5 | 1 |
| DGSS 6 | 2 |
| DGSS 7 | 21 |
| DGSS 19 | 1 |
| DGSS 22 | 9 |

The CI artifact 16624989558 from run 48996016061, PR head
596992633f84ded5a9ba3f2fad5bae5cbcf81c25, contains binaries reporting
checkout commit 61dde4c4d88d59ce3263c6ec8e5f7b3df32bded9.
The ZIP SHA-256 matches GitHub's artifact digest
77dbb4afee52bd8d20ab3fb92d8b849f752c60c5e997cf4ab1072bb29a95d2ce.
Both internal executable/library checksums match. The structure CLI
ran locally and reported 258 checks, zero failures. This is execution
of the CI-built Linux program, not a new local compilation.

The new archive harness reuses the existing archive reader with an
optional member selector and the saved-point extractor moved into
inspect_d1_layout.position_records. The original model tool imports
that function; no new C parser or production rule is added.
For the batch, installation roots are explicit. Campaign level names
are resolved from the signed save level number; positive custom levels
from the actual MSN list and a HOG entry or loose RDL. Abyss and Caverns
of Croix use the explicitly supplied Levels of the World collection;
the other custom missions use their installation resources.
The seven special saves were tested against the provided Registered
1.5 assets as an explicit diagnostic assumption, not independent proof
of their executable provenance. Older v7 variants likewise use the
1.5 arithmetic model, not a verified per-executable model.

Actual Python 3.13.5 local run using the verified CI CLI:

| Reference subset | Saves | Live objects | Active AI pool points | Outside originals |
|---|---:|---:|---:|---:|
| Main collection, supported v7 header | 14 | 1196 | 169 | 0 |
| Special state collection | 7 | 601 | 122 | 0 |
| Total | 21 | 1797 | 291 | 0 |

All 21 reached exact EOF through the integrated structural, reference,
resource, topology and position checks. Independent bounded Python
record extraction agrees with the active-object and distinct AI counts.
This is not a new per-coordinate Python normal-model comparison.
The special subset includes built-in levels 1, 3, 10 and secret -1.
No between-level save was present in the tested v7 subset.

For each successful original with no outside observations, change only
the x component of the first active object and, separately if present,
the first referenced AI point to one world unit beyond the maximum
level vertex x. All 21 object and 14 AI mutations yielded exactly one
outside observation of the intended kind, with the correct coordinate
offset, nonzero mask, unchanged active counts and successful exact EOF.
Each mutation retained all bytes outside the position and the original
segment index; the CLI did not write the temporary inputs. Original
archive hashes were unchanged:

- main archive: fabbff4154b735fe5f5e0c88495b954a77f94a01aff4ed861b2e53dccba980f1
- special archive: 2a0f11c1cd2f8b73c34b1ac58bf591790affae5d353097392213c137db4a2a5c

Eight synthetic archive-mapping checks, eleven existing layout checks
and Python compilation passed locally. The relocated extraction code
was executed by the archive harness for all 21 originals. The existing
saved-point model's separate synthetic suite and new CI invocation
remain to be checked at the updated PR head. Locally used script blobs:

- audit_d1_assets.py: 0c98205299c2cac98ac6680830ecf3ae5ba54776
- inspect_d1_layout.py: 7d4689f406f45c8560410eaa32efef78f23284f6
- verify_d1_archive_positions.py: c5e2d135854ed7b7d1067e7a856ed65283b5d03b

The earlier network checkout limitation remains; the artifact bypasses
it for the tested binary. This completes an integrated private
reference run, not the full historical 17-pair rerun by identity,
original-game execution, complete semantic validation or write gate.
Next: implement bounded alternative-segment existence diagnostics
for the four result states, then evaluate a write policy.

## Bounded alternative-segment existence diagnostic

Refs #54, after merged #92. Both final #92 workflow runs
49014486000 (GCC/MSVC) and 49014486023 (Open Watcom) succeeded.
The earlier private run and corner study motivate distinguishing a
declared-segment mismatch from absence of any accepting segment.

The independent C89 helper dms_d1_locate_point queries the declared
segment first. If its mask is nonzero, it visits the distinct internal
children in local side order, then all remaining segments in ascending
index order. External and boundary sentinels are skipped. The search
stops at the first accepting candidate; it is not a uniqueness test,
a connectivity/path test, a collision test or a reproduction of the
engine's distance-ordered recursive trace_segs. Each segment is queried
at most once, at most 900 queries per point, without recursion, a heap
allocation or a visited table. The caller reuses its existing bounded
vertex cache and reconstructs only one segment at a time. An invalid
argument, failed query or invalid mask terminates the search and
invalidates the result; NOT_FOUND requires all queries to succeed.
No new arithmetic tolerances are introduced.

The opt-in dms_locate_d1_positions extends the shared streaming
diagnostic with a separate DmsD1LocationReport. Existing structure and
position report layouts, dms_check_d1_positions behavior and its CLI
output are unchanged. The new CLI switch --locate-positions appends
one report line: alternative/unmatched counts and the first alternative
coordinate offset and candidate segment for each record kind. The
outside counts partition into alternative + unmatched. Inside counts
are total - outside. The first alternative need not be the first outside
record. Segment 0 is a valid alternative; inspect the associated count
before using the first-candidate fields. Any parser/read/calculation
failure clears both diagnostic reports. Nonzero masks still do not
reject a save, and no input is modified.

Tests added: 14 focused C89 lookup assertions (declared fast path,
neighbor order, repeated children, complete scan, query/mask errors,
invalid bounds, output aliasing and maximum 900 queries); seven
integrated synthetic cases in the existing Python fixture harness
with three cubes sharing real vertex IDs, including direct and
nonneighbor candidates, shared boundary, no match, separate first
outside/alternative offsets, truncated save and arithmetic error.
These are newly configured tests, not claimed passing until execution
is verified. The full local source checkout is still blocked by DNS.
The earlier #92 private archive result applies to the previous
declared-segment diagnostic, not a run of this new search.

The search is deliberately diagnostic. A candidate is evidence of an
accepting modeled mask, not an instruction to relink the object.
A no-match result is also not proof of corruption (see original
corner-mask study and engine repair semantics). Next verify the new
test suite and private inputs, then establish record-specific policy
and independent pre-/post-write invariants. No GUI or write-gate change.

### Verified lookup results

PR #93 (code head 64bddeb72075d127009858907b0aaf026489921a):
GCC/Linux and MSVC run 49017217751, Open Watcom run 49017217819,
all completed successfully. Linux job 150770070162 explicitly
reports 31 point checks, zero failures (including 14 new lookup
checks), 258 structure checks, seven existing and seven new integrated
synthetic cases with byte preservation, and 40,000 generated
face-point comparisons.

Local GCC 14.2.0 strict C89 with ASan/UBSan: the new point source
and point tests compiled against the unchanged arithmetic symbols
in the earlier verified CI point library, and all 31 checks passed.
The existing library's two artifact checksums were confirmed; this
is not a sanitizer rebuild of the entire validator or of the
library's arithmetic implementations. Locally compiled file blobs:

- dms_d1_point.c: f943751837a0e4d1e6223da076b9a6bbf28d5db6
- dms_d1_point.h: bb276a99e458bf690c899fe1889279bb28e180ce
- dms_d1_side.h: 570bc2f2170f8e093bc6cda9897e06051aec4a6d
- dms_d1_normal.h: 497ea039f6d683564cbc0017529518ad6d100f5c
- test_d1_point.c: 6054dd64c560786960f260414568cbc518b88af3

The new Linux artifact 16634757883 from run 49017217751 has
ZIP SHA-256 ce22af227740df63a1956fa36ba158a2d893a73731f205b0181c661966de4c79
(matched GitHub metadata) and checkout commit
b59c0234e06c08cbb851d682497d724ead1d0a2e; internal checksums matched.
Its structure test CLI ran locally: 258 checks, zero failures.
The maintained private archive harness now has --locate mode;
Python 3.13.5 compilation and its eight mapping checks passed.
With the same explicit roots, input hashes and reference assumptions
as #92, the new CI-built binary reached exact EOF on all 21 v7
occurrences, 1797 live objects and 291 active AI pool points.
No original outside/alternative/unmatched counts. For the same 21
object and 14 AI coordinate mutations, all 35 had the correct
outside offset/mask, one unmatched observation, no alternative,
and unchanged active counts. Original archive and working-copy
checks passed. No accepting alternative occurred in the private
originals; positive alternative cases were exercised in synthetic CI,
not observed in actual original saves. Original game execution and
per-executable historical arithmetic equivalence remain unverified.
The changed private harness is blob
417cbc885f9e955b5f2dcaf5076d38d1147f5eb9; its unchanged dependencies
audit_d1_assets.py and inspect_d1_layout.py match the #92 blobs.
See the tool README for the local reproduction commands.
The later harness/documentation update does not change C code.

## Conservative spatial prerequisite for the future write gate

Refs #54, after merged #93. The diagnostic and the editing policy are
separate. The 21 reference occurrences from #92/#93 have all 2,088
active centers accepted in their declared segments; the 35 outside-level
mutations have no accepting candidate. Synthetic cases establish that
alternatives can occur, and the level corner study found even eight
original vertex occurrences with no accepting segment under the model.
None of this proves that every genuine runtime save has accepted centers.

The original sources pinned in the previous section were reviewed again:
STATE.C restores links using the saved segment number; OBJECT.C
update_object_seg can relink an object and fix_object_segs can replace
its position if lookup fails. AIPATH.C insert_center_points constructs
additional points offset toward a destination and labels them with that
destination segment. An alternative segment is not proof that an AI
transition remains valid, nor proof of a corruption. No automatic repair,
relabel, radius check or additional tolerance is introduced.

The first conservative policy for the future editor is:

| Complete location result | Spatial prerequisite | Meaning |
|---|---|---|
| All live object centers and referenced AI points accepted in declared segments | ACCEPTED | This prerequisite only passes |
| At least one alternative, no unmatched | HOLD_ALTERNATIVE | Declared segment disagrees; review before editing |
| At least one unmatched center | HOLD_UNMATCHED | No modeled candidate; review before editing |
| Parser/resource/read/calculation failure or incomplete/inconsistent reports | UNAVAILABLE | Spatial result cannot be established |

Both holds mean that a future strict write gate must not proceed.
Neither is a declaration that the original save is corrupt. Read-only
presentation remains subject to independently established safe preview.
The decision applies to both record categories, but their counts remain
separate. No positive exception for an authentic saved position has
been established; do not infer an exemption from synthetic vertices,
runtime repair code or a whole-sphere collision rule. If genuine
exceptions are later reproduced, review the policy explicitly.
Unknown/missing mission or installation identity remains a separate
precondition. No automatic bypass is added.

dms_d1_position_decision consumes the status and reports of one
complete dms_locate_d1_positions invocation; its inputs are not an
independent validation of arbitrary or forged report structures.
Check exact-EOF section, in-level status, nonempty object count,
bounds and the partitions of outside counts. Reject inconsistent
partitions using subtraction to avoid overflow on 16-bit targets.
Priority: unavailable before unmatched before alternative before
accepted. No new file I/O or dynamic allocation. The public API
and outputs of --check-positions and --locate-positions are preserved.

The test CLI --assess-positions runs the full location diagnostic and
adds position_decision=0/1/2/3; exit 0 only for accepted, exit 3 for
either hold, exit 1 for unavailable. The report still shows separate
object and AI diagnostics. This is a read-only test CLI, not the
editor's production write gate. No writer or GUI changes.

Actual local GCC 14.2.0 strict C89 with AddressSanitizer and
UndefinedBehaviorSanitizer: 32 focused policy checks, zero failures.
The test exercises both record categories, all existing nonzero
parser statuses, mixed findings, missing/incomplete reports, bounds
and counter partitions. Locally compiled blobs:

- dms_d1_position_policy.c: 4a1febd3e1bac15001561786a122cbb69e871d9d
- dms_d1_position_policy.h: 1dd8393393fe66ebf5c9f8e41214c272f9be6ee3
- test_d1_position_policy.c: d01034478573210323c633296db64749a247d1a5
- unchanged dms_d1_structure.h: ef39c3b206a59003e78fae412bddd4732c43104b

Seven additional assessment invocations on the existing three-cube
integration fixtures are configured in Linux CI. The private archive
harness supports --assess and compares the new CLI exit and report with
the complete diagnostic for originals and coordinate mutations.
The updated complete C89 CLI and private assessment batch require
separate verification; the local Git network checkout remains blocked.
The previous #93 results are historical evidence, not a new policy run.
Next: verify the new integration and then independently check patch
plans and the actual staged output before connecting a common write gate.
