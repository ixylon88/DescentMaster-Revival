# DOS Descent I Registered PIG metadata

Refs #54. Standalone bounded reader, not yet part of the save validator or editor. The scope is the packed DOS Registered layout of the known 1.5 reference PIG, also present byte-identically in the supplied 1.4, 1.4a and Anniversary installations (SHA-256 093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe; 4,920,305 bytes). Registered 1.0, Saturn and Shareware have different PIGs and are not covered by this evidence. A successful metadata read is not proof of edition identity.

Source: [BM.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BM.C) and [PIGGY.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/PIGGY.C), with the corresponding record declarations in BM.H, VCLIP.H, EFFECTS.H, WALL.H, ROBOT.H, WEAPON.H, POWERUP.H and POLYOBJ.H.

| Count field offset | Table | Capacity | Packed record bytes | Reference count |
|---:|---|---:|---:|---:|
| 4 | Textures and tmap info | 800 | 2 + 26 | 584 |
| 22908 | Vclips | 70 | 82 | 0 (53 defined slots) |
| 28652 | Effects | 60 | 130 | 55 |
| 36456 | Wall clips | 30 | 66 | 26 (24 defined slots) |
| 38440 | Robots | 30 | 486 | 24 |
| 53024 | Robot joints | 600 | 8 | 500 |
| 57828 | Weapons | 30 | 115 | 30 |
| 61282 | Powerups | 29 | 16 | 28 |
| 61750 | Polygon models | 85 maximum | 734 + separate variable payload | 78 |

Two 250-byte sound tables follow the texture tables. Model descriptors and payloads end at 516550 in the reference. The remaining fixed tables and bitmap translation occupy 6640 bytes, matching the independently read PIG directory offset 523190. The directory starts with 1555 bitmap and 98 sound entries (17 and 20 bytes per directory record, respectively).

The animation arrays are sparse: the vclip count is zero in the real file despite 53 entries having a frame count of 1..30. Undefined entries have -1. Likewise, 24 wall clips have a positive frame count (1..20) with holes below the declared count of 26. Do not treat the count as a dense ID bound. Weapon homing flags at packed offset 19 are set for IDs 15, 18, 19, 21, 28, 29.

The reader uses explicit little-endian widths, checked counts and seeks within the metadata boundary; it returns resource counts, frame counts and homing flags. It checks model descriptor counts and aggregate model payload lengths and bounds the bitmap/sound directory. It deliberately does not decode the model payloads, validate all skipped metadata, individual bitmap/sound offsets or verify all resource relationships. Game/edition recognition, full resource validity and save-side checks remain separate. No writes or production integration.

Local strict GCC C89 (-pedantic -Wall -Wextra -Werror) with ASan and UBSan: 30 synthetic checks, zero failures, and successful read of the real v1.5 PIG. Exact tested Git blob hashes: C source 5150cce49525920b1dc95d1393f88a7e5a8978b8, header 641904c5719167e8053331be71a7f26b4462a8ca, test b88008f447baab2fcfaaea6ca4d3a5fbdb36f785. Reproduce using the test executable with no arguments for synthetic checks or with the path to the private PIG for metadata output. No copyrighted assets are committed.


## Save-side resource references

The resource-aware entry point `dms_check_d1_resources(path, segments, pig_path, report)` reads PIG metadata once, then calls the existing streaming DGSS v7 parser with the same structural and reference checks. It checks resource references in the existing object and wall record walks; there is no second save parser. A missing or invalid PIG is rejected (argument or resource status); the resource-aware entry point rejects between-level saves, which are still unsupported for full validation. The existing shape-only and selected-reference entry points remain unchanged in scope. The caller must independently resolve the level and establish that the supplied PIG belongs to the installation.

Rules in `dms_d1_resources.[ch]`:
- Live robot, weapon, powerup and positive contained robot/powerup IDs must be in the corresponding PIG counts.
- Homing weapons have a target index of -1 or an index within the original 350-object array. Nonhoming target bytes are ignored.
- Polygon render records require an existing model and either -1 or an existing texture override. The saved alt_textures field is not used by this check (the original loader resets it).
- Fireball rendering uses object.id as the vclip index. Hostage/powerup rendering uses the saved vclip index and frame index. Check defined sparse slots, not the declared vclip count. Weapon vclip rendering instead uses Weapon_info and is not yet fully checked.
- Door and blastable wall animation IDs must reference defined wall clip slots; other wall types do not consume this field in the same way.

Sources: [OBJECT.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/OBJECT.C), [FIREBALL.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/FIREBALL.C), [VCLIP.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/VCLIP.C), [POWERUP.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/POWERUP.C), [HOSTAGE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/HOSTAGE.C), [WALL.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/WALL.C), [LASER.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/LASER.C).

Local standalone helper evidence: strict GCC C89, ASan/UBSan, 24 synthetic checks with no failures. Compiled helper plus actual reference PIG metadata accepted all object/wall records in the 17 private DGSS v7 saves (1903 object slots, 1182 wall records); 68 in-memory mutations, 17 each of invalid robot ID, model ID, clip frame and active wall clip, rejected. Exact tested Git blobs: source 57fad8bffae1e002fa49d72f11e0ffb86c5fcec6, header c6976281088f23554588099b484fed7be19a778c, tests 5cfd637649e02f1187e01f315c4905f3dc782fc9. No originals modified. The integrated parser and Windows builds have not been locally executed for this increment; CI is required. The existing test executable exposes the integrated diagnostic:

```text
dms-d1-structure-tests.exe --check-resources path/to/SAVE.SG0 285 path/to/DESCENT.PIG
```

Use the independently resolved actual segment count (285 is an example).

**Deferred:** segment texture checks cannot simply bound every stored primary texture by NumTextures. Sixteen sides in the real samples contain primary texture 1056 despite NumTextures=584. Determine actual geometry/visibility and engine use before adding a rule. Model subobject constraints, weapon vclip relationships, full PIG validity, control/type compatibility and remaining save semantics also remain open. The new mode is not a write authorization, and the GUI/writer are unchanged.


## Robot gun and joint inventory (PR #103, research only)

Pinned published sources:
[ROBOT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.H),
[ROBOT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.C),
[AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C),
[BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C).
Packed offsets derived from the DOS declarations and exercised on the
fingerprint-matched reference PIG in this increment:

| Record | Relative byte | Interpretation |
|---|---:|---|
| robot_info | 0 | signed i32 model index |
| robot_info | 4 | signed i32 gun count (physical maximum 8) |
| robot_info | 104 | eight unsigned gun submodel indices |
| robot_info | 302 | 9 x 5 joint lists, each signed i16 count then signed i16 offset |
| jointpos | 0 | signed i16 submodel index, followed by three i16 angles |
| polymodel | 0 | signed i32 submodel count |

The animation lookup iterates groups 0 through n_guns inclusive;
the extra group describes the body. Normal AI animation returns early for
zero guns. The diagnostic inventories that body's lists too, without
asserting they are consumed. The original loads the full 600-entry joint
array independently of its declared count. Therefore distinguish the
physical bounds from the declared count; an empty list at the physical
end is not an out-of-bounds dereference. Negative values and nonempty
ranges extending beyond capacity are reported separately. The published
animation routine forms an angle pointer before checking the saved
object's model submodel count; negative indices are not covered by its
upper-bound comparison. The inventory compares against the robot
definition's model only, not the saved object's potentially different
model. Gun parent chains and saved render compatibility remain untested.
The original gun-point lookup falls back to gun zero for an excessive
nonnegative gun index. No new save-index rule follows from this finding.

The independent Python diagnostic checks relevant fixed table extents
only; it does not parse model payloads or replace the C89 reader.
Eight synthetic tests passed under Python 3.13.5. The private installation
archive contained 23 PIG occurrences with 13 distinct fingerprints;
five matched the reference SHA-256. The single distinct matching PIG
was inspected, with 24 robot types, 78 models and 500 declared joints.
Gun count distribution (0..4): 2, 6, 12, 1, 3. All 345 inventoried
lists (105 empty) and 500 joint references yielded no findings under
the physical, declared and model-relative bounds. This is an inventory,
not proof of all resource relationships or saved-object compatibility.
The archive hash remained unchanged. Other fingerprints were not parsed.
Private #102 mutation rerun and C89 integration remain pending.


## Physical robot capacity checks (PR #105)

The existing bounded C89 PIG reader reads one 486-byte robot record
at a time for the declared robot types, preserves the raw boss flag,
and skips unused robot slots. It rejects gun counts outside 0..8
(including signed-negative encodings), active gun submodel bytes
outside 0..9, and, for robots with nonzero gun count, any of the
(guns+1)*5 animation lists whose signed count/offset cannot represent
a subrange of the physical 600-entry joint table. Unsigned decoding
makes negative encodings exceed the permitted range; the checked
subtraction `count <= 600 - offset` avoids addition overflow. Empty
lists may point to offset 600; nonempty lists may not. Inactive gun
slots and zero-gun lists are not interpreted in this increment, based
on the normal AI animation consumer described in #103. The declared
joint count is not enforced as a list bound here, and no actual joint
indices or saved-object model compatibility are checked yet. No change
to the stored CURRENT_GUN bounds. This is a resource metadata check,
not a complete resource validator, save authorization, or writer change.

Local strict GCC C89 ASan/UBSan: 64 checks, zero failures; independent
Python inventory eight tests. The fingerprint-matched PIG from the
private installation archive passed, as did all 93 accepted and 180
rejected mutation trials (accepted trials include no-ops); the archive
SHA-256 remained unchanged. See the [tool instructions](../../modern/tools/README.md)
for exact tested Git blobs and commands. CI, full private save
integration, DOS/Win16 stack/runtime measurements, and #102 private
AI mutation rerun are separate and pending.


## Referenced physical joint indices (PR #106)

While reading the validated animation-list ranges of each declared
nonzero-gun robot, the reader marks their union in a 75-byte bitmap
(one bit per physical joint record). It then reads the 600 eight-byte
joint records once in order. For marked records only, the signed
16-bit jointnum encoding must represent 0..9, the physical capacity
of the angle arrays. Negative encodings exceed the unsigned bound.
Overlapping ranges mark the same bit; empty ranges mark nothing.
Unused capacity and zero-gun animation groups still contribute no
references. This follows the active animation consumer in the
published AI.C discussed in #103; it does not prove all original
consumers equivalent. The declared joint count remains a separate
question and model-relative indices, parent chains and the actual
saved-object model are not yet validated. The existing reader
returns failure with cleared metadata on an invalid referenced
index. No production writer or authorization change.

Local strict C89 ASan/UBSan: 92 checks, eight Python inventory
tests, 485 unique referenced physical slots in the known PIG,
115 unreferenced. The original and previous capacity matrix pass;
new isolated joint matrix (42 used and two unused slots, four
values each): 92 expected acceptances, 84 expected rejections.
Archive unchanged. See [tools](../../modern/tools/README.md) for
exact revision checks and reproducibility. Full new integration,
DOS/Win16 memory/runtime and original-game compatibility pending.


## Robot-definition model bounds (PR #107)

The model index of a declared nonzero-gun robot must address a declared
polygon model. The gun submodel and every jointnum referenced by its
(guns+1)*5 active lists must fit the resource model's n_models, not
only the physical ten-entry arrays. This is a resource consistency
rule, grounded in the ROBOT.C gun-point lookup and robot_set_angles
producer described in #103. AI.C also compares with the saved object's
model; a positive index beyond that model is skipped by the published
consumer, so this new rule is not a proof of a runtime memory error
or of saved-object model identity. Zero-gun model/list relationships,
parent chain validation, declared joint count and saved-object render
compatibility remain separate.

Implementation: replace the #106 bitmap with a compact 600-byte
joint-index cache and 85-byte per-model minimum-size array. Read the
joint records first using bounded lookahead, rewind to robot records,
then seek to the verified end of the joint table. For each active robot
accumulate the maximum referenced index plus one; combine multiple
robots sharing a model by maximum. Compare once against each model
descriptor. This needs 685 array bytes rather than 75, but no full
robot/joint table, dynamic allocation or duplicate record reads.
A bad index in an unreferenced joint slot remains irrelevant. No
native legacy stack measurement or performance benchmark yet.

Local strict C89 ASan/UBSan: 142 checks; independent Python: 11 tests.
Known PIG has 22 distinct active robot models. All 804 private matrix
runs matched expected outcomes: 291 accepted (including original
and possible no-ops) and 513 rejected. Earlier physical-only matrices
now reject 22 additional gun-boundary and 42 additional joint-boundary
cases because the actual model is smaller. See
[tool instructions](../../modern/tools/README.md). The original archive
was unchanged. Full #107 integrated CLI and original-game runtime
verification pending. No production writer or authorization change.


## Weapon submodel parent chains (PR #108)

Original sources at f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[POLYOBJ.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.H)
declares submodel_parents as ten unsigned bytes;
[POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C)
loads the POF parent field into that array; the packed DOS polymodel
offset is 452 (12-byte prefix, 40 bytes submodel pointers, three
120-byte vector arrays, 40 bytes radii). The ten parent bytes end
at 462, leaving 272 bytes of the 734-byte descriptor.
[ROBOT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.C)
calc_gun_point follows the parent chain until index zero, applying
submodel transforms. No parent byte is consumed at root zero.
The new bounded C89 rule checks each distinct gun start of each
declared nonzero-gun robot model. A chain of an n-submodel model
must reach zero in at most n-1 edges; a nonzero index outside
0..n-1 or a longer chain is rejected. Cycles reachable from a gun
start therefore fail. Unreachable nodes, root parent byte, unused
gun positions and zero-gun robots remain outside this rule.

An unsigned int mask per model records the union of gun start
indices (ten bits). It uses 170 bytes on a 16-bit unsigned-int ABI,
340 on a 32-bit unsigned-int ABI, plus ten parent bytes. No dynamic
allocation or duplicate model record reads. These are array sizes,
not measured legacy stack use. Model index/size and joint checks
from #107 remain unchanged. Saved-object compatibility, other parent
consumers, declared joint count and model payloads are not settled.

Local ASan/UBSan C89 182 checks, Python 13 tests. Known PIG: 45 gun
positions, 64 distinct reached model/node parent links; depths
0:7, 1:9, 2:29. The original and three previous matrices pass; the
new matrix includes 119 expected acceptances and 221 rejections
(root, unreachable nodes, direct root links, self-loops, two-node
cycles and invalid bounds). 1144 total runs, archive unchanged.
See [tools](../../modern/tools/README.md) for exact revisions.
New integrated CI and runtime tests pending. No writer change.

## Vclip duration metadata (PR #114)

For the packed DOS 82-byte Vclip entry, frame_time is a signed
32-bit 16.16 field at record offset +8 (absolute 22920 + 82*i).
See original
[VCLIP.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/VCLIP.H).
The reader retains one byte per physical slot indicating a defined
frame count and a positive signed duration (raw 1..0x7fffffff).
It reads the value within the existing record traversal; no second
pass. Undefined slots have zero flags regardless of duration bytes.
Nonpositive durations are not global metadata failures; the
CT_POWERUP consumer enforces positivity in the resource helper.
Existing frame-count and wall-clip handling are unchanged.
See [saved-object validation](D1_REGISTERED_VALIDATION.md) and
[tools](../../modern/tools/README.md) for scope and executed tests.

## Lifetime rendering references (PR #117, research)

The signed byte weapon_vclip at packed weapon_info +15 is selected
by saved RT_WEAPON_VCLIP rendering (VCLIP.C), regardless of the
bytes in the object's saved render union. Physical weapon table
start 57832, stride 115. Vclip.play_time is a signed 16.16 field
at Vclip record +0 (absolute 22912 + 82*i), distinct from frame_time
at +8. Pinned WEAPON.H, VCLIP.H and VCLIP.C declarations/consumers
are linked from [validation details](D1_REGISTERED_VALIDATION.md).
The matching original inventory covers weapon IDs 5, 6, 27 and
clips 56, 64; all have positive total play_time. These fields are
not yet retained in C89 metadata. No general global weapon_vclip
constraint, and no new PIG rejection in this increment.

## Positive total duration and weapon clip references (PR #119)

From the existing Vclip record traversal retain one byte per
slot indicating defined frame count and positive signed play_time
(+0). The frame_time flag (+8) is unchanged and independent.
The existing 22-byte weapon prefix includes the signed weapon_vclip
at +15; retain the raw byte for each declared weapon, zero for
unallocated capacity. No extra resource traversal and no global
rejection for an unused clip or duration. The resource helper
checks the fields according to the fireball/weapon consumers
described in [validation](D1_REGISTERED_VALIDATION.md).
100 additional bytes of metadata, no floating point or native64.

## Raw total duration for arithmetic bounds (PR #120)

Replace the 70 one-byte positive-play flags from #119 with the
70 raw four-byte little-endian play_time values at packed Vclip
offset +0. This preserves the signed value for the original
multiplication and division bounds; net metadata increase 210
bytes. The positive single-frame-duration flags and weapon
clip bytes are unchanged. Undefined slots' raw durations are
not independently interpreted. No native64, added resource
traversal, or global duration rejection. See
[validation details](D1_REGISTERED_VALIDATION.md).

## Wall animation total duration (PR #121)

The existing WallAnims table traversal now retains each raw
signed little-endian play_time (+0 of the 66-byte record) in
wall_play_time[30][4]. Absolute first record offset 36460;
num_frames is the signed short at +4. The same existing
frames() helper captures these duration bytes during its
single traversal. The new wall resource rule is consumer-specific:
defined WALL_DOOR clips require signed play_time >= num_frames,
rather than merely a nonzero duration. No global rejection
of unused negative or zero resource durations. The blastable
and nonanimated scope is unchanged. Net metadata growth 120
bytes. See [validation details](D1_REGISTERED_VALIDATION.md).

## Effect clips (Eclips): resource inventory (PR #127)

Pinned [EFFECTS.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.H),
[EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C),
[BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C),
[BM.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.H),
[PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C).
Clarification of the first table above: its combined texture width is
28 bytes (2 + 26), not 2 + 28. The two arrays are separate: 800 unsigned
16-bit bitmap indices start at 8, 800 packed 26-byte TmapInfo records at
1608. The signed eclip_num is at record +22. Subsequent table offsets
are unchanged.

Effect count at 28652, 60 physical 130-byte records at 28656.
All multibyte fields little endian. Embedded Vclip width 82:
num_frames +4 (signed 32-bit), frame_time +8, 30 unsigned 16-bit
bitmap IDs at +18. The following offsets are relative to the Eclip:

| Offset | Width | Field |
|---:|---:|---|
| 82 | 4 | time_left |
| 86 | 4 | frame_count (current index) |
| 90 | 2 | changing_wall_texture |
| 92 | 2 | changing_object_texture |
| 94 | 4 | flags |
| 98 | 4 | crit_clip |
| 102 | 4 | dest_bm_num |
| 106 | 4 | dest_vclip |
| 110 | 4 | dest_eclip |
| 114 | 4 | dest_size |
| 118 | 4 | sound_num |
| 122 | 4 | segnum |
| 126 | 4 | sidenum |

Flags: critical 1, one-shot 2, stopped 4. Destination indices are
signed shorts, -1 means absent. Physical wall/object destination
capacities 800/210. Normal animation skips entries with both
destinations absent or stopped; reset still uses destinations and the
current frame index. Critical substitution selects a different clip's
current frame, and one-shot completion replaces a segment's secondary
texture index (not a raw bitmap ID). The two upper orientation bits
are preserved. The PIG bitmap count excludes the built-in index zero,
so 0..count is the registered bitmap index range.

Independent fingerprint-specific research tool: 24 PIG occurrences,
five byte-identical reference matches, inspected once. 55 declared
effects, 46 with destinations (37 wall, 9 object), 9 without; 293
destination frame references, 18 raw critical links, 18 raw
destruction bitmap/eclip links each, 55 raw destruction Vclip links,
10 sound links, 37 declared texture-to-effect links, zero findings
under the diagnostic checks. No critical/one-shot/stopped flag set
in these initial records. Raw non-sentinel fields are not necessarily
consumed; the inventory does not establish graph reachability,
destruction target safety, timer safety or canonical unused fields.
12 synthetic cases pass. The existing C89 reader still skips all
effect records; no change to rejection rules in this increment.

## Direct Eclip prerequisites (PR #128)

The existing bounded metadata reader now visits each declared 130-byte
Eclip once. A record with both signed texture destinations equal to -1
is not directly consumed by reset_special_effects or do_special_effects;
the frame fields in such records and undeclared records are not examined
by this rule. Potential indirect consumers are separate future work.
For all other declared Eclips, including stopped or critical ones,
require each destination to be -1 or within its physical array
(Textures 0..799, ObjBitmaps 0..209), num_frames 1..30, initial
frame_count 0..num_frames-1, signed frame_time 1..INT32_MAX.
The physical destination bound is not a proof of a declared texture
or a valid mapping. Reset can restart a stopped effect and reads its
frame index even for a critical effect; flags do not bypass the check.
Checking every declared animation frame is a conservative prerequisite
for subsequent cyclic animation, not a claim each frame is always used.

Track the maximum unsigned bitmap index over the declared frame ranges
of these directly consumed clips, ignoring unused frame slots. Compare
it against the PIG bitmap directory count at its existing read site,
inclusive because PIGGY.C registers an additional built-in bitmap zero.
No second Eclip pass, new seek, heap allocation or retained metadata
growth; one 130-byte temporary record and a maximum accumulator.
The existing failure path leaves the caller's output cleared.
No new TmapInfo links, critical/destruction target checks, timer
overflow or loop-cost restrictions, save-write gate or original-game
execution.

Local GCC 14.2.0 strict C89 with ASan/UBSan: 224 checks, zero
failures (184 prior checks plus 40 including fixture mutations).
Independent Python 3.13.5 matrix on synthetic metadata: 33 trials
(15 accepted, 18 rejected); fingerprint-matched private reference PIG:
1207 trials (517 accepted, 690 rejected), all expected. Five matching
PIG occurrences; one inspected, archive SHA-256 unchanged.
Previous unrelated private mutation suites and full save integration
not rerun; new CI pending. See the tools README.

## Critical Eclip consumers (PR #129)

Pinned [EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C)
and [PAGING.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PAGING.C)
consume the signed crit_clip field at +98 differently. The runtime
substitution selects the alternate's current physical frame when the
reactor is destroyed, the source has a destination, lacks EF_CRITICAL
and crit_clip != -1. EF_STOPPED does not exempt a source because reset
can restart it. Wall-effect paging (potentially reachable for any
declared wall destination) touches the alternate's declared frame
range if crit_clip >= 0, independently of the source's EF_CRITICAL
flag and reactor state. Object-effect paging has no equivalent
alternate lookup. Both consumers use a single lookup, not recursion.

For either potential consumer require the target in 0..Num_effects-1,
a conservative declared-entry prerequisite (physical storage is 60).
For runtime require the target current frame in physical 0..29 and
its bitmap in 0..directory count. For paging, positive target frame
count must not exceed 30 and all declared frame bitmap indices must
fit the directory. A nonpositive signed count does not iterate.
For targets with no direct destination this rule does not invent a
positive duration or require current index below declared count;
the direct animation prerequisites still apply to any target with a
destination. Unconsumed links are ignored. Cycles and self-links are
not rejected solely for being cycles: no recursive traversal occurs.
No claim about other consumers (e.g. destruction or stop_effect) or
future changes to a static target's frame index.

Reuse the existing Eclip read. Temporary per-slot flags and two
unsigned-int maxima arrays summarize runtime and paging needs,
allowing forward/backward references. 60 bytes + 120 unsigned ints
(300 bytes with 16-bit unsigned int, 540 with 32-bit), no retained
metadata growth, no extra seek, no new heap allocation. An out-of-range
frame/count maps to 65535, rejected by the existing bitmap maximum
comparison; valid bitmap IDs never reach this sentinel. No actual
level texture reachability analysis: all declared wall destinations
are considered potential paging sources.

Local GCC strict C89 ASan/UBSan: 273 checks, zero failures, including
49 additional checks with fixture mutations. Independent Python
oracle and plain strict C89 executable: 31 synthetic trials (19/12),
1668 private reference trials (894/774), all expected. The initial
sanitized matrix invocation timed out; the complete plain matrix
passed. Reference PIG: nine potential runtime and nine potential
paging edges (same nine links), seven distinct targets, all with
direct destinations. 18 raw links are not 18 consumed links. Five
matching archive occurrences, inspected once, archive unchanged.
Older independent mutation matrices and full save integration not
rerun. No new write authorization or original-game execution.

## Destruction references: consumer inventory (PR #130)

Pinned [COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C)
(check_effect_blowup), [PAGING.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PAGING.C)
(paging_touch_wall_effects), [EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C)
(do_special_effects, reset_special_effects), and
[FIREBALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C)
(object_create_explosion_sub).

The three signed 32-bit destruction indices are Eclip offsets
102 (dest_bm_num), 106 (dest_vclip), 110 (dest_eclip).
The first is a texture-table index despite its name, the second a
physical Vclip index, the third an Eclip index. Paging reads each
nonnegative destruction reference independently for matching wall
destinations. Object-effect paging does not do this. In contrast,
collision starts with a nonzero encoded secondary texture, reads
TmapInfo[texture & 0x3fff].eclip_num, and tests dest_bm_num != -1
and absence of EF_ONE_SHOT before checking the hit pixel. Transparent
pixels (255) do not destroy the effect. The explosion Vclip is
then consumed without a -1 check. Its play_time supplies the created
fireball lifetime; its sound_num is read by collision. The target
Eclip is optional (-1), otherwise its segnum is tested for -1
(free). If free, initialize timer from its frame_time, reset current
frame to zero, assign the actual segment and side, set EF_ONE_SHOT,
and copy the original destroyed texture index to it. The temporary
secondary texture is the target's changing_wall_texture. If absent
or occupied, immediately assign the destroyed texture. Both texture
assignments preserve orientation bits; on animation completion
EFFECTS.C assigns the final texture and clears one-shot ownership.

Research inventory (not a new production rule): inspect declared
nonzero texture IDs for potential collision sources, and all wall
destinations for potential paging sources, not the actual level
visibility or observed hits. For these paths the Python tool checks
candidate conservative declared texture bounds, corresponding
bitmap mappings, physical Vclip bounds and frame ranges, declared
Eclip bounds, and positive frame count/play_time or frame_time
for runtime explosion and one-shot consumers. Paging alone accepts
negative destruction indices as unconsumed; signed nonpositive
frame count makes its loop empty. Collision uses != -1, not >= 0.
Flags and ownership are not inferred from initial values as permanent
exemptions. Texture ID 0, other TmapInfo entries beyond declared
count, actual level reachability, bitmap dimensions, transparency/RLE,
sound IDs, orientation-dependent UV safety and timer arithmetic are
not established by this inventory. No production enforcement yet.

Fingerprint-matched PIG inventory: 37 wall-paging sources, nine
nonnegative destroyed-texture links, 37 nonnegative Vclip links,
nine nonnegative Eclip links. Nine potential collision texture links
to nine distinct source clips, all with an optional one-shot target.
Zero findings under the candidate diagnostic checks. Five matching
archive occurrences, inspected once; archive unchanged. Fourteen
synthetic cases passed, including direct fallback, negative sentinel
distinction and invalid index/frame/duration mutations. No C89 change,
original-game execution or new write authorization.

## Destruction paging prerequisites (PR #131)

The existing streaming metadata reader now checks the three signed
destruction links at Eclip offsets 102, 106 and 110 independently for
each declared Eclip with a wall destination. This follows the
nonnegative tests in pinned
[PAGING.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PAGING.C)
(paging_touch_wall_effects). No new restriction on negative links;
object-only effects and effects with no destination have no new
destruction paging consumer.

For a nonnegative dest_bm_num require a declared texture ID and
check the unsigned mapped bitmap index from the separate Textures
array. The declared texture bound is conservative, not simply
the physical capacity of 800. Zero is allowed in this paging path.
For nonnegative dest_vclip require physical index 0..69 and check
all frames of its already validated frame count. Undefined Vclip
slots (count -1, previously accepted by the reader) have an empty
paging range and are not newly rejected. For nonnegative dest_eclip
require a declared Eclip index and reuse the existing one-hop
paging need and maximum; a signed nonpositive frame count makes
the paging loop empty. No recursive traversal.

The metadata reader retains 1600 raw texture mapping bytes and
70 temporary unsigned-int Vclip maxima within the effect resource
phase (1740 bytes for a 16-bit unsigned int, 1880 for 32-bit).
Reading each Vclip's remaining 70 bytes replaces a skip; reading
the 1600-byte Textures array replaces the corresponding portion
of a skip. No new seek, no second pass, no heap allocation or
retained metadata growth. A temporary Vclip record buffer adds
70 bytes while that helper runs; stack high-water mark is not
measured on DOS/Win16. Referenced bitmap maxima are folded into
the existing final directory bound (inclusive of the built-in
index zero). Failure clears output as before.

Local strict GCC C89 shared reader with UBSan: independent
Python paging-only oracle, 39 synthetic variants (27 accepted,
12 rejected), 1092 reference variants (722 accepted, 370 rejected),
all as expected including cleared failure output and restored
temporary copies. Five fingerprint matches, archive SHA-256
unchanged. Both complete matrix runs (before and after the
read optimization) passed. Existing C89 test file has additional
regressions; these and full legacy integration await CI, not
locally run. No actual level reachability, collision rules,
one-shot ownership, positive explosion lifetime, timer or sound
checks added here. No new write authorization.

## Potential monitor-hit resources (PR #132)

Pinned [COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C)
(check_effect_blowup) selects its effect through the secondary texture's
TmapInfo entry, not through changing_wall_texture. Read the declared
26-byte TmapInfo records in the existing resource pass; for each signed
eclip_num (+22), accept -1 or a declared Eclip index. Include texture
index zero: a nonzero encoded secondary texture can consist solely of
orientation bits. Ignore undeclared texture entries; the declared
bound is a conservative resource prerequisite, not a level reachability
proof.

For each linked Eclip with dest_bm_num != -1, require a nonzero
declared destroyed texture ID, source and destroyed bitmap mappings
within the actual bitmap directory, a defined physical dest_vclip
with positive signed play_time and valid used frame bitmap indices.
There is no sentinel for dest_vclip in this collision branch.
Require dest_eclip == -1 or a declared Eclip whose changing_wall_texture
is nonzero and declared. Existing direct-effect checks provide its
frame count, positive duration and bitmap prerequisites. Reset can
clear EF_ONE_SHOT, so the initial flag does not exempt a linked source.
The optional target is conservatively checked even if it could be
occupied at a particular hit. No additional rule for unlinked
nonanimating clips or nondestructible linked clips beyond prior checks.

Temporarily retain 60 source flags, 60 unsigned-int source bitmap
maxima and 60 one-shot eligibility bytes (240 bytes with 16-bit
unsigned int, 360 with 32-bit), plus a 26-byte TmapInfo read buffer
during the texture pass. No retained metadata growth or added seek.
Reuse the existing bitmap maximum and per-target needs mask. No
new sound, pixel dimensions, UV, timer, ownership-state or subsequent
collision transition checks. No original-game execution or new
write authorization.

Local strict C89 shared reader with UBSan compared against the
previous #131 reader plus independent Python signed-field oracle:
60 synthetic trials (26 accepted, 34 rejected), 3874 reference
trials (1897 accepted, 1977 rejected), all expected; five matching
PIG occurrences, archive unchanged, temporary copies restored.
After adapting the shared synthetic fixture's absent links to -1,
all 60 synthetic cases passed again; reference matrix used the same
unchanged reference data and earlier dependency revision. Added C89
fixture cases and corrected synthetic integration fixture sentinels,
not compiled/executed locally; CI pending.

## Eclip clock and one-shot ownership (PR #133, research)

Pinned [EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C),
[COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C),
[GAME.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C),
[GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C),
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C).

init_game calls init_special_effects, which initializes every declared
time_left to vc.frame_time; a newly acquired one-shot similarly initializes
time_left and frame_count. Level reset clears ownership (segnum = -1) and
EF_ONE_SHOT/EF_STOPPED but does not reset time_left or frame_count itself.
The model below assumes initialized, unstopped direct effects, valid
positive duration d and frame count n as checked by #128, nonnegative
normal FrameTime D <= 13107, and current timer 0 <= s <= d.
The subtraction s-D lies in [-13107, INT32_MAX]. While negative,
adding positive d cannot overflow signed 32-bit (the sum lies between
-13106 and INT32_MAX-1 under these assumptions). The loop restores
0 <= s <= d. The increment of an already valid frame index is at most
n <= 30 before the wrap. Thus the normal initialized clock needs no
additional bound on the raw resource time_left. This is an inductive
arithmetic result, not a complete proof of every engine execution path;
debug/demo timing, other writers and competing state changes remain open.

The mathematical count q is max(0, ceil((D-s)/d)); the resulting index
is (k+q) mod n and timer s-D+q*d. An active one-shot completes exactly
once if q >= n-k, even with further wraps in the same call. A fresh
one-shot starts at s=d, k=0, so completion occurs on the first processed
cumulative time E strictly greater than n*d. At E=n*d the last frame
is still selected and the timer is zero. n*d is a mathematical product
only: the engine does not need to compute it in a signed 32-bit value.
q <= ceil(13107/d) <= 13107; no arbitrary loop-cost rejection.

Reference PIG inventory: 46 direct effects, d=72..16384 raw, all
46 initial time_left values differ from d, none negative. Seven
distinct one-shot targets, n*d=32766..32768 raw (about half a second);
worst per-direct-clip normal frame catch-up bound 183. Five matching
archive occurrences, one inspected, archive unchanged. Independent
Python direct loop versus closed formula: 22376 comparisons plus
four explicit completion cases passed. No C89 change, no original
game execution or new authorization.

STATE.C saves/restores secondary texture indices, but does not
serialize the Eclip ownership table. It starts the level (including
reset_special_effects) before restoring saved segment-side textures.
A snapshot during a one-shot may therefore leave a temporary texture
without its former owner after restore. This is a source-derived
possibility, not a reproduced game bug or a rejection criterion.
Investigate private save/level evidence and runtime behavior before
imposing any constraint on such saved textures.

## Eclip sound sources and translation (PR #135, research)

Pinned source: [GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C) (set_sound_sources),
[COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C) (check_effect_blowup),
[VCLIP.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/VCLIP.H), [BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C),
[PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C), [DIGI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/DIGI.C) and
[README.TXT](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/README.TXT). The published original-style
translator and positional sound routines in DIGI.C are commented
out or stubbed; the release omits third-party low-level sound code.
The following translation is a source-derived model, not retail-driver
equivalence.

On level load, set_sound_sources clears old sounds, scans all segment
sides (no render/wall filter), extracts the low 14 bits of nonzero
encoded secondary textures, and follows TmapInfo.eclip_num. An Eclip's
signed 32-bit sound_num at +118, if not -1, requests a looping sound at
the side center with max volume F1_0/2. Do not exclude texture zero if
orientation bits make the encoded value nonzero.

On a successful hit, the signed 16-bit sound_num at +16 of the separate
explosion Vclip (dest_vclip) requests non-looping playback at the hit
position with max volume F1_0, unless -1. The source Eclip sound_num,
if present, is passed to the segment/side-linked sound killer. The
commented historical body matches segment, side and translated sound.
Neither sound is mandatory; the one-shot target's sound is not
read by this collision path. The embedded Eclip Vclip.sound_num
must not be confused with Eclip.sound_num.

Sounds and AltSounds are 250-byte logical-to-physical/alternate tables
at 22408 and 22658. The historical translator skips negative logical
IDs; normal mode uses Sounds[s]. Low-memory first obtains a=AltSounds[s],
skips a==255, otherwise uses Sounds[a]. Active logical indices must be
0..249; an actual mapped sample must refer to a registered sound
record. Unlike bitmaps, sound index zero is the first directory
record; 255 in Sounds is not explicitly handled by the commented
translator like 255 in AltSounds. Do not reject unused mapping slots.
PIGGY.C's active low-memory loading scan indexes Sounds for every
AltSounds value below 255, so 250..254 exceed the physical table.
This is a separate, whole-loader prerequisite.

At directory D, B bitmap headers and N sound headers give payload
base P=D+8+17B+20N. The 20-byte sound header at D+8+17B+20i has
name[8], signed length (+8), data_length (+12), and relative offset
(+16). The DOS loader uses length (not data_length) at P+offset.
Inventory checks: N<=250, directory bounded, 0<=offset<=file_size-P
and 0<=length<=file_size-P-offset. Zero length and unequal data_length
are counted, not additional rejection rules. Overlap, aggregate
allocation arithmetic and other sound consumers remain separate.
The loader allocates the full sum of sound lengths plus 16;
low-memory selected bytes are not measured overall RAM savings.

The aggregate reference results already illustrated in the research
journal are 98 registered sounds (35 selected in low-memory mode),
one linked ambient sound (omitted by the alternate map), and nine
potential destruction sources sharing an explosion Vclip mapped in
both modes. All 98 header spans were bounded. This is read-only
diagnostic evidence, not proof of actual sound playback or any
particular side being present/hit. 28 synthetic checks passed,
reference hash unchanged. No new C89 rule, retail runtime check or
write authorization. On restore, level sound initialization precedes
the saved texture reads; whether a stale sound is audible remains open.
Next derive narrow sound directory and alternate-table prerequisites
before UV/bitmap safety.

## Sound directory and low-memory loader prerequisites (PR #136)

Implements only the source-established bounds from #135, not the
commented retail-driver translation model. Pinned
[PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C) (piggy_init, piggy_is_needed,
piggy_read_sounds), [CFILE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/CFILE/CFILE.C) (size/raw
position and seek/read), [BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C).

The common metadata reader now reads all 250 AltSounds bytes after
skipping the normal mapping. Allow 0..249 or 255, reject 250..254
even for slots not used by declared effects: the loader scans all
physical alternate slots when selecting a sound in low-memory mode.
This conservative resource prerequisite applies independently of any
current mode or particular save. Do not constrain normal Sounds
entries, Eclip/Vclip sound IDs or mapped physical IDs here.

The original CFILE size and raw position are signed 32-bit. Require
file size F <= 0x7fffffff on all hosts, including LP64. Existing
bitmap/sound directory count and complete extent checks are retained.
For directory D, bitmap count B and sound count N, after reading
the counts skip B*17 bytes and read N 20-byte sound headers only.
With payload base P=D+8+17B+20N and available=F-P, require the
unsigned interpretations of signed fields to satisfy offset <= available
and length <= available-offset. Negative encodings cannot satisfy
these bounds because available <= 0x7fffffff. A zero-length span at
EOF is accepted. Do not decode data or impose ordering, non-overlap,
a positive length, or equality with data_length (unused by the DOS
read loop). Bitmap header/payload validity is a separate increment.

piggy_init also sums all sound lengths in a signed DOS int before
allocating total+16. Accumulate in unsigned long only after verifying
length <= 0x7fffffef-total, so sum(lengths)+16 <= 0x7fffffff.
Even overlapping spans count separately. No proof that an otherwise
bounded allocation will succeed on a particular system. Nonnegative
lengths ensure every selected partial sum is likewise bounded.

No retained metadata change or dynamic allocation. One additional
250-byte table read; one directory seek when N>0 and 20N bytes of
sound headers read. 250-byte temporary alternate buffer and 20-byte
header in separate functions; actual legacy stack usage not measured.
Reader continues clearing output on failure.

Local strict GCC C89/UBSan: 394 checks, zero failures (baseline 352).
Independent baseline-plus-oracle comparison: 1289 synthetic
(775/514), 2 allocation boundary (1/1), 2 sparse file-size boundary
(1/1) and 2537 fingerprint-matched reference trials (1447/1090).
Actual reference accepted and SHA-256 unchanged. Earlier basic
Eclip synthetic matrix 33/33 also passed (15/18). No integrated
private save matrix rerun, original-game sound test, complete
resource validation or editor write authorization. Further
sound-ID reachability/retail behavior and UV/bitmap dimensions
remain separate questions.

## Registered DOS executable: active sound translation (follow-up to #136)

The earlier source-derived translation model is now corroborated for
the fingerprint-matched Registered 1.5 DOS executable (Jan 5, 1996).
SHA-256: `7940375a9e5ed4d097842290523b14edff984235d43f1f71a6db6e223bcf940e`.
Use the existing reference PIG fingerprint. Static analysis only:
no executable or payload redistributed, no original runtime test.
Code-object-relative half-open ranges (contiguous LE code at file
offset 0x668a4, length 0x9615a):

| Range | Observation |
|---|---|
| 0x11ace–0x11afa | Two 250-byte reads, normal then alternate mapping. |
| 0x212c0–0x212f7 | Standalone translation: negative input returns −1; only alternate 255 suppresses; normal byte is zero-extended. |
| 0x22c64–0x22cfe, 0x22eb4–0x22ed8 | Positional playback and wrapper; inlined translation and negative/NULL checks. |
| 0x22ed8–0x22f95 | Position-linked stop matches translated ID, segment and side. |
| 0x25503–0x2550c | Sound registration uses 8-byte records. |
| 0x25b40–0x25b8d | Low-memory scan loops over 250 entries and skips alternate 255. |
| 0x29f66–0x29fbd | Destruction reads explosion Vclip sound and source Eclip sound. |
| 0x37e47–0x37eb6 | Side scan uses 26-byte texture records and 130-byte Eclips. |

The normal and alternate data-object offsets are 0xd0bde and
0xd0ae4, respectively; their separation is 250 bytes. At 0x22ce6
the positional consumer checks the data pointer at GameSounds
base 0x121f64 plus 8*p+4, after the nonnegative test at 0x22cd4.
There is no positive upper-bound guard in that path before the
indexed pointer read. The sound registration stride independently
corroborates the array identification. The published PIGGY.C
initializes the 250 physical slots with NULL pointers; this is
source evidence, not a separately verified retail initialization
sequence. The stop path translates and compares an ID but does not
index the sample array in the inspected routine.

For signed logical input s, separate these cases:

- s = −1: the two caller paths skip the call.
- s < −1: the translator returns −1 before a table access.
- s >= 250: outside the logical tables; do not access.
- Low-memory A[s] = 255: deliberate omission; 250..254 remains an
  invalid alternate index, already covered by #136.
- Mapped p = S[s] or S[A[s]] is a nonnegative byte, even when 255.
  For p >= 250, positional playback can index outside the physical
  array when initialized and called with nonnegative volume.
- N <= p < 250 is physically in bounds but lacks a registered
  directory record. The source-derived NULL initialization and the
  observed positional NULL guard distinguish this from out-of-bounds.
  A stricter registered-record completeness rule is separate from
  the proven physical bound. Do not generalize to other consumers.

Reference inventory (N = 98):

| Potential consumer | Source count | Logical ID | Normal p | Alternate a | Low-memory p |
|---|---:|---:|---:|---:|---:|
| Ambient Eclip 3 | 1 of 37 | 121 | 42 | 255 | omitted |
| Explosion Vclip 3 | 9 (shared clip) | 157 | 60 | 20 | 1 |
| Destruction stop | 0 of 9 | −1 | skipped | — | skipped |

Nine unlinked raw Eclip sound fields remain outside this consumer
inventory. It is potential reachability through declared texture
links, not proof of an actual side/hit or audible playback.
17 synthetic classification cases, 72 static anchors across nine
ranges, one matching executable and five matching PIG occurrences;
archive SHA-256 unchanged. No new C89 rule in this research step.
Next implement only the justified active logical/physical bounds
with independent tests, keeping completeness and other sound
consumers separate. See [research journal](../research/DESCENT_TECHNIK_UND_MATHEMATIK.md)
and [reproduction instructions](../../modern/tools/README.md).

## Active sound-ID bounds (implementation after PR #137)

The shared C89 reader now implements the physical bounds established
in [PR #137](https://github.com/ixylon88/DescentMaster-Revival/pull/137)
for the potential ambient and destruction playback paths. No
new completeness rule or sound payload decoding is introduced.

After the declared texture-to-Eclip lookup, read both 250-byte
sound mappings in file order. For every alternate byte A[s], retain
the #136 rule (0..249 or 255) even for unused logical slots. Produce
a 250-byte temporary logical-validity array:

```text
ok[s] = (S[s] < 250) AND (A[s] == 255 OR S[A[s]] < 250)
```

Evaluate the second lookup only after checking the alternate range,
and skip it for 255. Normal 255 is a positive physical index,
not an omission. Do not reject a false ok[s] until a nonnegative
sound ID actually references the logical slot. Signed negative IDs
(including −1 and other negative encodings) are accepted by this
specific check because the retail translator does not index either
table for them. Decode the 32-bit Eclip and 16-bit Vclip fields as
unsigned Little-Endian values and test their sign bits before the
index comparison. Thus no implementation-dependent signed narrowing
is needed on 16- or 32-bit C89 hosts.

Summarize the result for the signed sound_num at +16 of each
physical 82-byte Vclip (70 temporary bytes). The existing Vclip reads
already include the field, so no extra per-clip read is needed.
Reject an invalid signed sound_num at Eclip +118 only for a
declared TmapInfo-linked Eclip, including a potential texture-zero
selection with nonzero orientation bits. Even nonanimating linked
effects may be ambient sources. On the already-validated
destructible path (dest_bm != −1), require the referenced physical
Vclip's sound result as well. The destruction stop consumes the same
source Eclip ID; no separate sample-array restriction is imposed on
the stop routine. Merely paging a Vclip is not a playback consumer.
Embedded Eclip Vclip sound fields, unlinked Eclips and Vclips not
reachable through a destruction source remain outside this rule.

The physical result p is bounded independently of the number N of
registered directory records. N <= p < 250 is accepted by this
increment (even N=0 in synthetic tests); registered-record
completeness, sound restoration and other playback consumers remain
separate. The whole-loader alternate and directory bounds from #136
are unchanged. No new retained metadata, 320 temporary summary
bytes, 250-byte temporary normal map in a helper (replaces the old
250-byte alternate buffer), 250 additional bytes read and no extra
seeks or sound-payload reads. Output remains cleared on failure.

Local strict GCC C89/UBSan: 463 checks, zero failures (previous 394).
Independent oracle plus previous reader: 4356 synthetic trials
(3752 accepted/604 rejected) and 4231 reference trials (3490/741),
five fingerprint-matched occurrences, archive unchanged. Previous
basic Eclip synthetic 33/33; #136 sound-directory synthetic 1289/1289,
allocation boundary 2/2, sparse file size boundary 2/2 also passed
using the pre-#136 baseline. Earlier full private save/archive
matrices and original game playback not rerun. No writer change
or complete resource validation claim.

## Wall bitmap dimensions, translation and compiled UVs (after PR #138)

Scope: source-derived wall-rendering and texture-merge prerequisites,
with a matched Registered PIG/HOG inventory. The pinned published
[DOS source](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1)
is the control-flow/arithmetic evidence, not a fresh retail EXE
disassembly or in-game playback test.

[PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C)
reads the 17-byte bitmap headers in directory order; bitmap ID i
(1 <= i <= B) corresponds to header D+8+17(i−1). Bitmap zero is a
built-in 64x64 placeholder, not a disk directory record. Header
relative fields: dflags at +8, width byte +9, height byte +10,
flags +11, average color +12, signed relative offset +13.
Width/row stride is width_byte + 256 if dflags bit 7 is set,
otherwise width_byte. Height is the byte at +10. Bit 6 of dflags
denotes animated names, not width or RLE. The RLE bit is 8 in
flags (+11), as in
[GR.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/GR.H).
With P=D+8+17B+20N and F=file length, the payload offset o must
be nonnegative and <=F−P. Raw bitmap page-in reads width*height
bytes. RLE page-in reads a signed 32-bit size z, then z−4 bytes;
require room for the size word, 4<=z<=F−P−o. These are file-span
conditions, not proof of valid compressed rows, cache arithmetic,
or same-size payloads; the generic DOS RLE decoder has further
conditions to investigate. No blanket dimension rule for all
directory bitmaps.

GameBitmapXlat consists of 1800 little-endian uint16 entries
immediately before D. In low-memory page-in, a nonzero registered
original bitmap is translated once, without another xlat lookup.
Original zero bypasses disk paging/translation; zero as a translated
target refers to the built-in placeholder. A positive translated
slot beyond B lacks a registered record, while >=1800 is outside
the physical array. Do not impose a blanket registered range on
unused xlat entries. For positive original IDs, the source's
pre-translation checks are not repeated after translation.
The source copies the selected bitmap descriptor back to the
original slot. Full paging/cache lifecycle and data validity remain
separate from this static one-hop inventory.

[RENDER.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C)
render_face selects the primary bitmap or, for nonzero encoded
secondary texture, merges both.
[TEXMERGE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/TEXMERGE.C)
allocates a 64x64 merge cache, masks the top texture ID with
0x3fff and gets orientation from the upper two bits. Its explicit
super-transparent merge loops read the top pixel by the following
source coordinate for destination x,y in 0..63:

| Orientation | Source x,y | Source linear index |
|---|---|---|
| 0 | x,y | 64y+x |
| 1 | 63−y,x | 64x+63−y |
| 2 | 63−x,63−y | 64(63−y)+63−x |
| 3 | y,63−x | 64(63−x)+y |

All four are bijections of the 64x64 raster; source index 0..4095.
The normal merge dispatches to assembler entry points (the same
formulas are in its commented historical loops); the super-transparent
C loops are the directly examined rotation evidence. No new rule
on the two-bit orientation values. A secondary texture with low
14 bits zero and nonzero orientation is not the zero sentinel.
The affine
[TMAP_LIN.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/TEXMAP/TMAP_LIN.ASM)
extracts the wrapped six-bit x/y coordinates by shifts; examined
perspective loop in
[TMAP_PER.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/TEXMAP/TMAP_PER.ASM)
reduces signed division results to six-bit coordinates as well.
[NTMAP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/TEXMAP/NTMAP.C)
scales 16.16 UVs by 64 instead of using bitmap width/height.
[RLE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C)
texture expansion uses a fixed 64-row table and 64x64 target,
unlike generic sprite decoding. A 64x64 shape is therefore a
well-supported conservative wall-texture layout prerequisite,
not a necessary-and-sufficient proof of safe raster arithmetic
or a universal bitmap restriction.

[GAMEMINE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMEMINE.C)
decodes the four stored RDL UVL vertices of an external/walled
side as signed int16 u,v multiplied by 32 (16.16), unsigned
uint16 l multiplied by 2. With signed raw UV q, normalized
coordinate q/2048; the initial 64-times scaled fixed value is
q*2048, representable in signed 32 bits for the entire stored
domain. Affine texel coordinate floor(q/32) modulo 64 is 0..63.
Do not require q to be 0..2048. The full perspective interpolation,
lighting arithmetic and framebuffer address safety are not proved
by this local identity. STATE.C restores side texture fields,
not these original RDL UVL coordinates.

Inventory: 1555 bitmap records, 998 of size 64x64, 557 other
dimensions, 1472 RLE, 548 non-64 RLE, three width-extension records;
no zero dimensions, invalid offsets or basic page-in spans.
Source-derived candidates are distinct original bitmaps in the
declared texture map, directly wall-changing Eclip frames, and
critical substitutions of a noncritical wall-changing effect
(current frame for a static target, all frames for an advancing
target; see
[EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C)).
These are conservative candidates, not a complete all-resource
reachability proof.

| Group | Normal distinct targets | Low-memory distinct targets |
|---|---:|---:|
| Declared texture map | 581 | 492 |
| Wall Eclip frames | 221 | 137 |
| Critical alternates | 29 | 19 |
| Union | 765 | 592 |

Every listed target was registered and exactly 64x64; no placeholder,
bad input or bad translated index in these groups. Union 696
normal RLE targets, 528 low-memory RLE targets. Five matched PIG
roots with paired HOGs, two distinct HOG hashes and 30 distinct
RDL hashes. 91998 side records, 58502 stored UVL faces (56932
outside the normalized unit interval), 234008 UVL vertices,
468016 UV components (124744 negative, 82095 above 1), raw
extent −20610..23034. 8243 nonzero overlays, orientation counts
4949/676/1722/896; no texture outlier or encoded texture-zero
overlay in this particular corpus. Synthetic tests exercise the
encoded-zero case. Archive unchanged. This does not establish
actual visibility, runtime states, or all custom levels.
No new C89 rule or writer authorization. Next implement narrowly
scoped bitmap header/span and wall-candidate/one-hop translation
prerequisites, separately derive bounded RLE row validation.

## Bitmap directory validation in C89 (PR #140)

Implements the preceding source-derived prerequisites for the exact
Registered metadata layout. All B disk headers are streamed in
blocks of at most 16. For each record, check o <= F-P, then
width*height <= F-P-o for raw, or read the four-byte RLE size word
after first bounding that read and require 4 <= z <= F-P-o.
Because F <= INT32_MAX, negative signed offsets and sizes cannot
pass the unsigned comparisons. Sound headers follow at the correct
directory position; their previous checks are unchanged. Raw
zero-size non-wall entries and overlapping bounded spans are not
rejected merely by this increment.

The normal candidate set S comprises every declared texture map
(including index zero), every declared direct wall Eclip frame,
and the runtime critical alternate of a noncritical wall Eclip:
all frames if the alternate advances (wall or object destination),
otherwise its current frame only. This is the static union, not a
trace of active runtime states. Paging-only links do not create
wall shape obligations. Other bitmap consumers retain their
previous reference checks. For positive i in S, read xlat[i]
once from the fixed 1800-entry table before D. Do not translate
i=0 or recursively translate a target. Require every positive
ID of S union xlat(S minus {0}) to be a registered 64x64 bitmap;
zero is the built-in placeholder. An unused translation entry may
hold a value outside the registered range.

![Bitmap header and wall shape prerequisites](../research/figures/d1-bitmap-bounds.svg)

No retained metadata growth: 225 bytes for S and a temporary
225-byte low-memory set, 120-byte translation blocks, 272-byte
header buffer and four-byte length buffer. The extra logical
reads are 3600 + 17B + 4R bytes (R is the number of RLE records)
plus 130 bytes per advancing object-only critical alternate that
needs rereading. Restore the header position once per RLE-containing
block, not once per record; actual filesystem I/O may differ
due to stdio buffering. No whole payload or bitmap decoded.

Source basis: pinned PIGGY.C, TEXMERGE.C, EFFECTS.C and RLE.C in
the preceding sections. [PR #140](https://github.com/ixylon88/DescentMaster-Revival/pull/140).
565 strict C89/UBSan checks, 0 failures. Differential Python
oracle vs base #139: 302 synthetic trials (205 accepted, 97
rejected) and 730 reference trials (394 accepted, 336 rejected);
accepted metadata output byte-identical to the baseline. Five
matching reference occurrences, archive SHA-256 unchanged.
Earlier synthetic Eclip 33, sound directory 1289 + 2 aggregate
+ 2 sparse, active sound 4356 passed. No full private save matrix,
Windows build or original game runtime tested locally. RLE size
bounds are not row decoding, cache arithmetic or complete resource
validity. Next research and verify bounded RLE row tables, tokens
and decoded row lengths before adding another C89 constraint.

## RLE row consistency, before C89 integration (PR #141)

[PR #141](https://github.com/ixylon88/DescentMaster-Revival/pull/141)
investigates the exact D1 byte grammar, without implementing new
C89 acceptance rules. The pinned published DOS source is the
control-flow evidence, not a new retail EXE disassembly:

- [RLE.C:111–154](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L111-L154):
  the complete-row decoder stops on an end token, with no input
  row byte-length or destination width argument.
- [RLE.C:159–278](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L159-L278):
  masked and unmasked clipped scanline consumers can stop after
  requested pixels, or at the marker. Clipping is not a proof
  that the original unbounded row stream is valid.
- [RLE.C:281–401](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L281-L401):
  the encoder emits a marker for each row; the compressor stores
  the total size, a single unsigned byte per row, then concatenated
  encoded rows. It declines compression when a row would exceed
  255 bytes or the whole compressed representation exceeds w*h.
- [RLE.C:502–520](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L502-L520):
  texture expansion advances the input using the 64 length bytes
  independently of decoding, advances the output by 64 bytes
  and asserts the decoder returned that same output boundary.
- [BITBLT.C:930–992](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/BITBLT.C#L930-L992):
  generic bitmap consumers use the declared height and row lengths,
  not a fixed 64-row table.
- [GR.H:193–197](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/GR.H#L193-L197)
  defines the D1 RLE bit (8). No D2 large-row-table format is
  inferred here. [PIGGY.C:871–894](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C#L871-L894)
  reads the compressed size word then its remaining payload.

### Exact producer layout and independent consumer preconditions

Let z be the signed little-endian 32-bit total size (including
itself), w and h the header dimensions, and L[i] the unsigned
one-byte length of row i, 0 <= i < h. Relative to the payload
start, the table is [4,4+h), row i begins at
s[i] = 4+h + sum(L[j], j < i), and ends exclusively at
s[i]+L[i]. The #140 file-span checks must hold first. Require
z >= 4+h, 1 <= L[i] <= 255, and z = 4+h + sum(L[i]).
These exact extents match the producer; trailing padding or early
termination could sometimes remain within the allocation but
are not structurally consistent rows.

| Token byte (hex) | Input bytes | Decoded width contribution |
|---|---:|---:|
| 00–DF | 1 | 1 |
| E0 | 1 | 0; end of row |
| E1–FF | 2 | 1–31 (token minus E0) |

A run consumes the next byte as a value (any 00–FF, including E0
and FF). Do not parse that operand as another token. Only E0 in
token position ends a row. At most L[i] bytes may be inspected,
and every run must have its operand inside that row. The end token
must be its final byte, with the accumulated pixel count exactly w;
reject overflow of the width at each contribution. This avoids
both cross-row input reads and a too-short or too-long complete
decoded row. No palette lookup or pixel buffer is necessary.
Noncanonical encodings, e.g. adjacent literals of the same value
or a one-pixel run for a literal-range value, are structurally
valid. The source compressor's z <= w*h is a producer policy,
not a decoder precondition; do not reject a larger but structurally
valid block solely on that basis. Likewise the structural model
does not add a separate positive-dimension rule for non-wall
bitmaps: a zero-width E0-only row or zero-height empty row table
is modeled separately from safe producer input or visibility.
Neither occurs among the reference RLE records.

![Synthetic RLE byte layout](../research/figures/d1-rle-rows.svg)

Since a run expands to at most 31 pixels and any token uses at
most two input bytes per pixel, for a width w >= 0:

- minimum possible L = 1 + 2*floor(w/31) + min(w mod 31, 2);
- maximum possible L <= min(255, 2*w+1).
- z <= 4+h+255*h <= 65284 for h <= 255; for a 64x64
  bitmap the mathematical extent is 516 <= z <= 8324.
  The source producer's stricter size preference is z <= 4096
  for this wall shape.

Thus an individually structurally valid record has a bounded
compressed extent well below the published non-editor cache
capacity of 2 MiB ([PIGGY.C:417](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C#L417)).
This is not a proof of aggregate cache lifetime, aliasing, editor
allocation arithmetic, or all clipped/rendering call sites.

### Read-only registered reference results

Fingerprint as in the preceding sections. Five archive occurrences
of the same PIG; one distinct PIG scanned, original archive unchanged.
All 1,472 RLE records (83 raw excluded) and all 85,020 rows passed
the exact grammar/extent model; no zero dimensions, size > w*h,
missing operand/terminator, row-length or decoded-width outlier.

| RLE category (overlapping sets) | Records | Rows | L range | z range |
|---|---:|---:|---:|---:|
| All | 1472 | 85020 | 3–252 | 36–21160 |
| 64x64 | 924 | 59136 | 7–82 | 516–4090 |
| Other sizes | 548 | 25884 | 3–252 | 36–21160 |
| Normal wall candidates | 696 | 44544 | 7–81 | 516–4090 |
| Low-memory wall targets | 528 | 33792 | 7–81 | 516–4090 |
| Wall union | 696 | 44544 | 7–81 | 516–4090 |

Width 9–320, height 3–200. 2,755,893 compressed bytes including
the size words/table, versus 5,858,546 raw-equivalent bytes for
these RLE records (47.04%, saving 52.96%). Aggregate counts:
1,158,389 literal tokens; 710,788 run tokens including 56,704
single-pixel runs and 57,352 31-pixel runs. No payloads/pixels
exported. See [reproduction](../../modern/tools/README.md).

Independent regex grammar and bounded token-count model agree
in 77,130 small grammar/width comparisons; all 256 single-byte
literal candidates and 7,936 run-length/value combinations
tested, 1,024 generated rows with three comparisons each,
8 valid and 15 malformed synthetic blocks (including a shifted
row boundary with unchanged total size). Diagram example and
maximum 65284-byte synthetic block tested. No C89 reader,
original game runtime, full save matrix or writer change in
this research step. Next implement streamed row/table validation
for all D1 RLE directory records, with bounded scratch storage
and an independent old/new differential test on temporary copies.

## Shared C89 RLE row validation (PR #142)

[PR #142](https://github.com/ixylon88/DescentMaster-Revival/pull/142)
implements the #141 row grammar in the existing bounded bitmap
header reader. Source basis and consumer restrictions are linked
in the preceding section (pinned RLE.C, BITBLT.C, PIGGY.C).
After #140's signed-32-bit-compatible size/span check, the
reader is positioned immediately after the size word. It reads
exactly h length bytes, bounds and subtracts each positive
length from the remaining block bytes, and requires zero
remaining before reading any encoded row. Each bounded row is
then read once in sequence. If a token is 00–DF, count one
pixel; E1–FF contributes token−E0 and consumes one following
value byte, regardless of its value. At E0 in token position,
require precisely the declared row boundary and width. Reject
missing operands, premature/missing end markers and any
increment exceeding width−pixels. The latter subtraction is
safe by the invariant pixels <= width.

Scratch arrays: 255 length bytes plus one 255-byte row, only
510 extra bytes plus scalars, no decompressed bitmap, heap or
retained metadata. Arithmetic uses the existing bounded
unsigned long file extents, and accumulated pixel counts never
exceed the <=511 declared width. Even 16-bit unsigned int suffices
for those per-row counters; actual 16-bit binaries are not
locally tested here. The helper has no additional seeks;
keep the existing header cursor restoration per block. Sound
headers follow unchanged. On the fingerprint-matched PIG the
additional logical read count is sum(z−4) = 2,750,005 bytes
(1,472 size words were already read). Actual physical I/O and
runtime depend on stdio buffering.

No new producer canonicality, larger-than-raw, or blanket
positive-dimension rule: non-wall marker-only zero-width rows
and a size-word-only zero-height block match this structural
predicate. Shape obligations for potential wall candidates
remain exactly 64x64; non-wall zero dimensions do not imply
validity for other consumers. Raw spans, low-memory translation,
sound validation, public metadata and save write logic are
unchanged. Cache lifetime, other bitmap consumers and full
game execution remain outside this increment.

The introductory 16-pixel synthetic example now has its own
diagram, distinct from the previous technical 8x2 diagram.
Three two-byte run tokens encode 8 + 4 + 4 = 16 pixels;
including E0, the one-byte row table and four-byte size word,
the complete D1 block occupies 12 bytes, not merely six.
![RLE intuition and bit fields](../research/figures/d1-rle-intuition.svg)
Both examples are exercised by C89 fixture tests.

Local strict C89/UBSan: 603 checks, zero failures (merged base
565). Independent Python row predicate plus merged #141 reader:
426 synthetic cases (124 accepted, 302 rejected) and 705
fingerprint-matched reference cases (178 accepted, 527
rejected). All 9 synthetic RLE records and 8 selected reference
RLE records mutated, including size, dimensions, row length,
row bytes and paired row-length changes preserving total size;
the unmodified file also passes. Combined former bitmap
predicate and new row predicate vs pre-#140 baseline:
302 synthetic (203 accepted, 99 rejected), 730 reference
(338 accepted, 392 rejected). For every acceptance, emitted
diagnostic stdout equals the previous reader. Five matched PIG
occurrences per archive pass; archive unchanged. Earlier
synthetic Eclip 33, sound directory 1289 + 2 aggregate + 2
sparse, sound IDs 4356 also passed. No full private save
matrix, DOS/Win16 or Windows compilation locally or original
game runtime rerun. See reproducible commands and exact blob IDs
in [tools README](../../modern/tools/README.md).

## Polygon-model texture indirection and low-memory inventory (PR #143)

Research only, building on #139–#142. A polygon model consumes
a **slice of a table of pointers**, not a contiguous slice of
bitmap IDs:

```text
p = first_texture + i, 0 <= i < n_textures
o = ObjBitmapPtrs[p]
b = ObjBitmaps[o]
bitmap = GameBitmaps[b]
```

Both serialized tables contain 210 little-endian uint16 entries.
For M declared models and positive model payload lengths s[m],
the payload end T = 61754 + 734*M + sum(s[m]); the directory
offset D = T + 6640. All offsets below are relative to T unless
specified otherwise.

| Field | Offset | Bytes |
|---|---:|---:|
| Gauge bitmap indices | 0 | 160 |
| Dying/dead model arrays | 160 | 680 |
| ObjBitmaps | 840 | 420 |
| ObjBitmapPtrs | 1260 | 420 |
| Player ship descriptor (model number at start) | 1680 | 132 |
| First_multi_bitmap_num | 2928 | 4 |

Model descriptor m begins at 61754 + 734*m (absolute).
Its texture count is uint8 at +730, first texture uint16 at
+731 and simpler-model link uint8 at +733.
The relevant storage/reader/producer evidence is
[BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C#L150-L180),
[BM.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.H#L275-L285),
[GAUGES.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.H#L122-L124),
[POLYOBJ.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.H#L142-L161),
[BMREAD.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1063-L1092) and
[BMREAD.C writer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1965-L1989).
The fixed tail does not serialize the producer's two object
bitmap allocation counts.

### Consumer-derived bounds

For n > 0, require n <= 50 (temporary texture-list capacity),
first < 210, n <= 210 - first; for every consumed p, require
ObjBitmapPtrs[p] < 210, then validate b as a bitmap ID
(0 is the built-in placeholder; positive IDs must be registered
and < 1800). At n = 0, first is not consumed. The original
producer asserts n < 50; this research uses the physical
consumer capacity as the slice bound, not canonical producer
output. Do not blanket-reject unused table entries.
[Normal draw and paging](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L524-L581),
[producer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L705-L724),
[morph](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L499-L524),
[preload](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PAGING.C#L174-L196).

The interpreter independently indexes the temporary texture
list from polygon command operands. This is a separate model
payload validation obligation, not proved by the slice bounds
([INTERP.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L319-L322),
[texture dispatch](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L386)).
The default texture mapper scales UV by 64 and expands RLE
into a 64-by-64 cache, also for model textures
([DRAW.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/DRAW.ASM#L566-L574),
[NTMAP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/TEXMAP/NTMAP.C#L1043-L1101),
[RLE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L502-L519)).
Require 64x64 for possible consumed texture bitmaps, both
original IDs and one-hop low-memory targets, as for wall
textures. A flat-rendering shortcut is not evidence that a
candidate cannot reach the mapper. This does not impose that
shape on unrelated sprites.

An Eclip's changing_object_texture is an **ObjBitmaps index**,
not a pointer position or bitmap ID. Every model referring to
that entry sees the update. Include initial IDs and all direct
effect frames for consumed entries. For a non-critical source
with an active critical link, include all target frames if the
target has its own wall or object destination (its clock can
advance), otherwise only the static current-frame operand.
Restore/reset behavior and direct sound/frame bounds from
earlier increments are independent. A paging-only reference
does not itself establish a 64x64 obligation.
[Effect reset](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C#L130-L145),
[frame updates](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C#L148-L204),
[critical and object write](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C#L208-L240).

![Synthetic model indirection and shared Eclip update](../research/figures/d1-object-bitmap-indirection.svg)

### Optional network path and simpler models

The multiplayer ship color list copies six ship textures,
then substitutes two from 14 consecutive pointer slots
(7 alternatives, first + 2*(player_id-1)). A supplied block
must fit the 210 pointer slots. First_multi_bitmap_num = -1
is a producer sentinel for an absent block, not proof of
safety if the network consumer executes. The player ship
descriptor and fixed counts leading to this field are in
[PLAYER.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L257-L267) and
[BM.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.H#L245-L285).
[Network producer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1427-L1456),
[network consumer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MULTI.C#L1909-L1936).
The simpler-model link stores target + 1 (zero: none).
Reference inventory checks its range, cycles and chain
length; runtime selection, command indices and alternate
texture-list compatibility (object override list of 10,
network list of 6) remain separate
([OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L640-L673)).
These observations are not editor multiplayer-save support.

### Fingerprint-matched Registered 1.5 reference

All distinct candidate and translated target IDs in the table
are registered, positive and 64x64. There are 78 models
(24 empty lists, maximum n=6), T=516550. 177 per-model slot
occurrences consume 171 distinct pointer indices and 152
ObjBitmaps indices. The network block adds 14 independent
pointer slots and 14 independent object entries; combined
185/166, leaving 25/44 unused. Nine direct object Eclips
write consumed normal entries; zero critical substitutes.
24 simpler-model links, maximum chain length three models;
the ship and its LODs use at most six texture slots.

| Candidate set (distinct IDs) | Normal | Low memory |
|---|---:|---:|
| Initial model textures | 59 | 59 |
| Direct object Eclip frames | 72 | 42 |
| Normal model union | 122 | 92 |
| Additional network candidates | 14 | 14 |
| Combined object union | 136 | 106 |
| RLE within combined object union | 131 | 101 |
| Wall + combined object union | 898 | 695 |

Sets overlap: 59 + 72 does not equal 122; object/wall
intersection is three in both modes. All 30 remapped
object source IDs come from direct effect frames.
The reference has 456 nonidentity translations among
registered positive IDs, all with registered positive
targets of identical dimensions and xlat[xlat[b]]=xlat[b].
244 xlat entries for unregistered IDs point outside the
registered directory. These are observations, not a new
global canonicality rule.

### Paging and conditional memory bound

[PIGGY.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.H#L73-L98) and
[PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C#L834-L941) show the page-in
condition, special ID 0 bypass, exactly one low-memory
lookup per page-in and copying of the target descriptor
back to the original ID. Flush resets paging state/data
pointers; this is not simply a pure translation table for
all descriptor lifetimes. The non-editor cache is 2 MiB
([PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C#L417)).
#142's structural RLE predicate gives a 64x64 raw size
4096 bytes, or compressed upper bound 4+64+64*(2*64+1)
= 8324 bytes. For 50 slots even counting duplicates,
one pass <= 416200 bytes; the two draw passes
([POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L568-L581)) <= 832400
< 2097152. This is conditional on validated/stable
descriptors, correct accounting and no unrelated
intervening allocations; it is not a complete
cache/alias/flush lifecycle proof.

Reference maximum sum over model lists of the largest
stored byte count per slot across possible initial,
effect and translated choices (duplicates counted)
is 20480 bytes in either mode; network variants 18145
in either mode. These are modeled disk-byte sums,
not measured cache traffic.

### Next validation increment

Retain the current C89 prerequisite predicate. Mark
normal consumed pointer slots while scanning descriptors,
then map them through the fixed tail to a consumed object
entry set. Mark initial bitmap IDs and revisit relevant
Eclips once consumed object entries are known. Generalize
the wall candidate set to the union with these object
candidates, preserve the one-hop low-memory shape checks
and existing physical payload checks. Bounded rereads,
fixed bitsets/tables, no new retained metadata or writer
change. Separate optional network, LOD/override compatibility,
interpreter operands and broader cache behavior from
normal slice validation; do not reject unused fields
by inventing producer invariants.

41 synthetic checks passed, five identical fingerprint
matches in a read-only archive pass, archive SHA-256
unchanged. See [tool instructions](../../modern/tools/README.md)
and [German research journal](../research/DESCENT_TECHNIK_UND_MATHEMATIK.md).
No C89 patch, runtime execution, platform build or complete
private save matrix in this research increment.

## C89 normal model texture validation (PR #144)

Implements the normal model path derived in #143. The existing
resource reader now reads descriptor bytes 730..732, records
only consumed ObjBitmapPtrs slots (count zero ignores first),
and requires count <= 50 and positive slices within 210 slots.
After the model payload skip, require exactly 6640 bytes
remaining before the directory, then resolve used pointer
slots at T+1260 to used ObjBitmaps entries at T+840.
The physical bound on the pointer value is 210; positive
bitmap IDs require a directory record and physical bound
1800, with bitmap zero retaining built-in placeholder semantics.

Two 27-byte sets represent used pointer and object entries.
A single 420-byte buffer is reused for the two serialized
tables; no new permanent metadata. The first Eclip pass
retains only its section position and declared count for
the later pass. Revisit the declared Eclips after resolving
object entries; mark initial IDs, every direct frame assigned
to a used object slot, and critical-substitute IDs for
non-critical source clips. An 8-byte set deduplicates critical
target clips; reread only marked targets. A target with a
direct wall or object destination has an advancing frame
list; one with neither destination consumes only its
physical current frame (not all declared frames). Direct
frame/critical link/paging/sound predicates from earlier PRs
remain unchanged, even when a destination is unused by
models. No shape constraint is added for a paging-only
reference without a texture consumer.

The earlier wall set is now the texture candidate union.
Run the unchanged one-hop translation against the original
set, then union the targets, use the existing directory
maximum and 64x64 shape checks, raw bounds, streamed RLE
rows and sound directory checks. The model-only path does
not use the optional network range. In a file with all empty
texture lists, the reader skips the two tables and extra
Eclip pass entirely. Additional logical reads when there
are consumed model textures: 3*M + 840 + 130*(N+K) bytes
(M models, N declared Eclips, K distinct selected critical
targets); when none, only 3*M. At the deepest extra call
the new arrays total 615 bytes (27+3 + 420+27 + 130+8)
plus scalars/section range and compiler-dependent stack
layout. The existing candidate set, RLE scratch and public
metadata layout are unchanged. No heap/pixel expansion
or writer change. Actual I/O depends on stdio buffering.

The #143 diagram remains applicable:
![Shared object bitmap slots and animation](../research/figures/d1-object-bitmap-indirection.svg)

Local GCC 14.2.0 strict C89/UBSan: 735 checks, zero
failures, base 603. The independent Python model from
#143 supplies the added predicate; the merged #143 C89
reader supplies earlier prerequisites. Results: 456
synthetic (343/113 accepted/rejected), 1503 Registered
1.5 reference (908/595); all 78 reference model descriptors
mutated, representative used/unused pointer slots and
object entries, bitmap IDs/dimensions, translation entries,
object Eclip links and frames. Synthetic case includes
shared slots, count 50/51, the 209/210 boundary, ignored
first sentinel, static/advancing and forward/backward
alternates, and one-hop translation including placeholder.
All accepted diagnostic stdout unchanged; five fingerprint
matches, archive SHA-256 unchanged. Earlier synthetic
Eclip 33, RLE 426, bitmap+row 302, sound-directory 1289+2+2,
active sound 4356 and #143 research 41 checks passed.

See the [source-derived #143 section above](#polygon-model-texture-indirection-and-low-memory-inventory-pr-143),
[German journal](../research/DESCENT_TECHNIK_UND_MATHEMATIK.md)
and [reproducible commands](../../modern/tools/README.md).
Not yet validated: optional network range, simpler-model
selection/link and alternate-list compatibility, polygon
interpreter commands/operands, entire cache lifecycle or
all other bitmap consumers. No original game run, local
DOS/Win16/Windows build or complete private save matrix.

## D1 polygon interpreter command streams (PR #145 (documentation follow-up))

Research following #144; not yet a C89 acceptance rule. The
POF file's IDTA chunk supplies the interpreter payload
([POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L418-L426)); in Registered
PIG metadata the M packed 734-byte descriptors precede the M
payloads, in descriptor order
([BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C#L150-L157)).
Descriptor m begins at 61754+734*m, contains signed int32
submodel count at +0, payload byte count at +4, obsolete
serialized memory pointer at +8, and ten signed int32
submodel offsets at +12..51 (only declared entries consumed).
Payload start = 61754+734*M+sum(previous payload lengths).
Offsets and command-relative call displacements are relative
to the individual payload, not the PIG file. The whole-model
entry is byte zero; selected debris submodels and morph
entry points use the descriptor offsets
([POLYOBJ.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.H#L142-L161),
[draw](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L584-L613),
[morph](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L499-L537)).
The producer loads subobject offsets from SOBJ
([POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L322-L341)).
Do not use the serialized memory pointer.

### Opcode layout

The DOS interpreter dispatches on a little-endian uint16
opcode, zero through eight
([INTERP.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L106-L116),
[dispatch](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L161-L182)).
All short operands below are unsigned where the assembly
zero-extends them. Vectors occupy 12 bytes (three fixed-point
components); UVL uses 12 bytes per vertex. Let n be the
declared point/vertex count and q = (n & ~1) + 1 = 2*floor(n/2)+1.
q is the number of 16-bit index words including the single pad
word for an even vertex count.

| Opcode | Command | Bytes | Fields relative to command start |
|---:|---|---:|---|
| 0 | EOF | 2 | End current list, return to caller |
| 1 | DEFPOINTS | 4+12*n | count +2, vectors +4, destination indices 0..n-1 |
| 2 | FLATPOLY | 30+2*q | n +2, point on plane +4, normal +16, color +28, n indices +30 |
| 3 | TMAPPOLY | 30+2*q+12*n | same point/normal/indices as 2; local texture +28, UVL starts +30+2*q |
| 4 | SORTNORM | 32 | unused short +2; normal +4, point +16, front relative offset +28, back +30 |
| 5 | RODBM | 36 | local texture +2, top point +4, width field +16, bottom point +20, width field +32 |
| 6 | SUBCALL | 20 | angle index +2, position +4, relative child offset +16, unused short +18 |
| 7 | DEFP_START | 8+12*n | count +2, starting point index +4, pad +6, vectors +8 |
| 8 | GLOW | 4 | glow index +2 |

Evidence: [point definitions](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L214-L242),
[flat](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L244-L297),
[textured](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L309-L412),
[sort](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L414-L453),
[rod](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L455-L476),
[subcall](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L479-L509),
[glow](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L299-L306).
The table labels rod fields by byte position: the DOS handler
passes +16 as bottom width and +32 as top width; this study
does not infer geometry or validate width values. The
producer's initialization walk uses the same sizes and
converts flat color indices before PIG serialization
([INTERP.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L524-L656));
do not re-run color conversion or impose a POF color rule
on these PIG bytes.

For a triangle, q=3, flat size 36, textured size 72.
For four vertices, q=5, flat size 40, textured size 88.
The pad word is skipped, not a fourth/fifth point index.
Normal polygon counts must be >=3 (producer checks) and
<=25 (physical pointer list capacity); the debug draw
assertion rejects n>=25, a stricter debug expectation.
The downstream clipper's 100-point capacity is not the
interpreter's 25
([INTERP.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L149-L153),
[debug checks](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L260-L275),
[producer checks](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L541-L586),
[3D.INC](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/3D.INC#L115)).
A zero-point definition enters a decrementing loop with
no initial zero check, so require n>=1 and n<=1000-first,
first<1000 (first=0 for opcode 1), using the physical
robot_points[1000] allocated by the normal caller
([POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L138-L143)).
Every polygon point number must be <1000 and defined
before its potential read. Every opcode 3 or 5 texture
index must be <n_textures, which #144 already bounds by
50; it indexes the local texture list, not GameBitmaps
directly. The producer checks highest textured polygon
index+1 against the allocation count, but equality is
an observed producer invariant, not the new consumer
bound ([POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L705-L724)).
SUBCALL with supplied angles indexes anim_angles[10]
([INFERNO.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/INFERNO.H#L43),
[OBJECT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L394-L400)); model_count
and animation compatibility are additional semantic checks.

### Control flow and definition availability

Each non-EOF advances to p+size. SORTNORM calls both
p+front and p+back (back then front when facing, otherwise
front then back) before resuming at p+32. SUBCALL pushes
an instance transform, calls p+delta, pops it on return,
then resumes at p+20. EOF returns from the current list.
Relative operands are unsigned 16-bit. For the structural
model, require delta>0, target has at least two bytes
inside the same payload, and no overlap of independently
decoded instruction spans. Normal forward edges strictly
increase addresses; therefore the reachable instruction
graph is acyclic. The conceptual return is maintained by
the call stack, not a backward encoded jump.
Acyclicity does not bound total repeated work: a shared
child called twice can double the execution cost at each
nesting level. The research analyzer resolves each
address once, checks spans without requiring all bytes
to be instructions, and computes costs/depths in reverse
address order (execution count saturates at 2^63-1).
No canonical alignment/padding contents or arbitrary
reference-sized global limit is asserted. Forward checked
subtraction before addition is needed in C89. Unknown
opcodes and truncated commands are failures.

![Synthetic command graph and byte positions](../research/figures/d1-polygon-command-stream.svg)

The exact synthetic stream pictured is 186 bytes:
offsets 0 DEFPOINTS n=3, 40 SORTNORM +34/+72,
72 EOF, 74 FLATPOLY n=3, 110 EOF, 112 TMAPPOLY n=3
texture 0, 184 EOF. Both children consume defined points.
It executes seven commands, with nested call depth one.
The EOF at 72 is the caller continuation, not the end
of the model allocation.

The point list is global scratch shared by nested calls;
it is not saved/restored with the instance transform.
For normal rendering define a bitset summary (R,D),
where R are indices required upon entry and D are
indices defined during execution. For sequential lists:

```text
R(A;B) = R(A) union (R(B) minus D(A))
D(A;B) = D(A) union D(B)
```

SORTNORM merges both possible orders: union the required
sets for A;B and B;A and union their definitions, then
compose with the continuation. SUBCALL composes one child
and continuation; EOF has empty R,D. Point definitions
always execute; polygons may be culled, so include every
potential point read. Each standalone entry should have
empty R if started without any reliance on prior draws.
This is a must-define model, not proof that a point's
coordinates were computed in the correct transform or
that clipping/geometry/normals are mathematically valid.
Whole-object root zero and each declared root are
inventoried independently. The authoring min/max reader
and morph min/max reader expect opcode 1 or 7 at each
declared root ([POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L638-L680),
[MORPH.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L171-L203)); the
whole-object entry need not begin with a point definition.

There are two different stack resources. SORTNORM and
SUBCALL consume interpreter call depth; only SUBCALL
consumes one 3D instance-stack entry. The DOS physical
instance stack has five entries
([INSTANCE.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INSTANCE.ASM#L65-L71),
[save context](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INSTANCE.ASM#L99-L125)).
Whole-model draw already starts one instance; selected
submodel draw starts one extra context. Thus the
normal top-level budget is at most four nested SUBCALLs,
or three from a separately drawn entry, assuming no
additional caller contexts. Do not confuse that with
the much deeper sort-call stack. Actual surrounding call
contexts/stack budget require separate verification.

GLOW sets a pending index only with a non-NULL glow
pointer; a later facing textured polygon can read the
index and reset it ([INTERP.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L299-L306),
[read/reset](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L330-L340)).
The usual object renderer passes a single scalar address
([OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L618-L673)); zero is the
only valid consumed index for that caller. Do not invent
a blanket shape/texture condition from GLOW; caller
and conditional consumption analysis is distinct.
The research tool inventories the operand, not full
pending-glow-state validity.

### Registered 1.5 inventory (fingerprint matched)

| Opcode | Unique reachable instructions |
|---|---:|
| EOF | 1529 |
| DEFPOINTS | 0 |
| FLATPOLY | 525 |
| TMAPPOLY | 3464 |
| SORTNORM | 671 |
| RODBM | 0 |
| SUBCALL | 109 |
| DEFP_START | 187 |
| GLOW | 6 |
| Total | 6491 |

78 models, 187 declared submodel roots, no repeated root
addresses and no commands exclusively reachable from
separate roots. All 187 roots start with point definitions,
all are reached from byte zero. At byte zero 55 models
start with DEFP_START and 23 with SORTNORM (their
descriptor root[0] differs from zero). Of 109 SUBCALLs,
43 targets differ from the matching declared submodel
root, all 43 start with SORTNORM and subsequently reach
that root. The remaining 66 target the matching root
directly. No angle index beyond declared submodels
(reference observation, not a requirement that offsets
be identical). Requiring equality would reject retail
models. No duplicate sort targets or repeated command
execution per modeled entry in this reference, but the
synthetic test covers legitimate shared call targets.

397170 decoded bytes out of 397544 allocated payload
bytes, 374 skipped bytes in 187 two-byte runs (156 trailing
bytes over all models); no overlapping spans, no odd
command addresses. Do not require EOF at the last byte,
or all bytes decoded, or even addressing solely from
this inventory. No missing point definitions in the
78 whole-model and 187 independent-entry summaries.

| Quantity | Maximum observed |
|---|---:|
| Payload per model (bytes) | 31168 |
| Unique instructions per model / executed per entry | 457 |
| Submodels per model | 9 |
| Nested interpreter calls | 32 |
| Nested SUBCALL contexts from whole root / separately drawn roots | 4 / 0 |
| Relative call displacement (bytes) | 20640 |
| Points per definition / exclusive definition endpoint | 407 / 407 |
| Referenced point index | 406 |
| Vertices per polygon | 10 |
| Texture-list index | 5 |
| SUBCALL angle operand | 8 |
| GLOW operand | 0 |

### Morph is a separate consumer

Morph has 200-element vector/delta/time arrays
([MORPH.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.H#L65-L74)),
reads the declared root definition's starting index
and count ([MORPH.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L211-L243),
[update](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L280-L319)), then passes
an alternate vector pointer to a modified interpreter
([MORPH.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L524-L537),
[INTERP.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L710-L737),
[alternate dispatch](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L962-L989)).
Eight declared root definitions exceed the morph
array capacity, none end exactly at 200. This does not
establish that those models are ever morphed. No global
200-point restriction on the normal interpreter.

The morph fan loop for a textured polygon with n>3 reads
another U,V pair after drawing its last triangle:
the final read is 8 bytes beyond that command's UVL
array, not used for another draw
([INTERP.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L866-L924)).
Of 1808 such textured commands in the inventory, 18
would have that hypothetical read extend beyond the
model payload if this morph handler were invoked.
Source/extent observation only: actual morph eligibility,
memory allocation layout, extra index fetch, and
runtime execution have not been tested. Do not reject
the normal reference from this finding.

### Reproduction and next increment

76 source-derived synthetic checks passed, including
all opcode sizes, 25/26, point/texture/angle bounds,
EOF/truncation, overlapping spans, relative offset zero,
two sort orders, different whole/submodel entries,
SORTNORM wrapper SUBCALL, shared child and saturating
call cost, and the exact diagram. Five identical
reference PIG occurrences, archive SHA-256 unchanged.
Only aggregate counts; no private bytes published.
See [tools README](../../modern/tools/README.md) and
[research journal](../research/DESCENT_TECHNIK_UND_MATHEMATIK.md).

Next C89 increment: implement bounded normal-command
decoding/traversal (model-relative roots, operand spans,
forward calls, continuation, local table bounds,
nonoverlap; explicit bounded work/stack policy). Keep
definition-flow, context/glow and transform semantics
separable if needed for a small DOS/Win16 memory budget;
test the reference before turning any conservative
resource policy into a write gate. The measured maxima
are not general format capacities. Do not recurse
unboundedly on untrusted data or allocate by unchecked
payload size. Separate morph eligibility/reads, LOD,
network and overrides, geometric consistency and
cache lifecycle. No C89 change, no platform build,
original game runtime or complete private save matrix.


## C89 normal polygon stream structure (following #145/#146)

The shared reader now visits each model payload before consuming the
fixed tail. The descriptor pass establishes the exact payload sum
and 6640-byte tail; a second pass reads the first 52 descriptor bytes
(count, size and ten entry offsets) and byte 730 (texture count).
Each command read is confined to its own payload. No model-sized
allocation, no new retained metadata, no writer change.

The C89 decoder implements the nine normal-interpreter lengths above.
Counts, physical point slots (1000), polygon pointer capacity (25),
local texture indices (count <= 50), and physical angle slots (10)
are checked. Both SORTNORM displacements and the SUBCALL displacement
must be positive unsigned words and fit inside the payload, leaving
space for an opcode. For every non-EOF instruction, its continuation
must likewise leave space for an opcode. Coordinates, colors, UVLs,
padding and the GLOW operand are not interpreted; their required
extent is checked. These are structural checks, not a rendering test.

### Bounded traversal

Initialize a pending set with byte zero and every declared submodel
entry. Maintain it as a descending sorted, deduplicated array of
offsets; pop the smallest. Decode that instruction, add its
continuation (except EOF) and both potential SORTNORM calls or the
SUBCALL target. All edges advance strictly in byte address.
Inductively, no processed start can be reinserted, and no later
instruction can start before an earlier processed instruction.
Track only the previous exclusive end; a popped address less than
that end is an overlap (including entry into an operand).
Unreachable gaps and duplicate pending entries are permitted.
EOF terminates its list, not other pending lists. This checks the
actual graph of potential instructions, not a recursively expanded
execution trace.

See the [186-byte synthetic example](../research/figures/d1-polygon-command-stream.svg):
addresses 0, 40, 72, 74, 110, 112, 184 are decoded in that order;
both branches and the caller's continuation are reached. The C89
test uses exactly these offsets.

To keep workspace and work predictable for 16-bit consumers,
reject a model requiring more than 128 pending offsets or more
than 65536 distinct decoded commands. These are conservative
validator **policies**, not claims about POF format limits or
original runtime stack limits. A structurally valid but larger
graph may be rejected. The fingerprint-matched retail maxima
are 17 pending offsets and 457 distinct commands. The additional
explicit array workspace at the deepest new call path is
128*sizeof(unsigned long)+52+80 bytes (644 on a 32-bit-long ABI,
1156 on LP64), plus scalars and compiler stack layout. No recursion
or allocation proportional to file size. Each model uses 53
additional logical descriptor-read bytes, then only the necessary
command header/index bytes (2/4/8 for EOF/DEFPOINTS/DEFP_START,
30+2n for polygons, 32/4/20/2 for SORTNORM/RODBM/SUBCALL/GLOW).
This is not a physical disk-I/O or platform stack measurement.

### Verification

Strict C89 + UBSan: 871 checks, zero failures (previously 735).
Differential against merged #146 and the independent Python graph
decoder, with set-based frontier tracking:

| Matrix | Accepted | Rejected | Total |
|---|---:|---:|---:|
| Synthetic commands | 90 | 167 | 257 |
| Frontier / command policy boundaries | 2 | 2 | 4 |
| Fingerprinted Registered 1.5 | 812 | 1701 | 2513 |

All expected results and accepted diagnostic stdout match. Every
declared root of all 78 reference models is mutated; representative
opcodes, counts, point/texture/angle operands, call offsets, adjacent
payload boundaries and root-count fields as well. All nine opcodes
covered synthetically, including those absent from the reference.
Five matching reference occurrences, unchanged archive SHA-256.
Earlier synthetic matrices also passed (see
[tools README](../../modern/tools/README.md)).

Still separate: must-define dataflow (e.g. an in-range point may
never have been defined), correct transform/instance and GLOW
consumer context, repeated-execution cost and runtime stacks,
morph eligibility, LOD and alternate lists/overrides, network
and cache lifecycle. No original game execution, platform
build or full private save matrix in this increment; not closure
of #54. Next step: design bounded C89 must-define summaries
using bitsets; establish and test resource policy before enforcement.


## Normal point use before definition — [PR #148](https://github.com/ixylon88/DescentMaster-Revival/pull/148)

This extends the structural predicate of #147. The normal interpreter
shares its transformed point array across nested calls; definition
operations populate point slots, and potential polygon draws read
them. See the pinned
[normal interpreter](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L214-L509)
and [whole/separate model draws](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L584-L613).
This is a conservative independent-entry normal-mode check: byte
zero and every declared root must work without borrowing previously
transformed points. It does not prove correct coordinate spaces,
visibility, morph validity or actual runtime execution safety.

For a list, R is the set of slots required to be defined at entry
and D the slots always defined before return. Both are 1000-bit
sets (125 bytes each). Definitions never remove a slot from D;
a polygon adds each of its used slots not already in D to R.
Later definitions do not clear earlier requirements.
The original sequential rule from #145 is implemented directly:

```text
R(A;B) = R(A) union (R(B) minus D(A))
D(A;B) = D(A) union D(B)
```

SUBCALL composes the child summary with the current summary.
SORTNORM may execute either child first. The union of both order
requirements simplifies to R(A) union R(B):
each branch can be first, so each needs its own requirements met
before the pair starts. The definitions are D(A) union D(B).
Compose the pair as one operation with the prefix and continuation.
EOF contributes no requirements or definitions. RODBM and GLOW
do not consume transformed point indices in this model.

[Illustrated example](../research/figures/d1-sort-point-definitions.svg):
A defines {0,1,2}, B needs {0,1,2}. Starting with {1,2,3},
A then B is safe but B then A is not. Both orders are necessary,
even though the final defined set would be the same on success.
The C89 test changes DEFP_START's first index from 0 to 1,
and also swaps both encoded branch targets.

### Segment summaries, not expanded interpreter traces

During the previous ascending structural sweep, additionally
record all distinct entry addresses (byte zero, declared roots,
call targets). Record a use for every call edge (including two
identical SORT targets), and a use if the preceding non-EOF
instruction has its continuation at a recorded entry. A later
forward edge cannot discover a new entry at an earlier address,
so all references are known when that address is processed.

Now iterate entries in descending address order. Decode commands
forward from each entry, stopping at EOF or at the next recorded
entry, in which case compose that entry's already-computed suffix.
Both call targets are higher than their source and therefore
already summarized. Disjoint segments partition reachable
commands; each decoded command is visited once in each pass,
including a heavily shared callee. The second pass enforces
command/count/extent limits again and verifies consumed references.
Required bits must be zero at every independent root.

Store only summaries still needed by lower-address consumers.
After composition, decrement the use count for each consumed
edge; release a slot at zero. Empty (R,D) is represented by a
single shared zero summary and needs no pool slot. For identical
targets, compose before decrementing both counts. Roots are
checked when calculated, not counted as synthetic call consumers.

### Workspace and validator policy

Maximum 256 distinct entry addresses and 32 live nonempty
summary slots per model; fingerprinted reference maxima are
115 and 14. These are rejection policies for bounded resources,
not original format constraints. A larger otherwise valid model
may be rejected. The previously established 128 pending-offset
and 65536 distinct-command limits still apply. The entry table
contains two unsigned longs and two bytes per entry (plus ABI
padding), an 8000-byte fixed summary pool, 32 occupancy bytes,
and the entry count. Allocate one fixed-size ModelFlow on the
heap only if there are models, reuse it for all models and free
on every exit path. Allocation failure rejects. With ordinary
32-bit-long, 4-byte struct alignment and 32-bit int, this is
11108 bytes; with 16-bit int and 2-byte alignment about
10594 bytes. ABI estimates, not measured DOS/Win16 builds.
One additional 250-byte temporary summary (stack) and a static
250-byte zero summary. The previous pending array is not live
during summary evaluation. No allocation proportional to payload
size, no recursion, no retained metadata or writer change.
The second pass rereads the same limited command header/index
fields; not point vector/UVL payloads. This is logical I/O,
not a disk timing measurement.

### Verification

Strict GCC C89/UBSan: 974 checks, zero failures (baseline 871).
Differential comparison uses merged #147 for earlier predicates,
the independent #145 per-instruction summaries, and a lifetime
oracle based on lowest-address consumers rather than C refcounts.

| Matrix | Accepted | Rejected | Total |
|---|---:|---:|---:|
| Four synthetic models and mutations | 103 | 253 | 356 |
| 300 seeded small DAGs + shared-call case + four policy boundaries | 107 | 198 | 305 |
| Fingerprinted Registered 1.5 | 776 | 1737 | 2513 |

All expected outcomes match, including unchanged accepted stdout.
All 300 generated programs were also checked by direct small-graph
execution in both sort orders, independent of summary algebra.
The shared-call fixture doubles call expansion for 64 levels
without expanding the trace during validation. The entry and
live-slot policies were checked at 256/257 and 32/33. All 78
retail models pass; 36 of the earlier 812 accepted reference
mutation trials now fail the stricter point-definition predicate.
Five fingerprint-matched archive occurrences, archive SHA-256
unchanged. All earlier synthetic object/Eclip/bitmap/RLE/sound
matrices passed. See [reproduction](../../modern/tools/README.md).

No actual original game execution, local platform build or full
private save matrix. Still unresolved: actual instance-stack and
runtime-call/work budgets, pending GLOW consumer context, morph,
LOD/alternate texture lists and network/overrides, geometry
and cache lifecycle. Not closure of #54.


## Normal interpreter execution and instance budgets — [PR #149](https://github.com/ixylon88/DescentMaster-Revival/pull/149)

The #148 segmented point-flow pass now also summarizes executed
commands, nested interpreter calls and nested instance contexts.
These are three different quantities, not the number of distinct
decoded instructions in #147.

### Source evidence

Rechecked the pinned D1 source at
f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
- [INTERP.ASM lines 161–183](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L161-L183):
  normal continuation dispatch jumps; call dispatch calls. EOF
  returns ([lines 193–215](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L193-L215)).
- [SORTNORM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L414-L453):
  both target lists are called in either order. Each returns
  before the next one starts. No new instance context.
- [SUBCALL](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L479-L509):
  starts an instance, calls one list, restores the caller
  instance, then continues.
- [INSTANCE.ASM, capacity](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INSTANCE.ASM#L65-L71)
  and [saving the context](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INSTANCE.ASM#L99-L125):
  five entries, each twelve 32-bit components (48 bytes);
  the max-depth break is debug-only.
- [POLYOBJ.C: draw_polygon_model](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L584-L613):
  one outer instance for the entire draw; an extra instance
  for each separately selected submodel, released after that
  submodel returns. The permitted nested SUBCALL peak therefore
  depends on the entry type.

Source blob IDs (read via GitHub, not copied into this repository):
INTERP.ASM c0728b4c99799c6ad8ec22fe91f557dae3b04c9d,
INSTANCE.ASM 60d0c488663bc41bb9df7fd5bad22c24255a72cc,
POLYOBJ.C 9776ff78dd36a92e6e13c41cad607da45a70ada0.

### Three scalar summaries

For a normal list denote C as the number of executed opcodes
(including EOF), H as the peak number of nested interpreter calls
(excluding the entry call), and I as the peak simultaneous SUBCALL
instances introduced inside the list (excluding external caller
contexts). For sequential segments, C adds, H and I take maxima.
For EOF the summary is (1,0,0). For an ordinary instruction and
continuation Q it is (1+C(Q), H(Q), I(Q)). For call instructions:

```text
SORTNORM(A,B); Q:
    C = 1 + C(A) + C(B) + C(Q)
    H = max(1+H(A), 1+H(B), H(Q))
    I = max(I(A), I(B), I(Q))

SUBCALL(A); Q:
    C = 1 + C(A) + C(Q)
    H = max(1+H(A), H(Q))
    I = max(1+I(A), I(Q))
```

Both SORT orders produce identical cost and peak depths, because
they both execute and return sequentially. Even identical call
targets count twice in C, but peak depths never add merely
because siblings run sequentially. A tail continuation into a
recorded entry adds its C without adding a call or instance.
No recursive trace expansion. For example, 14 identical-target
SORT levels, each with its own EOF continuation, and the leaf
GLOW/EOF give C(0)=2 and C(k)=2+2*C(k-1); C(14)=65534.
Adding two GLOW instructions to the outer continuation gives 32
distinct instructions yet 65536 executions. One more gives
65537; the exact boundary is a C89 and Python differential test.
[Diagram](../research/figures/d1-polygon-execution-budgets.svg).

### Enforced limits and scope

The instance stack has five physical entries. For the ordinary
draw_polygon_model contexts above, the whole-model entry (byte
zero) must satisfy I <= 4 and each declared independent submodel
entry I <= 3. Mark full/separate roots independently; if byte
zero also is a declared root, the separate bound applies.
Separate entries are checked even when unreachable from byte zero.
A caller using additional external instances would require a
stricter budget; no proof for arbitrary call sites or morph.
Each selected submodel is checked independently, not a claimed
aggregate per-frame work bound.

Independently reject more than 65536 executed opcodes per entry
or more than 64 nested interpreter calls. These are conservative
validator policies, not file-format limits or the measured
physical CPU-stack size. The runtime's retained return address
and saved EBP are 8 bytes per nested SORT/SUBCALL (32-bit DOS),
but external frames, temporary registers, clipping and rasterizer
calls consume additional stack. C counts opcodes, not point
rotations, pixels or actual wall-clock render time. The previous
distinct-command, pending-frontier, entry-table and live-point-set
limits remain. Checked subtraction before adding C or depth
prevents overflow; all quantities are monotone in included
children, so excess in any reachable partial summary cannot be
made safe by a surrounding list.

Store C (unsigned long), H and I (unsigned char) per existing
entry record, including entries whose R,D point summary is empty.
The existing summary lookup already finds the entry, so no
additional reads, recursion, allocations or lifetime tables.
With 32-bit long and ordinary 4-byte alignment, the entry record
is now 16 bytes (previously 12), the fixed ModelFlow workspace
12132 bytes (previously 11108: +1024). With 16-bit int and
2-byte alignment, estimated 12130 bytes (previously 10594).
Small additional scalar accumulator; no retained metadata or
writer change. ABI estimates, not measured platform builds.

### Verification

| Maximum observed | Whole-model entries | Separate entries |
|---|---:|---:|
| Executed commands | 457 | 457 |
| Nested interpreter calls | 32 | 32 |
| Nested SUBCALL instances | 4 | 0 |
| Including normal external contexts | 5 | 2 |

All 78 registered 1.5 models pass. Strict GCC C89/UBSan:
1007 checks, zero failures (baseline 974).

| Differential matrix | Accepted | Rejected | Total |
|---|---:|---:|---:|
| Seven synthetic models and mutations | 138 | 323 | 461 |
| 300 seeded DAGs + 16 execution cases | 119 | 197 | 316 |
| Fingerprinted reference | 767 | 1746 | 2513 |

All expected outcomes and accepted stdout match merged #148
plus the independent #145 per-command summaries. All 300 small
generated DAGs were additionally traced directly (both global
SORT order choices) to check C,H,I without summary composition;
both order choices have identical counts/peaks. The large shared
graph is never expanded. Nine of the previously accepted 776
reference mutation trials now fail these limits. The earlier
256/257 entry-limit fixture was redesigned into four sibling
groups so it isolates the entry limit without violating the new
runtime stack budget. Tests include aliased/independent separate
roots, sibling return, tail continuation, 64/65 nested SORTs,
mixed SORT/SUBCALL, and exact 65536/65537 expanded counts.
Five fingerprint-matched archive members; archive SHA-256
unchanged. All earlier synthetic object/Eclip/RLE/bitmap/sound
matrices passed. [Reproduction](../../modern/tools/README.md).

Not a proof of all runtime stack contexts, render performance,
GLOW, morph/LOD/network/override, geometry or cache lifetime.
No local platform build, original game run or complete private
save matrix. #54 remains open.


## Normal GLOW: caller and pending-state dataflow — [PR #150](https://github.com/ixylon88/DescentMaster-Revival/pull/150)

### Source-derived behavior

Rechecked the pinned D1 source at
f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
- [INTERP.ASM, global state](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L123-L125)
  and [normal entry](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L190-L210):
  a fresh normal interpreter invocation saves the caller's
  glow_values pointer and initializes the 32-bit pending index
  glow_num to -1.
- [GLOW handler](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L299-L306):
  if the pointer is NULL, skip the assignment. Otherwise clear
  EAX, read the low 16-bit operand and store the zero-extended
  result in glow_num. Important clarification of #145: the
  internal dword sentinel -1 is not an encoded uint16 sentinel.
  0xffff becomes 65535, and 0x8000 becomes 32768.
- [TMAPPOLY handler](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L310-L339):
  the normal-facing test occurs first. A non-facing polygon skips
  the read and leaves the pending index unchanged. A facing
  polygon with a nonnegative pending index reads a 32-bit fix
  value from glow_values[index] and resets pending to -1, before
  the actual rasterizer call. This is conditional on facing,
  not on whether a later clipping/draw actually produces pixels.
  A second GLOW replaces the pending index; EOF may leave it
  unused. FLATPOLY and RODBM do not consume it.
- [SORTNORM and SUBCALL](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L414-L509)
  call lists with the same global pending state. Return does not
  save/restore this value. Both possible SORT orders must be
  considered. A tail entry does not reset pending.
- [OBJECT.C, normal object draw](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L613-L674)
  supplies the address of one fix scalar (engine_glow_value),
  including normal, override, network alternative and inner
  weapon model draw paths. Cloak fading uses another single
  scaled scalar; [cloaked draws](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L596-L610).
  Thus index zero is the only valid consumed index for this
  caller. [POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L584-L613)
  forwards the pointer for whole and separately selected
  submodels, each a fresh interpreter invocation. The
  [model-to-bitmap helper](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L775-L778)
  passes NULL, for which all GLOW assignments are ignored.

Scope: validate every model for potential use by the scalar
normal object caller (conservative, not an exhaustive set of
actual call sites or a guarantee that every model is drawn in
that context). A NULL-only model could work despite a consumed
nonzero operand under the scalar abstraction. No blanket
rejection of every nonzero encoded GLOW word. The morph
interpreter [changes four handlers](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L962-L989)
and its textured handler does not use the normal GLOW read;
morph caller/global-state/eligibility remain separate.
Source blob IDs (read from pinned GitHub, not copied):
INTERP.ASM c0728b4c99799c6ad8ec22fe91f557dae3b04c9d,
OBJECT.C abecf7abceb472073d56a69375a301185520a731,
POLYOBJ.C 9776ff78dd36a92e6e13c41cad607da45a70ada0,
3D.H 562c0b387e57f8ea316d17a46c32cfd5fef9c348.

### What the value means

The caller calculates engine_glow_value as a baseline fixed-point
f1_0/5 and, for physics objects, adds four fifths of a ratio:
local thrust-controlled player thrust magnitude / maximum thrust,
otherwise speed magnitude / i2f(50). This is the source arithmetic
with fixed-point rounding and no new clamping assumption. The
fading cloak branch scales both the model light and glow scalar.
See [OBJECT.C lines 509–513, 626–638](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L626-L638).
Without a pending glow the normal textured light calculation is
approximately L = model_light * (1/4 + 3/4 * (-dot(view_forward,
surface_normal))), with the original fixed-point operations.
With pending glow it uses the indexed value instead. It writes
L to each vertex UVL record before textured drawing
([INTERP.ASM lines 330–362](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L330-L362)).
The opcode itself is a surface-light override, not a new dynamic
light source or post-processing bloom. This validation does not
interpret numerical lighting values or verify rendering.

### Three states plus absorbing error

For a non-NULL scalar caller define the pending-state classes:
N = off (-1 internally), Z = index zero, B = index 1..65535.
E denotes a potentially unsafe read (absorbing error). A list
maps each input state to a set of reachable successful exit
states plus E if any path errors. Both facing/skipped alternatives
are considered independently (conservative; actual normals,
transforms and camera may constrain realizability).

| Operation | Incoming N | Incoming Z | Incoming B |
|---|---|---|---|
| EOF, FLATPOLY, RODBM, point definitions | N | Z | B |
| GLOW 0 | Z | Z | Z |
| GLOW nonzero | B | B | B |
| TMAPPOLY | N | N or Z | B or E |

For TMAPPOLY, the B exit represents a skipped face; E the
possible read on a facing face. Z may be retained or consumed.
E propagates through all subsequent operations including GLOW.
The NULL-pointer context starts in N and GLOW is identity,
so never produces a read from the scalar pointer.

For sequential lists A;B, compose their relations as
F(A;B)(s) = union over t in F(A)(s) of F(B)(t), with E -> E.
SUBCALL uses the child's relation followed by continuation.
SORTNORM composes A;B and B;A separately, then unions their
results before composing with the continuation. Merely unioning
the child relations would miss sequential effects (even when
both targets are identical). The #148 point summaries and #149
runtime metrics remain unchanged. Only the independent entry
row for N is required to exclude E. Leaving B at EOF, or
overwriting it before any potential read, is allowed. A fresh
external call resets N; a SUBCALL or suffix does not.

[Diagram](../research/figures/d1-glow-pending-state.svg):
A sets index 1 and B is TMAPPOLY. With no incoming index,
B then A can leave index 1 unused at EOF; A then B can attempt
a bad read. Swapping encoded sort offsets cannot remove that
possibility. A second call of a shared child can also see the
pending index left by the first. Both cases are tested.

### C89 implementation and cost

In the existing reverse entry pass store three byte masks per
entry (one mask per input state, bits N/Z/B/E), including an
entry whose point sets are empty. Sequential composition is
constant-size, no call expansion. Both sort orders are composed
before the shared summary slots are released. Each root starts
in N. No additional graph traversal, retained metadata or writer
change. The structural pass still extent-checks GLOW. The
summary pass now reads its two operand bytes: for the retail
inventory six commands, 12 additional logical bytes; no
measurement of actual disk I/O.

With 32-bit long and 4-byte struct alignment entry size grows
16 to 20 bytes (3 new bytes plus padding); fixed ModelFlow
workspace becomes 13156 bytes (previously 12132). With 16-bit
int and 2-byte alignment, estimated 13154 bytes. Small temporary
three-byte relations, no additional allocation; ABI estimates
not local DOS/Win16 measurements.

### Verification

All 78 Registered 1.5 reference models pass. Six GLOW commands
in three models, all operands zero. Three whole entries and
four declared separate entries may leave zero pending at
EOF under conservative facing/order choices; none may leave a
bad pending index or read error. This is not an observed game
frame. All six operands were tested individually at 0, 1,
32767, 32768, 65535: six accepted and 24 rejected.
Strict GCC C89/UBSan 1132 checks, zero failures (baseline 1007).

| Differential matrix | Accepted | Rejected | Total |
|---|---:|---:|---:|
| 11 synthetic models and mutations | 151 | 356 | 507 |
| 350 generated DAGs + 19 focused cases | 205 | 164 | 369 |
| All reference GLOW operand probes | 6 | 24 | 30 |
| Representative fingerprinted reference matrix | 763 | 1750 | 2513 |

All expected outcomes and accepted stdout match the merged
#149 predicate plus the independent per-command set oracle.
The 350 generated graphs also compared concrete unsigned
operand execution for each input state (including two distinct
nonzero values), all possible sort orders and facing/skipped
paths, and verified NULL entry safety. Direct evaluation is for
small synthetic programs only. The shared fourteen-level
GLOW-only graph is summarized without expanding the trace.
Four previously accepted cases in the representative reference
matrix now fail. Five reference occurrences, archive SHA-256
unchanged; older synthetic regression matrices passed.

No local platform build, original-game runtime or complete private
save matrix. No proof of numerical lighting or geometry,
actual morph eligibility, LOD and alternate lists, network,
arbitrary call contexts or cache lifecycle. #54 remains open.
[Reproduction](../../modern/tools/README.md).



## Morph producer eligibility and alternate interpreter (PR #151, research only)

Unlike normal drawing, morphing stages points in an additional
per-object array of 200 vectors, with parallel displacement and
remaining-time arrays. The released source declares five concurrent
morph slots; no free slot means morph_start returns without changing
the object. Sources:
[MORPH.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.H#L65-L82),
[MORPH.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L172-L451).
The initial submodel must begin with DEFPOINTS or DEFP_START and
contain at least one point (find_min_max reads the first vector
before looping). The producer uses first=0 or the encoded unsigned
first index. Its assertion is first+count < 200; physical array
accesses require first+count <= 200. Distinguish the original
assert condition from the exclusive physical bound.

### Which models enter the alternate interpreter?

Two concrete producers in the pinned tree:
[FUELCEN.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L528-L572)
creates an AI robot and selects Robot_info[id].model_num;
[factory choice and start](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L719-L774)
enumerates the bits of the 32-bit matcen robot_flags, then invokes
morph_start for the chosen robot.
[AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2147-L2186)
creates a gated robot with the model from its robot descriptor;
the [boss table](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L399-L401)
contains 13 distinct robot IDs (0, 1, 8, 9, 10, 11, 12, 15, 16,
18, 19, 20, 22). These are positive call-site witnesses, not an
exhaustive whole-program or demo/network proof. Other normal models,
including variants selected through other render pathways, do not
become morph candidates merely by appearing in the PIG.

morph_start switches CT_AI/RT_POLYOBJ to CT_MORPH/RT_MORPH
and stores the original control, movement and physics. Root zero
starts first. Its initial points are projected toward a small
bounding box; child points start at zero in their own coordinate
space. Approximate direction and distance use fixed-point quick
normalization and a rate of 3 units/s. A point is integrated with
the elapsed frame time until its timer expires, then snapped to the
target. Completing a parent marks it visible and starts all
children. Completion of all active submodels restores the original
state. [MORPH.C update and draw](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L280-L383).
The separate draw walks the active parent tree (including completed
parts), sorted using each child's separating normal, with an
external object instance and nested child instances.
[MORPH.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L455-L569).
Parent byte zero must not refer back to any declared node in this
tree; every other declared node should reach zero without a cycle.
Completed and animated parts share the same point storage, so
overlapping root ranges are suspicious even after one part completes.
The normal independent point-flow test remains necessary.

The save producer explicitly finalizes live RT_MORPH objects
before serializing the object array, restoring normal state or
marking an object without morph data dead and neutralizing its
control/movement. See [STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L685-L710).
This supports investigating actual runtime producers instead of
assuming a save contains the transient point arrays. No new
save-side rule is added here.

### Four replacement handlers and two distinct point indices

[INTERP.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L710-L737) replaces
the two point definitions, and
[alternate dispatch](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L962-L989)
also substitutes flat/textured polygon handlers. SORTNORM,
RODBM, SUBCALL and GLOW remain shared. Morph calls begin at the
declared submodel entry (not necessarily whole-model byte zero).
They pass the address of morph_vecs[root.first]. Every point
definition encountered in this invocation reads from that same
base, even within a shared call; DEFPOINTS writes rotated points
starting at zero, DEFP_START at its own encoded destination index.
For a later definition of m points the source range is therefore
[root.first, root.first+m), not [definition.first, definition.first+m).
A later definition may read beyond that root's initialized prefix
even if its destination fits the normal 1000-point table.
The alternate textured handler calculates surface light itself,
does not consume the normal GLOW value; morph entry does not
initialize the normal GLOW globals. Keep shared-handler state and
actual caller conditions separate. No GLOW, RODBM, SUBCALL or
additional point definition was reachable from any declared
separate entry of the 24 candidate robot models in the reference.

### Triangle fans and the unused final read

Flat/textured morph handlers split n-gons into n-2 triangles with
a fixed first vertex. For example a quadrilateral is drawn as
(0,1,2), (0,2,3). For n>3 the assembly advances the last vertex
after *every* iteration, including the last; it fetches one extra
16-bit point index at polygon_offset + 30 + 2*n and computes a
point pointer, which is not used to draw another triangle.
For even n this is the padding word. For odd n it reads the next
word (textured: first U word; flat: following opcode). The normal
decoder already bounds the command and its continuation. A
textured fan also advances U,V and fetches one additional pair
of 32-bit values starting at polygon_offset + command_size,
with exclusive end +8, after the final draw.
[Fan loops](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L739-L955).
It does not read a third light component there; the computed
morph surface light is reused. The three-vertex shortcut does
not make this extra index/UV fetch.

[BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C#L150-L156) allocates
model_data_size bytes for each model. Even if allocator rounding
happens to make more bytes accessible, a read crossing this logical
extent is not justified by the model format. The fetched final
values are not subsequently consumed in drawing that fan. This is
a historical out-of-extent read, not evidence of a corrupt UV
field, and not proof of an observed DOS fault. A safe independent
consumer should omit the unused final advance; a format validator
must not require invented padding or reject the reference
merely to accommodate the historical access.

### Static reference results

The read-only inspector maps all 24 declared robot records to
24 distinct model indices (conservative set for custom level
flags). It then pairs the five fingerprint-matched PIG occurrences
with the HOGs in their own installation directories, deduplicates
by SHA-256 (two HOGs, 30 distinct RDLs), and reads 79 matcen records.
For RDL LVLP v1 / game fileinfo v25 the game data pointer is at
byte 12; the packed 119-byte game_fileinfo's final three i32s
(offset 107) are the matcen offset, count and record size.
Matcen records are 16 bytes, flags the first unsigned 32-bit word,
maximum 20 centers. See
[GAMESAVE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESAVE.C#L423-L452),
[explicit read](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESAVE.C#L1249-L1278),
[matcen loader](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESAVE.C#L1461-L1476),
[FUELCEN.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.H#L221-L233).
Only record extents and used robot flag range are checked, not
trigger reachability or whether a spawn actually happened.
18 distinct robot IDs occur in those masks; the 13 boss gate
IDs are a subset. Models corresponding to that union are
0, 2, 3, 5, 9, 11, 14, 16, 18, 19, 20, 24, 25, 28, 30, 32,
34, 36.

| Metric | All models (hypothetical) | Declared robot models | Built-in factory or boss candidates |
|---|---:|---:|---:|
| Distinct models | 78 | 24 | 18 |
| Separate entries | 187 | 124 | 94 |
| Maximum exclusive point end | 407 | 160 | 142 |
| Root point ranges over 200 | 8 | 0 | 0 |
| Textured fans (unique commands) | 1808 | 667 | 525 |
| Unused final U/V reads crossing payload | 18 | 5 | 4 |

All 187 entries begin with a point definition; ranges within
each descriptor are disjoint, parent trees rooted, no later
point definition or SUBCALL reachable from a declared entry,
no incoming rotated points required. No extra index read crosses
the payload. The eight excessive root point ends are in five
non-robot models (40, 42, 43, 44, 45). All 24 declared robot
models fit the strict original assertion; candidate UV outliers
are model IDs 7, 14, 18, 24, 34. Only 7 is outside the observed
factory/boss set. The boss subset has three cases (14, 18, 24).
Maximum extra UV extent beyond the allocated payload is four
bytes. These are static command locations, not runtime reaction
or frame counts.

Original source blobs (pinned above):
MORPH.C 6c4d7b123bd0a4749e3c0486300e01de2240564c,
MORPH.H 0ba61af1dc06e659b2b4bf78ee91f338641a475d,
FUELCEN.C 8af10e2644805f1dd41a73df71b24198d386c0bd,
AI.C 85a092e4844ff0f3ff17405438052a91883ce876,
STATE.C 49acde87f394f336ab9167b3970d701ad7494204,
POLYOBJ.H 7bd62b7bb5126dea7f483be3a94c0147fcf10114,
ROBOT.H 348df42c7122178906a5cd9ca2f56ad3f080a4d8,
INTERP.ASM c0728b4c99799c6ad8ec22fe91f557dae3b04c9d,
BM.C 07f0c5dc309cbe5afad84d82c0836b707683d99e,
GAMESAVE.C 60653fc8a80c4f41a5e799bbba13be31b3180f64,
FUELCEN.H 16a7bb4c771d740c2b8c4f6ee27f3d93444d7c2e.
51 synthetic checks plus fingerprinted archive analysis;
[reproduction and exact tool blobs](../../modern/tools/README.md).
No C89 changes in this research increment. Next establish a
bounded candidate-only producer/consumer rule (including parent
tree/instance depth and point-source slices); explicitly keep
the historical unused fan reads a diagnostic, not a new global
format rejection. Additional runtime callers, demo/network,
geometry/cache, LOD and override paths are unproven. #54 remains
open; no original-game runtime or platform build.



## Candidate-only morph source and instance validation (PR #152)

The source evidence in #151 supports a bounded C89 rule for
every model referenced by a **declared** robot definition,
including zero-gun robots and robot types absent from the supplied
level masks. Custom levels can select these types. Do not apply
the morph limits to arbitrary non-robot models or only to the
18 demonstrated factory/boss candidates.

The existing robot record pass now reads the signed-on-disk
model index before the zero-gun early return. A declared index
must be within both the physical 85 slots and declared model
count. Reuse the existing minimum-submodels array: every
declared robot contributes at least one, larger gun/joint
requirements still take the maximum. A zero entry denotes
no declared robot reference. Undeclared slots and zero-gun
animation lists remain ignored. Duplicate robot references
do not repeat model validation. No public metadata change.

### Producer ranges and alternate source summary

After normal graph, extent, point-flow, cost and GLOW checks,
each separate entry of a candidate model must start with
a nonempty DEFPOINTS or DEFP_START. For initial count n and
source base b, require b < 200 and n <= 200-b (checked subtraction),
with all initial half-open ranges [b,b+n) pairwise disjoint.
The released producer's assertion is stricter (b+n < 200);
we deliberately validate the physical exclusive end <= 200,
not impose the historical debug assertion on this retail
format. A boundary case at end 200 is therefore accepted.
An overlapping completed parent still owns visible points, so
a subsequent child is not allowed to reuse its initialization
range. This is conservative lifetime validation.

For the root's reachable opcode graph define M, the largest
count from any point-definition command, including executions
inside SORT/SUBCALL and a tail continuation. Every alternate
definition reads starting from b, irrespective of its rotated
destination index, so require M <= n. This both bounds the
source and ensures that it comes from that root's initialized
prefix, without relying on data initialized by other parts at
particular animation times. Destination bounds remain the
normal 1000-entry table with previous must-define analysis.
A later definition writing destination 999 can read just one
valid alternative point; conversely reading two from a
one-point prefix fails even if both addresses are in the
physical 200-array. Source math and pixel/geometry correctness
are not proved by this rule. See
[MORPH.C producer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L172-L274),
[draw call](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L524-L536) and
[alternate definitions](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L710-L737).

M is composed by maximum for local commands, shared calls
(counts are independent of order) and suffixes. Values larger
than 200 are saturated to 201: no root candidate has a longer
valid prefix. A single unsigned byte per entry retains M
alongside cost/instance metrics, including summaries with no
live point-bitset slot. No recursive expansion or third full
graph pass. The same summaries for non-robot models are
computed but not used to impose the morph limit.

### Parent graph and combined instance count

The root parent byte must not identify any declared submodel,
since the morph loops test parent equality even for index zero.
No canonical sentinel byte is required; it just must be outside
[0,n_models). Every other node's parent chain must reach zero,
without encountering an undeclared node or exceeding physical
instance capacity. The bounded chain walk needs no separate
visited allocation. Let d be its number of edges to root;
the object caller contributes one instance and each edge adds
one. Reuse the normal per-entry maximum instance depth I
(shared SUBCALLs). For every separate morph root require

    1 + d + I <= 5.

This is not the same as the normal two-context separate draw;
the deepest morph hierarchy leaves less available stack.
Sibling instances return before the next child. SORT itself
does not add an instance context. Source:
[MORPH.C tree draw](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L455-L569),
[SUBCALL](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L479-L509),
[INSTANCE.ASM physical capacity](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INSTANCE.ASM#L65-L125).
Normal separate/root budgets remain unchanged, including the
existing conservative independent separate-draw context.
The candidate-only check reads ten parent bytes per model
and at most eight header bytes per separately declared root
after the normal passes; no vectors or UV records read for
this new rule. In the reference at most 24*10 + 124*8 =
1232 additional logical input bytes (not actual disk I/O).
The temporary occupancy bitmap is 25 bytes; no additional
heap allocation. M fits the existing ModelEntry padding at
32-bit-long/4-byte or 2-byte struct alignment and LP64/8-byte
alignment; previous estimated 13156-byte workspace on the
common 32-bit-long ABI unchanged. Added scalar locals and
bounded scratch space are not a measured DOS stack footprint.

The historic unused final index/U/V fetches are **not** made
a new format restriction. The five declared-robot reference
fan sites described in #151 remain accepted. A safe independent
renderer would avoid those fetches; this reader does not render
or alter model data. No new shared-GLOW morph state or runtime
visibility guarantee. Model selection through demo/network,
alternate textures, actual LOD/overrides, geometry/numerical
fixed-point safety and cache lifecycle remain independent.

### Verification

Strict C89/UBSan: 1203 checks, zero failed (baseline 1132).
The old normal-only synthetic fixture intentionally pointed
24 robots at an EOF model; unrelated tests now use a no-robot
normal fixture; robot/gun/joint tests use real independent
point-definition streams with a valid hierarchy. Previous
zero-gun-model and otherwise gun-unreachable-cycle acceptance
tests have intentionally tightened. Four-edge parent paths can
fit, nine-edge paths cannot. No earlier unrelated acceptance
criteria were deliberately relaxed.

The independent Python oracle maps declared model membership,
expands each parent tree from root zero, computes reachable
commands and independent per-command SUBCALL high-water marks,
uses sets for initialized ranges and tests the largest reachable
definition for each root. It composes the new predicate with
the merged #151 C89 reader (all preceding checks). The generated
case seed is fixed at 152; all 400 small programs are accepted
by the previous reader. Focused cases exercise source/destination
distinction, exact end 200, shared call across unequal roots,
both SORT branches, tail into another entry, ordinary-only
whole drawing, candidate membership and tree+SUBCALL depth.
The targeted reference matrix mutates all 24 robot model IDs,
parent bytes and DEFP_START first operands in robot roots,
restoring each mutation. No original geometry exported.

| Differential matrix | Accepted | Rejected | Total |
|---|---:|---:|---:|
| Normal-only synthetic polygon | 151 | 356 | 507 |
| Focused morph | 31 | 30 | 61 |
| Generated morph | 110 | 290 | 400 |
| Targeted reference | 419 | 1309 | 1728 |
| General reference polygon mutations | 496 | 2017 | 2513 |

All expected outcomes agree, accepted output matches baseline,
five matching PIG occurrences and unchanged archive hash.
All 78 original models still pass; max exclusive candidate
point end 160. General reference matrix previously accepted
763: 267 formerly accepted mutations now rejected. Historical
synthetic regression matrices for object bitmap, Eclip, RLE,
bitmap, directory sound and active sounds all matched.

No game execution, local DOS/Win16/Windows builds, full save
matrix, or new production write authorization. Exact tool
blobs and reproduction in [tools README](../../modern/tools/README.md).
Source commit and original source blob IDs in #151 and the
normal execution notes above. #54 remains open.


## Normal model LOD and caller-owned texture lists (PR #153, research)

Scope: packed DOS Registered reference, published sources pinned
to f6fb1c30a06725b403dfa7db4b251ecea1c3efc1. Static inspection,
not a runtime trace. The independent C89 reader currently skips
the last descriptor byte and radius; normal command/slice checks
alone therefore do not prove safe model selection. No validator,
public metadata, renderer or writer changed in this PR.

### Descriptor, selection and lifetime

| Field relative to 734-byte descriptor | Type | Meaning |
|---|---|---|
| +726 | signed LE32 (16.16) | model radius |
| +730 | U8 | selected texture count |
| +731 | LE16 | first normal pointer slot |
| +733 | U8 | simpler model target + 1 (0 means absent) |

[MAIN/POLYOBJ.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.H#L142-L161) declares these fields.
[MAIN/BMREAD.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1214-L1230) (robots),
[ship](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1450-L1469) and
[weapons](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1747-L1769) show how
successive models are linked; production initially sets link
zero ([MAIN/POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L700-L730)).
This explains forward-linked reference IDs, but forward order
need not be imposed on a finite acyclic graph.

At draw time ([MAIN/POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L527-L607))
let the full-object starting ID be m0. Follow the descriptor's
link only when the subobject mask is zero and

    z_raw > k * s * radius_raw(current model)

where k starts at 1 and advances on each successful transition,
and s is the integer object-complexity scale. At equality the
current model stays selected. A missing link short-circuits the
test. Starting directly at a later descriptor resets k to 1.
The initial scale is 5; preset/custom menu values are 2, 4, 8,
16, 50 ([MAIN/MENU.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L420-L455),
[custom](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L515-L528)).
No second 16-bit shift is needed for integer times fixed-point
radius. The product in the DOS C expression is signed 32-bit;
a portable validator should prove representability by checked
division before multiplication, not emulate signed overflow.
For an acyclic graph of at most 85 nodes, k <= 84; k*s itself
fits even an ANSI-C89 16-bit int.

The depth is the rotated **z coordinate**, not radial distance
or saved object size. [3D/POINTS.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/POINTS.ASM#L311-L338) takes
three signed products of (pos - View_position) by components
of View_matrix.fvec, adds them into a 64-bit accumulator and
extracts bits 16..47. In ordinary non-overflowing arithmetic:

    z_raw = floor(sum((p_raw - eye_raw) * f_raw) / 65536)

The forward row is from the **scaled** view matrix (see
[3D/MATRIX.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/MATRIX.ASM#L103-L142)); aspect/zoom setup can
affect it. Coordinate difference, accumulator and output range
safety are separate from this threshold inventory. The model
radius used here is not necessarily the object's collision
radius: see [MAIN/GAMESAVE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESAVE.C#L584-L598) for robots,
[MAIN/LASER.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L283-L287) for the weapon radius/length
calculation. LOD chooses only a local descriptor pointer; the
stored object model, size and animation array do not change.
No loading or freeing happens during selection. BM.C allocates
each declared payload separately at load
([MAIN/BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C#L150-L157)); cleanup frees model payloads
([MAIN/POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L519-L522),
[cleanup](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L617-L623)).
A selected texture list is paged independently after selection.
Cache lifetime is not established by this observation.

For a chain with thresholds T1, T2, ... and starting depth z,
model j (j >= 1) is reached only if z > max(T1,...,Tj).
If the next threshold does not exceed that maximum, the
intermediate model has no depth interval from that start.
That is valid selection behavior, not proof of a malformed
graph. Nonzero subobject flags bypass the entire chain, as
needed by separately drawn debris. The same ten-angle array
is passed; equal declared submodel counts between LODs
are not required. Existing independent payload checks still
apply to every model.

![Measured reference chain and caller-owned texture list limits](../research/figures/d1-lod-selection.svg)

### Caller contracts

- Normal list: the **selected** model supplies first_texture and
  n_textures. Existing graph/bitmap checks already cover each
  declared normal list and command operand separately. It need
  not share the initial IDs or number of textures of its source.
- Override: [MAIN/OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L640-L652) constructs a
  ten-element local array; only exactly the base model's
  n_textures elements are initialized, each from Textures[tmap_override].
  The selected descriptor supplies the read count, not the base.
  Thus base count <= 10 is necessary even for nonzero flags;
  for whole-object drawing every reachable selected count must
  be <= base count. This is a **caller-specific** rule, not a
  universal assertion that all normal model lists decrease. The
  override branch skips the cloak/inner-weapon branch. Validating
  its actual bitmap and low-memory candidate is a separate task.
- Multiplayer: [MAIN/MULTI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MULTI.C#L1909-L1936) resets the
  player model to Player_ship->model_num, copies six textures
  (asserts base count 6), replaces slots 4 and 5 per player/team,
  and sets a positive list selector for a nonzero ID. The
  physical array has eight rows of six, but the seven alternate
  pairs and the actual player/team range determine initialized
  rows ([MAIN/MULTI.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MULTI.H#L465-L467)). All selectable
  ship LODs must fit those six elements. A valid physical pointer
  alone is not evidence of a populated row. The Registered
  DGSS loader resets alt_textures to -1 for every restored
  object ([MAIN/STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L934-L954)); the positive
  network selector is therefore not a new saved-field gate.
  No multiplayer-save support inferred.
- Inner weapon: in the non-override, non-cloaked branch, after
  the outer draw, a weapon with nonnegative inner reference gets
  another draw if the quick eye distance is strictly less than
  s * 2 in world units. This is a different distance function
  and inequality; each draw starts its own LOD search. The same
  flags, angles and alternate list pointer are passed. A real
  saved RT_POLYOBJ weapon can reach this consumer independently
  of the nominal Weapon_info render type; the producer stores
  signed byte outer and inner at weapon +1/+2 (type at +0;
  [MAIN/WEAPON.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.H#L140-L145), [MAIN/LASER.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L219-L243),
  [consumer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L653-L674)). Keep the
  intended polygon producer predicate and actual saved-object
  type/render rules distinct. Non-polygon slots may contain
  inactive bytes, and a negative inner value is skipped by the
  consumer; -1 is the producer's initialization, not evidence
  to reject every other dormant byte. The network pointer, if
  used, has the same six-element capacity for each separate draw.
- Morph does not call this normal LOD chooser; it has a distinct
  selection/draw contract established in #151/#152.

### Fingerprint-matched static results

| Measurement | Result |
|---|---:|
| Declared models / nonzero simpler links | 78 / 24 |
| Starts with a two-model / three-model suffix | 20 / 4 |
| Maximal nontrivial chains | 20 |
| Out-of-range, cyclic or nonforward links | 0 |
| Nonpositive radii (all models) | 0 |
| Target larger radius | 14 edges |
| Target smaller payload bytes | 24 edges |
| Different declared submodel count | 13 edges |
| Texture count decreases / same / increases | 8 / 16 / 0 |
| Matching normal initial bitmap prefix (including empty) | 18 of 24 edges |
| Base override count or transitive selected count outliers | 0 |
| Whole-entry texture indices outside starting count | 0 |
| Nonincreasing thresholds, scale 8 | 0 chains |
| Largest threshold over all starts at scale 50 | 22710100 raw (346.5286255) |

All threshold products for the six listed scales fit signed
32-bit. Four three-model maximal chains are 46→47→48,
50→51→52, 54→55→56, 58→59→60. Each has raw radii
116463,116452,118015, and zero textures. At s=8,
T1=931704 (14.2166748), T2=1863232 (28.4306641).
Compare at raw integer equality and one unit above;
do not round threshold decisions to displayed decimal units.
A larger radius does not contradict lower polygon detail,
and no global monotonic radius rule is justified.

Ship chain 43→44: six slots each, identical initial normal
bitmap prefix; network block first=156, 14 consecutive pointer
slots fit. This does not prove live network state/paging.
16 declared polygon weapons, eight with inner (0,1,2,3,10,14,24,25);
each of those outer and inner models has zero textures.
Non-polygon slot 7 has raw (render,outer,inner) = (0,0,0):
do not interpret all model fields indiscriminately as active.

### Next bounded validation step

Read radius and link during the existing descriptor scan;
for every possible starting model prove target range, termination
and non-overflow of k*50*radius for each consumed source along
its chain (including k advancing, not only the first edge).
Acyclicity and the signed radius domain for active links are
reasonable safety requirements; terminal radius is not used
by this chooser, so its other semantic uses need separate proof.
Retain separate context-specific limits for override and network,
rather than globally rejecting texture growth. Decide the saved
weapon type/render predicate before gating inner IDs. A short
fixed summary or bounded walk over at most 85 descriptors is
sufficient; no new game code or asset needed. Keep #54 open.

34 synthetic selection, boundary, chain, override and weapon
checks passed. Fingerprint-matched inventory of five identical
occurrences, archive unchanged. Older object bitmap (41),
polygon (76), morph (51) and wall bitmap self-tests passed;
see [reproduction](../../modern/tools/README.md). No new C89
test, game execution, platform builds or full save matrix.


## C89 bounded normal LOD selection (PR #154)

Refs #54, research #153. Add the independent format gate to
`read_metadata` before any polygon payload work. Public
metadata and write decisions are unchanged. Based on
[descriptor layout](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.H#L142-L161),
[draw selection](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L537-L555)
and [detail settings](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L423-L448)
([custom](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L515-L528)).
All active descriptor links are checked, not only robot
references or IDs observed in the supplied saves. A future
normal whole-object draw may start at any declared model.

### Range, termination, arithmetic

For N <= 85 declared descriptors, a nonzero simpler_model
byte b consumes descriptor b−1. Require 1 <= b <= N before
indexing it. A chain that still has a nonzero link at stage
k >= N must repeat a descriptor: a path between distinct
nodes has at most N−1 edges. Reject that path. The index is
bounded before every transition, and a repeated descriptor
never leads to unbounded work. Link zero ends the walk even
when the terminal radius is negative or huge: that operand
is not used by this consumer.

The original uses a signed 32-bit fixed-point comparison
against k*s*r_raw, where k starts at 1 at each draw, and
the positive detail scale s is at most 50. The independent
validator deliberately selects the nonnegative linked-radius
domain (negative active values rejected; zero allowed)
and tests the worst-case unclipped signed 32-bit product.
For r_raw > 0, compute

    L = min(84, floor(floor(2147483647 / 50) / r_raw))

directly by unsigned long division, which is equivalent to
floor(2147483647 / (50*r_raw)) before clamping, without an
overflow-prone multiplication. For zero, use L=84; a raw
signed-negative little-endian pattern is >= 2^31 and has
quotient zero. Require k <= L for every nonzero link on
the chain. k*50 <= 4200 even on a 16-bit-int target.
No signed conversion or signed shift of the raw field, no
dependence on a host LP64 signed-long size, no recursion.
For every start, even when the actual depth would stop
earlier, the gate proves the finite sequence of possible
threshold operands in this domain. It does not prove
the earlier view-matrix/depth arithmetic or other uses
of a model radius.

The reader extracts +726..733 in its existing descriptor
walk. Two byte arrays of 85 elements hold the one-based
link and saturated stage limit. No full radius array, extra
heap allocation, output metadata or extra descriptor pass.
Compared with the earlier scan, 5 additional logical
bytes per model are read (radius and link), so 390 in the
78-model reference; 175 additional bytes in local arrays
(170 summary bytes plus 5-byte trailer-buffer growth).
This is not a measured DOS stack footprint. The bounded
walk has at most 85 starts, each at most 84 successful
transitions, and exits immediately on an invalid stage.
On a single 85-node valid chain the total successful
transitions over every start is 85*84/2 = 3570.

![Bounded LOD validation and stage-dependent signed threshold](../research/figures/d1-lod-validation.svg)

Example: a synthetic chain A→B→C→D has C radius
14316558 raw. From C the stage-1 product with s=50 is
715827900; from B the stage-2 product is 1431655800.
From A the stage-3 product is 2147483700, exceeding
2147483647 by 53. Checking only direct successors
would miss that third-stage overflow. The limit stored
for C is 2. The next model's terminal radius is not
checked by this gate. Forward IDs, decreasing radius,
decreasing texture counts and strictly increasing
thresholds are not imposed; normal model texture growth
remains valid. Caller-owned list limits are still a
separate predicate.

### Verification

Strict GCC C89 + UBSan: 1265 checks, zero failed
(previous exact merged baseline 1203). New fixtures
include linked signed-minimum and −1, zero, one-based
range/self/multi-node cycles, finite backward links,
shared successor, inactive terminal operands, the largest
85-node chain, stage 1/2/84 quotient and next-unit boundary,
and normal texture growth. Failed reads must clear the
entire public metadata object.

Independent Python oracle uses a topological traversal with
in-degree counts and longest predecessor paths, then direct
arbitrary-precision signed products: it does not implement
the C89 bounded walk or division summary. Compose its
predicate with the unchanged baseline reader; compare
output for every accepted case. The fixed-seed synthetic
generator includes joined, permuted and deliberately invalid
graphs; tested stages 1,2,3,4,8,16,42,83,84 at exact
floor boundaries. Targeted real mutations cover every
descriptor's link and radius; original bytes restored
after each trial in a disposable file.

| Differential matrix | Accepted | Rejected | Total |
|---|---:|---:|---:|
| Focused + generated synthetic LOD | 195 | 288 | 483 |
| Normal-only synthetic polygon | 151 | 356 | 507 |
| Targeted Registered LOD | 784 | 409 | 1193 |
| General Registered polygon mutations | 496 | 2017 | 2513 |

All 4696 differential trials agree, accepted stdout is unchanged.
All 78 models in the unmodified reference still pass, five
fingerprint-matched occurrences and unchanged archive SHA-256.
The general reference polygon matrix has the same 496/2017
outcomes as #152; no unrelated change was observed.

Integrated GCC/C89 structure diagnostic: 6 additional
LOD cases, 2 accepted and 4 rejected with status 8,
PIG metadata, offset zero, cleared counters; input
save/PIG/RDL bytes unchanged. The complete streaming
position synthetic suite (all 15 groups) also passed.
Sources/commands/exact blobs in
[tool README](../../modern/tools/README.md); figure
rendered and inspected. No local DOS, Win16 or Win32
build, no original-game run or full private save matrix.
CI tracked independently.

### Next

Validate the actual saved override context (base count <= 10,
initialized-list count vs every selectable LOD, and actual
bitmap/translation candidates), then inner weapon IDs with
saved type/render predicates. Optional network lists, numeric
geometry/coordinate checks, cache lifecycle and final game
round trips remain separate. #54 remains open.
