# Random robot contents, failed births and successive generations

## Evidence identity

[DescentMaster-Revival #339](https://github.com/ixylon88/DescentMaster-Revival/pull/339) continues #338 after its two public workflows passed. DMR base `477c727baaf3d9d462a7606a177feb00c334ba41`. New independent [Win64 source pin 0.0.118-10](https://github.com/ixylon88/Descent-Win64/tree/d9f78fa4aee1642aeaf720999173e88111c8364b) and [manifest](D1_NATIVE_OFFSPRING_EVIDENCE.json), with 89 exact source blobs and all 50 portable core compilation units. The previous pin 0.0.118-09, its manifest and observer, and the original tick series remain unchanged. The new core revisions concern drop animation/continuation; the robot offspring producer is unchanged.

This is synthetic, portable native execution of actual public core interfaces, not an original DOS run, Windows renderer, editor write admission, file-format specification or an assertion of original campaign behavior. No protected game data. The [observer](../../modern/tools/d1_native_offspring_observer.cpp) contains the fixtures and the independent counting oracle. Q = 65536, T(n) = floor(nQ/60), wall-clock input ceil(n·10^9/60) ns.

## 1. Count and allocation are separate decisions

For a fixed positive contents count m, no initial probability or number draw is made. An empty contents record does not enter the release routine. For probabilistic contents with maximum m > 0 and probability p in [0,16], let r and u be successive 15-bit samples in [0,32767].

- Requested q = 0 if r ≥ 2048p; otherwise q = 1 + floor(um/32768).
- The strict boundary matters: p=8 and r=16384 fail; p=16 always succeeds, but still consumes both draws (even m=1); p=0 consumes one draw and cannot succeed.
- A successful draw is not a successful allocation. If a slots are available to the robot release, created c=min(q,a). Each attempted child consumes three scatter draws **before** its allocation. The first failed attempt ends this batch, so attempted b=c+[c<q], where [condition] is 1 if true and 0 otherwise. No subsequent retry.
- Total draws for a positive probabilistic request: 2+3b; zero request on nonempty probabilistic contents: 1; positive fixed contents: 3b; empty contents: 0. A full batch and a batch that fails exactly on its last requested child use the same draw count but have different identities. Conversely, zero newborns can result from three distinct paths with different RNG advances.

Native owned RNG recurrence: s' = (1103515245s+12345) mod 2^32, sample = floor(s'/65536) mod 32768. The oracle uses explicit 64-bit multiplication and truncation. For the exhaustive first-draw threshold matrix, s=(forced_next_state−12345)·0xeeb9eb65 mod 2^32 forces each of the 32768 first sample values, using one fixed low-16-bit representative per value. Test 17 probabilities and four maxima 1,3,12,127 plus four fixed/empty cases: **2,228,228** checks of request and final state. This is coverage of the first-sample domain, not all 2^32 starting states or all possible second samples.

Actual public `CreateRobotOffspring` helper: 64 starting states, two fixed/probabilistic modes, four probability values (0,8,9,16), five maxima (0,1,3,12,127), five capacities (0,1,2,7,127); **12,800** batches (5,040 no request, 1,552 zero admission, 2,842 partial, 3,366 complete). Oracle checks requested count, admitted count and ending RNG for every batch. Every successfully allocated child is compared to the same prefix of the unlimited native batch for scatter velocity; this is a prefix consistency check, not an independent fixed-vector velocity oracle. Position, segment, type/radius, identity orientation, normal behavior, fresh Direct AI, Hit awareness and LOCK/LOCK are also checked.

## 2. Actual capacity and probability cases during breakup

Seven synthetic rooms, a stationary pilot (0,0,15Q), ordinary level parent slot 0 at the centre of room 1, shield zero (still alive), one actual primary salvo at tick 1. Speed 240Q, power Q, life Q/6, interval Q/8, no hit flash, no debris, no dropped items, no factory or boss. The parent has radius Q, clip duration Q/2, score 123. A sparse level slot prefix varies the logical port budget without requiring hundreds of moving robots; the slot count is not actual visible hull count or the historical DOS free-object table.

All six cases kill at tick 7 and break up at tick 21. At this boundary there are no live projectiles; the newly allocated fireball occupies one effect slot and the pilot another. The old delay owner has already transitioned, so available=350−prefix−1−1 in the four capacity runs. The observed expiry of that fireball later frees its effect allocation but does not retry the release.

| Case | Prefix | Contents p,m | Available at breakup | Requested | Created | RNG draws | Ending state |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| Empty contents | 6 | 16,0 | not entered | 0 | 0 | 0 | 1 |
| Threshold miss | 6 | 8,12 | 342 | 0 | 0 | 1 | 1103527590 |
| Full | 345 | 9,12 | 3 | 3 | 3 | 11 | 180171308 |
| Partial two | 346 | 9,12 | 2 | 3 | 2 | 11 | 180171308 |
| Partial one | 347 | 9,12 | 1 | 3 | 1 | 8 | 2633739833 |
| Zero allocation | 348 | 9,12 | 0 | 3 | 0 | 5 | 4182499122 |

At seed 1, the first two samples are 16838 (bucket 8) and 5758 (requested 1+floor(5758×12/32768)=3). Empty contents emit no `RobotBirth`; a nonempty probability miss emits a zero-request/zero-created report, and complete allocation failure emits request 3/created 0. The report's `first_slot` is the current append cursor, not a dereferenceable new robot when created=0. Only created owners enter the persistent sequence. The first two cases both end with zero descendants but have different RNG; zero allocation is yet a third state.

Control never captures/restores. For each of six runs compare a fresh restore after each completed tick to the uninterrupted control through tick 160; 960 fresh loads and 1,920 comparisons. Compare pilot motion/resources/score/kills, robot allocation, hull identity, shields and visible motion/AI/joints, projectiles/fireballs, output reports and drained combat cues. The capture is after audio drain and before kill/birth reports are drained. Restoring does not replay reports or drained cues. Check checkpoint RNG every tick and item RNG remains 1. No need to retain failed-child slots, fabricated identities or completed event reports. The independent random position is necessary even when there were no children.

## 3. A three-descendant lineage, not just an unordered set

Separate real projectile run at the same pilot and parent positions, six level slots. Children have radius 7Q, shield zero and drag Q/3, a deliberately synthetic size/drag to keep subsequent generations within the stationary pilot's line of fire. No AI steering/fire, no physical hand-placement or mutation of the checkpoint. Fire at completed ticks 1,45,89,133. Child type 3 uses m=1,p=3; child type 4 uses m=1,p=2; child type 5 uses m=1,p=8. The initial type 2 parent uses m=3,p=9.

| Dying owner | Type | Kill | Breakup | Available | Requested / created | Source RNG → next |
| --- | --- | ---: | ---: | ---: | --- | --- |
| 0 (level) | 2 | 7 | 21 | 342 | 1 / 1 (slot 6, type 3) | 1 → 4182499122 |
| 6 (child of 0) | 3 | 50 | 64 | 340 | 1 / 1 (slot 7, type 4) | 4182499122 → 267834847 |
| 7 (child of 6) | 4 | 94 | 108 | 338 | 1 / 1 (slot 8, type 5) | 267834847 → 2111915288 |
| 8 (child of 7) | 5 | 138 | 152 | 337 | 0 / 0 (sample bucket 8 = p) | 2111915288 → 3297241969 |

Each newly appended child is observed at the live parent breakup position and segment, with its own immutable initial release origin, independent motion, no factory morph, normal behavior, Direct mode, zero path/firing/previous visibility and Hit/LOCK. Its contents come from its own bound type rather than the exhausted parent's batch. Death records persist even after hull removal. Through tick 300: four distinct deaths, three descendants, no fourth child, all four hulls gone and all impact sprites expired. Each tick is compared before and after fresh restore: 300 fresh continuation loads, 600 comparisons. Three malformed variants rejected with a fresh unchanged baseline, then the original valid checkpoint restored and compared: self-parent reference, wrong earlier ancestor whose type cannot release that child, omitted second-generation parent's death. Three negative/retry pairs are additional to the main comparison tally.

A useful invariant for a logical DIFF is the ordered append graph (parent precedes child) plus death and owner state. It is not sufficient to encode type totals, live-hull totals, or assume a missing child means the RNG did not advance. On this pin the in-memory checkpoint already retains `launcher.generated` source variants and `offspring_random`; validation checks earlier parent, type, maximum count, consecutive siblings and a matching breakup. It intentionally does not reconstruct the exact random history from type counts. No schema or write admission is proposed.

## 4. Historical source comparison and new defect DROP-04

Historic pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. Exact blobs verified:
- [FIREBALL.C:808–875](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L808-L875), [1064–1083](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1064-L1083), blob `8dcc41ebacbeb04e8ae41509917326d725779b84`: fixed object count takes precedence; otherwise the robot table supplies probability/max; three scatter draws precede each allocation, failure aborts the remaining siblings. Single-player branch; multiplayer accounting is separate (existing [NET-08 / DOS #78](https://github.com/ixylon88/Descent/issues/78), [Win64 #213](https://github.com/ixylon88/Descent-Win64/issues/213)). The actual DOS uses shared rand(), a reusable object-slot allocator and frame processing, not the native owned stream/monotonic generated slots. No DOS stochastic trace or actual retail pool saturation measured.
- [OBJECT.C:1246–1284](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1246-L1284), [1405–1434](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1405-L1434), [1524–1557](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1524-L1557), [1943–1949](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1943-L1949), blob `abecf7abceb472073d56a69375a301185520a731`: free stack, object-only zeroing/new signature, no AI-local reset on deletion, CT_AI dispatcher.
- [AISTRUCT.H:135–154](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L135-L154), [226–248](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L226-L248), blob `e21563cfd7e3e5839e3c2672674fed3ff620916b`: separate local mode, previous visibility, firing countdown, retry counters and animation fields; STILL=0, CHASE=3, RUN_FROM=4.
- [AI.C:351](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L351), [585–676](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L585-L676), [696–705](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L696-L705), [2779–2791](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2779-L2791), [3088–3104](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3088-L3104), blob `85a092e4844ff0f3ff17405438052a91883ce876`: normal initial mode maps to CHASE, separate array of local records, first frame consumes prior values.
- [FUELCEN.C:528–573](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L528-L573), blob `8af10e2644805f1dd41a73df71b24198d386c0bd`: ordinary materialization invokes the AI initializer, unlike robot eggs.

**DROP-04 / [DOS #108](https://github.com/ixylon88/Descent/issues/108), bug for patch15a; [Win64 audit #156](https://github.com/ixylon88/Descent-Win64/issues/156).** The robot egg constructor sets static AIB_NORMAL, awareness of a weapon collision for three seconds, LOCK/LOCK and remote owner -1, but only two fields of the separate local AI record. Even a virgin zero-mode record is STILL rather than the explicit normal-initialization mapping CHASE (STILL may be legitimate later, but it is not the normal constructor's initial mode). A reused index can retain a previous robot's local mode, prior visibility and firing timer. A new object signature is not sufficient to renew this separate owner. Source-level example: release former robot slot A, then another object slot B. The next explosion can take B; an egg can take A under the stack allocator. Local record A has no reset and retains its previous values. The conditional reuse sequence is a static ownership witness, not a measured retail encounter, and does not imply C uninitialized-memory access or a crash.

The ordinary initializer on its own is not a drop-in repair: it resets velocity and pose and does not clear all local fields. A targeted fix must preserve intended scatter, awareness and LOCK initialization while making local ownership independent; any flag/cloak compatibility differences need separate assessment. No game code modified in this PR.

**Win64 structurally avoids DROP-04** at the new pin. [d1_robot_offspring.cpp:33–60,83–114](https://github.com/ixylon88/Descent-Win64/blob/d9f78fa4aee1642aeaf720999173e88111c8364b/src/core/d1_robot_offspring.cpp#L33-L114) appends a new slot with freshly constructed awareness/joints; [d1_robot_hits.cpp:139–153](https://github.com/ixylon88/Descent-Win64/blob/d9f78fa4aee1642aeaf720999173e88111c8364b/src/core/d1_robot_hits.cpp#L139-L153) initializes RobotState. The above native checks cover the fresh Direct/Hit/LOCK state in each observed generation and successful prefix, not every possible real retail model's cloak policy. [DOS DROP-01 #68](https://github.com/ixylon88/Descent/issues/68) concerns radius and remains distinct; [DROP-02 #66](https://github.com/ixylon88/Descent/issues/66) concerns indeterminate return of suppressed batches; [OBJ-01 #70](https://github.com/ixylon88/Descent/issues/70) concerns DOS reclamation. No newly established Win64 defect.

## Reproduce and qualify

From DMR root, use a trusted complete source export at the new pin:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --series offspring --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --series offspring --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --series offspring --win-root /path/to/Win64 --jobs 8 --sanitize
```

Local GCC 14.2.0 Linux x86-64: check-only, optimized, fail-fast UBSan PASS; byte-identical stdout. Both older series separately pass check-only, not a rerun of their earlier measurements. New series 2,228,228 count checks, 12,800 helper batches, 1,260 fresh native loads / 2,520 main comparisons, 3 malformed variants rejected and valid retries admitted. Last line `OFFSPRING OBSERVER PASS`. No Windows/DOS/retail execution; no private workflow triggered; public DMR CI checked separately. Refs [historical backlog #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) and [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).

Next: boss helper death, alive-gate cap saturation and retry, including gate-origin content policy, separate from the still-excluded boss checkpoint domain.
