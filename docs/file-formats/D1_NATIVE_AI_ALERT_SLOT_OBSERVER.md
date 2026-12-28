# D1 native ordinary tick: awareness urgency and sparse object-slot scheduling

Continuation of [the actual scheduled sight witness](D1_NATIVE_AI_SIGHT_OBSERVER.md)
([#320](https://github.com/ixylon88/DescentMaster-Revival/pull/320), merged
d6ad632d55e7f3be24186e8ccf229450e5aa9ef5). The ordinary native AI
dispatch is retained. The next comparison isolates actual public
alert ingress, expiry and object-slot visit skew. No production change.

## Evidence and checkpoint boundary

DMR base d6ad632d55e7f3be24186e8ccf229450e5aa9ef5, dev identical at
start. New merged Win64 pin
[2ae0d927d90aabe1115544387496e0088be4687f](https://github.com/ixylon88/Descent-Win64/tree/2ae0d927d90aabe1115544387496e0088be4687f)
(Package 0.0.116-34, [#227](https://github.com/ixylon88/Descent-Win64/pull/227)
merged; dev identical at start, #228 still open). Updated
[evidence manifest](D1_NATIVE_TICK_EVIDENCE.json) checks 83 exact
Git blobs / 44 implementations. Seven replaced blobs and one added:

| Path | Git blob |
| --- | --- |
| CMakeLists.txt | 13203175fcee8751a0925cdcf3b2c9bf1b4cae4d |
| src/core/d1_doors.cpp | 8d28799ff12ba5b6974d479060b5e3ff1d5e9a5f |
| src/core/d1_doors.h | 2cced31a82e4c6cd72fe8195ec152fe338976395 |
| src/core/d1_laser.h | 01a3e01ddcef6dbb000245fdc9d73ee13cbe05c3 |
| src/core/door_checkpoint.cpp | fd317222e2264fcb3a6f9883af88e9ba86ac4f68 |
| src/core/flight_checkpoint.cpp | ae7d061f617660969f5d1fd1d3a5ccf628ff99a1 |
| src/core/flight_checkpoint.h | e00eee317b3a1a5f901c4801930c188f4901d1b0 |
| src/core/flight_simulation.h | 1657811d60ae9d7dd00302b8f379c27e06271cf4 |

AI and movement implementation blobs unchanged. The earlier #320
manifest, source scope and historical checkpoint statement refer to
the [merged #320 revision](https://github.com/ixylon88/DescentMaster-Revival/blob/d6ad632d55e7f3be24186e8ccf229450e5aa9ef5/docs/file-formats/D1_NATIVE_TICK_EVIDENCE.json).
Win64 #227 now represents moving doors including active order and
paired phase/passability in its limited in-memory checkpoint:
[door_checkpoint.cpp](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/door_checkpoint.cpp),
[CheckCheckpointOwners](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/flight_checkpoint.cpp#L152-L187).
But the launcher still rejects active movable/AI targets and pending
alerts ([CheckStaticTargets](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/flight_checkpoint.cpp#L12-L25)).
This research runs no checkpoint capture/restore, nor #227's own
continuation tests. It updates evidence for a later AI-capable restore.

Historical source f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
local MAIN/AI.C (85a092e4844ff0f3ff17405438052a91883ce876) and AI.H
(30a83719971fb9d778b126e0336b6e14640c4825) match pinned Git blobs.
[AISTRUCT.H:121–125](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L121-L125)
fetched at the same pin (e21563cfd7e3e5839e3c2672674fed3ff620916b):
levels 1 nearby robot firing, 2 weapon-wall collision, 3 player
collision, 4 weapon-robot collision.
[AI.H:147](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.H#L147)
initial timer 3Q (Q=65536).
[AI.C:2918–2933](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2918-L2933)
decays awareness and reloads 2Q; [3021–3046](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3021-L3046)
time slices below level 3 and resets the visit clock using object
number mod 4; [3404–3410](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3404-L3410)
consumes a level-4 transition and rearms 3Q; [3604–3648](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3604-L3648)
propagates through child connectivity, reduces Hit to level 3 and
only raises an existing awareness level. These are source
relationships, not proof of the DOS executable's exact timing, full
positional/alert behavior or a new defect.

## Fixture, independent deadlines and actual dispatch

Same long artificial four-room corridor and mixed ABC/BAC histories
as #320. Living pilot at segment 1 center z=120, one Still guard
at segment 0 center z=0 with field threshold Q, radius 2, firing
disabled, no weapon/animation resource. Identical ordinary
FlightSimulation ticks at 60 Hz. Both positions remain fixed;
no blocking body, real shots, actual physical hit or renderer.
Slots 0–7 are tested by constructing sparse robot arrays with only
the desired slot occupied; preceding entries are genuinely inactive
placeholders, not extra robots. Stable slot identity is also compared.
The no-alert case uses ABC, 420 ticks per slot.

Eight additional 560-tick alert runs use the same public ingress
[AlertRobots](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_ai.cpp#L154-L195)
explicitly before tick 361. This simulates delivery of a chosen
event class only — it is NOT produced by a real projectile/contact.
The actual native MoveRobots dispatch calls DeliverAlerts then
UpdateRobot; active guard receives the room's maximum delivered
level if higher than its current stimulus. The
[awareness Raise/Decay](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_ai.cpp#L137-L152)
and [scheduler/decision](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_ai.cpp#L342-L425)
are executed without explicit private AI calls. Hit conversion occurs
in [497–516](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_ai.cpp#L497-L516).
The previously checked door arithmetic and direct RobotSight at every
observed endpoint verify actual geometry separately from retained sight.

Independent deadline oracle: T(n)=floor(nQ/60), last reached visit k
(initially 0), s=k's positive skew in raw time,
s=floor((slot mod 4)*(T(k)−T(k−1))/2), initially zero.
A nonurgent visit is due iff T(n)>T(k)+s+Q/2. If a visit occurs,
the native expected clock resets to −s; otherwise its expected value
is T(n)−T(k)−s. This is an absolute-deadline formulation rather
than reimplementing native incremental since_check. Derive event
expiry from absolute delivery time T(n−1)+3Q and later expiry steps
from the actual fixed schedule. Level ≥3 **after decay** bypasses the
time gate. For an eligible local Hit branch, consume to Contact
and rearm at T(n)+3Q. An adjacent-room Hit is Contact at delivery.
Actual state agrees at every endpoint; visit anchors are identified
by the exact reset/retention clock and pinned branch conditions,
not recorded with an internal call counter. Separate fire-clock
oracle max(−8Q,−T(n)), no actual firing. The memory oracle renews only
on the reached clear acquired observation, not a closed world query.

## Eight slot identities, four reset classes

All eight nonurgent guards have initial visit at tick 31. Subsequent
fixed dt rounding and the negative reset differ by slot class.
Examples for 420-tick ABC case:

| Slot(s) | Reset at first visit (31) | Second visit | Last clear visit before close | First blocked visit |
| --- | ---: | ---: | ---: | ---: |
| 0,4 | 0 | 62 | 341 | 372 |
| 1,5 | −546 | 62 | 341 | 372 |
| 2,6 | −1092 | 63 | 349 | 381 |
| 3,7 | −1638 | 63 | 351 | 383 |

Each has 13 expected and state-confirmed visit anchors. All reset
values and visit ticks agree exactly between mod-4 partners.
Class 0 and 1 still share visit ticks in this particular schedule,
not all raw clocks; class 2 and 3 need not share visits. Example:
slot 2 resets −1093 at 349; slot 3 resets −1639 at 383 because
that step is 1093 rather than 1092. No simultaneous multi-robot
performance measurement, no claim of perfectly distinct visit frames.
ABC's A closes at tick 361, but stored sight 1/Watch is retained
until each corresponding blocked visit. Object identity affects
future timing even at otherwise matched initial AI state.

## Alarm level, propagation and rearm

All cases except "contact-clear" use closed A at 361 (ABC).
All use slot 0 except explicit contact-slot3. Events are injected
at public ingress; initial no-alert history is the same.

| Event at tick 361 | Receipt level / visit | Post-361 visibility | Post-361 alert raw | First urgency loss |
| --- | --- | ---: | ---: | --- |
| Shot, room 0 | 1 / skipped | 1 | 195516 | none (never urgent) |
| Wall, room 0 | 2 / skipped | 1 | 195516 | none (never urgent) |
| Contact, room 0 | 3 / reached | 0 | 195516 | 540 |
| Hit, room 0 | 4 / reached, converts to 3 | 0 | 196608 | 541 |
| Hit, room 1 across closed A | 3 / reached | 0 | 195516 | 540 |
| Contact, repeated Contact at 400 and Wall at 401 | 3 / reached | 0 | 195516 | 540 |
| Contact, BAC (A clear at 361) | 3 / reached | 1 | 195516 | 540 |
| Contact, slot 3 | 3 / reached | 0 | 195516 | 540 |

Weak alerts update the actual awareness timer without forcing a
visit. Shot/Wall retain the old visibility at 361–371 and first
observe blocked at 372, exactly like no-alert slot 0. Contact
forces a visit at 361 despite an immature time gate; then each
tick through 539 is reached. At 539 alert=1093; at 540 decay runs
**before** the urgency guard: Wall level 2, timer=131072, visit
skipped and slot 0 since_check=1093. Slot 3 still resets negative
on each urgent visit, and at 540 since_check=−545 (the preceding
−1638 reset plus dt=1093), also skipped. The local Hit case
rearms full 3Q at the reached tick 361 after ordinary initial decay,
extends urgency exactly one tick (540 still Contact with alert 1092;
541 becomes Wall/131072 and skips). Hit in adjacent segment
propagates by topology despite closed visibility, reduced to Contact;
there is no local Hit rearm. This measures alert input/consumption,
not an actual weapon hit, damage, shot or contact impulse.

Same-level Contact at 400 and lower Wall at 401 in the repeat run
do not extend original Contact's deadline. Alert raw values
152918 and 151826 exactly match the single Contact run; urgency
ends at the same tick 540. The event spread/aggregation and
alarm timer are thus logically distinct from geometrical sight or
repeated sound requests. A weak alert can be applied while the
visibility decision is skipped.

When Contact at tick 361 is combined with BAC, actual geometry is
still clear in that tick; retained visibility 1 is sufficient to
acquire because stimulus is nonzero. Memory=524288 with last_seen
at the pilot, compared with zero in the identically alarmed ABC
run. At 362 both geometries and sight are blocked but memory
523196 vs 0; at 540 BAC still has 328772, and ABC zero. This
isolates the interaction of active-door order and urgency with
a real downstream acquisition decision. No shot occurs, no path
or physical pursuit; no later memory-expiry claim.
The separate next-fire clock reaches −524288 at tick 480,
then is saturated in these runs.

## Reproduction and limits

[External native observer](../../modern/tools/d1_native_tick_observer.cpp)
and unchanged [compiler verifier](../../modern/tools/verify_d1_native_tick_observer.py),
trusted source export at the new manifest revision:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Local Linux x86-64, GCC 14.2.0, C++17 -O2 and fail-fast UBSan.
Check-only verified 83 blobs/44 implementations; both normal and
UBSan builds PASS with identical stdout. All previous cases rerun
against new pin. 8×420 + 8×560 = 7840 newly observed endpoints,
two independent bound/unbound prefix lanes at each endpoint (15680
state, 7840 report comparisons), repeated read and 16 reset epochs.
1281 visit anchors (104 no-alert, 1177 alert runs including pre-event
visits); 5 local comparator mutations (slot identity, negative reset,
consumed Hit level, rearm clock, same-level retention). Cumulative
39932 state / 19786 report comparisons, 81 local comparator mutations
per build; earlier directed query sets counted separately.
No field-level direct call tracing or private full-state/RNG proof.
One live synthetic guard per run, no use of original resources.

W11 actual AI decision/skip extended, W09 actual door state still
partially sampled, W02/W03 external read/tick not generic capture
admission, no entire family closed. No new independent historical
DOS bug; time distribution and strict alert level raise are
intentional observed policies. Existing
[research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182) and
[DOS #42](https://github.com/ixylon88/Descent/issues/42) remain open.
No production core/save-format modification, private workflow,
actual DOS/Windows executable gameplay or capture/restore. Future
AI-capable persistence must preserve stable slot identities and
their visit-clock/alert context or prove equivalent reconstruction.
Next: reach actual path creation/retention on loss of player visibility
and reacquisition, then real firing decisions, without treating a
logical Fire pose as a projectile.
