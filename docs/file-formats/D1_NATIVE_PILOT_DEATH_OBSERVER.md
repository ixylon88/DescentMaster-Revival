# D1 native pilot death, explosion, ghost and equipment continuation observer

Extends [pilot radial boundaries](D1_NATIVE_PILOT_RADIAL_OBSERVER.md).
DMR base `d3eb3e48abbae360201f21ae5ecc630164eaa6c1` (#326 merged),
unchanged native pin `8309129d015ae51b42f73cb651f504e14bbfeeee`;
[84 exact blobs and 45 implementations](D1_NATIVE_TICK_EVIDENCE.json).
No original resources, engine changes, actual DOS executable execution,
Windows rendering or save restoration.

## Setup and endpoint chronology

Three 138-tick cases extend the actual closed-portal robot-shot fixture.
Initial pilot shields: 819199 raw (one below two 409600 hits), energy
70Q, score 1234, two hostages, blue key, Quad and upgraded weapons.
Q=65536. The shooter is configured at construction with a 30Q firing
wait, so the first shot is the only one in this window. No direct damage,
death-controller invocation, manual object mutation or extra contact.
The two EXP-02 dispatches in tick 1 cause actual death; the prior
two robot kills remain, but the chosen stationary slot 7 stays alive
at zero shields. The synthetic breakup configuration has two nonzero
fragment radii Q/4 and Q/2, small flash duration Q/8. All cases use
synthetic powerup radius Q/4 and four animation frames of duration Q/8
for the included types.

| Tick | Elapsed death time (raw) | Explosion age | Stage | Ship z | Drops (armed / ammo-only / suppressed) |
|---:|---:|---:|---|---:|---|
| 1 | 0 | 0 | Tumbling | 851968 | 0 / 0 / 0 |
| 121 | 131072 | 0 | Tumbling | 915163 | 0 / 0 / 0 |
| 122 | 132164 | 0 | Exploded / ghost | 915163 | 20 / 22 / 0 |
| 123 | 133256 | 1092 | Exploded / ghost | 915163 | 20 / 22 / 0 |
| 138 | 149640 | 17476 | Exploded / ghost | 915163 | 20 / 22 / 0 |

The independent clock oracle is elapsed = floor(nQ/60)-floor(Q/60),
with explosion only when elapsed > 2Q. The ship is anchored at the
previous endpoint once the ghost is active. Its linear and angular
velocity are zero. Clear in-segment death eye at every endpoint; zero
extra shots, robot hits, wall contacts or rejected movements in the
logged anchors. All cases keep -1 actual shields, score 1234, energy
70Q, two kills, two hostages and full pre-death inventory during
the observed interval. The hostage-loss message (count 2) is posted
once on the blast tick, not an immediate counter or life decrement.
No later explosion/rebirth is simulated before explicit continuation.

## Drop identity, motion and death effects

Initial loadout: laser level 3, Quad, blue key, all primary flags
except Vulcan in ammo-only; 200 Vulcan rounds, secondary ammo
(9,6,9,4,5), all secondary ownership flags.
The analytical expected ordered item IDs are:

- Armed: 3,3,3,12,13,14,15,16,17,17,20,20,20,21,21,21,19,18,18,11.
  ID 13 carries exactly 200 Vulcan rounds.
- Ammo-only: same list without ID 13, with three ID 22 ammo pickups
  immediately before the final ID 11 packet. Count 22.
- Suppressed: explicit construction-time `DeathRules::drop_equipment=false`
  and one life, versus two lives in the other cases. This is only
  a no-drop/last-life control, not a complete historical arcade model.

Three laser upgrades, one Quad, three other primaries, two Proximity
packs ((9+2)/4), three each Smart/Mega (cap 3), one four-homing pack
and two single homing missiles (cap 6), one four-concussion pack
(cap 4). Ammo-only makes three Vulcan ammo boxes (200, 102, 4
before subtracting the 98-round packet size). No shield, energy,
key or invulnerability drop in this single-player fixture.
All equipment remains present with stable identities through tick
138. ID 11 has a finite lifetime decremented each tick; the others
are immortal in this implementation. At tick 122 the animation is
already advanced by dt; at least one drop moves in its birth tick.
Both non-hull debris fragments have moved and have remaining lifetime
2Q-dt at tick 122, with synthetic radii and distinct fragment indices.
The comparison includes full public fragment/flash fields (including
left and attachment status), drop position, velocity, animation and
count. Does not independently reconstruct the entire random scatter
stream. A separate disposable sound-draining run for each case
witnesses exactly one ShipFireball cue (31) and one ShipExplosion cue
(11), the latter only at tick 122 and at the blast center/segment;
each final state agrees with the undrained state sample. No physical
audio playback or renderer test. The observational bound/unbound
comparisons do not drain queues.

At tick 121 a public continuation request fails without a projected
state change. At tick 138 a continuation is accepted exactly once.
Armed/ammo-only: life 2 -> 1, ship start pose restored, shields/energy
100Q, new Rookie inventory, blue key and score retained, no passengers,
dead/ghost cleared, death effects cleared, drops and kill count retained,
clock still tick 138. Independent bound/unbound respawn projections
agree. Suppressed: life 1 -> 0, GameOver and Finished, not a new ship.
The game-over projection is limited to tested postconditions; reset
of all three instances restores the initial sampled state and report.

## Native difference: historical player-owned radial explosion absent

Historical source revision [f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Five source blob IDs independently checked against local bytes:
OBJECT.C abecf7abceb472073d56a69375a301185520a731;
FIREBALL.C 8dcc41ebacbeb04e8ae41509917326d725779b84;
COLLIDE.C a1f69c859ffda308c8f0b5a688f857d7c70c600c;
GAME.C a8b96b8c0dab275761f8e181b8dd225f85a4e19d;
GAMESEQ.C 5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f.

[OBJECT.C 1657–1759](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1657-L1759)
uses the strict death-time threshold, drops equipment before the
radial and ordinary explosions and then makes a ghost. The latter
ordinary explosion is not a second damaging radial dispatch.
[FIREBALL.C 307–319](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L307-L319)
provides the pilot parent and the three peak/range values (50Q,40Q,150Q).
[FIREBALL.C 147–260](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L147-L260)
performs force/damage and pilot credit for eligible visible robots,
and reactor damage, after allocation. Compared native
[flight death-event dispatch](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/flight_simulation.cpp#L204-L222),
[D1Death](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/d1_death.cpp),
[D1Laser::PilotExplosion](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/d1_laser.cpp#L590-L594)
(queues sound only) and [D1Pickups::DropEquipment](https://github.com/ixylon88/Descent-Win64/blob/8309129d015ae51b42f73cb651f504e14bbfeeee/src/core/d1_drops.cpp#L111-L147).
No actual native death radial recipient dispatch in this path.

Witness at tick 122 (all three cases): blast position (0,0,915163),
recipient slot 7 position (12Q,0,3Q/2). Independent axial quick-distance
oracle d=(915163-3Q/2)+3(12Q)/8=1111771. Same-segment native
visibility succeeds and d < 40Q. Conditional historical formula
D=50Q-floor(d*50Q/(40Q))=1887087 (about 28.79 shield units).
This is a positive source-derived value at the native fixture geometry,
conditional on historical allocation, visibility and recipient eligibility,
not a measured DOS result. A local-player parent does not cause the
same-robot-type exclusion. The actual native robot is stationary,
visible, not exploding, at exactly zero shields before and after the
blast; no force, new hit, kill or score credit. Separate from prior
EXP-02 (two expiry dispatches); distinct original behavior to audit.
[Win64 #233](https://github.com/ixylon88/Descent-Win64/issues/233)
tracks missing radial effects; parent [#183](https://github.com/ixylon88/Descent-Win64/issues/183).
No new confirmed historical source defect; no DOS bug issue.

The historical [death entry](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1767-L1830)
sets OBJECT shields to 1000Q while retaining separate player-resource
shields and clears the palette, a distinct source state from the
native -1 resource shield during tumbling. Do not equate the two
historical owners or infer matching death feedback. Historical
[COLLIDE.C 1447–1525](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1447-L1525)
establishes the ordered single-player inventory drops and capped
packet counts. [GAME.C 2959–2977](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2959-L2977)
gates ordinary fresh input on explosion; [GAMESEQ.C 1303–1341](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1303-L1341)
ends death and debits life in single-player, then checks final-life
outcome. No proof of the DOS timer being at the identical frame count,
UI messages, allocation failure, multiplayer, arcade, real resource
distribution or reactor-death branch.

## Reproduction and follow-up

[Observer](../../modern/tools/d1_native_tick_observer.cpp),
[verifier](../../modern/tools/verify_d1_native_tick_observer.py).
Linux x86-64, GCC 14.2.0; optimized C++17 and fail-fast UBSan passed,
stdout identical. All earlier cases rerun; 3 x 138 ticks: 828 new
state / 414 report prefix comparisons, 21 local mutations; three
premature-continue controls, six independent terminal continuations,
three main-run terminal continuations and three reset controls, three
separate sound runs. Terminal comparisons and sound runs not added
to prefix totals. Cumulative 47328 state / 23484 report / 215 local
mutations per build; 38 older NoClip cross-checks and 2520 geometric sets
separate. Reproduce:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141) and the radial
audit remain open. W08/W11 and W02/W03 limited extension. In particular
the death sequence is not supported by the current limited live-flight
checkpoint. Do not use the report as a complete restore contract.
Next: player vs robot ownership/credit, allocation and actual effect
capacity; then controlled state continuation, including the deferred
death-related cases. DMG-01 follow-up preference: optional blue feedback
in Win64, default unchanged; see [#231](https://github.com/ixylon88/Descent-Win64/issues/231)
and [DOS #106](https://github.com/ixylon88/Descent/issues/106).
