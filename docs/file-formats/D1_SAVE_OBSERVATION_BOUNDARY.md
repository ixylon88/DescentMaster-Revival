# D1 DGSS v7: in-level save observation boundary

Research increment for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54),
[PR #259](https://github.com/ixylon88/DescentMaster-Revival/pull/259),
after [launch and wall motion](D1_HOMING_LAUNCH_AND_WALL_MOTION.md).
Scope: registered D1 DOS source, ordinary single-player in-level
Alt+F2 path, successful save; not every historical executable, multiplayer,
demo playback, between-level save or Saturn layout. This is read-only
source and synthetic witness research, not a production rule change.

## Source evidence

Pinned public source revision
[`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The source probe checks Git objects and actual working copies.

| Source lines | Git blob | Role |
|---|---|---|
| [GAME.C 1192–1236](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1192-L1236) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` | Pause/resume timer accounting |
| [GAME.C 2908–2957, 3240–3286, 3568–3577](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2908-L2957) | same | Secondary firing first; dead/endlevel keys restricted; registered save hotkey |
| [GAME.C 3954–4050, 4114–4123](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L4050) | same | Render, calculate time, read controls, advance GameTime, reset Homing distance, object pass, primary fire |
| [STATE.C 567–710, 759–775](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L567-L710) | `49acde87f394f336ab9167b3970d701ad7494204` | Menu, thumbnail, time/player, morph resolution, raw object table, later AI/map |
| [STATE.C 926–967, 1039–1043](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L926-L967) | same | Restore relinks occupied slots, rebuilds signature high-water mark; later resets weapon timers |
| [RENDER.C 1677–1764](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L1677-L1764) | `83d8e3e4c33ca012fd803dc96d1255f62f14b2a7` | Direct render increments FrameCount |
| [RENDER.C 828–839, 964–983, 2010–2016](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L828-L839) | same | Rebuild rendered-object list; visible-segment visit flag |
| [OBJECT.C 1278–1285, 1470–1475, 1524–1557](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1524-L1557) | `abecf7abceb472073d56a69375a301185520a731` | Creation timestamp; deletion changes type/signature; trim trailing holes |
| [OBJECT.C 1831–1859, 1918–1953, 1988–2003, 2034–2069](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2034-L2069) | same | Sweep first, then controller and physics per occupied unflagged slot |
| [OBJECT.H 239–245, 295](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L239-L245) | `8eba158be8a009a3813251c8ef04caabeb542788` | Type 255/free, type 5/weapon, death flag 0x02 |
| [LASER.C 304–307, 565–585, 681–705, 911–945, 995–1007](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L911-L945) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Lifetime initialization, rendered-list target selection, distinct cadence predicates, deferred vs immediate death |

## An input-phase snapshot, not an end-of-tick checkpoint

In an ordinary iteration, let T be GameTime on entry to ReadControls,
F the calculated FrameTime, N FrameCount immediately before the thumbnail (after the ordinary render).
Earlier work in the iteration (stats, cloak/invulnerability, rendering,
dead-player and reactor processing) has already occurred. Secondary
weapons, flares and proximity drops are processed before keyboard
save handling. The successful registered single-player save enters
the save menu with stop_time, calls the writer, resumes the timer
and returns to input processing. The dead-player and endlevel
branches prevent ordinary save-hotkey processing; multiplayer is
rejected in the ordinary non-MULTI_SAVE path.

Only **after** ReadControls returns does GameTime become T+F, and
only later does object_move_all run (ordinary non-demo branch).
Primary firing in this iteration is after object movement.
Thus these are different phases, even if the screen looks the same.

A successful secondary creation in the same input pass can already
appear in the snapshot with creation_time=T and its initial lifetime,
without a controller or physics move yet. Primary fire in the later
part of this iteration cannot appear from that future call. Primary
projectiles from earlier iterations can of course be present. The
first ordinary movement visit of the new secondary would see age F
if not deleted/reused and if the loop resumes normally. This extends
the [saved player/weapon clock relation](D1_PLAYER_WEAPON_RELATION.md);
it does not assert that every projectile at age zero was created by
this particular input path.

The saved player record includes the Homing distance field before
the later reset to -1. It is not a freshly recomputed target-distance
invariant of all serialized positions. Target motion and the order
of controller visits matter. Do not reconstruct FrameTime or the
render phase from that field.

## The save itself has observable side effects

The in-level thumbnail path allocates a canvas and calls the same
low-level render_frame(0) if allocation succeeds. In the normal
completed render path FrameCount increases once. A failed canvas
allocation writes zero pixels without that render. The save writer
then writes GameTime T, not T+F. These are separate clocks; the
timer stop/resume excludes the ordinary pause interval from timer
accounting but does not suppress the render counter increment.

Other rendering state matters: render_mine resets the rendered-object
count and do_render_object records robots/players; target selection
for a local player searches this list during creation. render_segment
also marks a segment visited when its clipping test passes; automap
bytes are serialized later. The extra render can therefore contribute
to the saved map and replace the candidate list used by subsequent
creations. No claim that a particular thumbnail reveals additional
segments or changes a specific target: both depend on scene and view,
and the same-input secondary shot precedes the thumbnail.

For nonnegative bounded N, let delta=1 for completed thumbnail
render, else 0 for no canvas. Distinguish the following **conditional**
tests at the next reached controller visit, absent other rendering:

    slow-delete gate = ((N + delta) XOR signature) & 3 == 0
    lost-target search gate = ((N + delta) XOR slot) & 3 == 0

Equality means phase eligibility, not that an action must happen:
the slow guard requires positive resource speed, non-Flare ID and
quick speed < 2Q; expiration is earlier; immediate slow deletion
returns before the tracking branch. Search also requires active
Homing, elapsed straight interval, and lost target, and subject to
further selection logic. E.g. N mod 4=3, slot mod 4=0, signature
mod 4=3: without thumbnail the phase pair is (true,false), with
thumbnail (false,true). The signature and slot need not agree.
GameTime T in the file is unchanged between these alternatives.
No serialized FrameCount/FrameTime scalar in this writer or restored
as such in the reader; do not infer a unique future decision from T.
Other menu/render consumers have not been exhaustively modeled.

The writer then resolves morph objects **in the live table** before
writing it: known morph data restores saved control/movement/physics
and switches to polygon rendering; missing morph data sets death bit,
polygon renderer and no control/movement. This is not a passive copy
of an arbitrary inner morph step. Existing structural restrictions
on saved morph selectors remain independent.

## Three different object states

The movement pass first sweeps flagged objects (special player
handling, non-player obj_delete); then visits occupied unflagged
objects. Finite life decreases by F before controller execution.
Expiration or a later Homing penalty can set death bit and exit
before physics. An ordinary collision can also mark death during
physics. There is no sweep at the end of object_move_all. The next
save hotkey is *before* the following sweep, so a marked non-player
object can persist as a typed record, including negative life,
unchanged position from an earlier phase and partially updated
controller fields. No claim that every marked record has negative
life or skipped movement. Other object interactions can delete
or reuse slots before save, and slow-speed culling can immediately
delete instead of marking.

The save writer does not compact or filter the table: it emits
Highest_object_index+1 and all those raw records (all 264 bytes
in the supported packed layout). obj_delete sets type=255,
signature=-1, unlinks and frees; trailing free slots can shorten
Highest_object_index whereas internal holes remain. Stale bytes in
an unused record are not active state. A typed pending slot is not
a hole: references and structural safety must be judged separately
from whether its controller will execute. On restore the pinned
reader relinks all non-OBJ_NONE slots including marked ones and
rebuilds the signature counter, and later resets weapon firing
timers; it does not make the snapshot an exact runtime continuation.

| Record state | Serialized? | Ordinary following sweep/pass, absent intervening changes |
|---|---|---|
| Occupied, flag 0x02 clear | yes | eligible for controller/physics subject to branch guards |
| Occupied, flag 0x02 set | yes | non-player deleted at sweep |
| Type 255, internal hole | yes | not moved; other bytes stale |
| Slot above highest retained index | no | no serialized record |

A negative life in a flagged weapon, an unflagged zero-life weapon
or a newly created unadvanced weapon is not by itself corruption.
For an unflagged negative-life weapon from an unknown path we do
not infer safety or impossibility universally. Do not equate
`dms_d1_object_live` (occupied slot in attachment scan) with
controller eligibility. Existing `dms_d1_parent_identity` and
`dms_d1_tracking_phase` already distinguish pending/unused and
inactive cases; no relaxation of the full structural/resource gate
and no change to production code.

## Reproduction

From repository root, with git, Python 3 (tested 3.12.16),
GCC-compatible C compiler (tested GCC 14.2.0) and separately
obtained original source checkout at the pinned revision:

```sh
B=$(mktemp -d)
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_object.c -o "$B/object.so"
python3 modern/tools/verify_d1_save_observation_boundary.py --source <original-source-checkout> --library "$B/object.so"
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object-test"
"$B/object-test"
python3 modern/tools/verify_d1_save_observation_boundary.py
```

The witness constructs only a synthetic 4-byte count + seven
264-byte records (1852 bytes), not a full valid save. With F=1024
and T=2Q it demonstrates a previous finite-life countdown from
F-1 to -1, a supplied controller penalty taking 1 to -1,
zero-life unflagged, an internal hole, survivor and new secondary
with creation timestamp T. No splash effects, no slot pressure,
no other movement or interactions are modeled. Life penalty 2 raw
is a supplied input to the stage witness, not a proven Homing
arithmetic outcome. The next sweep clears the two pending types
while leaving their old bits stale; the C89 identity helper
classifies PENDING then FREE (2 comparisons). One phase matrix
checks 128 pairs (64 triples × two thumbnail cases); 48/64 triples
change at least one potential gate. In 128 independent C89
tracking comparisons the earlier slow/expiry guards are assumed
bypassed. Expected existing object unit test: 12883 checks,
0 failures. Source probe: 14 pinned blobs and working files.

Neither the synthetic table nor the phase matrix executes the
original game or validates a real save/installation. Actual
thumbnail side effects, resource-specific reachability and
restore/reload behavior remain to be tested separately. Next:
audit snapshot-only vs derived/cache fields for temporal
weapon/resource checks before devising any production rule.
