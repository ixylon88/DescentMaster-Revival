# Native boss lifecycle: cloak, teleport, hit, gate and terminal death

## Evidence identity

[Research PR #341](https://github.com/ixylon88/DescentMaster-Revival/pull/341) continues [#340](https://github.com/ixylon88/DescentMaster-Revival/pull/340) (merged, both public workflows successful). DMR base `39be6ea638afe07ce4bac2da49c290cb869134c4`. New independent Win64 pin [0.0.118-12, 0bcbd12ceb7bc23fd387a6c99a84215bab71c529](https://github.com/ixylon88/Descent-Win64/tree/0bcbd12ceb7bc23fd387a6c99a84215bab71c529), [manifest](D1_NATIVE_BOSS_LIFECYCLE_EVIDENCE.json), from [Win64 #249](https://github.com/ixylon88/Descent-Win64/pull/249) and [#251](https://github.com/ixylon88/Descent-Win64/pull/251). Compared with the previous pin, seven of the 89 manifest blobs changed (CMakeLists, d1_robot_ai.h, d1_robot_boss.h/.cpp, flight_checkpoint.h/.cpp, robot_checkpoint.cpp). All 89 verified, all 50 portable core compilation units used. No change to previous pins/observers. The upstream pin now admits living **nongating** boss checkpoints, not the gate or death sequence. The prior #340 exclusion is correct for its own pin.

Data-free portable native execution of public core interfaces, not an original DOS/Windows gameplay run, actual level placement, renderer, sound output or save-file write. T(n)=floor(nQ/60), Q=65536, input times are differences of ceil(n·10^9/60) ns. The live observer compares independent native trajectories and selected source-derived invariants; no engine edits, forced live positions or timer injection. Separate direct controller cases deliberately assign local boundary values; not every combination is a reached game state.

## 1. Cloak and teleport clocks

For active, non-dying boss AI, the first cloak is started by a pending hit or strictly more than 10Q since the prior cloak end. The duration is 7Q; reveal only at age >7Q. Teleport requires age >floor(7Q/3), remaining cloak >floor(7Q/3), and time since last teleport >8Q. At a successful jump, select one room using the owned teleport stream, move to its center, face the true pilot, keep translational/rotational velocity and clear next_fire. A same-room jump is still a jump.
   
When the teleport predicate is false, a pending hit under cloak is consumed and last_teleport moves back by 2Q. When the teleport predicate is true, the jump wins and the hit remains pending. A real boss shot subtracts another 4Q from last_teleport; this is independent of the gate clock, which retains its own timestamp, RNG and effect request. During death, the cloak state and teleport RNG are unchanged; no new jump is selected. Normal controller advance can still increment its time before the terminal stop.

Direct `RobotBoss::Advance` / `BossCycle::Fired` matrix: 2 cloak states × 2 hit states × 2 firing-credit states × 2 death states × 12 raw age boundaries (third, final third, end and end+pause ±1) × 3 raw interval boundaries (8Q±1) = **576 cases**, 16 jumps. Verify all clock/latch/RNG transitions, preserved gate/death fields, exact arrival room and native geometry direction, retained velocity, zero firing delay on jump, no movement change otherwise. The room ordering is explicit and includes the already tracked duplicate origin, [DOS KI-13 #24](https://github.com/ixylon88/Descent/issues/24). The independently computed RNG recurrence uses unsigned 64-bit multiplication and truncation to 32 bits; vector operations remain public native math, not a second geometry engine.

## 2. Live combat and same-tick order

Base mine is a 12-room corridor (room center spacing 40Q), pilot at z=28Q in room 1 facing +z, boss slot 2 center of room 1, facing pilot, radius Q, synthetic 100Q shield for living cases, zero steering speed, mass 4096Q, one gun in firing cases. Fire wait 3Q, harmlessly short hostile projectile life Q/16, primary shot speed 240Q, strength Q per bolt, interval Q/8, life Q/2, score 123. All fixtures difficulty 4; prefix six slots. Super-boss child types are stationary synthetic non-firing actors with small morph models. No factories or real resources.

| Case (enum) | Primary input ticks | First cloak | Jumps (tick:room) | Boss shots | Gate births |
|---|---|---:|---|---:|---:|
| Ordinary (0) | 1,31,140 | 5 | 146:5 | 5 | 0 |
| Super (1) | 1,31,140 | 5 | 146:5 | 5 | 5 |
| Coincident super (8) | 37,67,177 | 41 | 181:5,302:0 | 6 | 5 |
| Coincident ordinary (9) | 37,67,177 | 41 | 181:5,302:0 | 6 | 0 |

All run through tick 1000. Super and coincident super gates create at 181,362,543,724,905. In the coincident super case, the actual shot at 177 reaches the boss before the tick-181 update: the prior hit latch is true. At **181** the event order is precisely:
   
1. Teleport to room 5 (same independent teleport selection for the ordinary control).
2. Gate attempt and successful new helper ID 6.
3. Boss shot, despite the pending hit on entry.
   
The jump writes last_teleport=T(181); the shot changes it to T(181)−4Q. Hit remains true after the completed tick. At 182 the hit is consumed, changing last_teleport to T(181)−6Q. The gate timestamp is independently T(181), not the backdated teleport timestamp. No extra gate or teleport RNG draw from the hit credit. Second jump at 302 into room 0. The independent ordinary control has the same two jumps, shots and pending hit but no gate owner; it freshly restores through both 181 and 182. The same-tick event order is actual observer order, not an assumption that all real DOS objects update in the same order.

## 3. Player cloak changes gate eligibility, and range is sampled before the jump

Far pair: 22-room corridor, boss in room 20, pilot at center of room 0, neither firing (distance initially 800Q). One case plain; the other starts with a real placed cloak pickup at the ship. Cap and resource budget are not exhausted. Boss first cloaks at 601 in both and first jumps at 742 into room 11, bringing it to 440Q from the stationary pilot.

- Plain pilot: far visible gates at 181,362,543,724,905 (actual native LOS/eligibility; not a claim about all levels).
- Cloaked pilot: no early remote gate while actual range ≥600Q; the due clock is not advanced. At jump tick **742** the old pre-jump range is still used and there is no gate. At **743**, next reached AI update, first helper; next at 924. The new nearer position has not retrospectively altered the previous tick's sample.
- The player cloak is separate from boss cloak: it disables visibility override of remote gating but does not stop nearby gating, or the boss's own cloak, jump or timing.

No original FVI reproduction is claimed. [Native pre-jump sampling](https://github.com/ixylon88/Descent-Win64/blob/0bcbd12ceb7bc23fd387a6c99a84215bab71c529/src/core/d1_robot_ai.cpp#L367-L384), [native gate](https://github.com/ixylon88/Descent-Win64/blob/0bcbd12ceb7bc23fd387a6c99a84215bab71c529/src/core/d1_robot_factory.cpp#L128-L151).

## 4. Death sequence is not an immediate ban on helper creation

Four actual player-shot death cases, no boss gun, same synthetic controls, through tick 650. Starting boss shields zero for visible, terminal and ordinary deaths (zero still alive); 2Q in cloaked-death case: first salvo reduces exactly to zero at tick 4, contact flag starts cloak at tick 5, second salvo at tick 31 makes shields negative at tick 34. All cases credit exactly one boss kill, 123 points. No further cloak start or jump during dying; the cloaked-death case retains its cloak bit, not an independent animation of reveal.

| Case (enum) | Fire input | Kill | Death voice | Terminal / reactor handoff* | Breakup | Hull removed | Successful gates (dying) |
|---|---|---:|---:|---:|---:|---:|---|
| Visible (2) | 1 | 4 | 204 | 365 | 379 | 394 | 181,362 (both) |
| Cloaked (3) | 1,31 | 34 | 234 | 395 | 409 | 424 | 181,362 (both) |
| Terminal coincidence (4) | 179 | 182 | 382 | 543 | 557 | 572 | 181,362 (only 362) |
| Ordinary (5) | 1 | 4 | 204 | 365 | 379 | 394 | none |

*Reactor countdown fixture attached only to the three gated death cases. Its destroyed flag first appears at the terminal tick; ordinary death tests launcher death without a reactor owner. In these synthetic fixtures there are no linked doors. No entire countdown/detonation/escape is exercised.

Voice threshold e>6Q−0x2ae14=217580 raw, terminal e>6Q=393216 raw; e=T(n)−T(kill). At terminal c.time stops at T(n−1), the gate effect request is Unchanged, and no new gate attempt or shot occurs. The ordinary delayed explosion consumes Q/4 including terminal tick; at halfway through the second clip Q/4 later, hull removed. Delay/clip/active-hull state remains separate from the terminal controller state and from retained identity. The previous #340 helper-death results covered a different actor, not the boss controller itself.

The terminal case isolates a **real compatibility boundary**. At 542, T(542)−T(362)=3Q; at 543, T(543)−T(362)>3Q. Yet the terminal controller returns before the gate update and no birth, new effect or cue occurs. The gate last timestamp stays 395400 raw and RNG state stays 2633739833, unchanged since 362. Until that terminal point the live gate oracle allows attempts during the death phase and finds the five total successful dying-phase births in the three gated death cases (2+2+1). See [Win64 audit #252](https://github.com/ixylon88/Descent-Win64/issues/252). Historical wrapper source has no terminal gate filter (below); no actual original terminal birth or retail difference inferred.

## 5. Death RNG and audio requests

Separate local `BossDeath` step matrix uses 30, 60 and 120 nominal Hz, raw elapsed T_h(n)=floor(nQ/h) and one additional step after terminal. Size/room and probability-derived sound member checked on returned flashes with contained geometry; independent recurrence, threshold test before voice start, skip random draw on exact crossing update, early probability r<8dt, late r<16dt, and 6 additional draws on a successful contained request (size, three direction samples, radius factor, sound sample). Rotation is e/9, e/5, e/7 before ordinary physics. The flash point uses native geometry support; the sample counts are not statistical expectations or measurements of an original DOS renderer/audio playback.

| Nominal Hz | Voice tick | Terminal tick | Early / late flash returns | Early / late sound sample true | Final RNG |
|---:|---:|---:|---:|---:|---:|
| 30 | 100 | 181 | 46 / 81 | 13 / 8 | 1470285147 |
| 60 | 200 | 361 | 50 / 87 | 17 / 16 | 282126955 |
| 120 | 399 | 721 | 51 / 85 | 11 / 22 | 3644656129 |

**1,266 direct steps**. The different flash counts and final RNG states demonstrate sampled schedule dependence of this helper, not the production 60 Hz simulation varying with render rate. All four live 60 Hz deaths issue exactly 137 small-flash observer callbacks each (548 total); they check the RNG transition every death step and one voice and one terminal blast cue per run. Playback consumers return no repeats. The sound member of each flash is not a request from the boss action consumer: `UpdateRobot` forwards only the geometry, independently producing the voice and terminal blast.

**New historical source defect AUD-02**, [DOS #109](https://github.com/ixylon88/Descent/issues/109), [Win64 audit #254](https://github.com/ixylon88/Descent-Win64/issues/254): after the successful attached small-fireball allocation and r<8192, `create_small_fireball_on_object` sets volume Q/2, doubles it for a robot but calls playback exclusively in the **else if (sound_flag)** branch for nonrobots. Thus the robot-specific volume is dead and the early boss flag 1 cannot reach playback. This is a local logic/dead-store finding, not a claim that someone heard (or did not hear) a particular retail audio recording. Source truth table conditional on successful geometry/allocation and sound sample <8192:

| Owner | sound_flag | Effective playback request |
|---|---:|---|
| Robot | 0 | none |
| Robot | 1 | none (doubled volume unused) |
| Nonrobot | 0 | none |
| Nonrobot | 1 | SOUND_EXPLODING_WALL, Q/2 |

At sample ≥8192 no sound branch; the historic helper skips this probability draw if allocation fails. Win64 small-fireball sound member is derived but not delivered by boss update, preserving the audible omission without the exact unreachable branch. Do not equate RNG trajectories: DOS uses a shareable CRT stream and an allocation-conditioned sample; native owned stream and helper point check differ. Optional correction/compatibility decision left to the audit, with targeted `patch15a` candidate and no unrelated source changes.

## 6. Checkpoint admission, reset and evidence boundaries

On this new pin the alive ordinary boss and the ordinary timed coincidence control each complete **1,000** fresh restores at completed ticks (one lane never restores; the other builds a fresh mine after each tick, restores and compares). The ordinary death case restores through tick 3 only, before its lethal hit at 4. **2,003 successful restores**, compared after restore and before the next refresh. Compare clocks, hit, cloak, teleport, gate/death fields, position, motion, hulls, resources, score, AI/joint/morph data, projectiles/effects/debris, event order and drained stereo/combat cues. Saved boss record keyed by level slot includes kind, active time, cloak start, last teleport, RNG and pending hit; rebuilds end/cloak from clock and immutable lists. Four invalid record mutations (slot, kind, future cloak start, future teleport time) at ordinary coincident tick 181 are rejected on the same fresh candidate, still tick 0 and default cycle; then valid restore, pending hit consumed at 182 and next jump/shot at 302. No replay of consumed cues or prior events.

37 **paired exclusion boundaries** (launcher and flight calls, 74 refusals) independently check that actual boss gate/death states cannot be captured. For the gated death runs with a countdown fixture and no separate reactor object, the outer flight checkpoint rejects unsupported owners before the launcher; the launcher call directly establishes the intended gate/death policy. Ordinary death after kill and nonghost gated living cases reject at the launcher boundary. No successful super-boss gate/death restore. After each of the ten cases reset both lanes and compare: zero time, default cycle incl. hit, gate/teleport/death RNG seeds, no cloak, six prefix slots and no pending boss cues. This is native fresh-scope reset, not a historical level-switch execution.

Live totals: ten pairs, **8,600 completed tick comparisons**, plus 2,003 post-restore comparisons, 37 unchanged-state exclusion comparisons and ten reset comparisons; 22 boss shot events, 8 jumps, 23 gate attempts/23 births (five during death), 548 death flash callbacks, four kills. No failures at the sampled gate placements; the previous #340 independently covers cap and budget refusals. Counts are separate from all earlier series.

Logical DIFF: retain active boss clock and cloak origin, pending hit, teleport last-time credit and RNG, separate linked helpers/gate clock/RNG/signal, death elapsed and RNG, reactor handoff and delayed breakup/hull state. The hit latch cannot be reconstructed from total damage. Direction/facing and identity are independent of whether room changes. Do not infer death terminal from negative shields, or gate stopping from cloak alone. Before future capture admission, bind boss phase/owner records and playback delivery appropriately; no file layout or write admission proposed.

## 7. Historical reference and follow-up

Historical DOS pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; verified blobs and lines:

- [AI.C:1396–1399, 2357–2438, 2480–2590, 2980–3013](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2480-L2590), `85a092e4844ff0f3ff17405438052a91883ce876`: fire credit, shared cloak/teleport/death, gate after shared routine, pre-jump distance and actual cloaked-player distance. The terminal invocation calls control-center destruction and explode_object, then returns to do_super_boss_stuff, which can still evaluate the gate. This was identified statically in #276/#282; the new isolated native fixture establishes the contrasting terminal early return, not a new DOS bug. [#252](https://github.com/ixylon88/Descent-Win64/issues/252).
- [COLLIDE.C:1248–1281](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1248-L1281), `a1f69c859ffda308c8f0b5a688f857d7c70c600c`: strict shield death, contact sets boss latch even before some later checks.
- [OBJECT.C:765–794](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L765-L794), `abecf7abceb472073d56a69375a301185520a731`: AUD-02.
- [FIREBALL.C:955–1021](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L955-L1021), `8dcc41ebacbeb04e8ae41509917326d725779b84`: delayed explosion changes active control to CT_NONE for subsequent object dispatch. [CNTRLCEN.C:211–226](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L211-L226), `80259ab3d1787269773990d02fe7a8bcfcc8f119`: starts countdown and toggles links without requiring a physical control-center object.
- Scope-reset question, **audit only**: [AI.C:601–606, 696–727](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L696-L727) clears Boss_been_hit but not Boss_hit_this_frame in those two local initializers. [GAMESEQ.C:1483–1487, 1664](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1483-L1487), `5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f`, reaches these reset routines; [GAME.C:2730](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2730), `a8b96b8c0dab275761f8e181b8dd225f85a4e19d`, is an additional call. [AI.H:158](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.H#L158) `30a83719971fb9d778b126e0336b6e14640c4825` exposes the global. Whether another writer or transition resets the latch, and a real fresh/restarted boss can inherit it, remains to be qualified; do not classify missing local assignment alone as a proven end-to-end DOS bug. Native [ResetRobots](https://github.com/ixylon88/Descent-Win64/blob/0bcbd12ceb7bc23fd387a6c99a84215bab71c529/src/core/d1_robot_hits.cpp#L95-L106) resets full cycle; tested above. Follow [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156) and [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).

Existing clock overflow [DOS #29](https://github.com/ixylon88/Descent/issues/29) / [Win64 #175](https://github.com/ixylon88/Descent-Win64/issues/175), destination list/capacity/fit KI-13/14/15 and retained budget #250 remain separate; not retested here. Historical shared boss globals, network authority, exact frame order, audio, allocation effects and game assets are not measured. Next: follow actual reactor/exit handoff and remaining helper states across terminal boss, countdown and level teardown, then revisit the remaining continuation-owner matrix.

## 8. Reproduction

From DMR root, trusted Win64 source tree at the above exact pin:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --series boss-lifecycle --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --series boss-lifecycle --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --series boss-lifecycle --win-root /path/to/Win64 --jobs 8 --sanitize
```

[Observer](../../modern/tools/d1_native_boss_lifecycle_observer.cpp), [shared verifier](../../modern/tools/verify_d1_native_tick_observer.py). GCC 14.2.0/Linux x86-64, check-only/optimized/fail-fast UBSan PASS, stdout byte-identical. All four earlier series check-only separately passed (not re-executed). SVG raster-reviewed; no private GitHub Actions used.
