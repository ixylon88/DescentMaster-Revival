# D1 native factory reactivation, occupancy and production-quota release

Follow-up to [factory limits](D1_NATIVE_FACTORY_LIMITS_OBSERVER.md) (#336). This changes the independent native observer and documentation only. Distinguish reachable runtime states, admitted checkpoint owners, and defective checkpoint rejection. No DOS/Windows executable run or file-format implementation.

## Evidence pins

- DMR base `497cff724c8881f72cd90fb42e94d4732d714152` (merged #336, both public checks successful). Unchanged Win64 `cb79b180e65251968997988c437ab9aaa9ce9da1` (0.0.118-05), exact [88-blob manifest](D1_NATIVE_TICK_EVIDENCE.json), including 49 core sources. Paths: `src/core/d1_matcen.cpp`, `d1_robot_factory.cpp`, `d1_robot_hits.cpp`, `d1_laser.cpp`, `flight_simulation.cpp`, `flight_checkpoint.cpp`, `matcen_checkpoint.cpp`, `robot_checkpoint.cpp`.
- Registered D1 source pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`: [FUELCEN.C:444–484,528–775](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L444-L775), blob `8af10e2644805f1dd41a73df71b24198d386c0bd`, [COLLIDE.C:639–648,1233–1264,1669–1728](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1669-L1728), blob `a1f69c859ffda308c8f0b5a688f857d7c70c600c`, [WALL.H:149–162,211](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L149-L211), blob `a2520988bda01a011d64565356276f25c4c0969e`, [WALL.C:248–260](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L248-L260), blob `1112ebf08c652a60a7de5b42269fd1e0400de4f9`. Source facts, not historical retail measurements.

## Occupied factory (nonlethal, exact zero, lethal)

Synthetic seven-room corridor, difficulty 2, Q=65536, T(n)=floor(nQ/60). Direct public station activation before tick 1 and duplicate before tick 2 (already enabled, ignored). Fixed-step flight simulation. Open pilot: room 0 at its center, one flyable exit; sealed pilot: same room and pose, close the two directed corridor links between rooms 0 and 1 (solid disconnected synthetic geometry, **not** a dynamic door test). Both have a harmless, immobile level owner in room 6. Robot controls: two immobile level robots in slots 1 and 4, positions x=-6Q/+6Q relative to station center, strength 10Q/2Q, mass 4096Q, no drag, no firing; open factory room 1 with pilot at z=15Q in room 0, sealed factory room 0 with pilot z=40Q in room 1. No movement inputs. The heavy synthetic hulls remain in the station during the observed hits.

For each blocked visit the delay is sampled before occupancy, not after. Independent threshold and fixed arithmetic:
```text
D = distance/64 + 2Q + 2*r;   timer += T(n)-T(n-1)
if timer > D and blocked: timer = floor(D/2)
```
Here no upper/lower delay clamp is reached. First RNG draw 16838 (state 1103527590). For the open pilot at one exit, three more draws make state 3295386429; sealed pilot executes no exit-noise draw. Both have first timer 82374. Robot waiting oracle uses stationary pilot-to-center distances 25Q and 40Q respectively, one draw per waiting tick until the lethal event, checking saved RNG at every admitted boundary. Actual slot selection picks the last active robot in the port's slot walk, not necessarily the first historical segment-list occupant; the other robot stays at 10Q through the lethal hit. No historical equivalence of object-list order asserted.

| Fixture | Block ticks | Shields after each block | Impulse at first block |
|---|---|---|---|
| Open pilot | 1 | 96Q | nonzero |
| Sealed pilot | 1 | 96Q | zero |
| Open robot | 1, 75, 153 | Q, 0, -Q (slot 4) | nonzero |
| Sealed robot | 1, 75, 173 | Q, 0, -Q (slot 4) | zero |

No grid, no capacity debit on occupancy. Capacity=5, lives=2, activation clock continues, blocked event and hit cue/effect occur. Exact zero shield is not lethal; the next one-unit hit records a real Matcen kill (slot 4, source -1, cause Matcen, no score or extra life), increments both kill counts, and excludes capture under the current no-kill launcher owner gate. Every admitted tick in the 31-tick pilot traces and up to the lethal boundary minus one in the 200-tick robot traces is freshly restored; compare every tick, including after rejected capture. Native outputs compared, not replayed. The robot observer terminates the independent first-occupant oracle at the lethal event; it does not assert exact later selection through dying objects.

### Historical COL-06 — uninitialized no-exit direction

Both player and robot materializer collision handlers declare an automatic exit direction, assign it only inside the flyable-side loop, then unconditionally pass it to the force helper. `bump_one_object` reads that local vector before scaling/applying it. With zero flyable sides no assignment occurs; there is no corresponding precondition in the FUELCEN occupied-branch dispatcher. Non-flyable wall and closed-door classifications make the condition meaningful. This is a **conditional source-confirmed uninitialized read**; no assertion about a particular retail level or Watcom runtime force/crash. Win64 `RepelOccupant` explicitly starts direction at zero. The actual sealed pilot and robot runs above verify zero impulse with the nonlethal damage, flash and cue intact; open controls verify nonzero impulse. Fix proposal for DOS patch15a: initialize to zero or skip the force if no qualifying exit while preserving the existing last qualifying exit in nonempty cases. [DOS #107](https://github.com/ixylon88/Descent/issues/107), [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156), [#183](https://github.com/ixylon88/Descent-Win64/issues/183). Existing EXP-06 [DOS #60](https://github.com/ixylon88/Descent/issues/60) null lethal-player killer pointer is separate, not re-tested.

### Win64 checkpoint defect: pilot-only factory hit

Repeat the open pilot fixture **without** the unrelated level robot. At tick 1 a genuine occupied event, shields 96Q and one hit flash, no shot/reactor/robot/grid. Capture fails with `Invalid wall effect.` while preserving the actual source state. The same pilot-hit trajectory with the unrelated level robot does admit capture. The launcher validation and wall timeline assume zero shots/reactor/robot records implies only wall-origin stationary flashes, but this flash is made by the station. The gap is in capture/effect ownership, not gameplay. [Win64 #243](https://github.com/ixylon88/Descent-Win64/issues/243). Do not use a dummy robot as a production workaround.

## Actual projectile kill frees quota before station pass

Two synthetic 18-room corridors: six empty prefix slots, 16 stations in rooms 1–16, stationary pilot z=15Q, type 2 immobile generated robots with 2Q shields and score 123. Primary weapon speed 240Q, strength 4Q, lifetime Q/6, zero gun offsets. Input activates all 16 stations in reverse order before tick 1; ascending station updates create 15 at tick 32 (slots 6–20). Duplicate input at tick 2 does not reset clock or spend life. Last station forming, timer Q/2, capacity 5, grids expire at 121. One real primary-fire input at the specified tick (not direct damage, synthetic kill-count injection, or an object deletion). The native projectile phase encounters slot 6 six ticks later, before station updates. Kill is credited, score +123, robot count 16, kills 1; the victim's negative shields and active delayed-death hull remain at that very boundary. Slot 21 is appended for the waiting station in room 16 with a fresh morph and capacity 4, no grid or old cue replay. Quota full again: 16-1=15. Later the old slot stops being visible, but remains part of the slot list; slot 21 persists. Actual capture at kill and final boundary fails on the documented no-kill owner exclusion. Compare independent ongoing runs, not purported post-kill restores.

| Trace | Fire input | Actual kill and birth | State just before release |
|---|---:|---:|---|
| Still enabled, grid expired | 130 | 136 | forming, timer Q/2 |
| Reactivated after expiry | 1563 | 1569 | forming, timer 1000Q |

### Reactivation sentinel and reachable captured state

In the late trace the station disables at tick 1560, still forming. Activation at tick 1561 spends one life (remaining lives 1), sets capacity 5, timer 1000Q=65536000 and 26Q lifetime, **does not reset forming**. Duplicate activation at 1562 is ignored; full quota prevents timer progression. Grid absent, last timer exactly activation sentinel. Real CaptureCheckpoint succeeds at both 1561 and 1562, with raw remaining 1702844 and 1701752. Fresh restore rejects both with `Invalid factory state.` because RestoreFactories requires a forming timer <= clip/2. Neither capture was tampered with. Fresh candidate remains unchanged; valid tick-1560 checkpoint can be restored on each rejected candidate. [Win64 #242](https://github.com/ixylon88/Descent-Win64/issues/242). After the real kill at 1569 the live trace correctly births without another grid. Fix the admission model, not the historical gameplay flag/timer semantics. DOS FUELCEN sets Timer, Enabled, Capacity, Disable_time and decrements Lives but does not clear Flag; it also requests a distinct activation light (not modeled by this experiment). No new historical bug claimed for retained formation itself.

All three activation lives have been consumed in the late trace: second deadline at 3120, third activation at 3121 (lives=0, forming=false, capacity=5 and timer=1000Q held at full quota), third deadline at 4680, fourth request at 4681 ignored. No additional birth/kill. That last phase is gameplay only; the previous real kill still excludes checkpoint owners.

## Results and boundary taxonomy

Each case compares two independently initialized native flights. One never captures/restores; the other captures/restores freshly at every admissible occupancy boundary and selected pre-kill quota boundaries (ticks 1–34, 121, early firing, 1559/1560); after the kill it remains live and is compared through the stated endpoint. No mutated-state injection; source/candidate samples and kill/cue/event sequences compared. Valid retry after each known reachable restore rejection.

| Case | Comparisons | Successful loads | Known owner capture exclusions | Reachable rejected restores |
|---|---:|---:|---:|---:|
| Open pilot | 62 | 31 | 0 | 0 |
| Sealed pilot | 62 | 31 | 0 | 0 |
| Open robot | 352 | 152 | 2 | 0 |
| Sealed robot | 372 | 172 | 2 | 0 |
| Enabled quota release | 256 | 36 | 2 | 0 |
| Reactivated quota release | 4720 | 39 | 2 | 2 |
| Total new | 5824 | 461 | 8 | 2 |

One further reachable pilot-only **capture rejection** is tracked separately (not a no-kill owner exclusion, not a malformed checkpoint). Cumulative native continuation 29190 comparisons / 7374 successful loads / 82 previous deliberate malformed-restore rejections unchanged; 15 separately known-owner capture exclusions (7 prior + 8 new), two reachable restore rejections, one reachable capture rejection. Do not mix expected regression witnesses with malformed-file rejection or claim the defects fixed.

GCC 14.2.0/Linux x86-64, exact manifest check, optimized and fail-fast UBSan PASS (including reproduction of the known defects), stdout byte-identical, prior #336 output prefix unchanged. Reproduce from a trusted checkout of the pinned Win64 tree:
```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```
Expected output includes the six totals above, one pilot-only capture rejection, two reactivation rejection lines, the two real kill/birth ticks, and `NATIVE TICK OBSERVER PASS`. PASS means evidence reproduced, not that the two reported port bugs are resolved.

DIFF requirement: retain actual manufactured count and independent kill accounting (including noncredited factory kills), stable generated identities including dying slots, current and pending death state, activation/life/formation sentinel and absolute relative clock; independent effect origin and lifetime. Full saves remain outside this witness. Next: generated-owner damage, delayed death, and offspring/boss-created owner accounting as separate domains, not broadening the currently admitted checkpoint arbitrarily. Refs [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#156](https://github.com/ixylon88/Descent-Win64/issues/156), [#183](https://github.com/ixylon88/Descent-Win64/issues/183). No real retail DOS level, dynamic closed door, actual save file, renderer or audible output.
