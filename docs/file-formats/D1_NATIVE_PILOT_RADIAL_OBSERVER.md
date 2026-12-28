# D1 native pilot radial damage, protection and death-entry observer

Extends [radial recipient observation](D1_NATIVE_RADIAL_RECIPIENT_OBSERVER.md)
without changing the engine or the evidence manifest. DMR base
`2b0cb8d7ae44c9ed9b7dec4a311edf97894a3bd0` (#325 merged).
Win64 pin `8309129d015ae51b42f73cb651f504e14bbfeeee`: [84 exact
blobs, 45 core implementations](D1_NATIVE_TICK_EVIDENCE.json). No
original level data, executable, save restoration or private workflow.

## Actual callback and endpoint boundaries

Reuse the closed-portal eight-robot fixture and a real robot shot.
On tick 1 its life changes from 1091 to -1 and the two EXP-02 radial
dispatches report the same bolt at z=98304, owner robot 0, no direct
contact. At the pilot the axial distance is 11.5Q, radius 24Q and
peak damage/force 12Q, where Q=65536. The independent integer
oracle gives damage D=409600 (6.25Q); each z-velocity increment
is floor(D*floor(Q/3)/Q)=136531. Both increments occur even if
the first damage kills the pilot or the flag protects the shields.
Ship position at the killing tick endpoint has not yet changed.
No second damage or flash once shields are negative.

Seven initial states, with raw shield values and synchronous
post-dispatch observations:

| Case | Initial | Callback 1 | Callback 2 | Dead after 1 / 2 | Palette after 1 / 2 |
|---|---:|---:|---:|---|---|
| zero-final | 819200 | 409600 | 0 | no / no | (24,-3,-3) / (30,-6,-6) |
| negative-final | 819199 | 409599 | -1 | no / yes | (24,-3,-3) / (30,-6,-6) |
| zero-first | 409600 | 0 | -409600 | no / yes | (24,-3,-3) / (30,-6,-6) |
| negative-first | 409599 | -1 | -1 | yes / yes | (24,-3,-3) / (24,-3,-3) |
| protected-zero | 0 | 0 | 0 | no / no | zero / zero |
| expiry-equal | 0 | 0 | 0 | no / no | zero / zero |
| expiry-past | 0 | 0 | 0 | no / no | zero / zero |

Palette oracle per accepted hit uses floor(D/Q)*4 and
-floor(D/(2Q)) per green/blue channel, with saturation at 30.
All callbacks still have death stage Flying, elapsed zero and no
ghost; the lethal negative-shield flag and death controller are
distinct. At tick 1 endpoint lethal cases enter Tumbling, elapsed
zero, rotational velocity (32768,65536,43690), clear in-segment
death camera. At tick 2 elapsed 1092, at tick 16 elapsed 16384
(quarter second). Three lives unchanged. No ghost, breakup, flash
or debris from the death controller in the short fixture (default
effect parameters); the robot and blast effects are still observed
separately. No assertion about later pilot explosion, drop or respawn.
All runs have two robot kills, no pilot score, exactly two radial
callbacks and seven ordered robot hit callbacks; no other projectile
or wall contact. No claim that all other pilot configurations share
this behavior.

## Invulnerability clock and phase

Three protected cases initially have the flag set and zero shields.
Let t1=1092 be closing tick 1, duration L=30Q and start s.
The flag is the damage guard, not a fresh remaining-time calculation.

| Case | s (raw) | Remaining during both callbacks | Flag at tick 1 end | Flag at tick 2 end |
|---|---:|---:|---|---|
| protected-zero | 0 | 1964988 | set | set |
| expiry-equal | t1-L | 0 | set | clear |
| expiry-past | t1-L-1 | -1 | clear | clear |

The two negative start timestamps are synthetic boundary seeds,
not claims about normal level-start states or restore support.
`D1Pickups::BeginTick` assigns the closing clock; damage honors the
existing flag; `EndTick` clears the flag only after expiry (strict
inequality), retaining the start timestamp. No additional hit
occurs on tick 2; no claim that an actual hit after expiry was tested.
The historical phase is not identical: GAME.C tests expiry before
advancing GameTime and before its object walk. For these seeds the
opening clock of tick 1 has not exceeded the limit in either expiry
case, so continued protection during the object walk is consistent;
the precise observation point of flag clearing differs. This is a
static comparison, not a retail DOS timing trace or proof of full
cross-phase equivalence.

## Historical source defect DMG-01 and audit

Historical source revision [f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Four blob IDs checked against local bytes:
COLLIDE.C a1f69c859ffda308c8f0b5a688f857d7c70c600c;
FIREBALL.C 8dcc41ebacbeb04e8ae41509917326d725779b84;
OBJECT.C abecf7abceb472073d56a69375a301185520a731;
GAME.C a8b96b8c0dab275761f8e181b8dd225f85a4e19d.
[FIREBALL.C 225–242](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L225-L242)
applies force before testing nonnegative object shields.
[COLLIDE.C 1548–1594](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1548-L1594):
the early invulnerability return makes the inner blue-only palette
feedback condition unreachable, with no intervening flag change.
The ordinary local-player path subtracts damage, flashes red,
marks OF_SHOULD_BE_DEAD only below zero and mirrors shields into
the object. [OBJECT.C 1834–1859](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1834-L1859)
separately processes the death flag; [GAME.C 2101–2119](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2101-L2119)
and [3954–4038](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L4038)
establish the strict expiry guard and relative scheduling.

DMG-01 is a proven unreachable branch and contradiction with its
explicit feedback comment, not proof that the released game was
intended to flash blue, nor that users saw a failure. Native
[damage and timers](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/d1_pickups.cpp),
[Explosion and D1Flash](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/d1_explosion.cpp),
[flight phase](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/flight_simulation.cpp#L204-L360)
and [death stages](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/d1_death.cpp)
have no duplicated unreachable blue branch and reproduce no
damage/no palette increase in the tested protected cases.
No new native bug claimed. [DOS #106](https://github.com/ixylon88/Descent/issues/106)
tracks the source defect for a future patch15a decision (remove dead
code preserving behavior versus deliberately enable feedback);
[Win64 #231](https://github.com/ixylon88/Descent-Win64/issues/231)
tracks compatibility. Separate from [DOS #48](https://github.com/ixylon88/Descent/issues/48)
and [Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183) EXP-02.

## Observation and reproduction

[Observer](../../modern/tools/d1_native_tick_observer.cpp) and
[verifier](../../modern/tools/verify_d1_native_tick_observer.py).
The radial snapshot now permits an active death sequence, while
retaining level-transition rejection. Public callback snapshots
include flags, dead/ghost, palette, remaining time and death stage.
Endpoint projection additionally includes camera, elapsed/explosion
age, lives, start timestamp and death-effect counts. Repeated reads,
independent bound/unbound prefixes and complete fixture reset;
63 local comparison mutations (nine per case); 7 x 16 ticks,
224 state and 112 report prefix comparisons. Neither new callbacks
nor new engine mutation are used. Prior cases remain executed.

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Linux x86-64, GCC 14.2.0, optimized C++17 and fail-fast UBSan
passed with identical output. Cumulative 46500 state / 23070 report
prefix comparisons / 194 local mutations per build; prior 38 NoClip
cross-case checks and 2520 geometric query sets separate.
W08/W11 and W02/W03 limited extension; no full state-equivalence
or save/restore guarantee. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141) and the
above audits remain open. Next: pilot death explosion/ghost/drop
and credit variants as separately controlled paths.
