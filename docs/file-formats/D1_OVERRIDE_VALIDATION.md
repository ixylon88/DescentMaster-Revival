# Saved normal model texture override and subobject mask (PR #155)

Refs #54; follows #153/#154. The original [normal object
dispatcher](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L640-L674)
allocates ten bitmap-index slots for a texture override, fills
only the starting descriptor's texture count, and passes that
list to [draw_polygon_model](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L527-L607).
The latter uses the selected descriptor's count; a nonzero
subobject mask bypasses LOD and consumes only declared parts.

For an identified live RT_POLYOBJ record, let m be the saved
model ID (+188), n its declared submodel count (1..10),
p the unsigned raw subobject flags (+252), and t the signed
raw tmap_override (+256). Require 0 <= p < 2^n, independently
of whether a texture override exists. An unused slot or an
inactive render union is not newly constrained. Transient
morph is rejected separately by the existing structure gate.
The existing model/texture range check continues to require
t = -1 (no override) or 0 <= t < N_textures, including zero.

Let c(m) be the base count and S(m) the base and all
successors in the already-validated finite LOD chain.
When t != -1, the required capacity predicates are:

- Part draw (p != 0): c(m) <= 10.
- Whole draw (p = 0): c(m) <= 10 and max(c(j), j in S(m)) <= c(m).

The second is conservative even for successors with no
actual depth interval in the current view. No global capacity
gate for ordinary selected normal lists. An empty override
list is safe for an entirely texture-free selection, and
one above ten is rejected only when the object consumes
the override. The override branch does not draw the inner
weapon model. This does not settle later model replacement,
dying/dead-model transitions, the separate inner draw or
network texture arrays.

![Caller-owned override list and whole/part draw bounds](../research/figures/d1-override-list-validation.svg)

During the existing descriptor scan, retain its count in an
85-byte temporary array. In the existing per-start LOD walk
initialize both mode bits when c(m) <= 10; clear whole-model
bit on any growing successor. Store one byte per declared
model in DmsD1PigMetadata (bit 0 = parts, bit 1 = whole;
unused entries zero). No extra asset read, allocation,
graph traversal, or new writer path. Appending this member
changes the independent internal C89 metadata ABI; the
Python ctypes representation and old saved-model comparison
are updated together. 85 logical bytes per metadata instance
plus 85 temporary bytes, excluding actual alignment/stack
padding; DOS/Win16 memory measurements remain open.

The override reads Textures[t], so the previous wall-texture
candidate analysis (initial declared slots, wall Eclip frames,
eligible critical substitutions and their one-hop
low-memory translations) already checks relevant physical
bitmap references, directory/payload and 64x64 geometry.
It need not add a duplicate bitmap scan. On the fingerprint-
matched reference the candidate unions have 765 normal and
592 low-memory distinct bitmap IDs, all in range and 64x64.
Per group normal/low: initial 581/492, wall Eclip 221/137,
critical 29/19. These are candidate-set counts, not the
observed draw count or a cache-lifetime proof. The known
reference dying/dead tables have one/two non-sentinel links
respectively, no declared-range or target mode shortages;
only inventoried, not a new gate.

### Verification

The exact merged #154 baseline and restored new sources
were compiled locally again with strict GCC C89/UBSan.
Metadata 1265 -> 1282 checks; resource objects 52 -> 64;
zero failures. The independent Python oracle computes
mask and count predicates on 80 permuted finite synthetic
graphs plus actual polygon records, composed with the
unchanged baseline predicate. It checks original metadata
prefix, per-model mode bytes, cleared unused mode entries,
record bytes and archive integrity.

| Matrix | Accepted | Rejected | Total |
|---|---:|---:|---:|
| Synthetic record trials | 3192 | 9038 | 12230 |
| Fingerprint-matched record trials | 8593 | 15203 | 23796 |

All 36026 comparisons agree. Five matching PIG installation
occurrences, all 78 models allow both modes; 15 distinct
same-directory in-level v7 saves examined, 1769 total
records, 506 unused, 1263 occupied, 661 normal polygon
records accepted by both readers. All 661 masks zero;
nine use a non-sentinel override (including texture zero).
This subset is not the complete private save corpus or
a full save validation run. All reference archive bytes
unchanged. 12 new integrated cases (6 accept/6 reject)
and all 16 streaming diagnostic groups pass; rejection
status 8, objects at the end of the record, counters
cleared, file bytes unchanged. Earlier saved-model Python
inspector 14 self-tests pass. SVG rendered and inspected.
See [Reproduction instructions](../../modern/tools/D1_OVERRIDE_VALIDATION.md) for exact
sources and reproducible invocation. CI tracked separately.
No original-game runtime, local platform build, full private
save-matrix rerun or write authorization.

Next: inner weapon model read based on actual saved
type/render and override predicate, with candidate-specific
inner LOD and part-mask bounds. Later model changes,
network, numeric geometry/depth, cache lifetime and other
#54 prerequisites remain separate.

## Normal polygon subobject flags and texture override (PR #155)

The live RT_POLYOBJ object's +252 raw mask must fit its saved
model's declared submodel count, independently of override
presence. The +256 signed override is -1 or a declared
texture ID; zero is valid. When active, a caller-specific
summary derived during PIG metadata reading proves the
original ten-slot override array can be initialized, and,
for mask zero, that all selectable LOD counts fit the
initialized prefix. A nonzero valid mask bypasses LOD.
Other render unions, unused slots and transient morph
handling are not newly interpreted. Format derivation,
source links, tests and limitations:
[D1 PIG metadata](D1_PIG_METADATA.md) and the detailed derivation above.

The integrated reference reader reports a resource mismatch
in the objects section rather than treating ordinary LOD
texture growth as a malformed PIG. Twelve synthetic cases
pass (six acceptance and six expected failures), with
unchanged input bytes and cleared counters on failure.
Fifteen same-directory reference saves contribute 661
accepted original polygon records to the isolated object
predicate matrix; this does not claim full save validation.
Inner model, model transitions, network contexts and
production pre-/post-write integration remain open (#54).
