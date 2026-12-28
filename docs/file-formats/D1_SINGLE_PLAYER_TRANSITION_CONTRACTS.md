# D1 single-player transition contracts

Historical registered Descent 1.5 source: revision
[f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Win64 comparison: [2df73995c1d213007b736b411bef37e48d681112](https://github.com/ixylon88/Descent-Win64/tree/2df73995c1d213007b736b411bef37e48d681112).
Continues [delayed effects](D1_DELAYED_EFFECT_LIFECYCLE.md),
[attachments and debris](D1_RESTORED_ATTACHMENTS_AND_DEBRIS.md) and
[multiplayer contents](D1_MULTIPLAYER_DROP_CONTRACTS.md). Scope: static
single-player paths and independent symbolic witnesses, not execution
of the DOS executable, a Win64 runtime parity test, a new file-format
implementation or editor write authorization.

## Three different boundaries

| State | New level | Ordinary death, lives remain, reactor intact | Mid-level restore |
| --- | --- | --- | --- |
| Mine/object identity | Load a fresh baseline; new local signature namespace | Same mine; original console slot/signature, new ship life | Load baseline, overlay saved object records and reconstruct links |
| Ship resources | Carry inventory, score, lives; replenish minimum energy, shields and Concussions; clear keys/timed flags and passengers | Reset equipment, energy/shields, selections and protection; retain remaining lives, score and keys | Install saved player record, weapon choices and flags; preserve active pilot callsign |
| Existing pickups and surviving robots | New level set | Retain already released items, collected-item absence and surviving nonexploding robots | Saved slots, world overrides and pending lifecycle state |
| Projectiles/effects | Level load removes transient objects including mines | Preserve proximity weapons unless otherwise selected by explosion flag; remove other weapons, fireballs, debris and exploding objects | Overlay admitted saved objects, including active weapons/effects |
| AI | Initialize objects, boss state, path pool and factory setup | Disable factories; reset AI paths and boss hit flag, not every robot/level state | Restore serialized AI/factory state; derived structures reconstructed with separate known gaps |
| Time | Per-level fractional clock reset; split hour bug below | Preserve level/campaign elapsed time; reset wall-clock sampling and ship charge | Restore GameTime and player counters; some weapon timers explicitly rearmed |
| External pilot progress | Normal unlock policy | Not a new level entry | Historical entry can write pilot data before saved policy is installed |

Source order: [GAMESEQ.C:1305–1516](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1305-L1516),
[GAMESEQ.C:514–611](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L514-L611),
[GAMESEQ.C:1631–1675](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1631-L1675),
[OBJECT.C:2222–2246](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2222-L2246),
[AIPATH.C:1239–1251](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L1239-L1251).
The ordinary death branch first ends the death sequence and decrements
lives. No remaining life means game over. Death after reactor destruction
instead takes the failed-escape/advance path; it is not the ordinary
same-mine replacement. Keep those conditions explicit in tests.

## Identity and retained state

A numeric slot and signature identify an object only within their
identity scope. For reasoning across boundaries use the abstract tuple
(mine instance, slot, generation). The mine instance is a proposed
model concept, not a stored DOS field.

- [GAMESAVE.C:1297–1316](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESAVE.C#L1297-L1316)
  restarts the signature counter and assigns signatures to loaded level
  objects. Equal numeric identifiers in consecutive mines need not refer
  to the same entity.
- Ordinary replacement positions and reconfigures the existing console
  object. Ship life and persistent object identity are not identical.
  A retained proximity mine can still refer to the same console identity.
  Keys are retained in the ordinary new-ship branch; new-level entry
  separately removes them. Do not equate killing a player with clearing
  the mine or every durable gameplay record.
- [OBJECT.C:2222–2246](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2222-L2246)
  selects transient types and any live exploding object. A delayed
  explosion controller/target can be removed before its pending contents
  are released. Already released pickups are not removed by that predicate.
  This is a source cleanup contract, not evidence that every pending
  lifecycle is visible during a real respawn.
- [STATE.C:929–973](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L929-L973)
  restores object slots and saved signatures, clears/relinks segment
  memberships and reconstructs the allocation frontier as one plus the
  maximum of zero and live signatures. The allocator's historical
  ordering and retired generations are not fully represented by this
  operation. Existing path-pool and debris-count defects remain distinct
  ([DOS #15](https://github.com/ixylon88/Descent/issues/15),
  [DOS #65](https://github.com/ixylon88/Descent/issues/65)).
  A modern snapshot must preserve generation and update/allocation order
  where they affect the next decision; a record's sorting key is not
  the live simulation's ordering.

## Restore is construction followed by overlay, not time reversal

The registered reader accepts versions at least 6. The v7 middle-of-level
producer writes mission, level pair, GameTime, player, selected weapons,
difficulty and policy, then world and runtime blocks. The reader reads
the mission/level/clock first, initializes a new-game player, calls
StartNewLevelSub, installs the saved player and policy, then (for
mid-level mode) overlays the objects, walls, doors, trigger/factory
and reactor state, AI and automap. The compatibility between-level
path reads player before creating the next level and does not overlay
those world blocks. The registered end-level producer is commented out;
do not infer that this dormant mode is produced by normal play.

After a mid-level restore the historical reader explicitly re-arms
Fusion sound, laser and missile timers relative to GameTime and clears
the pending Fusion auto-fire time. StartLevel has already cleared the
Fusion charge and reset wall-clock sampling. The random generator's
full current state is not in this serialization. Consequently an
identical persistent snapshot does not imply identical next-frame
behavior. See [STATE.C:865–1058](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L865-L1058),
[GAME.C:1248](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1248)
and [GAMESEQ.C:1663–1674](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1663-L1674).
Do not conflate this intentional legacy loss with the separately
identified restore defects.

### Saving can change the running mine

[STATE.C:685–716](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L685-L716)
explicitly finishes live morph objects before writing them: the
runtime morph owner restores control/movement/physics and switches to
polygon rendering, then releases the morph association. If the owner
is absent, the writer instead marks the object for deletion and uses
inert control/movement. This affects the running object, not just a
temporary copy in the file. The source's stated intent is normalization;
it is not classified as an accidental new bug. No actual timing of a
retail save during morph was measured. Preserve a genuinely observational
capture in the Win64 plan, including thumbnail isolation and partial
morph state. Compare save-and-resume with the same pause/resume without
capture, not with a game that never paused.

## Independent source findings

| ID | Historical source and consequence | Follow-up |
| --- | --- | --- |
| RSP-01 | [Death camera creation](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1798-L1817), [retry and movement](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1659-L1692), [cleanup](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1575-L1599): if allocation fails a borrowed viewer is treated as an owned death camera. Persistent failure allows mutation and deletion of that viewer; the console-object deletion guard in obj_delete is a debug assertion. Conditional, not an observed crash. | [DOS #81](https://github.com/ixylon88/Descent/issues/81) · [Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183) |
| LVL-01 | [New-game initialization](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L479-L488), [level initialization](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L533-L550), [rollover](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L688-L702): time_level reset without hours_level; stale hours survive a level switch. | [DOS #83](https://github.com/ixylon88/Descent/issues/83) · [Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141) |
| RST-01 | [STATE.C:890–920](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L890-L920): between-level load uses prior difficulty during level construction and reads saved difficulty afterward. The next level's ammo floor, [boss interval](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L696-L722) and [factory capacity](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L440-L469) can be inconsistent. Dormant legacy reader, not the normal registered writer. Mid-level overlays make a blanket claim about all old-difficulty fields incorrect. | [DOS #82](https://github.com/ixylon88/Descent/issues/82) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| RST-02 | [GAMESEQ.C:1484–1493](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1484-L1493) evaluates the old cheat flag before restore reads the saved flag. [PLAYSAVE.C:523–536](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYSAVE.C#L523-L536) may write the active pilot's highest-level record. Both mismatch directions matter; the actual high-water change depends on existing pilot state. | [DOS #85](https://github.com/ixylon88/Descent/issues/85) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| RST-03 | [STATE.C:1047–1058](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1047-L1058) calls the Lunacy activation only for a nonzero saved flag; [AI.C:725–764](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L725-L764) mutates robot firing definitions and the difficulty, with a separate off transition. The in-game path can retain old active state even for a saved zero. The [game-entry initialization](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2660-L2669) also needs a distinct menu-restore test; saved effective difficulty and previous difficulty are not the same. | [DOS #84](https://github.com/ixylon88/Descent/issues/84) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) |

All five are scoped to focused patch15a investigations and fixes;
historical and dev remain unchanged. For RSP-01 no unsafe pointer
operation is reproduced by the model. For LVL-01 the mathematical
counter is H*3600 + f seconds. Resetting f but not H preserves an
obsolete multiple of 3600. The historical threshold is strictly
greater than 3600, not greater-or-equal; the model preserves that
distinction. For RST-01 the three modeled difficulty-derived quantities
are 7-d (minimum Concussions), 5-d/2 seconds (gate interval), and
3+d (factory capacity) for d in 0..4, independently of the overlay.
For RST-02 policy should be decided from validated saved state or
explicitly defined as no unlock on restore, not implicitly inherited
from the outgoing session. RST-03's desired off transition must also
restore definitions without overwriting the validated saved difficulty.

## Win64 and logical differential snapshots

The inspected [D1Death](https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/src/core/d1_death.h)
uses its own camera eye/segment and effects, avoiding the historical
pooled-camera alias. [PlayerForNextLevel](https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/src/core/d1_progression.cpp#L39-L53)
receives difficulty explicitly and resets the player signature for
fresh binding. [FlightSimulation::FinishDeath](https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/src/core/flight_simulation.cpp#L126-L153)
resets ship/death/controls, calls [D1Laser::NewShip](https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/src/core/d1_laser.cpp#L241-L261)
and does not recreate the mine. NewShip disables factories and resets
weapons/charge/palette but intentionally keeps world objects; it does
not call the full Reset that clears bolts and impacts. The corresponding
DOS cleanup of nonmine projectiles and pending exploding targets, and
AI route reset, warrant a parity trace. This is a current source-path
difference, not a measured runtime bug (audit #183).

The [savegame plan](https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/docs/savegames.md)
already separates pilot preferences/unlocks, campaign ticks, mine
state, runtime ordering, allocator state, RNG and draw history. This
research strengthens the need for three explicit transitions, with
capture as a fourth operation that is not a transition of the running
simulation. It does not choose a final schema or grant implementation
approval. A future validated restore constructs the selected baseline
with saved policy, applies removals/changes/births by stable identity
and reconstructs derived state without incidental progress writes;
compare the first subsequent decisions with an uninterrupted
reference. Test old/new mine epoch, normal death, final life,
reactor-destroyed death, retained mine, pending drop and partial morph.

## Reproduction and limits

Python 3.12.16; no game data required:
```sh
python3 modern/tools/verify_d1_single_player_transitions.py
python3 modern/tools/verify_d1_single_player_transitions.py --dos-root /path/to/Descent --win-root /path/to/Descent-Win64
```
The second form checks byte-exact Git blobs at the revisions above
before the same symbolic assertions. The script covers clock boundaries,
identity scope, transient cleanup categories, camera ownership outcomes,
difficulty pairs, policy flags, Lunacy mode and observational capture.
It does not run copied game code, observe an allocation failure, load
a saved game, produce a save file, or perform a network test. The next
runtime trace is tracked by [research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301);
add pre/post transition observations and first-decision comparisons
when the observer is available.
