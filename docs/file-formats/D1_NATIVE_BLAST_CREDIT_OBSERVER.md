# D1 native blast credit and independent capacity boundaries

Follow-up to [pilot death](D1_NATIVE_PILOT_DEATH_OBSERVER.md) (#327). DMR
base `85a019a967606df1ef0f86b035ba7d95eda4fa35`, native pin
[`728f3254045dde1857e31f681301857dbff9d9aa`](https://github.com/ixylon88/Descent-Win64/tree/728f3254045dde1857e31f681301857dbff9d9aa)
(87 exact blobs / 48 implementations in the [manifest](D1_NATIVE_TICK_EVIDENCE.json)).
Five commits ahead of the previous native pin; the source graph is
reverified and all prior cases rerun rather than assuming old observations
still hold. Win64 [#234](https://github.com/ixylon88/Descent-Win64/pull/234)
restored the player-owned radial explosion; #235–237 include unrelated
diagnostics and checkpoint work. The previous missing-effect result was
correct for its older pin; this is a new independent measurement.

## Same setup, new result: source, credit and life ordering

Four 138-tick runs: armed, ammo-only, suppressed, and new extra-life
control (suppressed drops, one life, initial score 49900). All other
death fixture geometry and original three initial states stay unchanged.
Q=65536. The existing actual robot shot expires in tick 1; EXP-02 emits
two damaging dispatches. Two deaths are counted regardless of credit.
In separate disposable queue-draining runs the individual kill records
are asserted, in order, and the final undrained state agrees.

| Tick | Robot slot | Source (native) | Cause | Credited | Points |
|---:|---:|---:|---|---|---:|
| 1 | 4 | 0 (robot) | Blast | no | 0 |
| 1 | 3 | 0 (robot) | Blast | no | 0 |
| 122 | 7 | -1 (player) | Blast | yes | 100 |

At tick 121 elapsed death time = 2Q, the ship remains non-ghost,
slot 7 remains at exactly zero shields. At tick 122 elapsed = 132164,
the existing strict threshold fires. In the new pin the ship death
dispatch drops equipment first, calls the radial effect, then sets ghost.
The old stationary slot 7 witness is still visible and has the same
axis-independent quick distance 1111771. Source-derived raw damage:
50Q - floor(1111771 * 50Q / (40Q)) = 1887087.
Actual shields change 0 -> -1887087, velocity stays zero (stationary).
The actual movable same-type robot shooter (slot 0) and slot 1 receive
damage and impulse; the robot source exclusion does not apply to a
player-owned effect. The closed-portal slot 6 remains unchanged. The
hit callback sequence is 2,3,4,7,2,3,7,0,1,2,5,7 (seven earlier and
five new); no later repeated player blast through tick 138. Score
1234 -> 1334, kills 2 -> 3; all prior equipment identity and movement,
ghost, reset and continuation controls are retained. Exactly one
ShipFireball and one ShipExplosion cue in separate draining runs.

| Case | Score at tick 121 | Score at tick 122 | Lives before -> after blast -> after explicit continuation | Outcome |
|---|---:|---:|---|---|
| Armed / ammo-only | 1234 | 1334 | 2 -> 2 -> 1 | Respawn |
| Suppressed | 1234 | 1334 | 1 -> 1 -> 0 | GameOver |
| Extra-life | 49900 | 50000 | 1 -> 2 -> 1 | Respawn |

The extra-life count in the kill record is one, with score 50000.
The pilot is still ghost on the awarding tick. The later life debit
does not precede the award. This is measured native gameplay logic,
not a new DOS bug; the source ordering supports the same conditional
outcome without establishing the DOS retail executable's timing.

## Capacity A: logical allocation estimate at pilot breakup

Six independent data-free flights with a preseeded dead pilot, one
eligible movable robot at distance 8Q (100Q starting shields), no AI
or weapons, 347/348/349 reserved level indices (only slot 0 occupied
by an eligible robot), optional one Quad equipment drop. The death
clock reaches exactly 2Q in tick 120 and explodes in tick 121.
The native gate estimates occupied = reserved indices + pilot + live
added pickups + used shared bolt/impact slots + pending robot death
delays + robot debris; the latter three categories are zero in these
fixtures. Admission iff occupied < 350. Damage if admitted is
50Q - (8Q * 50Q / 40Q) = 40Q.

| Reserved | Drop | Estimate | Blast admitted | Remaining shields |
|---:|---:|---:|---|---:|
| 347 | 0 | 348 | yes | 60Q |
| 347 | 1 | 349 | yes | 60Q |
| 348 | 0 | 349 | yes | 60Q |
| 348 | 1 | 350 | no | 100Q |
| 349 | 0 | 350 | no | 100Q |
| 349 | 1 | 351 | no | 100Q |

Each admitted case also moves the robot. All six enter ghost, issue
exactly one explosion sound, retain the admitted equipment drop count
and do not retry on tick 122. The estimate 351 is observable arithmetic
over independent stores, not 351 allocated DOS objects. The pickup
store may accept an addition even when the subsequent radial gate
will reject. No out-of-bounds access or actual exhaustion of a unified
allocator is shown. DOS shares object slots: its damaging effect is
conditional on a successful fireball allocation; its linked explosion
sound also requires the returned fireball, whereas native always
queues its cue before the estimated admission check. These are comparison
boundaries, not newly confirmed historical bugs.

## Capacity B: live visual impact FIFO versus radial gameplay

Two matched one-room flights with one stationary target behind the
pilot, one-shield starting strength, invulnerable pilot; synthetic
fast primary pairs strike the wall for ticks 1–75. One clip is 4, the
other -1. Every tick the full/empty visual runs retain the same flight
sample and robot shields; one quiet tick retires the pending pair.
At tick 76 there are 128 effects versus zero, no projectiles. In tick
77 fire the same short-lived radial secondary (12Q peak, 10Q range,
1091 raw life). EXP-02 again dispatches twice: both cases keep the same
flight sample, pilot shield 100Q, robot shield -256902 raw, one kill
record (slot 0, player source -1, 100 points), score 100. The full pool
retains 128 impacts, the empty pool has two clip-5 impacts. Oldest
slots 26 and 27 are evicted/recycled in order; the remaining 126 have
precisely the old fields (age advanced one tick), and the new two agree
with the empty controls apart from allocated slot ID.

The native effect path applies radial gameplay before AddImpact, and
its bounded visual storage recycles the oldest entry. This does not
prove equivalence to DOS allocation failure. It does confirm that
the existing duplicate expiry dispatch (DOS [EXP-02 #48](https://github.com/ixylon88/Descent/issues/48),
Win64 [#183](https://github.com/ixylon88/Descent-Win64/issues/183))
is not made harmless just by filling the native visual pool. The
pilot breakup logical budget and this visual FIFO have distinct owners.

## Exact historical sources and native links

Historical pin
[`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1);
seven source/header blobs checked against local bytes:

- [OBJECT.C 1246–1286](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1246-L1286) abecf7abceb472073d56a69375a301185520a731: actual shared allocation/free; [1697–1728](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1697-L1728) equipment, player explosion, ordinary explosion, ghost.
- [OBJECT.H 236](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L236) 8eba158be8a009a3813251c8ef04caabeb542788: MAX_OBJECTS=350.
- [FIREBALL.C 147–260](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L147-L260) 8dcc41ebacbeb04e8ae41509917326d725779b84: allocate before radial recipients, strict range, source-type exclusion, visibility, robot credit iff local pilot parent and non-null source; [307–319](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L307-L319) player parent/50Q/40Q/150Q and sound only after allocation.
- [COLLIDE.C 1233–1284](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1233-L1284) a1f69c859ffda308c8f0b5a688f857d7c70c600c: shield transition and single-player kill counts.
- [GAUGES.C 1177–1220](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L1177-L1220) 5774cc26686d6fd18f9719e20b3ff9336fcbb138: non-cheat single-player score, extra life at each 50000 crossing, including this pending death case.
- [GAMESEQ.C 1303–1341](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1303-L1341) 5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f: later single-player life debit and zero-life game over.
- PLAYER.H a5c8dd4d9a9d9036637b49c754f66189bec873dd: player resource holder (additional verified header).

Native pin links:
[flight_simulation.cpp 211–223](https://github.com/ixylon88/Descent-Win64/blob/728f3254045dde1857e31f681301857dbff9d9aa/src/core/flight_simulation.cpp#L211-L223),
[d1_laser.cpp 590–600](https://github.com/ixylon88/Descent-Win64/blob/728f3254045dde1857e31f681301857dbff9d9aa/src/core/d1_laser.cpp#L590-L600),
[677–717](https://github.com/ixylon88/Descent-Win64/blob/728f3254045dde1857e31f681301857dbff9d9aa/src/core/d1_laser.cpp#L677-L717),
[d1_robot_hits.cpp 164–218](https://github.com/ixylon88/Descent-Win64/blob/728f3254045dde1857e31f681301857dbff9d9aa/src/core/d1_robot_hits.cpp#L164-L218),
[d1_robot_offspring.cpp 62–75](https://github.com/ixylon88/Descent-Win64/blob/728f3254045dde1857e31f681301857dbff9d9aa/src/core/d1_robot_offspring.cpp#L62-L75),
[d1_pickups.cpp 137–148](https://github.com/ixylon88/Descent-Win64/blob/728f3254045dde1857e31f681301857dbff9d9aa/src/core/d1_pickups.cpp#L137-L148).
Native own [pilot explosion tests](https://github.com/ixylon88/Descent-Win64/blob/728f3254045dde1857e31f681301857dbff9d9aa/tests/pilot_explosion_tests.cpp)
include additional reactor/range cases; this independent observer does
not claim to have executed that separate test target.

## Reproduction and follow-up

Linux x86-64, GCC 14.2.0. Existing [verifier](../../modern/tools/verify_d1_native_tick_observer.py)
and [observer](../../modern/tools/d1_native_tick_observer.cpp):

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Four death cases: 1104 state / 552 report prefix comparisons / 26
local mutations, instead of 828/414/21. Cumulative 47604/23622/220
per build; separate 38 NoClip checks and 2520 geometric sets as before.
Six allocation-gate and a pair of visual-pool cases, queue-draining,
continuation and reset controls are separate (not inflated prefix
totals). Check-only verifies byte identity; no tracing in engine code,
rendering or original assets. Native pin is not a DOS run, and the
capacity fixtures are not a full shared-pool failure or restore proof.
No new independent historical defect or DOS bug ticket.

Follow [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #233](https://github.com/ixylon88/Descent-Win64/issues/233),
[#183](https://github.com/ixylon88/Descent-Win64/issues/183)
and [#177](https://github.com/ixylon88/Descent-Win64/issues/177);
the owner/credit, pending death/drop and slot-budget observations
inform W08/W11 and W02/W03. Next compare controlled in-memory
continuation with the currently admitted live-flight owner subsets,
before death-related persistence becomes admissible. Keep the
historical execution and save-format work separate.

Executed results: check-only PASS (87/48), optimized PASS, fail-fast
UBSan PASS, byte-identical combined stdout/stderr. All former cases
rerun at the new pin. SVG rasterized and visually checked.
