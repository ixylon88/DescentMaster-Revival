# D1 boss cycle, death roll and gate continuation — restricted research r1

Extends [gate research](D1_BOSS_GATE_RESEARCH.md) and [the logical-delta classification](D1_LOGICAL_DIFF_CONTRACT.md). This is an observation-bound fragment and independent transition model, not a production save format. Sources: Win64 [pinned tree](https://github.com/ixylon88/Descent-Win64/tree/646b77547db36059791852702eb2c3c03190b715), [boss cycle](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_robot_boss.cpp), [AI](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_robot_ai.cpp), [robot restore](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/robot_checkpoint.cpp), [flight restore](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/flight_checkpoint.cpp), [flashes](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_death_effects.cpp). Win64 #318 does not change the measured core/robot scene from #317. All 202 compiled dependencies individually match the pin. The invented geometries and regression resources are separate from the verified original-mine bases.

## Owner contract

| Owner | Preserve / derive | Constraint or first consumer |
|---|---|---|
| Mine-entry recipe | Exact boss kind, slot, ordered teleport/gate lists including duplicates, difficulty and resources; derive lists only from the same immutable entry geometry and admission policy | Next teleport or gate draw; current door state is not a new entry recipe |
| Boss controller | Owner time, cloak start, effective cloak phase, pending hit, signed last-teleport stamp, independent random stream | Strict middle-third teleport window, hit and firing credits, next cloak |
| Physical boss | Current room, pose, velocity, angular velocity, shields, visible/exploding phases and next-fire timer | Actual contact, teleport arrival, render selection and shot readiness |
| Death ledger | Durable boss ID, elapsed roll and roll RNG, ordinary removal delay | Strict six-second exit, one-shot voice and blast, retained flash birth positions |
| Gate | Last attempt, independent RNG; observed warning signal and effect animation phase; generated IDs from common append suffix | Next attempt/retry, warning frame, limits and morph evolution |
| Reactor / walls | Countdown owner, RNG, trigger and door phases, distinct from boss controller | Handoff and next countdown step; paired door opening only once |
| Feedback | Pending voice/blast delivery is a checkpoint owner, not inferred from elapsed time | No replay for drained cue, exactly once for pending cue |
| Effects | Separate entries with original birth owner, age, size, room and position | Survive hull removal; no reparenting to a new slot occupant |

With ONE=65536 and fixed 60 Hz simulation, cloak duration is 7 ONE, normal interval 10 ONE and teleport interval 8 ONE. A hit advances the signed teleport stamp by subtracting 2 ONE, a shot by subtracting 4 ONE; a simultaneous teleport leaves the hit pending. Teleport uses the ordered list, preserving duplicate entry room. The death roll advances independently before ordinary boss AI: the controller clock may keep advancing during the roll, with gate processing on nonterminal ticks; cloak expiry does not run. At the terminal tick the controller is skipped, including a due gate attempt. The countdown and two controlled door openings begin on handoff rather than initial lethal damage.

The roll voice edge skips the flash draw. Otherwise the roll consumes a probability draw; a successful flash consumes another scale draw, three direction draws, size and (for admitted geometry) sound draws. The model derives roll RNG, ages and sizes for these admitted positions, not general collision or physical pose. Gate and cycle RNG streams are separate. No claim that an arbitrary intermediate RNG state proves its own history.

## Measured lanes

| Lane | Observed boundary |
|---|---|
| live ordinary and super, 1195 ticks each | Real pilot laser contacts 32/62/172. Cloak 33, teleports 173 (same room) and 294, expiry 453/454, second cloak 1086, teleport 1195. Super gate succeeds six times (181/362/543/724/905/1086), both cloaked and visible. |
| early roll, 540 ticks | Kill 12, voice 212, handoff 373, hull removed 402; helpers 181/362 within roll. |
| late roll, 732 ticks | Kill 311, voice 511, handoff 672, removal 701; restore at 600/601 across ten seconds remains valid (previous #291). |
| gate terminal, 603 ticks | Kill 182, voice 382, handoff 543, due third gate skipped, last gate stamp remains tick 362, controller freezes tick 542. Existing #252 policy, not a new DOS defect. |
| pending cue controls | At 212 and 373 pending cue survives one fresh restore without a second delivery. |
| cloaked roll audit | Kill 101 after cloak at 13; before deadline equal at 101/433. At 434 effective cloak diverges after fresh restore. See below. |

Five positive lanes have 4265 paired native simulation ticks and 93 persisted positive cuts including two pending-cue cuts; each roll yields 137 attached flashes. Ten native rejection controls and 520 independent observation-bound reader mutations reject. The independent Python clock model verifies selected transitions, exact raw timing, RNG and events; it does not implement a second AI/physics/FVI engine. Pose, next-fire and detailed effect positions are native observations retained verbatim; identity/typed canonical reconstruction checks their exact values.

## New Win64 defect — not an admitted candidate

[Win64 #320](https://github.com/ixylon88/Descent-Win64/issues/320): in the synthetic rolling-cloaked lane raw cloak end is 472951 (tick 433); at tick 434 global/controller time is 474043 and roll elapsed 363725. Uninterrupted cycle and target cloak flags remain true. Fresh native restore recomputes both false from the elapsed deadline. Positive comparisons at ticks 101 and 433 establish the boundary; mismatches at 434, 435, 462 (handoff), 491 (hull removed) differ only in those two selected flags. The six separate audit records are quarantined, not counted among the 93 passing persisted fragments. This is native checkpoint semantic loss, not an observed renderer discrepancy or new historical DOS bug. The production resolution requires either sufficient retained authority to reconstruct the frozen phase or an explicitly approved gameplay change with its own continuity tests. Do not silently normalize on load.

## Fragment representation and gate

Canonical UTF-8 JSON carries version, profile digest (source pin, adapter and fixture recipe), lane, phase, global clock, boss fields, associated state and ordered generated suffix. It derives fixed cloak end from nonzero start and the immutable duration, but does **not** derive effective cloak from current time. Target cloak remains an observed redundant witness; product schema must choose one authoritative value. Slot and kind derive from the fixture, generated IDs from the suffix beginning at six. Noncanonical, conflicting or mutated data is rejected against an independent measured reference, not accepted as a general standalone save. No arbitrary mine, boss multiplicity, real Windows renderer, fresh process disk activation, full native import or editor write permission is established.

Research issue [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177); historical terminal gate audit [#252](https://github.com/ixylon88/Descent-Win64/issues/252); previously corrected clock validation [#291](https://github.com/ixylon88/Descent-Win64/issues/291). [German report](../research/appendices/D1_BOSS_CYCLE_RESEARCH.md) · [reproduction](../../modern/tools/D1_BOSS_CYCLE_RESEARCH.md).
