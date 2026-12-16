# Original-engine generated AI portal points (PR #195)

Follow-up to the [five original-game round trips](D1_ORIGINAL_GAME_LOAD_TESTS.md):
the two alternative points are exact outputs of the published AI path
constructor, not merely close to a portal. This is a research witness,
not a new production acceptance rule.

Source snapshot: [videogamepreservation/descent at f6fb1c30](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The actual blobs read locally were:

| Source | Relevant functions / evidence | Git blob |
|---|---|---|
| MAIN/AIPATH.C | create_path_points, insert_center_points, validate_path, move_object_to_goal | `1ebce952cdc89715a76c9d689d4a3dbf346c93cf` |
| MAIN/GAMESEG.C | compute_segment_center, compute_center_point_on_side, find_connect_side | `8d58e7ec4decb4ea60e936fcca00799379361b96` |
| VECMAT/VECMAT.ASM | vm_vec_add2, vm_vec_sub, vm_vec_scale | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` |
| FIX/FIX.INC | signed fixmul: imul, shrd by 16 | `3a3517d114e8f76c163c2bf08857df04e57abf3d` |
| MAIN/AI.C | ai_save_state, ai_restore_state | `85a092e4844ff0f3ff17405438052a91883ce876` |
| MAIN/STATE.C | ai_restore_state call | `49acde87f394f336ab9167b3970d701ad7494204` |

In raw signed 16.16 units, given consecutive segments A, B, let
P be the average of the eight vertices of A, Q the center of B,
and C the average of the four vertices on A's side leading to B.
The exact componentwise equations in the checked, non-overflowing
32-bit domain are:

```text
P = floor(sum(A.vertices) / 8)
Q = floor(sum(B.vertices) / 8)
C = floor(sum(portal.vertices) / 4)
R = C - trunc_towards_zero((P - C) / 16)
path = (..., (A,P), (B,R), (B,Q), ...)
```

The center scaling is a signed fixed multiply, so division by 4/8
rounds down; the C integer division by 16 rounds toward zero. The
distinction matters for negative coordinates. In real arithmetic
R = C + (C-P)/16. For n segment-center records the expanded path
has 2n-1 records. The side returned by find_connect_side(B,A) is
an index into A, not B. The safety insertion assigns R to B without
a point-mask test. It does not guarantee that R is accepted by B's
triangulated faces. Debug validate_path (conditional) checks
adjacency, not exact coordinate containment; move_object_to_goal
explicitly uses find_object_seg and allows a different actual
segment, or a fallback if lookup fails. This does not prove every
runtime traversal is safe. AI.C saves and restores all 2,500
point_seg records; the constructor witness considers only live
AI-controlled objects' active, bounded referenced spans, not stale
entries. The free-pool pointer itself is not part of that serialized
block; allocator/cache history is outside this investigation.

#### Private observations

| Metric | Prepared inputs (5) | Original-game resaves (5) |
|---|---:|---:|
| Active path spans (owner occurrences) | 35 | 10 |
| Exact center-only spans | 20 | 6 |
| Exact expanded spans | 15 | 4 |
| Distinct referenced pool entries, summed per save | 165 | 76 |
| Points outside declared segment, in another | 0 | 2 |
| Exact expanded-path witnesses for every referencing span, predecessor accepts | 0 | 2 |
| Only destination entry-side bit set | 0 | 2 |
| Entry side triangulated | 0 | 2 |
| Averaged portal center itself outside destination | 0 | 2 |

For both original-game exceptions, a single raw-unit (+1 in x,
or 1/65536 world unit) in-memory change preserves the destination
mask but destroys the exact expanded-path witness in every owner
span. Thus a neighboring-segment check or mask match alone would
accept a deliberately non-constructor coordinate. The mutation is
only a calculation on the loaded data, not a modified save file.
All private inputs and resource hashes were unchanged.

The diagnostic requires a complete odd-length expanded span with
exact even-index segment centers, exact odd-index portal points
and correct destination tags, unique reciprocal child links with
matching four shared vertex IDs. Every owner of an exceptional
pool entry must provide such a witness and its preceding segment
must accept the coordinate. A separate C89/Python point-mask
comparison checks both observed predicates. The additional entry
side conditions above describe the measured cases and can motivate
a narrow future rule. Non-overflowing arithmetic is required;
other shapes or unmatched points are **not** explained by this
witness. A witness shows compatibility with the constructor, not
historical provenance, all runtime reachability, or general safety.

#### Reproduction

From the repository root, with Python 3.12.16 and GCC 14.2.0
(the recorded local tools):

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -shared -fPIC \
  modern/core/dms_d1_normal.c modern/core/dms_d1_side.c \
  modern/core/dms_d1_point.c -o /tmp/dms-d1-point.so
python3 modern/tools/verify_d1_ai_path_geometry.py --self-test
python3 modern/tools/verify_d1_saved_points.py /tmp/dms-d1-point.so --self-test
python3 modern/tools/verify_d1_ai_path_geometry.py \
  --library /tmp/dms-d1-point.so --kit PRIVATE_KIT.zip \
  --game PRIVATE_MATCHING_RESOURCE_DIRECTORY \
  --returns PRIVATE_1 PRIVATE_2 PRIVATE_3 PRIVATE_4 PRIVATE_5
```

Use the same kit and ordered return files verified in PR #193. The
resource directory must contain the matching HOG/PIG and any loose
level required by the kit, with the kit's exact manifest resource
hashes. The tool checks kit digests, levels, layout and unchanged
input hashes; the earlier independent round-trip check establishes
the resource/executable reference binding. For other explicitly
matched inputs, use repeatable `--pair SAVE RDL` with `--library`;
a HOG level can be supplied as `HOG::RDL_ENTRY`, an archived save
as `ARCHIVE::MEMBER`. This latter route does not establish resource
identity automatically. The self-test covers exact fixed rounding,
center and expanded shapes, wrong labels, one-unit changes,
truncated/incomplete shapes, missing reciprocity and vertex
mismatch (10 checks). CI runs the synthetic test on Linux and
Windows; the private ten-pair replay is local only.

**Policy:** the current C89 HOLD_ALTERNATIVE remains in force.
Next, evaluate a bounded streaming C89 witness predicate against
positive and negative cases, keeping raw geometric counts and
distinguishing object centers from AI transition records. No
relabeling, generic tolerance increase, or write authorization.
