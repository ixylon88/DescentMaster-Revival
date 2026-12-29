# D1 native factory quota, object budget and morph-context continuation observer

Follow-up to [the flight-activated factory observer](D1_NATIVE_FACTORY_CONTINUATION_OBSERVER.md) (#335). This is an independent host-native continuation experiment, not a save-file implementation, an original-game execution or a change to the Win64 core.

## Evidence and contracts

- DMR base `16e1876e1ecdbd257fef50bf7ca3a0608919f0b3` (merged #335). Win64 revision `cb79b180e65251968997988c437ab9aaa9ce9da1` (0.0.118-05), exact [88-blob manifest](D1_NATIVE_TICK_EVIDENCE.json), including all 49 core sources. Read upstream `tests/matcen_continuation_tests.cpp`, blob `260f1a25c2c85f33274f4562ca10791373dd9c05`; its Limits test already covers simultaneous production cap and failed creation. It was not run here. The independent experiment adds staggered batches, context membership/reuse, a full activation deadline, a one-slot differential control, and independent clock/event/RNG checks.
- Historical DOS Registered source `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`: [FUELCEN.C:528–650,720–775](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L528-L775), blob `8af10e2644805f1dd41a73df71b24198d386c0bd`; [MORPH.C:326–453](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L326-L453), blob `6c4d7b123bd0a4749e3c0486300e01de2240564c`; [MORPH.H:82](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.H#L82), blob `0ba61af1dc06e659b2b4bf78ee91f338641a475d`. Historical global cap compares total robots minus kills with original population plus 15; activation timeout is updated first. Capacity is debited and formation reset before allocation. The historical ordinary creation helper increments robot statistics before allocation and fails to roll them back (KI-18, [DOS #25](https://github.com/ixylon88/Descent/issues/25)); the station-local signed creator-tag defect (KI-16, [DOS #28](https://github.com/ixylon88/Descent/issues/28)) is separate. Five morph contexts are intentional: if all are occupied, morph_start returns before changing the newly created polygon robot's control/render/movement types. Normal birth is not prevented. On completion the context is released. These are source statements, not measured historical frame timings.
- Pin-specific Win64 contracts: `src/core/d1_robot_factory.cpp` (MaterializeRobot, ProduceRobot, AdvanceMatcens), `d1_matcen.cpp` (Trigger/Advance/RobotMorph::Advance), `d1_robot_offspring.cpp` (AvailableRobotSlots), `d1_robot_contact.cpp` (MoveRobots), `flight_simulation.cpp` (robot move before station updates), `matcen_checkpoint.cpp` (Capture/RestoreFactories). The quota is actual manufactured count >= kills + 15; the morph count is independent; the shared logical object budget includes allocated prefix holes, robot slots, pilot, live effects/projectiles, pending death delays, added pickups and debris. Only the prefix/pilot/robot/grid terms are exercised here.

## Independent experiments

Use Q=65536, T(n)=floor(nQ/60), difficulty 2, initial capacity 5, remaining activation 26Q, grid clip Q, grid storage age 2Q. Station i lies in room i+1. A fixed ship in room 0 at (0,0,15), original synthetic corridor/model from #335, all generated robots type 2 (root extent 2Q, two children and grandchild). Intentionally immobile robot definitions isolate allocation from occupancy/motion; actual flight simulation ticks, public TriggerMatcen inputs in descending order before tick 1 (stations 0–5) and 49 (6–15), not physical trigger crossings. No firing, kills, collisions or draw adapter updates. Station visits remain ascending. The six-slot level prefix consists of holes; separate one-station controls have 348 and 347 prefix slots, all holes.

| Tick | Actual births | Active morphs | Live grids | Station 15 |
|---:|---:|---:|---:|---|
| 1 | 0 | 0 | 6 | inactive |
| 31 | 0 | 0 | 6 | inactive |
| 32 | 6 | 5 | 6 | inactive |
| 49 | 6 | 5 | 16 | forming; timer 0 |
| 79 | 6 | 5 | 16 | forming; timer Q/2 |
| 80 | 15 | 5 | 16 | still forming; timer Q/2; capacity 5 |
| 121 | 15 | 5 | 10 | first six grids gone |
| 128 | 15 | 0 | 10 | timer unchanged |
| 169 | 15 | 0 | 0 | last grid expired, still forming |
| 1560 | 15 | 0 | 0 | first six stations disabled; station 15 still enabled |
| 1608 | 15 | 0 | 0 | station 15 disabled, forming retained, timer Q/2, capacity 5 |

First births slots 6–11, first five morph, sixth normal. Independently calculated finish tick 80 for first five; MoveRobots releases those contexts before station visits, enabling births in slots 12–16 to morph on the same tick, slots 17–20 ordinary; station 15 (16th) never produces. All 15 still alive. Second set of five finishes at 128. No artificial mutation needed to reach either limit. The independently calculated waiting thresholds use axial distance and LCG raw state, with no draw on single-type allocation; final state 2881533255 freezes at tick 80 even as activation clocks continue. Each tick checks the expected activation, grid and actual-birth event order, raw station fields, identity/count, exact context membership and grid slot/age. Checkpoint samples additionally check saved RNG and ordered birth/morph ownership. Former morphology point-level oracle in #335 remains intact; here point state/AI/motion and full observed sample are compared across native lanes, not independently rederived again.

Separate one-slot boundary at tick 32:

| Sparse prefix | Pilot | Live grid | Budget before attempt | Result | Station capacity | Actual manufactured |
|---:|---:|---:|---:|---|---:|---:|
| 348 | 1 | 1 | 350 of 350 | no robot | 4 | 0 |
| 347 | 1 | 1 | 349 of 350 | slot 347, morph | 4 | 1 |

Both have an actual grid from tick 1 and identical station timers/RNG; both reset forming and debit capacity at tick 32. The successful case retains its robot and finishes morph at 80; both grids expire at 121. The unsuccessful case produces no phantom increment or birth event, and its factory remains capable of later attempts (a second attempt was not exercised). This verifies a structural difference from KI-18, not a claim that DOS failed on an equivalent retail level. The capacity debit is intentionally compatible and not KI-18.

## Restore strategy and results

Three independently initialized runs per fixture: uninterrupted control never captures/restores; once-loaded lane rebuilt at tick 1; repeated lane torn down and freshly restored at every completed boundary through 170 (or 121 for the small controls), then at 1559, 1560, 1607, 1608. Compare every tick even between late sparse loads. Pending cues consumed and compared before capture; restored observers and cues remain empty, future event list matches the uninterrupted oracle. Capture stores station and generated object owners, not an anonymous morph pool; a full quota permits an expired grid with a frozen forming station. Reject two isolated malformed checkpoints: sixth active morph at tick 32, sixteenth generated record at tick 80, with unchanged fresh candidate and successful valid retry. Reordered valid histories are not authenticated; no general validation proof.

| Fixture | Comparisons | Loads | Rejected |
|---|---:|---:|---:|
| 16 stations (6+10) | 3393 | 177 | 2 |
| Prefix 348 | 364 | 122 | 0 |
| Prefix 347 | 364 | 122 | 0 |
| Total new | 4121 | 421 | 2 |
| Cumulative native continuation | 23366 | 6913 | 82 |

Former seven separately excluded captures and earlier independent suites remain unchanged. GCC 14.2.0/Linux x86-64, exact manifest check, optimized and fail-fast UBSan runs; stdout identical and previous output prefix unchanged. Reproduce from a trusted checkout of the pinned Win64 tree, without assets or network:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Expected final lines: `factory limits totals 16 prefix 6: 3393 comparisons, 177 loads, 2 rejected`, two one-station totals of 364 comparisons/122 loads/0 rejected, and `NATIVE TICK OBSERVER PASS`.

DIFF conclusion: station clocks and pending formation, grid age/slot, actual ordered robots and each active morph are distinct state. Full quota can leave a valid forming station without a visual effect even after timeout; neither grid presence nor morph context count defines robot count. Current admitted checkpoint scope assumes intact generated robots, no kills/boss offspring, and can reconstruct actual count from ordered records; do not extend that equivalence to a general save format. Next: reactivation of expired stations (including retained formation), occupancy blocking and quota release after a real kill, separating gameplay observation from the checkpoint's current owner exclusions.

Refs [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#156](https://github.com/ixylon88/Descent-Win64/issues/156), [#176](https://github.com/ixylon88/Descent-Win64/issues/176), [#141](https://github.com/ixylon88/Descent-Win64/issues/141). No new independent historical defect; no new DOS bug issue; KI-18 specifically corroborated as structurally avoided in this native case, KI-16 not re-tested. No renderer/audio playback, real DOS/Windows level or file reload, production recovery after kill, reactivation or larger owner acceptance claim.
