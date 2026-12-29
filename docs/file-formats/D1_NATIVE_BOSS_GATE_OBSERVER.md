# Native super-boss gate: helper lifetime, capacity and failed retries

## Evidence identity

[Research PR #340](https://github.com/ixylon88/DescentMaster-Revival/pull/340) continues [#339](https://github.com/ixylon88/DescentMaster-Revival/pull/339) (merged, both public workflows successful). DMR base `7492e40ea05944c9d22abb6f3f5b3c7567753eaf`. Win64 remains at [0.0.118-10, d9f78fa4aee1642aeaf720999173e88111c8364b](https://github.com/ixylon88/Descent-Win64/tree/d9f78fa4aee1642aeaf720999173e88111c8364b). Reuse the exact [offspring manifest](D1_NATIVE_OFFSPRING_EVIDENCE.json), not a duplicate source pin. The three older observer entry points are unchanged.

This is portable, data-free execution of public native core interfaces, with two independently initialized, **unrestored** trajectories per live case. No DOS/Windows gameplay, real campaign assets, renderer, audible output, save-file write or restore of bosses. Q=65536, T(n)=floor(nQ/60); tick inputs are differences of ceil(n·10^9/60) ns.

## 1. Clock, indicator, and admission are three decisions

For difficulty d=0…4, I=(10−d)Q/2. With elapsed E=now−last, a single-player attempt requires (distance/4 < 150Q or visibility) and E>I. The visual effect request is Restart for E>I/2, Stop otherwise, Unchanged if the range/visibility gate is not reached. These are requests, not measured texture updates. Success writes last=now; failure writes last=now−3I/4. The next eligible attempt requires **strictly** more than I/4 since failure, versus I since success. An eligible failure therefore does not immediately turn the indicator off; the subsequent reached evaluations remain in the restart region. Ineligible evaluations leave the clock alone. There is no unbounded retry loop inside one update.

| Difficulty | Normal interval (s) | Failure threshold (s, strict) | Maximum active tagged helpers |
|---:|---:|---:|---:|
| 0 | 5 | 1.25 | 4 |
| 1 | 4.5 | 1.125 | 6 |
| 2 | 4 | 1 | 8 |
| 3 | 3.5 | 0.875 | 10 |
| 4 | 3 | 0.75 | 12 |

Guard is pre-birth count >2d+3, not ≥. The last admitted count is 2d+3 and the maximum after birth is 2d+4; this is defined historical behavior, not an asserted off-by-one bug.

420 direct clock cases cover all difficulties, seven elapsed boundaries (zero and −1/equal/+1 around half and full intervals), three raw distance boundaries (600Q−1, 600Q, 600Q+1), visibility false/true, and last=0 or 2^33. All 40 due cases separately verify both strict retry branches at equality and +1 raw unit. The clock matrix tests wide signed timestamps without advancing a years-long flight.

## 2. RNG and placement

Type and room draws precede the cap check. A cap failure consumes two draws. If the cap admits the attempt, vertex and interpolation fraction consume another two, **even** if budget or overlap later refuses the placement. In this nonempty room-list fixture the selection matrix uses an independent unsigned 64-bit recurrence with truncation to 32 bits and the explicit 21-type weighted table plus corridor adjacency list (including the duplicated starting room). The position calculation uses the native public geometry primitives (not a separate fixed-vector arithmetic implementation). The matrix checks all d, counts 0…2d+5 and seeds 1…16, 800 selections including 160 cap refusals; room, type, position, final RNG and strict same-room overlap at radius equality and ±1 raw unit are checked (equality, one unit inside, and a different room).

Actual gate order: cap, resource budget, room containment/active robot overlap, pilot overlap, materialize append owner, flag as boss-gated, success clock, grid and one consumable stereo cue. A failure consumes no identity, emits no new grid/cue, and does not increase birth count. A frame's previous remaining effects need not disappear on failure. The [core source](https://github.com/ixylon88/Descent-Win64/blob/d9f78fa4aee1642aeaf720999173e88111c8364b/src/core/d1_robot_factory.cpp#L105-L151) and [clock/selection](https://github.com/ixylon88/Descent-Win64/blob/d9f78fa4aee1642aeaf720999173e88111c8364b/src/core/d1_robot_boss.cpp#L54-L93) are part of the verified manifest. The room-list duplicate remains the separate [KI-13 / DOS #24](https://github.com/ixylon88/Descent/issues/24) / [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156) audit.

## 3. Native saturation and ordinary failures

Twelve-room synthetic corridor, boss in level slot 2 (room 1, stationary speed, no guns, 100Q shields); pilot at (0,0,15Q) except pilot-block fixture. All available gated types have radius Q, shield 0 (still alive), a two-part morph model, stationary physics, mass 4096Q, death clip 3 duration Q/2, score 123, fixed energy contents. No factories, original resources or gameplay state injection. Prefix normally six level slots. Synthetic primary input uses speed 240Q, strength Q, interval Q/8, life Q/6, no robot hit flash (death effects remain). First appearance is type 19, room 0 from seed 1. The shot direction is fixed at initialization toward that first predicted position.

At each completed tick compare clock/indicator/RNG, append-slot identities, pilot/resources, active and retained hulls, shields, AI/motion/joints and morph points, bolts, impacts, debris, observer events and drained combat/gate cues. Independent schedule/count/selection oracle verifies exact attempt tick and draw state, new identity and geometry, grid/cue on success only; room/pilot blocking uses the public native predicates on the prior tick, not an independent collision implementation. All cases remain inside the range threshold; direct matrix separately tests far/visibility branches. No forced state edits. Capture rejection is explicitly checked on a subset before/after gate attempts, dying hulls and replacements; both flights otherwise continue normally.

| Case | d | End tick | Attempts | Created | Cap fails | Other fails | Peak | First cap refusal |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Delay kill | 0 | 1657 | 7 | 5 | 2 | 0 | 4 | 1505 |
| Explosion kill | 0 | 1657 | 7 | 5 | 2 | 0 | 4 | 1505 |
| Saturate | 1 | 1965 | 8 | 6 | 2 | 0 | 6 | 1897 |
| Saturate | 2 | 2230 | 10 | 8 | 2 | 0 | 8 | 2169 |
| Saturate | 3 | 2374 | 12 | 10 | 2 | 0 | 10 | 2321 |
| Saturate | 4 | 2399 | 14 | 12 | 2 | 0 | 12 | 2353 |
| Full prefix (349) | 2 | 363 | 3 | 0 | 0 | 3 | 0 | — |
| Robot blocks first point | 2 | 302 | 2 | 1 | 0 | 1 | 1 | — |
| Pilot blocks first point | 2 | 302 | 2 | 1 | 0 | 1 | 1 | — |
| Retained budget (345 prefix) | 0 | 1809 | 9 | 4 | 2 | 3 | 4 | 1505 |

In the budget-only case, 349 prefix slots + pilot consume all 350 logical allocations; attempts at 241,302,363 each consume four draws, no addition, ending RNG 836760821. The robot blocker is ordinary level slot 3 placed exactly at the first chosen point; the pilot case starts there instead. The independent selection oracle and native room/pilot predicates distinguish the two blockers at tick 241. Both succeed in a different sampled position on tick 302, ending RNG 2633739833, not a local resampling loop before the next deadline. No gate cue on first refusal.

## 4. A kill is not an immediate release of the cap

The two d=0 kill runs share four births and a first cap refusal at 1505, then a second at 1581. In each, a real primary fire input kills first helper ID 6; exactly one credited kill and 123 points. Both schedules deliberately straddle the death phases at the same retry boundary.

| Case | Fire | Negative shields / kill | Breakup starts | Hull removed | Cap refusal still counts dying ID | Next successful gate |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Delay kill | 1571 | 1576 | 1590 | 1605 | 1581 (delay) | 1657 |
| Explosion kill | 1556 | 1561 | 1575 | 1590 | 1581 (exploding) | 1657 |

The Q/4 delay includes the kill tick, so breakup is 14 completed ticks after kill here. Another Q/4 after breakup (15 ticks) removes the hull, independently of remaining effect age. Gate runs before the later projectile/death pass. The helper is active with negative shields throughout both phases, until the hull is removed. New helper ID 10 is appended at 1657; the dead ID 6 remains retained, invisible and un-reused. Both end with four active helpers, five successful births, one kill and RNG 675780521. The fixed energy content drops no item, item report or descendant. The retry clock is not reset by the kill, breakup or removal.

## 5. Separate capacity issue: identity history consumes admission

[Win64 audit #250](https://github.com/ixylon88/Descent-Win64/issues/250) records a **measured native constraint** rather than a new historical DOS bug. Repeat delay-kill with prefix 345: four births, slots 345…348; same fire, kill, breakup, cap-refusal and hull-removal ticks as above. The next three attempts 1657,1733,1809 consume four draws each but create nothing. At the latter two attempts only three live helpers remain, the room/pilot predicates allow the candidate, no teleport/bolts/impacts/debris remain, and the slot count is 349. The ordinary control does create at 1657. At 1657 the old impact still occupies a slot (portable impact lifetime 2Q), so only the latter two isolate retained occupancy. Ending RNG 4015624929.

[AvailableRobotSlots](https://github.com/ixylon88/Descent-Win64/blob/d9f78fa4aee1642aeaf720999173e88111c8364b/src/core/d1_robot_offspring.cpp#L68-L89) counts the entire logical target sequence, including removed hulls and sparse baseline slots, plus pilot and temporary effects. This ties retained logical identity history to physical admission. The historical allocator returns deleted object slots to a free pool. This data-free constructed boundary establishes a potential compatibility limitation; actual campaign reachability and allocation policy remain open. Audit all budget consumers before any fix: do not recycle logical identities or erase historical owners to reclaim physical capacity. Distinguish the cap, actual active resource budget, append identity sequence, successful manufactured count and credited/all kills.

## 6. Boss-created energy suppression

Fixed item contents, seed 1, held quad and Vulcan, empty ammo; direct public DropRobotItems ordinary versus boss-gated, enough capacity. Eight cases:

| Contents | Ordinary resulting ID, count, RNG | Boss-gated resulting ID, count, RNG |
| --- | --- | --- |
| Energy (1) | 1, 1, 3295386429 | 1, 0, 1 |
| Shield (2) | 2, 1, 3295386429 | 2, 1, 3295386429 |
| Owned quad (12) | 1, 1, 4182499122 | 1, 0, 1103527590 |
| Owned Vulcan (13) | 22, 1, 3295386429 | 22, 1, 3295386429 |

First sample 16838 >16384 permits replacement. Direct energy consumes no draw when suppressed; converted energy consumes the replacement draw but no scatter/lifetime draws. Vulcan converts to ammo, not energy, hence is not suppressed. Shield is retained. The item RNG is separate from gate RNG; the actual suppressed helper death also emits no drop report. These are fixed-count cases, not exhaustive probability/ownership combinations.

## 7. Historical source comparison and continuation requirements

Exact historical DOS source pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; verified Git blob IDs:

- [AI.C:719, 2092–2208, 2536–2590, 2994–3012](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2092-L2208), `85a092e4844ff0f3ff17405438052a91883ce876`: difficulty interval, same-room strict overlap against player/robot/control center, global count of OBJ_ROBOT with creator tag, cap before point draws, three backdating failures, full success reset and statistics after creation; quarter distance and visibility/cloak dispatch. Multiplayer has additional authority checks and is out of this fixture.
- [AI.H:150](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.H#L150), `30a83719971fb9d778b126e0336b6e14640c4825`: helper creator tag −1.
- [GAMESEG.C:1957–1968](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C#L1957-L1968), `8d58e7ec4decb4ea60e936fcca00799379361b96`: vertex and half-length interpolation draw. Original calls share CRT rand(); the native gate stream is separately owned. No equality of original random trajectories asserted.
- [FIREBALL.C:625–685, 938–951, 1068–1132](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L625-L685), `8dcc41ebacbeb04e8ae41509917326d725779b84`: suppression after replacement, breakup and delayed marking. The source also has a dead-model branch that retains an object; actual resource mapping is not tested here.
- [OBJECT.C:1524–1557, 1831–1858, 2043–2045](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1524-L1557), `abecf7abceb472073d56a69375a301185520a731`: marked ordinary nonplayer objects removed in deletion sweep, type OBJ_NONE and slot returned. Thus negative shields or even a deletion flag alone is insufficient to exclude an OBJ_ROBOT from historical gate count; exact DOS frame and order depend on death model, phase and FrameTime.

The strict count and shortened retries are observed semantics, not newly identified DOS defects. Known [KI-13](https://github.com/ixylon88/Descent/issues/24), [KI-18](https://github.com/ixylon88/Descent/issues/25) (ordinary factory failed-statistics bug; the boss increments only after success), and prior clock audits remain separate. No new DOS issue warranted. The **Win64** measured budget limitation is separately tracked in #250; no core change proposed here.

For a logical DIFF, retain gate timestamp/backdated retry, RNG cursor independent of successful births, per-boss clock and eligibility determinants, helper origin tag and immutable creation identity, negative shields/death phase/hull presence, actual budget/pool and effects independently, not merely count or score. Derive a living count only from the actual active owners. A failed gate does not need a fabricated owner or replayed cue; preserve the clock and RNG consequences instead. Existing checkpoint rejects boss launchers, so there is no claim of valid save/load at any of these boundaries. Follow [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).

## 8. Reproduction and limits

From DMR root, with the trusted exact Win64 source tree:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --series boss --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --series boss --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --series boss --win-root /path/to/Win64 --jobs 8 --sanitize
```

[Observer](../../modern/tools/d1_native_boss_gate_observer.cpp), [shared verifier](../../modern/tools/verify_d1_native_tick_observer.py). GCC 14.2.0/Linux x86-64, 89 exact blobs and all 50 portable core compilation units; check-only, optimized, fail-fast UBSan all passed, stdout byte-identical. The tick (88/49), generated (89/50) and offspring (89/50) series separately passed check-only, not re-executed. 420 clock cases/40 paired retry boundary cases, 800 selections/160 refusals, 8 direct item cases; ten live runs, 15,058 completed-tick comparisons, 74 gate attempts, 52 births, 14 cap and 8 other refusals, 22 intentional capture exclusions with additional unchanged-state comparisons, zero successful boss restores. These counts are independent of previous continuation series. No private GitHub Actions. SVG raster-reviewed.

Next: boss cloak/teleport, damage and dying state together with helper gating eligibility, the exact control handover and future checkpoints (still excluded until the actual owner is admitted). Real historical runtime comparisons remain in #301.
