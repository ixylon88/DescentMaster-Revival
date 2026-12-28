# D1 world state: walls, triggers, effects, reactor and stations

Historical registered Descent 1.5
[f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1);
Win64 dev
[2df73995c1d213007b736b411bef37e48d681112](https://github.com/ixylon88/Descent-Win64/tree/2df73995c1d213007b736b411bef37e48d681112).
Continue [single-player transitions](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md),
[wall resources](D1_WALL_RESOURCES.md),
[wall motion](D1_HOMING_LAUNCH_AND_WALL_MOTION.md),
[reactor countdown](D1_REACTOR_COUNTDOWN_ARITHMETIC.md), and
[wall explosion producers](D1_EXPLOSION_TARGET_UNION.md#player-death-and-exploding-wall-producers-pr-173).
This is a static lifecycle and snapshot contract with independent,
data-free witnesses, not a save reader/writer modification, runtime
reproduction or a statement that all combinations occur in stock levels.

## What is actually in the v7 file?

[STATE.C:713–755][save] writes the active prefix of Walls, ActiveDoors,
Triggers, six side records per segment (wall number, primary texture,
oriented secondary texture), destroyed/seconds words, RobotCenters,
ControlCenterTriggers, Station, five additional reactor words, AI and
automap. [STATE.C:972–1036][restore] restores these in that order after
rebuilding saved object identities. The level loader had already
constructed geometry, initial station links and effect definitions;
[StartNewLevelSub][start] had initialized robot/morph/factory state,
cleared the destroyed flag, reset effects and built derived reactor gun
positions. Overlay is not equivalent to rerunning the events that
produced the saved values.

| Owner | Baseline or stored data | Additional dynamic obligation |
| --- | --- | --- |
| Walls and doors | Wall identity, type, flags, damage, phase, key/clip, linked wall; ordered active door records and time; side texture IDs | Distinct flight, render and render-past decisions; linked part membership, active order and exact current texture |
| Destructible wall | Both blasted flags and saved side textures; already created fireballs | Separate exploding-wall owner list, age, future emission attempts and mine identity are **not saved** |
| Stuck projectiles | Object records and signatures, wall records | Wall attachment association and rotating table are **not saved** |
| Triggers | Flags, value, ordered links, timer | Consumed vs repeatedly dispatched policy; source and opposite owner validity; no replay of completed actions |
| Eclip animation | Level resource definitions; saved side overlay texture ID | Current clock/phase, stopped flag, one-shot owner/side/final texture, current texture-to-bitmap mapping **not saved** |
| Reactor | Destroyed word and displayed seconds, linked walls, stations, hit/seen/next-fire/present/dead-object words | Gun positions derived at baseline construction; separate optional fireball target and countdown; RNG/order and pending presentation |
| Factory and fuel stations | Segment-derived station IDs; RobotCenters and mixed Station records with flags, capacity, lives, timer, disable time and center | Pending production phase and live morph objects, counters, ordered updates/random draws; do not activate the restored factory a second time |

Ordinary respawn does not reload the mine or reset the active walls,
triggers or effect flags; the new-ship path disables factories
(subject to the known mixed-index bug), clears transient objects and
resets AI paths. Replacing the level or restoring another snapshot is
a different identity boundary. In ordinary simulation [GAME.C:3984–4046][frame]
does dead-player and reactor-death effects, advances exploding walls,
special effects, active doors and trigger timers, then moves objects
and dispatches player crossings, then updates stations and AI. Endlevel
frames advance special effects but return before the ordinary
exploding-wall/door/station work. Thus a change can be applied
before or after a query in the same frame; a save-boundary test should
record the next query, not only the eventual picture.

## Wall passage is not the picture

[WALL.H:149–161,211][wallh], [WALL.C:175–260][doorway]:
the child sentinel takes precedence over walls; a real connection
without a wall is flyable. A blasted wall becomes traversable immediately
even if its final texture has not appeared; a door still opening before
the opened flag can render past but not permit flight. An illusion that
is visible can be traversed; illusion-off removes its rendered wall.
Texture-derived transparency uses the primary bitmap's transparent
flag if no overlay texture exists and the overlay bitmap's
super-transparent flag otherwise. The overlay's orientation bits
are not its texture index. Visibility and collision are not the same
class; the texture-to-bitmap map can change as an Eclip advances.
[WALL.C:308–324][tmap] selects the clip frame on both reciprocal faces.
Do not infer a passage classification from a screenshot or infer the
exact saved texture from the door elapsed time alone (linked parts,
strict thresholds and previous [DOS #41](https://github.com/ixylon88/Descent/issues/41)–[#46](https://github.com/ixylon88/Descent/issues/46)
defects remain relevant). Preserve ordered active records and current
face state; rebuild derived permission maps before the first query.

### The two clocks of a blastable wall

[WALL.C:330–370][blast] immediately sets WALL_BLASTED on both faces.
For an exploding wall, a separate list entry in [FIREBALL.C:1141–1279][expl]
schedules one second of effects. For a raw elapsed T in 0..Q, Q=65536,
the cumulative number of attempted births is

    N(T) = floor(32 T²/Q²)

(compare PR #173). A step emits indices in the interval from N(T_old)
through N(T_new)-1; every fourth index has radial effects. Admission
to the object pool is a separate outcome, not a guarantee of N live
fireballs. The final texture is selected strictly after T>3Q/4.
Even before the first scheduled attempt two different timer values
can have the same blasted flags, pre-final picture and no born
fireballs. A snapshot of those observable fields does not identify
the remaining timer. The v7 save preserves generated object records,
not unexecuted future actions.

The omitted list cannot be recreated from only the flag and picture
without a policy decision. In addition, the list's initialization
occurs in [init_game][gameinit], not the inspected level-construction
or mid-level restore paths. Because endlevel can skip its updates,
an old owner can outlive a mine change. Treat missing continuation
and stale owner scope as different defects. A full fixed admission list
is another independent condition; the flags are already committed
when the explosion allocation is refused. Repeating wall_toggle also
does not qualify the already-blasted state before destruction.
These paths are conditional source findings, not claims about
retail frequency or an observed crash. Win64
[D1Doors::Reset/Blast/Advance][wdoors] clears its mine-local lists,
guards repeated blasts and reserves one exploding entry per
blastable definition, with the same strict picture boundary.

## Triggers and explicit actions

[OBJECT.C:2007–2023][cross] performs crossing dispatch only for the
moving player and only if the final segment differs from the original
segment. It iterates the accepted route rather than the set of
segments temporarily visited by FVI. [SWITCH.C:284–405][trg] evaluates
damage, normal/secret exit, energy drain, wall links, factory links,
illusion on then off; a secret exit returns before linked actions and
one-shot bookkeeping. Timer processing decrements nonnegative
timers but does not gate action dispatch. Repeated links retain their
file order; a door toggle opens only a closed door, not a closing door.
Both illusion flags set means the final action is off.

The flag named TRIGGER_ON is cleared after a one-shot action, but the
single-player crossing path never tests it before performing the action.
This is already documented in the port's
[trigger-runtime reference][wtrgdoc], which reports previously
executed synthetic DOS probes. The current
[Win64 test][wtrgtest] explicitly expects repeat activation and safely
handles a missing opposite trigger. The research here did not execute
those fixtures; we preserve their provenance separately. An eventual
1.5a correction needs compatibility qualification of original flags,
not a blanket gate that could disable legacy ordinary triggers.

The opposite trigger number is not necessarily defined on an existing
opposite wall. Illusion actions also need a valid pair, not just a
source record. [SWITCH.C:375–388][one] and [WALL.C:765–802][illus]
omit those separate checks. The inspected Win64 implementation
guards the optional opposite trigger and diagnoses an unpaired
illusion target. Do not equate absence with a reference to record zero.
The stored link count, segment and side references are interpreted
according to the consuming action (factory link uses a segment,
not the side index). The Win64 [parser][wparse] explicitly distinguishes
these domains. The registered matching-size reactor link reader is a
different branch from the size-mismatch fallback, whose loops have
empty bodies and fail to read the two arrays. Versions below 22 are
already rejected on the inspected registered RDL loader; older door
conversion branches below 20 are outside this admitted version range.
No old-format or intentionally malformed level run was performed.

## Effects: texture index, bitmap, owner, destination

[COLLIDE.C:819–842][monitor] sets an intermediate overlay for one
destroyed monitor when the one-shot Eclip is free, initializes the
clock/phase, records the side/owner and final texture; a busy clip
causes a later monitor to receive its final texture immediately. The
orientation bits from the original overlay survive both routes.
[EFFECTS.C:130–205][effects] clears active one-shots on level reset,
retains the selected frame rather than necessarily starting at zero,
and advances only when time_left drops strictly below zero. On
wrapping a one-shot clip it assigns the final oriented overlay to
the saved side. Current wall texture/bitmap mapping is a distinct
domain. Thus a persisted intermediate side texture does not encode the
transition owner, remaining frame time or final destination. Restoring
it without the missing owner need not produce the final destroyed
picture (EFX-01). General looping-phase loss is a legacy limitation;
losing an action with a durable final overlay is more than phase loss.

Critical Eclips advance their own clock and do not write mapping
tables directly; the referencing ordinary clip selects their current
frame after reactor destruction. This is ordered work; a dependent
clip earlier in the list can observe the critical clip's pre-update
frame. A modern implementation must explicitly preserve or qualify
that timing. The inspected Win64 [effect reader][wfxparse] validates
the alternate index but [EffectDefinition][wfxh] and [Advance][wfx]
do not retain/use the alternate link. [The existing documentation][wfxdoc]
marks reactor-dependent switching as deferred. One-shot monitor state
itself is implemented (replacement map and owner state); the
[existing tests][wfxtest] inspect busy second-owner behavior and reset.
No new renderer run or implementation defect claimed.

## Reactor and station domains

[CNTRLCEN.C:196–229,348–405][reactor] distinguishes the common destroyed
event, optional physical reactor fireball target, presence flag, and
gun positions built from the baseline object's pose. A boss can
cause destruction without a visible reactor object; the type-3
station still drives the countdown. Gun positions need a redraw/
rebind qualification if a restored live pose differs; normal
stationary reactor pose is not asserted changed. Dead object index
validity is a separate previously documented reference check; do not
infer a fireball target from a station or vice versa. A new restore
must not replay wall toggles, score or destruction audio as if it were
a new event. For each type-3 station [FUELCEN.C:791–885][count]
updates the shared seconds word from its own timer, using
RealFrameTime. The seconds value observed at the beginning of a
frame is a separate word, not required to equal every station's
derived value. The prior countdown arithmetic envelope remains
authoritative; no additional overflow claim.

Factories have two distinct indices: segment.matcen_num selects
RobotCenters, RobotCenters.fuelcen_num selects a mixed Station
record. A new level initializes three lives, the trigger debits
one and reinitializes capacity (d+3), remaining time (30-2d seconds)
and Timer; generation's phase Flag distinguishes wait vs formation.
[Trigger and phase sources][factory] and [init/disable][disable]
show that expiry disables the next tick but can still complete the
crossing tick, and a retrigger does not explicitly reset the pending
phase Flag. This is a historical state-policy boundary to qualify,
not a new asserted bug. Restore the saved station record, do not
call the trigger to recreate it. The known mixed-index disable,
signed creator and failed-birth counters are already
[DOS #26](https://github.com/ixylon88/Descent/issues/26),
[#28](https://github.com/ixylon88/Descent/issues/28),
[#25](https://github.com/ixylon88/Descent/issues/25).
Ordinary fuel-giving capacity debit is commented out in this revision;
actual delivered energy is the lower of the rate-derived amount
and the player's missing energy. Do not infer a finite fuel tank
from the station Capacity field alone.

The [Win64 Matcen][wmat] has independent enabled, lives, capacity,
timer and forming state, and explicitly retains the expiry-crossing
tick. The [Win64 save plan][wplan] already inventories ordering,
pending births and effects, reactor state, and reconstructed permissions.
This research extends the transition witnesses, not its final schema.

## Independent bug issues and audit linkage

| Finding | Classification | DOS / Win64 |
|---|---|---|
| TRG-01 | One-shot disabled bit not consulted; existing documented DOS synthetic repeat trace, historical compatibility choice | [#90](https://github.com/ixylon88/Descent/issues/90) / [#182](https://github.com/ixylon88/Descent-Win64/issues/182) |
| TRG-02 | Opposite no-trigger sentinel unqualified | [#92](https://github.com/ixylon88/Descent/issues/92) / [#182](https://github.com/ixylon88/Descent-Win64/issues/182) |
| TRG-03 | Illusion reciprocal wall/child unqualified; conditional unpaired target | [#87](https://github.com/ixylon88/Descent/issues/87) / [#182](https://github.com/ixylon88/Descent-Win64/issues/182) |
| WST-01 | Previously identified missing active explosion timeline in v7, now separately tracked | [#88](https://github.com/ixylon88/Descent/issues/88) / [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| WST-02 | Outgoing exploding-wall entry persists across mine reconstruction | [#86](https://github.com/ixylon88/Descent/issues/86) / [#183](https://github.com/ixylon88/Descent-Win64/issues/183) |
| WST-03 | Refused fixed-list admission leaves final texture unscheduled | [#89](https://github.com/ixylon88/Descent/issues/89) / [#183](https://github.com/ixylon88/Descent-Win64/issues/183) |
| WST-04 | Repeated toggle can dispatch an already blasted wall again | [#93](https://github.com/ixylon88/Descent/issues/93) / [#182](https://github.com/ixylon88/Descent-Win64/issues/182) |
| RST-04 | Missing wall-release association; separate from existing [#53](https://github.com/ixylon88/Descent/issues/53)/[#54](https://github.com/ixylon88/Descent/issues/54) | [#91](https://github.com/ixylon88/Descent/issues/91) / [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| EFX-01 | Missing one-shot owner/final overlay after restore | [#95](https://github.com/ixylon88/Descent/issues/95) / [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| RCT-01 | Empty loops in conditional size-mismatch reactor-link fallback; matching registered branch unaffected | [#94](https://github.com/ixylon88/Descent/issues/94) / [#184](https://github.com/ixylon88/Descent-Win64/issues/184) |

Patch work is separate against patch15a; no original code change here.
The issues describe static or previously documented facts, not new
retail observations. Data-free testing never performs an invalid array
access. For RST-04, [WALL.C:973–1048][stuck] holds the wall association
outside saved object records; the v7 serializer omits it independently
of the sentinel/identity bugs. Exact attachment after restore cannot
be presumed from a projectile pose.

## Proposed logical restore order and test boundary

1. Admit validated baseline, epoch, mission and policy; clear old
   mine-local owners. No gameplay action dispatch during preparation.
2. Install saved object identities, wall records, linked side flags,
   texture and trigger records; rebind station descriptors/records.
3. Install unresolved action ownership: doors, blast timelines,
   wall bindings, one-shot/looping effect state, reactor action
   latches, factory phases, RNG and allocation/iteration order.
4. Rebuild derived side passage, texture maps, gun/segment references
   from the final consistent state; verify ordered next decision.
5. Publish the entire restored state at the selected simulation
   boundary. Compare the first tick with an uninterrupted reference,
   including a just-blasted wall, partially opening door, crossing,
   active monitor, countdown and forming factory. Legacy missing
   state must be held or normalized by explicit compatibility policy;
   not synthesized from an ambiguous picture.

Reproduction (Python 3.12.16; no game assets):
```sh
python3 modern/tools/verify_d1_world_state_restore.py
python3 modern/tools/verify_d1_world_state_restore.py --dos-root /path/to/Descent --win-root /path/to/Descent-Win64
```
The second form verifies 20 historical and 23 Win64 source/document/test Git blobs first. The bounded witnesses cover 2,688 abstract doorway classifications, 65,537 raw explosion times, 6,144 trigger combinations, 38,870 Eclip phases, 80 factory activation/restore combinations, and 400 countdown cases, with additional admission, identity and ordering controls. Models exercise
bounded classifications, timeline non-identifiability, symbolic action
ordering, ownership, factory and reactor clocks. The historical DOS
reference runs described by the port are earlier evidence only.
[Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
remains the runtime tracker. No new editor write permission, format
extension, private game data or original engine execution.

[save]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L713-L755
[restore]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L972-L1036
[start]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1398-L1511
[frame]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3984-L4046
[wallh]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L149-L211
[doorway]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L175-L260
[tmap]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L308-L324
[blast]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L330-L370
[expl]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1141-L1279
[gameinit]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L561-L579
[cross]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2007-L2023
[trg]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SWITCH.C#L284-L405
[one]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SWITCH.C#L375-L388
[illus]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L765-L802
[monitor]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L819-L842
[effects]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C#L130-L205
[reactor]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L196-L405
[count]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L791-L885
[factory]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L437-L784
[disable]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L1281-L1327
[stuck]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L973-L1048
[wdoors]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/src/core/d1_doors.cpp
[wtrgdoc]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/docs/trigger-runtime.md
[wtrgtest]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/tests/trigger_runtime_tests.cpp#L253-L258
[wparse]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/src/formats/d1_triggers.cpp
[wfxparse]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/src/formats/d1_effect_clips.cpp
[wfxh]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/src/core/d1_effects.h
[wfx]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/src/core/d1_effects.cpp#L61-L139
[wfxdoc]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/docs/wall-effects.md
[wfxtest]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/tests/effect_tests.cpp
[wmat]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/src/core/d1_matcen.cpp#L26-L75
[wplan]: https://github.com/ixylon88/Descent-Win64/blob/2df73995c1d213007b736b411bef37e48d681112/docs/savegames.md
