# D1 saved sprite and direct robot resources

Scope: Issue #54, DOS Registered resource-dependent diagnostics.
This increment does not change the structure reader, editor write
permission, original game behavior or previously exposed metadata ABI.
It closes the direct saved sprite and candidate robot resource routes
as separately callable diagnostics, to be connected in the next pass.

## Saved sprite and pickup routes

A 264-byte object has type at +4, ID +5, control at +10, renderer
at +12, flags +13. For RT_HOSTAGE=4 and RT_POWERUP=5 the render union
at +188 contains the signed 32-bit Vclip number, +192 the signed
16.16 timer, +196 the frame byte. The saved value, not the
Powerup_info default, governs drawing. Both routines load the bitmap
from Vclip[selector].frames[frame]; draw_powerup always uses
draw_object_blob, draw_hostage always uses draw_object_tmap_rod with
lighting enabled. Neither consults VF_ROD. The existing
union_clip proof bounds the frame and the active CT_POWERUP timer.

For a clip with n defined frames, let b = frames[f] and let
T(b) be the one-hop low-memory bitmap translation (T(0)=0). For each
f in [0,n), in both memory modes:

- Blob: width and height of both b and T(b) are positive.
- Rod: width = height = 64 for both bitmaps.
- Paging: both indices reach defined directory slots (zero is
  resident); this alone says nothing about shape.

Use the shared validated directory, RLE grammar and translation
predicates. The optional actor summary adds only the forced-rod
predicate per Vclip; the previous PowerupBitmapMetadata already
supplies forced-blob. RT_POWERUP paging skips every signed negative
selector; RT_HOSTAGE paging does not. An undefined clip (-1 frame
count) can be an empty paging loop but cannot draw a frame.
The saved sprite diagnostic is concerned with possible animation
frames, not a frozen screenshot. The previously validated level
paging order is unchanged: saved selectors are diagnostic candidates,
not proof they were paged during original level loading.

Powerup_info has 29 physical 16-byte records beginning at 61286.
Its signed 32-bit hit_sound at +4 is independent of sprite selection.
For a possible successful single-player pickup use the **object ID**
to select this sound. Key cases 4–6 call the player directly without
the outer signed test and can repeat the sound in the common
successful-pickup tail. Negative logical sounds nevertheless translate
to silence in the matching DOS translator; do not require a sound
for unimplemented release pickup IDs 7–9, 24, 26–28. Other positive
IDs must satisfy the existing normal/low-memory mapping predicate.
Pickup evidence is not an inventory simulation; it does not assert
that a collision or successful pickup happens. Pending removal
is not treated as a future pickup. Multiplayer/demo-specific and
hostage rescue sounds are outside this particular powerup route.

## Materialized robot

The declared robot count is at 38440; 30 physical 486-byte rows
start at 38444. Only the declared rows are summarized by this API.

| Offset | Field | Type |
|---:|---|---|
| 0 | model_num | signed 32-bit |
| 112 | exp1_vclip_num | signed 16-bit |
| 114 | exp1_sound_num | signed 16-bit |
| 116 | exp2_vclip_num | signed 16-bit |
| 118 | exp2_sound_num | signed 16-bit |
| 120 | weapon_type | signed 16-bit |

FIREBALL.C creates contained robots with the historical radius
selector through ObjId[OBJ_ROBOT], then assigns the child's own
Robot_info[id].model_num, clears the subobject mask, and initializes
AI and physics fields. FUELCEN.C create_morph_robot and AI.C
create_gated_robot also choose the actual child model directly.
These producers differ in radius, motion and morph/gate state.
We do not recalculate physics or alter the separate egg radius route.

For an explicitly chosen declared robot r:
- Reuse the existing declared-model proof and joint minimum, and
  check the normal whole-model draw with no texture override.
- For the two explosion selectors, negative raw values skip the
  respective paging loop but resolve to Vclip 2 on death; nonnegative
  values must be in [0,70), and their direct paging must be safe.
  Apply the earlier initial-fireball arithmetic and draw predicate
  only for positive play_time. The stage-1 sound is a potential
  robot-hit action (COLLIDE.C), not necessarily emitted with stage 1
  death. The stage-2 sound is selected on the secondary explosion.
  Both are separate signed logical sound references.
- AI reads Weapon_info[weapon_type] directly even ahead of the
  constructor; the signed ID must name a declared weapon. The
  original paging guard accepts equality with N_weapon_types;
  requiring a declared row here is a conservative availability
  proof, not a claim of a crash for every equality case.
- Check its prior projectile visual/first sound and possible flash
  prerequisites, picture/weapon paging and nonnegative impact
  Vclip paging when damage_radius != 0. Reuse the earlier weapon
  Vclip positive-play-time test. No separate firing simulator,
  ballistic or damage/force check is implied.

Robot_direct takes a potential robot ID (applicable to an already
saved robot, a drop, or an explicitly selected factory/gate candidate).
Robot_drop shares the existing contained-candidate selector:
positive saved contains_count wins; otherwise a robot template with
nonzero signed count and positive signed probability can yield a
candidate. If the result is a robot, check the independent radius
model and the direct child resources. Do not recurse into all
potential descendants, invent a random outcome, allocate slots or
assume a boss gate is reachable. The factory bitset and gate-list
reachability (including recursive paging and morph clip) remain
separate from this direct proof. A saved robot's actual saved model
and dynamic AI state still have their existing independent checks.

## Consumer API

DmsD1ActorMetadata has 309 byte-sized fields: 70 forced-rod
predicates, 29 physical pickup-sound predicates, 30 seven-byte robot
rows (model, raw-stage selectors compressed to 0..69/254 negative/
255 invalid nonnegative, two sound predicates and raw LE weapon).
Undeclared robot rows are zeroed. A failed PIG read clears the
new summary. dms_d1_pig_metadata_with_actors obtains this and the
existing optional bitmap, contained, powerup, death and projectile
summaries within the same PIG read. No existing struct grows.
The previous entry points and outcomes are verified against the
merged wall-resources reader.

The standalone checks are dms_d1_resource_saved_sprite,
dms_d1_resource_saved_sprite_paging, dms_d1_resource_saved_pickup_sound,
dms_d1_resource_robot_direct and dms_d1_resource_robot_drop.
The latter two give a first diagnostic string or NULL; all
take previously validated caller-owned metadata. The checks
represent separate potential consumer obligations, not playability.

## Source and static executable evidence

Public source commit f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:

    d28b300527063ab5170b2d694f3ea2f33791c67a MAIN/POWERUP.C (194–247, 378–579)
    c34c58e98688c523d6d5a994913a22fb5b362da3 MAIN/HOSTAGE.C (331–337)
    86d41e7d54b304e0029cd4742e561eec2c62f8f4 MAIN/POWERUP.H (150–217)
    348df42c7122178906a5cd9ca2f56ad3f080a4d8 MAIN/ROBOT.H (136–149)
    ba125fb5902caacca95887dc24c567beffddd0b4 MAIN/PAGING.C (186–305, 330–345)
    8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (834–863, 903–915, 1086–1088)
    8af10e2644805f1dd41a73df71b24198d386c0bd MAIN/FUELCEN.C (528–570)
    85a092e4844ff0f3ff17405438052a91883ce876 MAIN/AI.C (1368–1381, 2115–2208, 2679)
    a1f69c859ffda308c8f0b5a688f857d7c70c600c MAIN/COLLIDE.C (1330–1331)
    a5b8b4bf0f35e09c888cc8d98607987d92863d0c MAIN/DIGI.C (513–531, 1126–1150; DOS logic commented out in public source)

47 instruction anchors checked in one matching DOS code-object
profile. At 0x1f520–0x1f550 the hostage path loads the signed frame
and calls Rod (with lighting); 0x1f944–0x1f96f loads the same
union fields and calls Blob. At 0x55dfa–0x55e22 the powerup
paging guard branches around the unguarded hostage entry.
At 0x20079–0x200a4 and 0x20502–0x20543 the 16-byte sound
row is accessed both directly and through the success guard.
0x55cd0–0x55d46 uses stride 486, model, both signed clips,
then signed weapon; 0x1b9cc–0x1b9de indexes the 115-byte
weapon row and reads homing. Hit/death sound field references
at 0x2abdb and 0x18088 are separately checked.
These anchors corroborate selected direct routes; they do not
claim full executable equivalence or successful gameplay.

## Reproduction and results

From repository root, PREV points to the merged PR #183 baseline,
B to a scratch build directory and A optionally to an independently
supplied local private archive:

```sh
flags="-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all"
cc $flags -shared -fPIC "$PREV"/modern/core/{dms_d1_pig,dms_d1_resources}.c -o "$B/previous.so"
cc $flags -shared -fPIC modern/core/{dms_d1_pig,dms_d1_resources}.c -o "$B/actors.so"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c -o "$B/resources"
"$B/resources"
cc $flags modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig"
"$B/pig"
python3 modern/tools/verify_d1_actor_resources.py "$B/previous.so" "$B/actors.so"
python3 modern/tools/verify_d1_actor_resources.py "$B/previous.so" "$B/actors.so" --archive "$A"
```

- 138 synthetic PIG trials (one rejected by both readers), 16,851
  actor-field/row comparisons, 4,247 robot-route comparisons,
  9,723 sprite/pickup comparisons and 6,482 drop-route comparisons.
  Deliberately rejected inputs include 616 sprite draw, 52 sprite
  paging, 29 pickup sound and 559 robot-drop comparisons. No oracle
  disagreements.
- 14 distinct private PIG candidates (13 rejected by the unchanged
  baseline compatibility checks); one compatible profile, all 24
  declared robot routes pass, seven out-of-range probes reject.
  15 exact private save layout candidates cross-applied against
  that profile: 1,769 object records, 596 occupied sprite records
  (554 powerup object observations in a separate type count), 631 robot
  observations. 5,307 sprite/pickup and 3,538 drop-route comparisons:
  no failing new predicate or oracle disagreement. All 631 saved
  robot ID observations pass their potential direct resource check.
  This is a cross-application, not proof of matched installations,
  distinct physical entities, successful load or actual combat.
- 629 resource, 1,470 PIG, 15 wall animation, 332 structure checks;
  31 integrated groups; 17,698 prior wall actions, 87,450 player
  projectile routes, 32,766 earlier contained-resource and 19,534
  prior powerup candidate comparisons passed without discrepancies.
  Only anonymized counts, public source blob IDs and original schematic
  are published. The input data and executables remain private.
- SVG rendered and visually checked. GitHub CI status is separate.
