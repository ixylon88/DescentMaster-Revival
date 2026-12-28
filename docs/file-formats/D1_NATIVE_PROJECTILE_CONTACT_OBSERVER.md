# Native tick observer: actual projectile contacts, damage and expiry

## Evidence level and setup

Continuation of [the firing observer](D1_NATIVE_AI_FIRE_OBSERVER.md)
(#323). DMR base `e7f862db6636a5499102d699d61ae33776dfbc32` (both
public workflows passed); Win64 source
[`3cc180609c4f3c17d262fc6ff8d24cb970ef2af5`](https://github.com/ixylon88/Descent-Win64/commit/3cc180609c4f3c17d262fc6ff8d24cb970ef2af5)
(#228, generator continuation). Compared to the preceding pin, six
changed compiled/dependency blobs and one new implementation:
84 checked blobs, 45 core implementations. The movement, damage and
projectile update implementations themselves are unchanged. The
[manifest](D1_NATIVE_TICK_EVIDENCE.json) is authoritative.

Data-free Linux host execution of the actual portable native source;
no original game resources, renderer, audio playback, real DOS/Windows
gameplay, loaded saves, or checkpoint capture/restore. The previous
cases remain unchanged. Five additional independently constructed
60-tick runs. All doors initially closed, no trigger or movement input.
Pilot centre z=13, radius 5, mass 3; stationary guard z=-1, first
muzzle z=1, skill difficulty 4, zero aiming error. In enemy cases one
actual shot in tick 1 (burst=1, subsequent wait=2 seconds). Q=65536,
time T(n)=floor(nQ/60). Direct and persistent shots have speed 40Q,
strength Q, radius Q/4, mass Q, life Q, no blast radius. Wall control:
one pilot primary salvo in tick 1, two co-located synthetic ports,
20Q speed, Q strength, Q radius/4, Q life, clip 4. Enemy firing disabled
for this control. Expiry controls: enemy weapon speed 2Q, life 1092
or 1091, blast radius Q/8, clip 4, strength Q; no recipient close enough
for radial damage. Synthetic configurations are not claims about
retail weapon records or actual levels.

## Results

| Case | Birth tick | Player contact | General Impact callbacks | Projectile retirement |
| --- | ---: | --- | --- | --- |
| Ordinary enemy | 1 | 10, one | none | 10 |
| Persistent enemy | 1 | 10, one | one Wall at 28 | 28 |
| Pilot wall (two bolts) | 1 | none | two Wall at 15, one per bolt | 15 |
| Radial expiry, raw life 1092 | 1 | none | two None at 2, same bolt | 2 |
| Radial expiry, raw life 1091 | 1 | none | two None at 1, same bolt | 1 |

Direct and persistent player contact: shield 6553600 → 6488064, one
clip-1 effect at z=524289 raw (near the pilot surface), age 0 on tick
10. The player has already moved for the tick: position remains 851968
but forward velocity becomes 327614 (direct) or 327675 (persistent).
It changes position in subsequent committed endpoints. Independent
positive integer impulse oracle: force weight 3Q/2 for masses Q and 3Q,
quarter of the force, then multiply by floor(Q/3) and divide by Q.
The persistent case uses the rescaled velocity 2621440 (before final displacement reconstruction); the direct case
uses the previous endpoint's rounded velocity. Persistent bolt continues
within the remaining budget to z=535184, remaining life 54614, last
hit=-2 (pilot), owner=0. Only one hit through tick 60, despite overlap
on later updates. It retires at the closed wall at tick 28, with one
general Wall dispatch; its definition has no wall clip, so this
dispatch does not allocate another visible effect.

Pilot firing comes *after* projectile advancement: the two bolts at
tick 1 still have life Q and z=989593. Both wall dispatches at tick 15
retain their distinct storage slots and positive lifetimes (after the
tick debit); each creates a clip-4 age-zero effect at
z=20Q−Q/4=1294336. No player shield loss or robot damage/score change.
The callback's bolt position is the prior movement endpoint, **not**
the actual impact point. The effect carries the geometric hit point.
The effect and callback are not interchangeable. The player collision
uses its own distinct OnPlayerHit callback without a general Impact
dispatch for nonradial damage.

### EXP-02: actual native double dispatch at negative life

At 1092 raw life the birth tick deducts 1092 → exact zero. The bolt
still moves to z=100488 (no dispatch); at tick 2 life is −1092, both
general callbacks carry the same slot/owner, position and negative
life, and two distinct effect entries are allocated at that point,
both age zero. With initial 1091, the birth tick makes life −1 and
dispatches twice at the pre-movement launch point z=98304; no live
bolt exists at the first public endpoint, yet the muzzle flash and
two new effects do. No damage is observed in these tiny-radius empty
neighborhood controls. Thus two callbacks are not two projectiles,
and two allocated effects are not independently two damaged victims.
The controlling boundary is strictly negative life, not nonpositive.
Callbacks alone are insufficient to distinguish object splash and
expiry (both use ImpactSurface::None); the clock, owner, logical
event/slot identity and effect position are needed.

Historical source pin
[`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Five blobs checked against local bytes:
COLLIDE.C a1f69c859ffda308c8f0b5a688f857d7c70c600c;
LASER.C 4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647;
OBJECT.C abecf7abceb472073d56a69375a301185520a731;
FIREBALL.C 8dcc41ebacbeb04e8ae41509917326d725779b84;
PHYSICS.C 604b1fbc8448004ef84a8854af2d1d0951a66397.
[COLLIDE.C 1597–1652](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1597-L1652)
separates persistent-hit guard, visual effect, radial damage, retirement,
bump and direct damage. Historical
[OBJECT.C 1917–1953, 1988–1996](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1917-L1996)
and [LASER.C 911–920](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L911-L920)
give the two ownership paths for EXP-02, already filed as
[DOS #48](https://github.com/ixylon88/Descent/issues/48) and
[Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183).
Native [AdvanceProjectiles 726–825](https://github.com/ixylon88/Descent-Win64/blob/3cc180609c4f3c17d262fc6ff8d24cb970ef2af5/src/core/d1_laser.cpp#L726-L825)
expressly retains both expiry dispatches as original-behavior policy.
The native witness confirms that compatibility path, not a new
independent finding or proof of a retail DOS occurrence. Associated
[MoveBolt](https://github.com/ixylon88/Descent-Win64/blob/3cc180609c4f3c17d262fc6ff8d24cb970ef2af5/src/core/d1_robot_hits.cpp#L322-L432),
[HitPlayer](https://github.com/ixylon88/Descent-Win64/blob/3cc180609c4f3c17d262fc6ff8d24cb970ef2af5/src/core/d1_robot_contact.cpp#L128-L147),
[Impact](https://github.com/ixylon88/Descent-Win64/blob/3cc180609c4f3c17d262fc6ff8d24cb970ef2af5/src/core/d1_laser.cpp#L675-L708).
No new separate DOS issue; retain patch15a correction/Win64 compatibility
decision on existing issues.

## Reproduction and limits

[Observer](../../modern/tools/d1_native_tick_observer.cpp) uses public
interfaces, copies synchronous callback records into bounded storage;
no retaining references or modifications to the engine. A distinct
contact projection includes all prior guard/bolt/effect/muzzle light
values, palette, score and total kills; report includes each general
impact's complete bolt snapshot and surface, actual robot shots and
actual player hits. Separate fresh bound and unbound prefixes, repeated
reads, independent terminal event/life/impulse anchors and reset checks.
No claim of complete engine-state equivalence.

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Local Linux x86-64, GCC 14.2.0, C++17 -O2 and fail-fast UBSan.
Five cases × 60 ticks: 600 additional state and 300 report prefix
comparisons, 14 mutations (including both player hit cases, dispatch
cause and lifetime), five reset controls. 45972 state / 22806 report
comparisons and 107 comparator mutations per build in total;
earlier 2520 geometric query sets separate.
The first exploratory run rejected the attempted radial player laser
definition (unsupported by native type validation); the final fixture
uses explicitly configured **enemy** radial projectiles, and a legal
nonradial pilot wall control instead. No immunity/death, different
robot recipients, bounce, actual radial damage, collision vs expiry
with identical damage-radius weapon, full two-sided real-game
comparison or restore. W08/W11 and W02/W03 limited extension, no family
closed. Keep [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#183](https://github.com/ixylon88/Descent-Win64/issues/183) and
[DOS #48](https://github.com/ixylon88/Descent/issues/48) open.
Next: actual radial damage/influence per recipient, parent/type
filtering and lethal/retirement versus effect allocation; keep
ordinary contact and age-expiry dispatch as separate inputs.
