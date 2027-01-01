# Factory production and hierarchical morph checkpoint research (r1)

Refs [#177](https://github.com/ixylon88/Descent-Win64/issues/177), [factory reactivation #242](https://github.com/ixylon88/Descent-Win64/issues/242), [pilot impact #243](https://github.com/ixylon88/Descent-Win64/issues/243), [#380](D1_ROBOT_LINEAGE_RESEARCH.md). This is a restricted synthetic research projection, not the native save format or editor admission.

## Ownership and phase rules

The immutable level defines station index, segment and available robot types. The station owns activation lives, enabled flag, remaining activation time, charge, materialization flag and timer. The factory RNG is independent of offspring and path RNG. An activation consumes a life, resets charge to difficulty+3, remaining lifetime to 30−2·difficulty seconds, and sets timer to 1000 seconds; it does not clear an already forming state. Expiry disables the station without clearing its pending materialization. The global production allowance compares cumulative manufactured robots with cumulative level robot kills plus 15. When full, lifetime still advances but the materialization/wait timer and type RNG do not. In contrast, an attempted birth at the active-object capacity consumes charge and (for multiple types) the type draw without creating a logical ID. Neither quota nor object pressure is derivable from current robot count alone.

A generated factory robot has an append-only logical ID, explicit origin station/type and initial orientation, distinct from current motion, shield and AI fields. An active morph is model-dependent: reconstruct constant target positions, parent hierarchy and point velocities from the model; retain each growing part's current positions and remaining time. Hidden/complete parts need no point payload; a complete model no longer needs a morph record. The five concurrent morph slots are not the global robot production limit. Effects and presentation queues are separate owners. Grid-effect metadata contains source station and age; an old pending station need not have an extant grid effect. Do not equate cue replay with simulation restore: the port deliberately starts a restored presentation queue empty.

Sources: pinned [d1_matcen.cpp](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_matcen.cpp), [d1_robot_factory.cpp](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_robot_factory.cpp), [matcen_checkpoint.cpp](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/matcen_checkpoint.cpp), flight_simulation.cpp, robot_checkpoint.cpp, and the previous research on DOS FUELCEN.C/MORPH.C. The later Win64 #318 change concerns pickup feedback, projection and diagnostics; these core files are unchanged. Reproduce against the exact #317 source pin, not a floating branch.

## Fresh native Linux observations

Four invented corridors; difficulty 2, 60 Hz, artificial placed prefix, stationary generated types, two-part model, one-second grid duration. Activation is an explicit native trigger callback, not a measured trigger-wall crossing.

| Lane | Observed transition | Native result |
| --- | --- | --- |
| Free | tick 2 grid → tick 33 birth | charge 5→4, RNG 1103527590→2524885223, ID 2, type 1, station 0 |
| Pressure | same phases with prefix 348 | pilot + grid + reserved prefix exhaust 350; charge and RNG change identically, no ID |
| Occupied | ticks 2 and 53 | no grid/birth, shields 100→96→92, charge remains 5 |
| Quota | tick 33, 16 stations | 15 births, IDs 2–16, five active morphs; station 15 still forming, timer 32768, charge 5 |
| Quota | tick 1561 expiry and reactivation | pending retained; lives 2→1, timer reset to 65536000; full allowance freezes it again |
| Quota | tick 1579 placed robot killed | score +500, level kills +1, ID 17 produced same tick, charge 4 |
| Quota | tick 1639 | 16 logical births retained; placed ID 1 remains in death ledger |

Grid age and elapsed simulation time are 16.16 raw integers. For a root target ±2·ONE and half box ±ONE, the starting point is ±ONE with 21845 time units remaining; the child starts hidden at its pivot with 43690 units. After 20 ticks (tick 53) the root is complete and the child has already moved to y=3279 with remaining 42597: the child advances on the same tick its parent completes. At tick 92 the morph record disappears. The robot's native current orientation/spin need not equal its birth orientation.

Across 1833 intervening ticks, every measured phase is captured and reconstructed into a fresh native simulation; the original and restored simulations compare selected fields and subsequent observer events on every intervening tick. Native invalid candidates are rejected, with selected no-mutation and successful valid retry: charge, lives, mask, deadline, pending timer, grid age, invalid origin station, child hierarchy, point time and count (10). Grid cue counts 1→0, 1→0, 16→0 across restore are the documented presentation policy, not a new DOS or Win64 defect.

## Independent persisted subset

Canonical JSON, revision 1, 256 KiB boundary. A profile digest binds fixture recipe, exact source pin and adapter hash. Keep the clock, sparse station rows and pilot/RNG differences; retain ship position, ordered generated records (ID derived from prefix+index), selected effects and deaths. Only changed station rows are admitted, in increasing station order. Complete/hidden parts contain no positions; ongoing part records contain the point/time pairs. No implicit default for unknown profile, reorder or missing historical identity.

The Python witness independently computes station state, fixed time, factory RNG, charge and quota, append identities, source stations/types, pilot totals and the two-part integer morph trajectory. Its geometry is restricted to this corridor: axial distance lower bound between observed phases, exact sampled transverse component at the observed transition; this is not a general independent movement simulation. Motion, AI, path RNG and selected death/effect metadata are observation-bound, not unrestricted editable values. The placed kill tick and phase schedule are controlled measurements, not independently predicted projectile trajectories. All 26 fragments are persisted and read back with exact selected-state equality. 108 malformed fragments rejected by the observation-bound reader; these are not 108 independently proven native invariants. 203 pinned build dependencies. #380 lineage freshly rebuilt and independently rechecked: 40 prior fragments, eight native and 27 independent rejections PASS. The SVG was rendered and visually checked. No original-mine battle, boss gates, native disk activation, Windows/DOS execution, general checkpoint schema or editor write admission.

[Reproduction](../../modern/tools/D1_FACTORY_MORPH_RESEARCH.md) · [German research addendum](../research/appendices/D1_FACTORY_MORPH_RESEARCH.md).
