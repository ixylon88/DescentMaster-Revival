# D1 DGSS v7: render-fed initial targeting and saved danger references

Research for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54),
[PR #263](https://github.com/ixylon88/DescentMaster-Revival/pull/263),
following [#262](D1_RESTORED_ATTACHMENTS_AND_DEBRIS.md).
This is a bounded single-player source-level investigation, not a
renderer, physics/AI replay, gameplay measurement or write authorization.
The original checkout is pinned to
[revision f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The witness verifies 16 blobs and working files; exact hashes are in
its BLOBS table.

## Source and consumer boundaries

| Source | Evidence |
|---|---|
| [OBJECT.H 322–325](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L322-L325), [OBJECT.C 416–418](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L416-L418) | 50 short indices plus count |
| [RENDER.C 809–873](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L809-L873), [2010–2016](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L2010-L2016) | Append on player/robot call, halve count, reset at mine render |
| [LASER.C 534–605](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L534-L605), [611–715](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L611-L715), [808–831](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L808-L831), [LASER.H 219–221](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.H#L219-L221) | Initial target selection vs full reacquisition, last shot index |
| [OBJECT.C 737–762](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L737-L762), [839–875](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L839-L875) | Render warns robot using scaled unprojected x/y and behind bit |
| [AISTRUCT.H 207–223](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L207-L223), [AI.C 1610–1689](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1610-L1689) | Saved danger slot/signature; conditional movement and early returns |
| [3D/POINTS.ASM 91–142](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/POINTS.ASM#L91-L142), [3D/SETUP.ASM 139–175](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/SETUP.ASM#L139-L175), [3D/MATRIX.ASM 77–147](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/MATRIX.ASM#L77-L147), [2D/GR.C 594–604](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/GR.C#L594-L604) | View scales, signed clipping, unprojected point |
| [RENDER.C 354](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L354), [1701–1764](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L1701-L1764) | Default zoom, view setup, mine render and frame count |
| [GAME.C 2901–2957](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2901-L2957), [3575–3576](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3575-L3576), [3969–3995](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3969-L3995), [4036–4049](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4036-L4049), [4114–4123](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4114-L4123) | Render precedes input; reset shot, secondary/save before object pass; primary after |
| [STATE.C 272–273](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L272-L273), [622–655](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L622-L655), [688–710](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L688-L710), [926–970](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L926-L970) | 100x50 thumbnail render before raw object-table write; read and relink |
| [FIX.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H), [FIX.INC](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.INC), [VECMAT.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM) | Fixed-point primitive semantics, quick vector math |

## Render list: a peculiar truncation rule and two acquisition orders

At each ordinary render_mine entry, Num_rendered_objects becomes
zero. A reached do_render_object on an OBJ_ROBOT or OBJ_PLAYER
records its slot *before* render_object and hence before some
draw/visibility exclusions. This list is a history of calls,
not a proof of visible pixels or the current live target set.
Its entries store only indices (no signature). Normal consecutive
calls append at the current count. If count is already 50, code
halves it to 25, then writes the next object at index 25.
There is no memory shift. Despite the comment about keeping the
most recently rendered objects, this preserves **the first 25**
of the current render forever and overwrites subsequent entries
in blocks, until another render resets the count. The source
also invokes Int3 at this point; the following analysis is
conditional on continuation through that diagnostic.

Numbered eligible calls 1 through n, for n>50, have retained
prefix {1,...,25} and last

    r = 1 + ((n - 51) mod 25)

calls {n-r+1,...,n}, in that sequence. For n<=50 every call
remains. Entries 26 through 50 disappear at call 51; calls
51 through 75 disappear at call 76. These are call numbers,
not slot IDs; repeated slot visits are not ruled out in the
mathematical witness's domain. The model uses a unique supplied
slot sequence for reproducibility.

The single-player local-shot path of find_homing_object (stored
parent index compares equal to local player slot) visits this
list **backwards**, excluding the local player and current cloaked
robots. A qualified raw dot must exceed 3Q/4 and the current
maximum strictly; for a promising candidate the function tests
object-to-object visibility (FQ_TRANSWALL). Among candidates
with equal greatest eligible dot, most recently retained visit
wins. A candidate may have been deleted or its slot reused since
the render, and the fast scan does not require the current type
to remain robot/player, a matching signature or nonpending status.
This is a source predicate distinction, not a guarantee of
successful/valid visibility for arbitrary stale slots. There is
also **no explicit 250Q distance cutoff** here.

The ordinary single-player nonlocal shot instead selects the
uncloaked local player directly (not this cache). Later due
reacquisition in track_track_goal uses find_homing_object_complete
in reached eligible search branches, scanning the actual object
prefix in ascending slot order and checking permitted types,
parent, cloak, distance <250Q, dot >3Q/4 and visibility.
Equal eligible dot favors the lowest slot in such a full scan.
Retaining an already trackable goal is a separate branch
([#254–258](D1_HOMING_DIRECTION_CADENCE.md)). No claim of
visibility or geometry calculated by the present witness.

Two synthetic examples with supplied visibility and qualified
current identities:
- After 50 visits the best (26th) is included. At visit 51 it
  has disappeared, leaving a newer, worse dot as the winner.
- Two axial candidates at 100Q and 300Q have equal raw dot Q.
  With the farther one later in the retained list, the cached
  search chooses it; the full query excludes it by distance.
  This is a prerequisite-level example, not evidence that
  particular stock-level objects can occupy those positions.

## The persisted warning is not the transient producer

Laser_player_fire_spread_delay's ordinary successful creation path
stores Player_fired_laser_this_frame when its shooter is the
ConsoleObject; later successful calls overwrite it (not a queue).
ReadControls resets it to -1. Not every projectile-creation
path is this function. At a reached non-viewer polygon robot
render, set_robot_location_info tests whether this index is
non-sentinel, rotates the robot center, rejects CC_BEHIND, then
uses strict tests |x|<4Q and |y|<4Q. On success it records the
index and the signature currently in that slot (no type/signature
check of the producer at this point). A rejected warning leaves
the old pair unchanged. This is a box in **scaled view
coordinates before perspective projection**, not a pixel-sized
screen rectangle or a depth-independent angular cone.

Unlike the global source index and 50-slot render list, ai_static
stores its danger signature (signed raw 32-bit, record +182)
and index (signed 16-bit, +186) in the active AI control union.
They are included by the raw object write/read; not reconstructed
from screenshot pixels. The loader does not explicitly restore
the rendered-object count/list or the global shot index from
the file; a future ordinary mine render / ReadControls rebuilds
or resets them, respectively. Do not claim that they are always
empty immediately after restore: process history and the actual
path to the first render/input matter. As with other stale
index fields, absent from the saved prefix is not an error on
its own. The existing helper bounds the AI index to -1 or 0..349.

## The thumbnail can change the warning predicate

Let Q=65536. In the bounded ordinary domain, CC_BEHIND is set
when z<=0 (avoid MIN_INT negation/absolute-overflow cases).
The view matrix scales the axes using both the current canvas
and configured screen aspect. In the following exact arithmetic
witness, the screen is 320x200, identity orientation, eye at
origin, default Render_zoom=0x9000 (9/16), compare a supplied
320x200 view canvas with the 100x50 save thumbnail. This is
not an assertion that the gameplay viewport always has those
dimensions (cockpit/menu/stereo can differ).

Configured screen aspect is floor((320*3)*Q/(200*4))=78643.
Since both canvas ratios are <=Q, x-scale is
floor(aspect*height/width), y-scale Q; zoom<=Q scales z only.
Thus the two scale triples are

    full      (49151, 65536, 36864)
    thumbnail (39321, 65536, 36864)

For a supplied relative robot center (6Q,0,20Q) the rotated
raw coordinates become:

| Canvas | x | z | warning if qualifying render/shot |
|---|---:|---:|---|
| 320x200 | 294906 | 737280 | no (x>=262144) |
| 100x50 | 235926 | 737280 | yes (x<262144) |

Both x/z values are inside the lateral clipping bounds; no
assertion about portal traversal, actual rendering or AI state.
The raw 4Q boundary in the scaled coordinates does not change;
the transform does. For identical relative positions, the
warning predicate can differ by canvas scale. In the ordinary
input path a secondary shot may occur before the save key
handler (after the global index reset). The successful canvas
allocation in the in-level save generates a thumbnail with
render_frame(0) before serializing the object table (previous
[#259](D1_SAVE_OBSERVATION_BOUNDARY.md) already established
the extra render and FrameCount/map consequences). If the last
shot index is non-sentinel and the normal polygon robot draw
is reached, this extra render may therefore **write a different
danger pair into the very object record that is about to be
saved**. Absence of rendering (canvas allocation fails), no
reached robot, or no shot prevents this particular update.
Not an observed real save or pixel comparison. Merely changing
the screenshot in a file does not run this producer on load.

## Consumer: matching identity is not proof of imminent impact

Upon a reached ai_move_relative_to_player:

1. A non-sentinel danger index dereferences the corresponding
   slot. The reference qualifies if current type is OBJ_WEAPON
   and signature equals stored signature. No explicit pending
   flag filter here. Array safety is a separate prerequisite.
2. With matching identity, the robot-to-weapon quick-normalized
   direction dot robot forward must strictly exceed the resource
   FOV. The threat direction uses weapon orientation for a
   polygon model; otherwise quick-normalized velocity. Dot
   against direction from weapon to robot must exceed 7Q/8
   and quick distance must be <80Q. When all conditions pass,
   ai_evaded is set and move_around_player called (resource
   evade speed). No swept-sphere prediction here.
3. **Matching identity returns even if no evasion occurs.**
   The normal movement block of this function is bypassed and
   the danger index retained. When identity fails or there is
   no reference, the non-attack evade-only branch can return
   before clearing the stale index; otherwise the index is
   set to -1 (signature not cleared) and normal movement follows.
   Outer AI scheduling, other motion, physics and visibility
   remain separate; this is not proof that the robot freezes.

Synthetic axial danger witness: robot sees weapon at 10Q,
polygon orientation points toward robot while velocity points
away. The polygon path's dot is Q, sprite path's dot is -Q;
with other gates supplied as passed, first calls evasion, other
returns without it. Reused current slot with different signature
cannot qualify; a stale index is an expected historical value.
Existing validation checks active union and capacity, not a
required equality with current slot signature or current type.
Do not reset or generate any warning merely to make the file
match a thumbnail. No new production gate.

## Reproduction

From repository root, use Git, Python 3 (3.12.16) and GCC
(14.2.0 tested), separately obtained pinned original checkout:

```sh
B=$(mktemp -d)
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_object.c -o "$B/object.so"
python3 modern/tools/verify_d1_render_caches.py --source "$ORIGINAL_SOURCE" --library "$B/math.so" --object-library "$B/object.so"
python3 modern/tools/verify_d1_render_caches.py
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object-tests"
"$B/object-tests"
```

Expected: 16 pinned source blobs, 351 cache prefixes (0..350),
24576 ordered reductions, 3855 paired canvas points (126
different predicates, not a frequency), eight exact raw
boundary points, 144 reached danger decisions, four raw
current identity cases, 28 C89 object-record comparisons.
23188 arithmetic operations compared with the existing C89
arithmetic helpers (not an original renderer). Standalone C89
object suite: 12883 checks, 0 failures. Python-only witness also
passes (no C89 comparisons in this mode). Source-level model
with supplied calls/visibility/geometry and no original game,
port or actual DGSS/installation test. No production mutation.
Next: AI local awareness/history events and restore boundary.
