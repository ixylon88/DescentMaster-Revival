# D1 reactor, countdown and escape continuation — restricted research r1

Extends [boss cycle](D1_BOSS_CYCLE_RESEARCH.md), [stock owner](D1_STOCK_OWNER_RESEARCH.md) and [logical-delta classification](D1_LOGICAL_DIFF_CONTRACT.md). Native source: [Win64 pinned tree](https://github.com/ixylon88/Descent-Win64/tree/646b77547db36059791852702eb2c3c03190b715). Relevant owners: [reactor](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_reactor.cpp), [trigger/countdown](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_triggers.cpp), [reactor restore](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/reactor_checkpoint.cpp), [flight order](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/flight_simulation.cpp), [flight validation](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/flight_checkpoint.cpp), [doors](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_doors.cpp). All 202 compiler dependencies match the existing source pin. Current Win64 dev was checked: reactor validation and runtime blobs match the pin; the two changed flight checkpoint/flight header blobs extract the same clock validation into a static helper, not a change to the tested rules. The actual native run remains on the pinned version.

## Separate authorities

| Owner | Preserve / derive | Constraint / first consumer |
|---|---|---|
| Immutable mine-entry identity | Physical reactor or ghost boss source, room, ordered linked faces, placement, radius, strength, mounts, wreck availability, difficulty | Exact recipe identity, valid source of destruction |
| Reactor damage and cues | Physical target shields, hit/seen/fire state and pending audio balances, wreck RNG when evolved | Zero is alive; first negative crossing credits 5000, does not count a robot kill. Ghost boss has no physical reactor target. |
| Countdown | Raw signed timer: -1 inactive; otherwise elapsed from first destruction/handoff step, not global tick | Reconstruct display, white value, current flash size, RNG and produced cue tuple from timer, exact tick phase and difficulty |
| Sound delivery | Delivered voice ID, siren count, detonation bit, plus separately pending reactor/boss/door cues | A produced event is not necessarily delivered. Replaying only the countdown owner must not replay door toggles or already delivered sounds. |
| Ship | Position/orientation/velocities, resources, control state | Restore already accumulated rotation without replaying countdown impulses |
| Door runtime | Two-sided phase/flags, current frame and elapsed time, front side, ordered active list | Link dispatch once in specified order. A nonautomatic opened door can retain opening phase while absent from active list; phase alone is insufficient. |
| Effects | Separate attached wreck-flash IDs, birth positions, ages, sizes; stationary siren flashes | Wreck RNG is not countdown RNG. Wreck stops generating when previous seconds display reaches zero, but existing effects continue aging. |
| Terminal result | Explicit normal/secret/failed/game-over outcome and later campaign settlement | Terminal/dead flights are outside current live checkpoint admission. Do not infer success from detonation or from ship supplies. |

## Fixed-step countdown model

Let Q=65536, T(k)=floor(kQ/60), dt(k)=T(k)-T(k-1). For difficulty d, L=(50-5d)Q. The first handoff in tick h advances the timer to -1+dt(h). For a later completed tick k, timer=-1+T(k)-T(h-1). The integer number of steps n is recovered by rounding 60(timer+1)/Q, then verifying the exact phase and n<=k. Reconstruct the clock alone from seed 1 for n steps, without applying the generated rotations to the already restored ship.

- Each active tick consumes two independent countdown RNG draws for pitch and bank.
- Display seconds are L/Q minus timer/Q with truncation toward zero. At the first whole second the initial announcement plays; warning crossing is L-12.75Q; integer transitions into 9..0 produce the corresponding words. A siren starts only after 5Q and on a change of floor(timer / floor(0.65Q)). The siren flash raw size is 10 times this quotient, at the room center; it is not a scaled time.
- Detonation is timer>=L. White intensity is floor(16(timer-L)/Q). Only white>64 ends the flight. Movement and trigger crossings precede this tick's reactor update: a successful exit on the otherwise terminal tick wins. Secret exit clears destroyed but does not clear historical timer; its terminal record is not a live countdown candidate.
- Wreck RNG consumes one probability draw per eligible tick; success consumes three direction draws, size and sound draws for admitted positions. The model predicts every draw and size in this bounded geometry, not general collision/FVI or flash position. Siren flashes start at age zero after projectile advancement; wreck flashes are aged on their birth tick.
- Ordered door list [1,0] is created by the two links on handoff. The nonautomatic door's final frame is n-1 (where n here denotes animation frame count); removal from the active list may skip the shifted entry for one tick. Derive only in this controlled recipe, not for arbitrary wall interaction.

## Measured boundaries

Two real pilot laser contacts at tick 12 leave the physical reactor at exactly zero shields; it remains active. Tick 42 crosses negative (two contacts with wreck, one without), starts countdown and opens two linked doors exactly once. Boss lane kills at 12 and hands off at 373, not at initial lethal damage.

| Lane | Handoff | Detonation | First white >64 / terminal | Wreck flashes |
|---|---:|---:|---:|---:|
| d0 | 42 | 3042 | 3285 | 396 |
| d1 | 42 | 2742 | 2985 | 353 |
| d2 | 42 | 2442 | 2685 | 319 |
| d3 | 42 | 2142 | 2385 | 275 |
| d4 | 42 | 1842 | 2085 | 238 |
| last life (no wreck) | 42 | 1842 | 2085 | 0 |
| ghost boss d4 | 373 | 2173 | 2416 | 0 |
| secret-exit recipe (no wreck), stationary | 42 | 1842 | 2085 | 0 |

All stationary lanes with three entry lives terminate with two remaining, zero supplies, retained score and failed escape; last-life lane ends game with zero lives instead. The last-life supplies are not normalized by the failed-escape settlement. The terminal state cannot be captured as a live checkpoint, and a subsequent Advance leaves it unchanged.

Four separate **controlled boundary-pose** probes use the exact same saved lane and override only ship pose/velocity before constructing two fresh candidates. These are not ordinary unedited flight continuations. A real geometric portal crossing at 1843 after detonation, and at 2085 (the exact previously fatal tick), produces normal or secret exit in the corresponding recipe. The clock stops at 1842 or 2084 respectively, not at the crossing tick. The secret exit clears the destroyed flag; timer survives in the terminal observation. For d4 at 2084 timer=2231500, white=64; stationary at 2085 timer=2232593, white=65. The normal crossing leaves timer 2231500 and white 64 with an exit latch. These four observations are separate terminal witnesses, not persistently admitted flight fragments.

Four pending controls establish exactly-once delivery of physical destruction at 42, first siren at 353, warning at 1077 and simultaneous zero word plus detonating sound at 1842. Positive fresh comparisons include before and after the detonation and last admissible tick; native capture rejects terminal checkpoints. Ten invalid native candidates are rejected atomically with a valid retry on the same fresh runtime: timer phase/range/future, room, ordered links, impossible siren/voice cursor, damage/clock mismatch, missing clock and mismatching wreck recipe.

## New Win64 validation defect: impossible wreck RNG

[Win64 #322](https://github.com/ixylon88/Descent-Win64/issues/322). At intact tick 1 pristine wreck RNG is 1. Mutating only the saved RNG to 2 is accepted by native restoration, although no wreck tick could have drawn yet. On tick 43, after identical physical reactor damage and countdown handoff, the original produces no wreck flash, while the edited candidate produces one. The RNG states are 1103527590 and 1775750268 respectively. The countdown RNG is identical. The no-wreck configuration at destroyed tick 42 also admits RNG 2. Validation must reject rather than repair these two impossible phases. Legitimately evolved random state remains authoritative and cannot be inferred solely from timer. Three audit records are quarantined. No natural unmodified save/load divergence or new historical DOS defect is claimed.

## Restricted fragment

Canonical versioned UTF-8 JSON binds the immutable recipe digest, lane, phase, global tick/remainder, raw countdown timer, pilot/outcome projection and physical reactor delta. Physical reactor placement is recipe-derived; shields and hit are retained, body activity derives from shields and wreck recipe. Encode the wreck random value only if a real wreck can have existed (otherwise seed 1 is required). The full countdown tuple is independently rebuilt from tick and timer, not serialized. The remainder of the measured state (door and trigger witnesses, pose, current effects, delivered cursor, pending reactor audio) is bound exactly to a measured observation; no claim that general door, physics, effects or audio fields can be reconstructed without an appropriate full owner contract. The reader rejects noncanonical/observation-conflicting files rather than admitting arbitrary plausible states.

202 compiled dependencies; 20,011 matched completed ticks including eight initial fresh comparisons; 231 persisted positive fragments (227 drained cuts plus four pending snapshots), 10 native and 1555 independent observation-bound negative tests; eight terminal observations, four explicit controlled-pose crossing probes and three quarantined audit records are separate. No original-mine battle, native on-disk activation, Windows rendering/audio perception, general save or editor write permission, mounted-reactor firing or ordinary player-death camera progression after destruction tested here.

Refs [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#322](https://github.com/ixylon88/Descent-Win64/issues/322); complementary [boss cycle #383](https://github.com/ixylon88/DescentMaster-Revival/pull/383).
[German research addendum](../research/appendices/D1_REACTOR_ESCAPE_RESEARCH.md) · [reproduction](../../modern/tools/D1_REACTOR_ESCAPE_RESEARCH.md).
