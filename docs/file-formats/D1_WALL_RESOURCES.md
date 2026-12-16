# D1 physical wall clip resources and potential wall actions (PR #183)

Previous checks (#121) already validate a door's defined clip and
nonzero positive per-frame duration. This increment adds the direct
frame texture, action-specific sound and fixed exploding-wall
resources, without changing the existing structure reader or writer.

The 30 physical 66-byte Wclip records start at offset 36460.
Num_wall_anims at 36456 is bounded but not a dense index limit.
All multibyte fields are little-endian:

| Record offset | Type | Consumer |
|---:|---|---|
| 0 | signed 32-bit | door total duration |
| 4 | signed 16-bit | number of frames (1..20, or undefined -1) |
| 6 | 20 signed 16-bit | texture indices, not bitmap indices |
| 46 | signed 16-bit | open sound |
| 48 | signed 16-bit | close sound |
| 50 | 16-bit flags | bit 0 WCF_EXPLODES; bit 2 WCF_TMAP1 |

The new caller-owned `DmsD1WallMetadata` (152 bytes) holds 30
five-byte Wclip summaries and predicates for the two fixed
explosion sounds. It is produced by
`dms_d1_pig_metadata_with_walls` within the same read, after
the Eclip pass while the effective sound mappings remain available.
It can return the existing explosion bitmap summary simultaneously.
The old basic PIG metadata ABI and entry points are unchanged;
the new output is reset on unsuccessful reads.

### Paging versus wall actions

The 24-byte wall record's signed byte at +20 is a clip selector.
`paging_touch_walls` iterates every wall regardless of type; any
negative selector skips the loop. For a nonnegative selector
require c < 30. Undefined Wclips (num_frames=-1) have no loop
iterations; they are not usable for animation. For a defined clip
require each signed frame texture index t in [0,N_textures).
The existing PIG checks already validate all declared textures,
their potential Eclip replacements, their normal/one-hop
low-memory bitmap destinations and bitmap shape/payloads. Reuse
that proof: no second table scan or bitmap decoder. Texture zero
is valid for paging, distinct from the bitmap-zero placeholder.

`dms_d1_resource_wall_paging` exposes this predicate for one
wall. STATE.C starts the level before restoring saved wall records,
so a valid saved record is not evidence that the original level
paging loop already visited that exact saved selector.

`dms_d1_resource_wall_action` diagnoses one explicitly chosen
potential action (open, close, or blast/damage). No assertion
about actually reaching that action from the save. It checks:

- Matching wall type (WALL_DOOR=2 or WALL_BLASTABLE=1)
  and the existing defined-clip check, which also requires
  signed T >= n for doors. The per-frame time floor(T/n)
  is then at least one raw unit. Damage uses n but not T.
- All active frame IDs in range; candidate frame writes use
  the same texture on both segment faces. WCF_TMAP1 uses
  the primary texture, including texture zero. Otherwise
  require nonzero frame texture IDs for the secondary
  destination, per the source assertion at WALL.C:320.
  This is a conservative semantic prerequisite, not an
  observed retail crash. The inspected DOS store itself does
  not enforce that assertion. The existing secondary field's
  nonzero precondition needs saved face context and is not
  examined here.
- Opening checks open_sound, closing close_sound; each is
  a signed 16-bit logical ID; negative values are silent.
  Positive IDs including zero reuse the prior two-mode
  physical sound mapping. Closing plays only at the first
  part and zero elapsed time in the original. These are
  independent action predicates, not an unconditional
  requirement that both sounds play for each saved door.
- A potential damage/destruction action considers the
  frame set used by wall_damage (direct blast alone writes
  the final frame). Ordinary blastable walls do not use
  the two door sound fields or door duration. The
  WCF_EXPLODES route calls explode_wall, then uses a fixed
  one-second sequence, long sound 31 and small explosion
  clip 2; every fourth explosion is damaging and uses
  the existing badass sound 11. Apply the existing initial
  fireball arithmetic and, only for positive play_time,
  the clip draw predicate. No simulation of the explosion
  list, geometry, damage/force, allocation or RNG.

### Source and static executable evidence

Pinned public source commit f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:

    1112ebf08c652a60a7de5b42269fd1e0400de4f9 MAIN/WALL.C (307–325, 340–414, 420–525, 581–621, 696–758)
    a2520988bda01a011d64565356276f25c4c0969e MAIN/WALL.H (147, 170–205)
    ba125fb5902caacca95887dc24c567beffddd0b4 MAIN/PAGING.C (311–328, 375–389)
    07f0c5dc309cbe5afad84d82c0836b707683d99e MAIN/BM.C (136)
    8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (294–316, 1141–1283)
    f981f765a81a357c6ed611e7350fc3bd54f39df7 MAIN/SOUNDS.H (175,185)
    df1a468729f6179f07e87dc8578d070899e183e0 MAIN/VCLIP.H (141)
    49acde87f394f336ab9167b3970d701ad7494204 MAIN/STATE.C (898–900,985)

44 static code-object-relative instruction anchors in one
matching DOS executable: 0x56024–0x56085 signed clip
selector, 66-byte stride, signed frame indices and frame
count, texture lookup and bitmap paging; 0x2816c–0x28259
frame read and bit-2 dispatch to both primary/secondary
stores; 0x28833–0x2887e and 0x28de6–0x28e44 signed
open/close sound reads and call; 0x2831c–0x283c4
WCF_EXPLODES and direct final-frame / explosion branch;
0x18214–0x18224 long sound 31; 0x182b0–0x18328 strict
0xC000 transition, Wclip frame count and final frame.
The further Vclip and badass sound dependencies are based
on the pinned source and previous resource research. No
original executable was run.

![Wclip resources and distinct consumers](../research/figures/d1-wall-resource-routes.svg)

### Reproduction and result

Build the previous library from the merged PR #182 checkout
(PREV) and compile the current library with the same flags:

```bash
B=out/walls
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags -shared -fPIC "$PREV"/modern/core/{dms_d1_pig,dms_d1_resources}.c -o "$B/previous.so"
cc $flags -shared -fPIC modern/core/{dms_d1_pig,dms_d1_resources}.c -o "$B/walls.so"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c -o "$B/resources"
"$B/resources"
cc $flags modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig"
"$B/pig"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_wall_animation.c -o "$B/wall_animation"
"$B/wall_animation"
python3 modern/tools/verify_d1_wall_resources.py "$B/previous.so" "$B/walls.so"
# Optional private archive; only anonymous aggregate counts are reported.
python3 modern/tools/verify_d1_wall_resources.py "$B/previous.so" "$B/walls.so" --archive "$A"
# --inspect with --archive prints local-only disassembly for anchor review.
python3 modern/tools/verify_d1_player_projectiles.py "$B/previous.so" "$B/walls.so"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing,dms_mission,dms_d1_installation}.c modern/tests/test_d1_structure.c -o "$B/structure"
"$B/structure"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
inkscape docs/research/figures/d1-wall-resource-routes.svg --export-width=1000 --export-filename="$B/walls.png"
```

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4;
archive reading via libarchive. Local synthetic oracle:
837 PIG comparisons (16 rejected), 24,630 physical Wclip
comparisons, 5,302 paging and old-predicate comparisons
(1,796 expected paging rejections), 17,698 action comparisons
(1,764 accepted; the remaining cases exercise invalid
action types, reference or resource conditions). Reference:
14 distinct PIG candidates, one compatible, 30 physical
Wclip comparisons (24 defined); 15 exact DGSS v7 layout
candidates cross-applied to that table. 1,008 wall records,
870 nonnegative selectors, 502 door and 44 blastable wall
records; 1,008/1,008 paging and 1,048/1,048 candidate actions
accepted (both open/close per door record; one blast per
blastable record, all 44 WCF_EXPLODES). Not distinct physical
doors or actual gameplay, and not matched installations.
Archive unchanged. Totals: 24,660 row, 6,310 paging and
18,746 action comparisons; zero oracle discrepancies.
607 C89 resource, 1,452 PIG, 15 wall animation and 332
structure checks plus 31 integrated groups passed. Previous
projectile regression: 269 PIG, 7,914 declared rows, 267
paging and 87,450 synthetic action comparisons passed.
SVG rendered and visually inspected. CI separate.

Upcoming: saved powerup and created robot direct resources,
then integrate the stand-alone predicates into the unified
snapshot diagnostics. No write gate or gameplay change here.
