# D1 first-continuation-tick projection and case index

Generated from the [projection TSV](D1_CONTINUATION_PROJECTIONS.tsv) and
[case TSV](D1_CONTINUATION_CASES.tsv), joined by stable IDs to the
[persistence matrix](D1_PERSISTENCE_MATRIX.md).
Read the [protocol and limits](D1_CONTINUATION_PROTOCOL.md) first.

The proposed projection is a semantic contract, not member-complete instrumentation.
Each closure is the known prerequisite closure plus common controls and cross-family case roots, not proof
that unspecified runtime interactions are irrelevant. Every family remains open.

## Witness and known dependency closure

| Family | Cases | Controlled input | Planned anchor / control | Roots / closure |
| --- | --- | --- | --- | --- |
| W01 | Matched resource/rule identity; effective content changed; rule profiles varied | Candidate admission without execution | context-admission; Matched baseline admitted under supported phase; mismatch rejected before construction; no first tick | 11 / 33 |
| W02 | Menu-only vs same menu + capture; thumbnail suppressed/produced; active morph | No extra live observation or simulation update during capture | capture-noninterference; Reach pre/post capture and check state; legacy save-through normalization kept as a separate outcome | 4 / 28 |
| W03 | Completed tick with remainder; accepted pending press; focus loss vs menu | Matched resolved tick input; separate host scheduler trial | clock-and-input-commit; Commit exactly one chosen tick in core trial; zero-tick and multi-tick host calls are separate | 7 / 30 |
| W04 | Pickup before/after collection; protection equality and next raw unit | Matched contact or no-contact input | player-contact; Compare actual resource/credit and identity; no automatic replay of already-collected item | 6 / 31 |
| W05 | Flare cutoff; Spreadfire/missile phase; Fusion canceled/reselected; warning deadline | One qualifying shot/hold/release; cold/warm outgoing timeline varied only | weapon-dispatch; Eligible shot vs blocked guard; first port/energy/cue observed, saved score separate | 8 / 34 |
| W06 | Slot reuse; equal-distance candidates; marked-dead sweep | Identical movement/contact trial with ordered candidates | object-dispatch; Reference identity and reached order; capture mid-call rejected | 10 / 31 |
| W07 | Before/at/after delayed release or deletion; quota full | Matched time step and owner context | delayed-effect; Observe child identity and pending/consumed event; completed release produces no second child | 9 / 37 |
| W08 | Homing launch/retention; Proximity boundary; active impact slot | Matched target/input/geometry on first reached call | projectile-decision; Active versus stale reference and actual guard; allocation failure is observable result | 6 / 33 |
| W09 | Paired moving door; obstruction; wall blast threshold; active eclip | Matched wall action and body location | world-transition; First actual ordered action/passability; differs from displayed texture alone | 11 / 37 |
| W10 | Physical reactor vs boss handoff; pre/post countdown; unsupported death/exit | Matched clock and trigger context or reject transition | transition-commit; Admitted ordinary countdown tick; unsupported phase returns rejection without commit | 10 / 43 |
| W11 | Cursor endpoints/empty path; queued awareness; cloak memory and animation | Matched AI visit/guard, no artificial call | ai-decision; Reached branch or explicit skip; next ordered waypoint/clock/draw observed | 12 / 42 |
| W12 | Shot before first new render; same full set with different bounded list order | Matched requested draw schedule or explicitly injected observation | draw-consumer; First actual draw-fed target/warning; vary draw cadence in independent case | 9 / 34 |
| W13 | Boss gate success/failure; cloak hit/teleport; dying sound/handoff | Matched eligible geometry, current clock, stream and owner | boss-decision; Observe actual result/blocked guard and next timer; no duplicate cue | 6 / 39 |
| W14 | Pending morph and birth; cap full; producer ownership | Matched station clock and allocation budget | factory-admission; First birth attempt/result and phase; no capture-induced release | 7 / 33 |
| W15 | Equal seeds with different draw counts; separate streams; palette draw coupling | Matched next consumer or explicit no-draw guard | random-consumer; Compare ordered actual draws and pre/post stream, never infer from seed | 6 / 43 |

Common controls: CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-03, OBS-03, OBS-06, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05.

### Exact known closure memberships

- **W01** (additional case roots: FAC-02,AI-12,WPN-01) — AI-01, AI-02, AI-12, CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-07, CTX-08, FAC-01, FAC-02, FX-03, OBJ-01, OBJ-02, OBJ-03, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-01, PLY-02, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-04, WPN-01
- **W02** (additional case roots: FAC-03,OBJ-09) — CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FAC-01, FAC-02, FAC-03, FX-03, OBJ-01, OBJ-02, OBJ-03, OBJ-09, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-04
- **W03** (additional case roots: WPN-03,PLY-04) — CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-03, OBJ-01, OBJ-02, OBJ-03, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-01, PLY-02, PLY-04, PLY-07, RNG-01, TIME-01, TIME-02, TIME-03, TIME-04, TIME-05, WALL-01, WALL-04, WPN-01, WPN-03
- **W04** (additional case roots: AI-08) — AI-01, AI-08, CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-03, OBJ-01, OBJ-02, OBJ-03, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-01, PLY-03, PLY-04, PLY-05, PLY-06, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-04
- **W05** (additional case roots: WPN-05) — CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-03, HUD-01, HUD-02, HUD-03, OBJ-01, OBJ-02, OBJ-03, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-01, PLY-02, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-04, WPN-01, WPN-02, WPN-03, WPN-04, WPN-05
- **W06** (additional case roots: OBJ-08,WALL-05,WPN-04) — CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-03, OBJ-01, OBJ-02, OBJ-03, OBJ-04, OBJ-05, OBJ-08, OBJ-10, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-02, WALL-04, WALL-05, WPN-04
- **W07** (additional case roots: OBJ-04,WPN-07) — CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-01, FX-02, FX-03, FX-04, OBJ-01, OBJ-02, OBJ-03, OBJ-04, OBJ-06, OBJ-07, OBJ-08, OBJ-09, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-01, PLY-05, PLY-06, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-04, WPN-04, WPN-07
- **W08** (additional case roots: WALL-05,OBJ-08) — CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-03, OBJ-01, OBJ-02, OBJ-03, OBJ-04, OBJ-05, OBJ-08, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-02, WALL-04, WALL-05, WPN-04, WPN-05, WPN-06, WPN-07
- **W09** (additional case roots: OBJ-04,FX-01) — CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-01, FX-03, OBJ-01, OBJ-02, OBJ-03, OBJ-04, OBJ-05, OBJ-06, OBJ-08, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-02, WALL-03, WALL-04, WALL-05, WALL-06, WALL-07, WALL-08, WPN-04, WPN-08
- **W10** (additional case roots: WALL-03,OBJ-08,PLY-05) — AI-01, AI-02, AI-12, AI-14, CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-03, HUD-05, OBJ-01, OBJ-02, OBJ-03, OBJ-05, OBJ-06, OBJ-08, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-01, PLY-05, PLY-06, PLY-07, RCT-01, RCT-02, RCT-03, RCT-04, RCT-05, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-02, WALL-03, WALL-04, WALL-08
- **W11** (additional case roots: WALL-05,AI-10) — AI-01, AI-02, AI-03, AI-04, AI-05, AI-06, AI-07, AI-08, AI-09, AI-10, AI-11, CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-03, OBJ-01, OBJ-02, OBJ-03, OBJ-05, OBJ-09, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-01, PLY-04, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-02, WALL-04, WALL-05, WPN-04
- **W12** (additional case roots: WPN-05,HUD-01,HUD-02) — AI-01, AI-02, AI-10, CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-03, HUD-01, HUD-02, OBJ-01, OBJ-02, OBJ-03, OBS-01, OBS-02, OBS-03, OBS-04, OBS-05, OBS-06, OBS-07, PLY-01, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-04, WPN-04, WPN-05
- **W13** (additional case roots: RCT-05,FX-01,OBJ-04) — AI-01, AI-02, AI-12, AI-13, AI-14, CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FX-01, FX-03, OBJ-01, OBJ-02, OBJ-03, OBJ-04, OBJ-06, OBJ-08, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-01, PLY-06, PLY-07, RCT-01, RCT-02, RCT-05, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-04, WPN-04
- **W14** (additional case roots: OBJ-04,OBJ-08,PLY-05) — CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FAC-01, FAC-02, FAC-03, FAC-04, FX-03, OBJ-01, OBJ-02, OBJ-03, OBJ-04, OBJ-08, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-01, PLY-05, PLY-06, PLY-07, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-04
- **W15** (additional case roots: AI-08,WPN-07,FAC-03,RCT-05) — AI-01, AI-02, AI-08, AI-12, AI-14, CTX-01, CTX-02, CTX-03, CTX-04, CTX-05, CTX-06, CTX-08, FAC-01, FAC-02, FAC-03, FX-03, HUD-04, OBJ-01, OBJ-02, OBJ-03, OBJ-04, OBJ-06, OBS-01, OBS-02, OBS-03, OBS-04, OBS-06, PLY-01, PLY-03, PLY-06, PLY-07, RCT-01, RCT-02, RCT-05, RNG-01, TIME-01, TIME-02, TIME-04, TIME-05, WALL-01, WALL-04, WPN-04, WPN-07

## Semantic group projections

### Context

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| CTX-01 / EXTERNAL | CONTROL | Envelope/version recognized; rejection preserves candidate boundary | Failed admission leaves live session and slot intact |
| CTX-02 / EXTERNAL | CONTROL | Preview requested versus omitted; before/after semantic observation and map digest | Same menu/thumbnail request cannot publish new gameplay observations |
| CTX-03 / RETAIN | CONTEXT | Signed level, route, mission identity and admitted phase | Same baseline and branch; between-level is separate |
| CTX-04 / BASELINE | CONTEXT | Effective resource identity, loaded topology and rule-version digest | Changed effective resource means incomparable, not gameplay difference |
| CTX-05 / RETAIN | CONTEXT | Difficulty, cheat/turbo and rules profile | First initialization and rule consumer use validated profile |
| CTX-06 / RETAIN | CONTEXT | Active rule overlays and effective derived parameters | First firing/physics/AI call with appropriate rule profile |
| CTX-07 / EXTERNAL | CONTROL | Legacy metadata only; no inferred object identity | Metadata variation does not redirect an object reference |
| CTX-08 / EXTERNAL | CONTROL | Before/after external pilot progress, unlock and score state | Rejected or successful isolated candidate does not re-award external progress |

### Flight

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| TIME-01 / RETAIN | CLOCK | Raw time and canonical tick in declared clock domain; exact delta | Next actual reached advance with same logical input |
| TIME-02 / RETAIN | CLOCK | Independent render/frame cadence and previous resolved step | Next periodic eligibility; not inferred from GameTime |
| TIME-03 / DERIVE | DERIVED | Exact tick-to-time value and next delta under fixed rule | Compare uninterrupted time and first deadline consumer |
| TIME-04 / RETAIN | ORDERED | Partial elapsed remainder; latched controls; ordered resolved ticks; ramps and cruise | Compare first pending press, queued drops and multiple ticks per presentation |
| TIME-05 / EXTERNAL | CONTROL | Host/input queue disposition and no added load elapsed time | Compare matched effective input, not host timestamp equality |

### Player

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| PLY-01 / RETAIN | VALUE | Active typed player record projection: resources, inventory, lives and score | First debit, damage, pickup or score change |
| PLY-02 / RETAIN | VALUE | Selected primary and secondary identity with active resource kind | First attempted relevant dispatch |
| PLY-03 / RETAIN | CLOCK | Active protection flags and age/start clocks in declared domain | Equality and one raw tick after expiry threshold |
| PLY-04 / RETAIN | IDENTITY | Player logical ID and typed live pose/motion; raw slot only diagnostic | First player reference resolution and movement |
| PLY-05 / RETAIN | IDENTITY | Placement tombstones, dynamic drop IDs, rescue count and timing | First collection or already-collected guard |
| PLY-06 / RETAIN | EVENT | Award state and ordered committed/owed effects | First score/rescue/kill credit, no duplicate |
| PLY-07 / GATE | GATE | Explicit support or rejection of current death/exit/respawn/briefing phase | Reject unsupported phase before candidate mutation |

### Objects

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| OBJ-01 / RETAIN | IDENTITY | Occupied, pending-removal and free identities; active range without stale tails | First sweep/admission; no hole equals pending object |
| OBJ-02 / RETAIN | IDENTITY | Stable ID/generation, status, birth/removal and mapped reference | First reuse, stale ref remains non-live or attribution as specified |
| OBJ-03 / RETAIN | VALUE | Active typed physical components and actual per-owner position/velocities | First reached controller/physics result |
| OBJ-04 / RETAIN | ORDERED | Dispatch order, free-list order, next identity allocation | Next claim/release and visit, not sorted storage order |
| OBJ-05 / RETAIN | ORDERED | Directional segment membership and actual ordered collision candidates | First equal-distance tie with both candidates reached |
| OBJ-06 / RETAIN | ORDERED | Attachment-chain order, owner ID and separate deferred-delete ID | First linked update/deletion/draw order |
| OBJ-07 / DERIVE | DERIVED | Occupied debris incl pending removal, configured limit, reconstructed count | First attempted admission before and after removal boundary |
| OBJ-08 / RETAIN | EVENT | Pending deletion flags and ordered actual sweep effects | First pending/expired object removal; not earlier replay |
| OBJ-09 / RETAIN | VALUE | Active renderer/model and animation state, no inactive tail | First active model/animation consumer |
| OBJ-10 / EXTERNAL | CONTROL | Inactive union/slot bytes not consumed; active coverage proof | No read or semantic inference from unused bytes |

### Weapons

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| WPN-01 / RETAIN | CLOCK | Last/next primary and secondary clocks, pending request count | First dispatch decision and resource debit |
| WPN-02 / RETAIN | VALUE | Flare deadline, Spreadfire plane, alternating port | First eligible shot and actual origin |
| WPN-03 / RETAIN | EVENT | Fusion charge, pending release, active damage/pulse/sound phase | Release/cancel/reselect with exact fee and event state |
| WPN-04 / RETAIN | IDENTITY | Live weapon ID/type, owner attribution, age, lifetime, multiplier, pose | First contact/filter and owner resolution |
| WPN-05 / RETAIN | IDENTITY | Launch target vs retained target with qualified identity and age | First acquisition/retention branch and target |
| WPN-06 / RETAIN | CLOCK | Age, owner-exclusion boundary, previous hit identity and state | First Proximity/last-hit guard at and just beyond threshold |
| WPN-07 / RETAIN | ORDERED | Active projectile/impact slot order; Smart children and pending split | Next allocation and ordered target/draw outcomes |
| WPN-08 / RETAIN | IDENTITY | Stuck projectile identity and actual wall/side relation, lifetime | First release on moving wall; no duplicate impact |

### AI

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| AI-01 / RETAIN | VALUE | Initialized flag and agitation value, not inferred sum | First reached awareness/AI guard |
| AI-02 / RETAIN | VALUE | Typed active AI owner, local behavior/mode, goal/current and timers | First reached AI visit/guard and local transition |
| AI-03 / RETAIN | ORDERED | Owned waypoint sequence, cursor, direction and actual segment references | First advance/reversal/empty-path branch |
| AI-04 / RETAIN | ORDERED | Allocation frontier, GC epoch and owned path intervals | First replan/GC and subsequent ownership integrity |
| AI-05 / RETAIN | VALUE | Active joint angles/goals/deltas, gun selection and recoil | First animation completion and gun-state decision |
| AI-06 / RETAIN | CLOCK | Separate relative and absolute AI clocks, active predicates/prior visibility | First fire/decay/sound guard with actual time values |
| AI-07 / RETAIN | EVENT | Ordered pending awareness events, count and delivery frontier | First delivery and non-replay; explicit empty queue if observed |
| AI-08 / RETAIN | CLOCK | Eight ordered shared cloak records with raw time and positions | First actual selected slot/drift draw |
| AI-09 / RETAIN | VALUE | Qualified remembered player/segment and reactor belief context | First reached consumer before fresh visibility |
| AI-10 / RETAIN | IDENTITY | Danger projectile slot/generation and current actionable threat | First matching identity and dodge guard |
| AI-11 / RETAIN | ORDERED | Visit/retry/skip phase; pending robot action and mode | First reached or explicitly skipped AI visit |
| AI-12 / RETAIN | CLOCK | Boss active owner and cloak/teleport/gate/death clocks and flags | First relevant gate/fire/death threshold |
| AI-13 / DERIVE | DERIVED | Destination order, membership, radius and rule inputs | First selected destination and RNG consumer |
| AI-14 / RETAIN | EVENT | Pending boss death/handoff and consumed cues, credited kill/children | First handoff, death flash or cue exactly once |

### World

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| WALL-01 / RETAIN | IDENTITY | Wall/owner side IDs and current type/flags/damage/phase | First wall lookup and passage branch |
| WALL-02 / RETAIN | ORDERED | Active door list, paired parts and raw phase times | First obstruction/reversal/advance and ordering |
| WALL-03 / RETAIN | EVENT | Ordered trigger links, flags/timers; consumed versus pending activation | First subsequent trigger dispatch or rejection |
| WALL-04 / RETAIN | VALUE | Side identity with wall reference, primary/secondary texture and orientation | First actual side/bitmap consumer |
| WALL-05 / DERIVE | DERIVED | Fly/render/render-past masks at actual reached side and effective texture | First geometry/AI passage consumer, not inferred from draw |
| WALL-06 / RETAIN | EVENT | Blast timer, spawn frontier, side ID and prior produced events | First birth around 3/4 second and ordered end texture |
| WALL-07 / RETAIN | EVENT | One-shot effect owner/destination, current clip frame/time and pending completion | First busy-gate or terminal transition, no replay |
| WALL-08 / RETAIN | CLOCK | Logical environmental animation phase and persistent emitter state | First frame advance and next logical cue, not backend buffer |

### Factory

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| FAC-01 / RETAIN | IDENTITY | Matcen/station IDs in separate namespaces and rule masks | First actual linked station/descriptor resolution |
| FAC-02 / RETAIN | CLOCK | Station type, lives/enable, phase, timer and capacity | First due/disabled guard and attempt |
| FAC-03 / RETAIN | EVENT | Pending form/birth phase, installed morph control/movement context | First next morph or birth; save-through did not finish morph |
| FAC-04 / RETAIN | IDENTITY | Producer identity, admitted children, living/dead/manufactured count | First cap check and producer attribution |

### Reactor

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| RCT-01 / RETAIN | CLOCK | Destroyed flag, displayed seconds and raw countdown domain | First countdown update, not physical target existence |
| RCT-02 / RETAIN | ORDERED | Reactor link target list and current validity | First linked wall action in order |
| RCT-03 / RETAIN | IDENTITY | Qualified optional reactor/dead owner plus hit/seen/next-fire state | First reached target or relative-fire guard |
| RCT-04 / DERIVE | DERIVED | Gun positions/effective geometry from actual restored pose/resources | First reached fire query |
| RCT-05 / RETAIN | EVENT | Countdown source and phase, pending versus consumed actions/cues | First countdown effect or new exit/score action |

### Effects

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| FX-01 / RETAIN | EVENT | Delayed explosion owner/target, phase/timer and consumed state | First secondary birth/deletion, not replayed prior blast |
| FX-02 / RETAIN | IDENTITY | Carrier release state and live child/drop/debris identities | First release or pickup; no duplicate child |
| FX-04 / RETAIN | EVENT | Committed damage/impulses and pending effect obligations | First actual radial application versus remaining visual effect |
| FX-03 / GATE | GATE | Single-player versus optional multiplayer branch supported explicitly | Ordinary native experiment rejects unsupported networking |

### Observation

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| OBS-01 / RETAIN | ORDERED | Prior bounded ordered candidate list with logical IDs, epoch and provenance | First acquisition before new draw, reverse scan where applicable |
| OBS-02 / RETAIN | IDENTITY | Full drawn membership/stamp set and publication epoch independent of candidate order | First shot-warning eligibility; compare sets, not list truncation |
| OBS-03 / GATE | GATE | No live call frame or uncommitted recursive/physics scratch at supported boundary | Reject mid-call capture; nested observations use existing visibility-v1 scope |
| OBS-04 / RETAIN | IDENTITY | Explored segment set, stable side/segment namespace | First map visibility/publication, thumbnail cannot reveal new rooms |
| OBS-05 / DERIVE | DERIVED | Map edges, mesh/camera derivation inputs and resulting declared projection | First corresponding derived consumer; visual resources not logical oracle |
| OBS-07 / EXTERNAL | CONTROL | Backend handles/buffers external, no publication while rebuilding | No unintended observation/event during isolated creation |
| OBS-06 / EXTERNAL | CONTROL | Diagnostic scope and preview non-interference, no previous report replay | Before/after logical state independent of observer activation |

### Global

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| RNG-01 / RETAIN | ORDERED | Per-stream identity, raw state, ordered actual draws and consumer IDs | First next draw including presentation-coupled consumer in DOS |

### Feedback

| Group / policy | Mode | Required projection | First discriminating evidence |
| --- | --- | --- | --- |
| HUD-01 / RETAIN | VALUE | Homing distance raw value and qualified warning state | Next actual eligible warning, stored distance may reset |
| HUD-02 / RETAIN | CLOCK | Page/relative warning age and last logical emission | First threshold/cue, not backend sound playback |
| HUD-03 / CHOICE | CHOICE | Explicit message/popup preserve or neutral policy and actual score independent | Resolved policy and proof no gameplay consumer; otherwise incomplete |
| HUD-04 / CHOICE | CHOICE | Visual palette/flash and cloak pulse policy, any shared RNG consumer | No discarded gameplay RNG draw; resolved policy required |
| HUD-05 / CHOICE | CHOICE | Persistent logical emitters versus already consumed sound/event report | Explicit restoration/neutral policy; no duplicate cue |
