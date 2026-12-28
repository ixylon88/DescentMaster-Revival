# D1 persistence matrix — historical v7 / proposed Win64 logical continuation

Generated from [D1_PERSISTENCE_MATRIX.tsv](D1_PERSISTENCE_MATRIX.tsv) by
[verify_d1_persistence_matrix.py](../../modern/tools/verify_d1_persistence_matrix.py).
See [interpretation and limits](D1_PERSISTENCE_CONSOLIDATION.md) first.

**86 semantic state groups, 13 owners, 15 witness families.**
These are research groups, not a byte/member-complete state schema.
S/A sites are direct historical writer calls in STATE.C / AI.C; a packed record
is assigned once to a primary group and may have additional semantic rows.

## Context

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **CTX-01**: DGSS identifier and format version | recognized historical envelope | HEADER → READ | EXTERNAL / 0 | —; W01 | [Readme](README.md), [Read Scope](D1_READ_SCOPE.md); S613, S617 |
| **CTX-02**: Description and thumbnail (normal render or zero fill) | optional preview; no authority over gameplay | HEADER → READ | EXTERNAL / 5 | —; W02 | [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md); S620, S649, S654 |
| **CTX-03**: Mission name, signed current and next level and between-level flag | known mission and route; distinct historical between-level branch | RAW → OVERLAY | RETAIN / 0 | CTX-01; W01 | [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md), [Read Scope](D1_READ_SCOPE.md); S658, S661, S664, S665 |
| **CTX-04**: Loaded level geometry, vertex/side topology, resource identities, weapon/robot/model/bitmap definitions | verified exact effective inputs and rules; resource IDs in their own namespaces | BASE → CONSTRUCT | BASELINE / 0 | CTX-03; W01 | [Resource Context Profile](D1_RESOURCE_CONTEXT_PROFILE.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md); — |
| **CTX-05**: Difficulty, cheat enable, turbo mode and effective rule profile | saved rules validated before modern construction | RAW → OVERLAY | RETAIN / 0 | CTX-03; W01 | [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); S678, S681, S682 |
| **CTX-06**: Rapid fire, ugly robot flag/texture, physics cheat, Lunacy | v7 footer; mode-specific resource/profile interpretation | RAW → NORMALIZE | RETAIN / 0 | CTX-04, CTX-05; W01 | [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md), [Restore Temporal State](D1_RESTORE_TEMPORAL_STATE.md); S758, S759, S760, S761, S762 |
| **CTX-07**: State game ID | legacy metadata; not proof of object identity | RAW → OVERLAY | EXTERNAL / 5 | CTX-03; W01 | [Read Scope](D1_READ_SCOPE.md), [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md); S757 |
| **CTX-08**: Pilot callsign, unlocks, high scores, host preferences | pilot/external policy; saved callsign replaced on restore | MIXED → NORMALIZE | EXTERNAL / 5 | CTX-05; W01 | [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |

## Flight

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **TIME-01**: Raw GameTime and canonical level tick | clock domain and supported nonoverflowing range; no host elapsed time | RAW → OVERLAY | RETAIN / 1 | CTX-05; W03 | [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md), [Ai Time Arithmetic](D1_AI_TIME_ARITHMETIC.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); S668 |
| **TIME-02**: FrameTime, RealFrameTime, frame count, periodic dispatch phase | input-phase DOS capture, not completed tick; independent clocks matter | ABSENT → MIXED | RETAIN / 1 | TIME-01; W03 | [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md), [Dispatch Reachability](D1_DISPATCH_REACHABILITY.md); — |
| **TIME-03**: Port fixed-point time from authoritative completed tick | valid fixed 60 Hz rule; exact integer floor | ABSENT → NA | DERIVE / 4 | TIME-01, CTX-05; W03 | [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |
| **TIME-04**: Partial tick accumulator, logical input edges, pending drops, cruise and retained ramps | admitted capture boundary; menu open/close versus focus loss | ABSENT → MIXED | RETAIN / 1 | TIME-01; W03 | [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md), [Restore Temporal State](D1_RESTORE_TEMPORAL_STATE.md); — |
| **TIME-05**: Host timer, hardware input queues, callbacks and loading elapsed time | outside logical input admission; no replay of OS events | ABSENT → NORMALIZE | EXTERNAL / 5 | TIME-04; W03 | [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |

## Player

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **PLY-01**: Packed player envelope: energy, shields, weapon stock/flags, lives, score, hostage and level/campaign counters | active player; historical packed record, no claim every byte live | RAW → OVERLAY | RETAIN / 1 | CTX-03, TIME-01; W04 | [Read Scope](D1_READ_SCOPE.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); S671 |
| **PLY-02**: Selected primary and secondary weapon | valid selection and actual resources; selection not firing action | RAW → OVERLAY | RETAIN / 1 | PLY-01, CTX-04; W05 | [Restore Temporal State](D1_RESTORE_TEMPORAL_STATE.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); S674, S675 |
| **PLY-03**: Cloak and invulnerability flags, start timestamps, active expiry rules | active flag gates clock; exact equality boundary | RAW → OVERLAY | RETAIN / 1 | PLY-01, TIME-01; W04 | [Cloak Belief History](D1_CLOAK_BELIEF_HISTORY.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |
| **PLY-04**: Player object reference and signature, ship pose, segment, momentum and controls | object exists; player record refers to live player owner | RAW → OVERLAY | RETAIN / 3 | PLY-01, OBJ-02, OBJ-03; W04 | [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md); — |
| **PLY-05**: Consumed level pickups, carried keys, released drops, rescue count and timing | baseline placement versus dynamic birth identity; collected does not mean absent record only | MIXED → MIXED | RETAIN / 3 | PLY-01, OBJ-02; W04 | [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md), [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md); — |
| **PLY-06**: Already credited level/kill/rescue award versus future pending action | committed counters not evidence of an unconsumed action | MIXED → MIXED | RETAIN / 3 | PLY-01, OBJ-02; W04 | [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md), [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |
| **PLY-07**: Death, respawn, appearance and exit/briefing transition state | admit only explicitly supported phases; historical regular save restricts phase | MIXED → MIXED | GATE / 0 | CTX-03; W10 | [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md), [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md); — |

## Objects

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **OBJ-01**: Highest retained slot count and raw object records including holes | occupied type versus OBJ_NONE; pending deletion still occupied | RAW → OVERLAY | RETAIN / 1 | CTX-04; W06 | [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md), [Restored Object Order](D1_RESTORED_OBJECT_ORDER.md); S709, S710 |
| **OBJ-02**: Stable logical identity, slot/signature generation, birth and removal tombstones | live membership; old reference must not bind to new occupant | MIXED → MIXED | RETAIN / 2 | OBJ-01; W06 | [Restored Object Order](D1_RESTORED_OBJECT_ORDER.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md), [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md); — |
| **OBJ-03**: Active movement union, position, segment, orientation, velocity, angular state, collision flags and lifetime | typed MT/CT/RT; inactive bytes not authoritative | RAW → OVERLAY | RETAIN / 2 | OBJ-01, CTX-04; W06 | [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md), [Read Scope](D1_READ_SCOPE.md), [Restored Attachments And Debris](D1_RESTORED_ATTACHMENTS_AND_DEBRIS.md); — |
| **OBJ-04**: Slot visit order, allocator free-list order and next signature | occupied and free slots distinct; future allocations and visits affect outcomes | MIXED → REBUILD | RETAIN / 3 | OBJ-02; W06 | [Restored Object Order](D1_RESTORED_OBJECT_ORDER.md), [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md); — |
| **OBJ-05**: Segment object heads, next/prev order and equal-distance tie precedence | only live chain with valid segment; order can differ for same membership | MIXED → REBUILD | RETAIN / 3 | OBJ-02, OBJ-03; W06 | [Restored Object Order](D1_RESTORED_OBJECT_ORDER.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md); — |
| **OBJ-06**: Typed explosion attachment parent/child ordered chain, scheduled delete target | CT_EXPLOSION and attachment flag; delete target independent from attachment | RAW → OVERLAY | RETAIN / 3 | OBJ-02, OBJ-03; W07 | [Restored Attachments And Debris](D1_RESTORED_ATTACHMENTS_AND_DEBRIS.md), [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md); — |
| **OBJ-07**: Debris count and admission limit | count occupied debris including pending removal; limit can be external rule | MIXED → NORMALIZE | DERIVE / 4 | OBJ-01, OBJ-02, CTX-05; W07 | [Restored Attachments And Debris](D1_RESTORED_ATTACHMENTS_AND_DEBRIS.md), [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md); — |
| **OBJ-08**: Pending death / expiry flags and deferred sweep | occupied flagged versus already absent, immediate/next visit | RAW → OVERLAY | RETAIN / 3 | OBJ-02, OBJ-03; W07 | [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md), [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md); — |
| **OBJ-09**: Projected render model fields, current animation and alternate textures | active render selector, alt_textures normalized historically | RAW → NORMALIZE | RETAIN / 2 | OBJ-01, CTX-04; W07 | [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md), [Restored Attachments And Debris](D1_RESTORED_ATTACHMENTS_AND_DEBRIS.md); — |
| **OBJ-10**: Inactive union tails, free-slot residual bytes and padding | non-consumed only; never semantic when union/slot inactive | RAW → IGNORE | EXTERNAL / 5 | OBJ-01; W06 | [Read Scope](D1_READ_SCOPE.md), [Ai Snapshot Audit](D1_AI_SNAPSHOT_AUDIT.md); — |

## Weapons

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **WPN-01**: Primary and secondary dispatch deadlines, previous primary call, firing request counts | clock domain and pending status; DOS rearm not exact continuation | ABSENT → MIXED | RETAIN / 1 | TIME-01, PLY-02; W05 | [Restore Temporal State](D1_RESTORE_TEMPORAL_STATE.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |
| **WPN-02**: Flare cooldown, spread plane, alternating missile port | absent in v7; next shot may depend on outgoing history | ABSENT → AMBIENT | RETAIN / 1 | PLY-02, TIME-01; W05 | [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |
| **WPN-03**: Fusion accumulated charge, pending auto-release, damage/pulse/sound clock | active charge distinct from pending release, historical reset | ABSENT → NORMALIZE | RETAIN / 1 | WPN-01, PLY-01; W05 | [Restore Temporal State](D1_RESTORE_TEMPORAL_STATE.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |
| **WPN-04**: Projectile owner type/identity, target, creation time, lifetime, damage multiplier and kinematics | active weapon union; distinguish owner no longer alive from slot reuse | RAW → OVERLAY | RETAIN / 3 | OBJ-02, OBJ-03, CTX-04; W08 | [Restore Temporal State](D1_RESTORE_TEMPORAL_STATE.md), [Homing Launch And Wall Motion](D1_HOMING_LAUNCH_AND_WALL_MOTION.md), [Object Contact Impulses](D1_OBJECT_CONTACT_IMPULSES.md); — |
| **WPN-05**: Homing launch target, retained target, follow cadence and age | active guided projectile; initial target and later target may differ | MIXED → MIXED | RETAIN / 3 | WPN-04, TIME-01; W08 | [Homing Retention Window](D1_HOMING_RETENTION_WINDOW.md), [Rendered Target And Danger Caches](D1_RENDERED_TARGET_AND_DANGER_CACHES.md), [Smart Runtime Contracts](D1_SMART_RUNTIME_CONTRACTS.md); — |
| **WPN-06**: Proximity age, owner exclusion, persistent hit/damage history | projectile mode gates age and last-hit identity; history is not a new hit | RAW → OVERLAY | RETAIN / 3 | WPN-04; W08 | [Object Contact Impulses](D1_OBJECT_CONTACT_IMPULSES.md), [Homing Launch And Wall Motion](D1_HOMING_LAUNCH_AND_WALL_MOTION.md); — |
| **WPN-07**: Active bolt/impact slots, ordered Smart target selection, living child identities | created children versus still pending split; allocation order | MIXED → MIXED | RETAIN / 3 | WPN-04, OBJ-04; W08 | [Smart Runtime Contracts](D1_SMART_RUNTIME_CONTRACTS.md), [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md); — |
| **WPN-08**: Stuck projectile-wall relation and remaining lifetime | identity plus side/wall binding, not merely stationary position | ABSENT → NORMALIZE | RETAIN / 3 | WPN-04, WALL-01; W09 | [Wall Material Callbacks](D1_WALL_MATERIAL_CALLBACKS.md), [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); — |

## AI

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **AI-01**: Ai_initialized and Overall_agitation | global AI state; not inferred by summing awareness | RAW → OVERLAY | RETAIN / 1 | CTX-05; W11 | [Ai Snapshot Audit](D1_AI_SNAPSHOT_AUDIT.md), [Awareness Event History](D1_AWARENESS_EVENT_HISTORY.md); A3773, A3774 |
| **AI-02**: ai_static and ai_local owner envelope: behavior, mode, current/goal, timers, gun, movement and awareness | active CT_AI owner, physical array slots not all semantic | RAW → OVERLAY | RETAIN / 3 | OBJ-02, OBJ-03, AI-01; W11 | [Ai Snapshot Audit](D1_AI_SNAPSHOT_AUDIT.md), [Robot State Transitions](D1_ROBOT_STATE_TRANSITIONS.md), [Robot Fire Clock](D1_ROBOT_FIRE_CLOCK.md); A3775 |
| **AI-03**: Robot path pool and per-owner span, cursor, direction and mode | active nonempty span; sentinel/zero path separate; validated local indices | RAW → OVERLAY | RETAIN / 3 | AI-02, WALL-01; W11 | [Path Cursor Lifecycle](D1_PATH_CURSOR_LIFECYCLE.md), [Ai Snapshot Audit](D1_AI_SNAPSHOT_AUDIT.md); A3776 |
| **AI-04**: Path allocation frontier, GC epoch and future ownership | rebuild only with proved future allocation equivalence, not max index guess | ABSENT → NORMALIZE | RETAIN / 3 | AI-03; W11 | [Path Cursor Lifecycle](D1_PATH_CURSOR_LIFECYCLE.md), [Ai Snapshot Audit](D1_AI_SNAPSHOT_AUDIT.md); — |
| **AI-05**: Joint angles, goal/delta angles, gun state, recoil and completion | polyobject and active AI, model/joint resource bounds | RAW → OVERLAY | RETAIN / 3 | AI-02, OBJ-09; W11 | [Robot Animation States](D1_ROBOT_ANIMATION_STATES.md), [Robot Fire Clock](D1_ROBOT_FIRE_CLOCK.md); — |
| **AI-06**: Relative fire/awareness/process timers, absolute sight/sound times, prior visibility | clock meaning specific to consumer; do not convert every time to deadline | RAW → OVERLAY | RETAIN / 3 | AI-02, TIME-01; W11 | [Ai Time Arithmetic](D1_AI_TIME_ARITHMETIC.md), [Robot Fire Clock](D1_ROBOT_FIRE_CLOCK.md), [Awareness Event History](D1_AWARENESS_EVENT_HISTORY.md); — |
| **AI-07**: Ordered pending awareness events, count and delivery frontier | only undispatched events at admitted boundary; if queue proven empty omit | ABSENT → MIXED | RETAIN / 3 | AI-01, AI-02, WALL-01; W11 | [Awareness Event History](D1_AWARENESS_EVENT_HISTORY.md); — |
| **AI-08**: Eight shared cloak memory timestamps and positions | shared slot mapping, not one record per robot; valid clock and consumer | RAW → OVERLAY | RETAIN / 1 | TIME-01, AI-01; W11 | [Cloak Belief History](D1_CLOAK_BELIEF_HISTORY.md), [Ai Snapshot Audit](D1_AI_SNAPSHOT_AUDIT.md); A3777 |
| **AI-09**: Current believed player position/segment, chosen reactor belief and local perception context | consumer may use previous belief before new sight; per-owner assignment | MIXED → MIXED | RETAIN / 3 | AI-08, AI-02, PLY-04; W11 | [Cloak Belief History](D1_CLOAK_BELIEF_HISTORY.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md); — |
| **AI-10**: Saved danger projectile slot/signature and pending robot threat | match live generation/type; stale/absent vs valid threat distinct | RAW → OVERLAY | RETAIN / 3 | AI-02, WPN-04; W12 | [Rendered Target And Danger Caches](D1_RENDERED_TARGET_AND_DANGER_CACHES.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md); — |
| **AI-11**: Retry counts, skip/visit phase, movement mode and pending robot action | only values used after admission; mid-call locals not saveable | RAW → OVERLAY | RETAIN / 3 | AI-02, TIME-02; W11 | [Dispatch Reachability](D1_DISPATCH_REACHABILITY.md), [Ai Snapshot Audit](D1_AI_SNAPSHOT_AUDIT.md); — |
| **AI-12**: Boss cloak start/end, last teleport, teleport interval, cloak interval/duration, last gate, gate interval, dying start and four boss flags | only relevant active boss or death owner; zero/stale globals distinct | RAW → OVERLAY | RETAIN / 3 | AI-02, TIME-01; W13 | [Boss Clock Arithmetic](D1_BOSS_CLOCK_ARITHMETIC.md), [Ai Snapshot Audit](D1_AI_SNAPSHOT_AUDIT.md); A3778, A3779, A3780, A3781, A3782, A3783, A3784, A3785, A3786, A3787, A3788, A3789, A3790 |
| **AI-13**: Boss gate/teleport destination lists and membership, draw/order dependencies | constructed from exact geometry/radius/rules; future selection order observable | ABSENT → CONSTRUCT | DERIVE / 4 | AI-12, WALL-01, CTX-04; W13 | [Robot Creation](D1_ROBOT_CREATION.md), [Boss Clock Arithmetic](D1_BOSS_CLOCK_ARITHMETIC.md), [Ai Snapshot Audit](D1_AI_SNAPSHOT_AUDIT.md); — |
| **AI-14**: Boss death handoff, dying sound phase, already credited kill, reinforcement identities | active boss death versus completed reactor/score action | MIXED → MIXED | RETAIN / 3 | AI-12, PLY-06, OBJ-06; W13 | [Boss Clock Arithmetic](D1_BOSS_CLOCK_ARITHMETIC.md), [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md), [Robot Creation](D1_ROBOT_CREATION.md); — |

## World

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **WALL-01**: Wall array/count, type, flags, hitpoints, phase, key/clip, linked wall and owner side | valid typed wall and reciprocal referenced segment/side when required | RAW → OVERLAY | RETAIN / 1 | CTX-04; W09 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md); S714, S715 |
| **WALL-02**: Ordered active door records/count, paired parts and time | active opening/waiting/closing; each owner/part validated | RAW → OVERLAY | RETAIN / 3 | WALL-01, OBJ-05; W09 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md); S719, S720 |
| **WALL-03**: Trigger array/count, flags, value, ordered links and timer | active link count and segment/side domains; consumed action distinct | RAW → OVERLAY | RETAIN / 3 | WALL-01, WALL-02; W09 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); S723, S724 |
| **WALL-04**: Per-side wall index, primary and secondary texture/rotation | known side and ID, overlay orientation; not a unique phase timer | RAW → OVERLAY | RETAIN / 2 | WALL-01, CTX-04; W09 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md); S729, S730, S731 |
| **WALL-05**: Doorway fly/render/render-past and effective material permeability | actual restored side/texture/bitmap flags and current wall phase | ABSENT → REBUILD | DERIVE / 4 | WALL-01, WALL-02, WALL-04; W09 | [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md), [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); — |
| **WALL-06**: Active blastable-wall timers, cumulative spawn progress and side identities | pending blast animation distinct from already passable wall | ABSENT → NORMALIZE | RETAIN / 3 | WALL-01, WALL-04, OBJ-02; W09 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); — |
| **WALL-07**: Active eclip/one-shot effect owner, target side/overlay, frame/time and destination | pending transition, existing destination owner, busy shared clip | ABSENT → MIXED | RETAIN / 3 | WALL-04, TIME-01; W09 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); — |
| **WALL-08**: Looping environmental animation phase and logical sound emitters | derive only when clock/owner/phase and future cue preserved | ABSENT → MIXED | RETAIN / 3 | WALL-04, TIME-01; W09 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); — |

## Factory

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **FAC-01**: Robot center descriptors and count, robot masks, station links | valid linked matcen/station domains | RAW → OVERLAY | RETAIN / 1 | CTX-04, CTX-05; W14 | [Robot Creation](D1_ROBOT_CREATION.md), [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); S738, S739 |
| **FAC-02**: Station array/count, lives, enable, phase, elapsed time, disable time, capacity | fuel/repair/robot center type and appropriate fields | RAW → OVERLAY | RETAIN / 1 | CTX-04, FAC-01; W14 | [Robot Creation](D1_ROBOT_CREATION.md), [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); S741, S742 |
| **FAC-03**: Pending formation/birth, installed morph context, original control/movement state | active morph; DOS save may finish it in live game | MIXED → NORMALIZE | RETAIN / 3 | FAC-02, OBJ-03; W14 | [Robot Creation](D1_ROBOT_CREATION.md), [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md), [Single Player Transition Contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md); — |
| **FAC-04**: Already produced robot identities, creator ownership, manufactured/living/dead counts, production limit | creator domain and actual admitted birth; count not simply all robots | MIXED → MIXED | RETAIN / 3 | FAC-01, FAC-02, OBJ-02, PLY-06; W14 | [Robot Creation](D1_ROBOT_CREATION.md), [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); — |

## Reactor

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **RCT-01**: Destroyed world flag and displayed seconds remaining | countdown active not equivalent to physical reactor exists | RAW → OVERLAY | RETAIN / 1 | TIME-01; W10 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); S736, S737 |
| **RCT-02**: ControlCenterTriggers linked actions/targets | physical count and valid link targets; assign before first event | RAW → OVERLAY | RETAIN / 2 | WALL-01, CTX-04; W10 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); S740 |
| **RCT-03**: Been-hit, seen-player, next-fire relative time, present flag and dead object slot | relative signed timer; optional dead target requires identity | RAW → OVERLAY | RETAIN / 3 | OBJ-02, RCT-01, TIME-01; W10 | [Restore Temporal State](D1_RESTORE_TEMPORAL_STATE.md), [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); S745, S746, S747, S748, S749 |
| **RCT-04**: Gun positions, static reactor definition and current derived geometry | rebind actual level resources; live pose may alter geometry | BASE → CONSTRUCT | DERIVE / 4 | RCT-03, OBJ-03, CTX-04; W10 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md); — |
| **RCT-05**: Countdown phase, source, remaining impulses, already toggled walls and announcement status | physical reactor versus boss handoff; avoid repeated action | MIXED → MIXED | RETAIN / 3 | RCT-01, RCT-02, AI-14; W10 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md), [Boss Clock Arithmetic](D1_BOSS_CLOCK_ARITHMETIC.md); — |

## Effects

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **FX-01**: Delayed explosion timer, delete/explode target and secondary fireball phase | typed owner; live target, despawn or already consumed action | RAW → OVERLAY | RETAIN / 3 | OBJ-06, OBJ-08, WPN-04; W07 | [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md), [Restored Attachments And Debris](D1_RESTORED_ATTACHMENTS_AND_DEBRIS.md); — |
| **FX-02**: Drop release phase, carrier contents, spawned items and debris | already released differs from pending; each new owner once | MIXED → MIXED | RETAIN / 3 | FX-01, PLY-05, OBJ-02; W07 | [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md), [Smart Runtime Contracts](D1_SMART_RUNTIME_CONTRACTS.md); — |
| **FX-04**: Radial damage and impulses already committed versus pending explosion action | completed hit has modified surviving bodies; retained fireball is not a request to hit again | MIXED → MIXED | RETAIN / 3 | FX-01, OBJ-03, PLY-06; W07 | [Delayed Effect Lifecycle](D1_DELAYED_EFFECT_LIFECYCLE.md), [Smart Runtime Contracts](D1_SMART_RUNTIME_CONTRACTS.md); — |
| **FX-03**: Multiplayer owner/respawn, network replacement and RNG synchronization | ordinary single-player only; no implicit network support | ABSENT → NA | GATE / 0 | CTX-03; W01 | [Multiplayer Drop Contracts](D1_MULTIPLAYER_DROP_CONTRACTS.md); — |

## Observation

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **OBS-01**: Prior ordered bounded rendered-object list (Homing acquisition) | logical observation with epoch, order, owner identity and renderer policy | ABSENT → AMBIENT | RETAIN / 3 | OBJ-02, WALL-04; W12 | [Rendered Target And Danger Caches](D1_RENDERED_TARGET_AND_DANGER_CACHES.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md); — |
| **OBS-02**: Full set of drawn robots / draw stamps and publication epoch | distinct from truncated candidate list; first tick may precede next draw | ABSENT → AMBIENT | RETAIN / 3 | OBJ-02, WALL-04; W12 | [Rendered Target And Danger Caches](D1_RENDERED_TARGET_AND_DANGER_CACHES.md), [Dispatch Reachability](D1_DISPATCH_REACHABILITY.md); — |
| **OBS-03**: FVI query/return locals, recursive candidate and ignore lists, collision response intermediates | only transient inside reached call; if consumer survives tick classify separately | ABSENT → IGNORE | GATE / 0 | CTX-05; W06 | [Ai Fvi Visibility Contract](D1_AI_FVI_VISIBILITY_CONTRACT.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md), [Dispatch Reachability](D1_DISPATCH_REACHABILITY.md); — |
| **OBS-04**: Automap visited array and explored rooms | count/segment domain and map discovery independent of thumbnail | RAW → OVERLAY | RETAIN / 1 | CTX-04; W12 | [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md), [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md); S755 |
| **OBS-05**: Map edges, meshes and camera matrices | rebuild render presentation from logical map/pose and declared view policy | ABSENT → REBUILD | DERIVE / 4 | OBS-04, OBJ-03, WALL-04; W12 | [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md), [Rendered Target And Danger Caches](D1_RENDERED_TARGET_AND_DANGER_CACHES.md); — |
| **OBS-07**: GPU handles, pixel buffers and platform presentation allocations | backend resource only; recreate without publishing gameplay observation | ABSENT → IGNORE | EXTERNAL / 5 | OBS-05; W12 | [Restored Visibility Context](D1_RESTORED_VISIBILITY_CONTEXT.md), [Rendered Target And Danger Caches](D1_RENDERED_TARGET_AND_DANGER_CACHES.md); — |
| **OBS-06**: Thumbnail renderer, diagnostics counters, last reported slot and observers | presentation/report only after consumers audited; no gameplay observation replacement | ABSENT → IGNORE | EXTERNAL / 5 | OBS-01, OBS-02, OBS-04; W02 | [Save Observation Boundary](D1_SAVE_OBSERVATION_BOUNDARY.md), [Rendered Target And Danger Caches](D1_RENDERED_TARGET_AND_DANGER_CACHES.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |

## Global

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **RNG-01**: Random stream states and consumption/order (AI, path, weapons, loot, factory, lava, countdown, effects) | shared DOS stream versus separate Win64 owner streams; seed insufficient | ABSENT → AMBIENT | RETAIN / 1 | CTX-05, TIME-01; W15 | [Smart Runtime Contracts](D1_SMART_RUNTIME_CONTRACTS.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md), [Multiplayer Drop Contracts](D1_MULTIPLAYER_DROP_CONTRACTS.md); — |

## Feedback

| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |
| --- | --- | --- | --- | --- | --- |
| **HUD-01**: Player homing distance and warning eligibility | stored derived value; reset at next reached object pass not always before use | RAW → MIXED | RETAIN / 3 | PLY-01, OBS-01, WPN-04; W05 | [Restore Temporal State](D1_RESTORE_TEMPORAL_STATE.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |
| **HUD-02**: Homing warning clock, page/bucket and relative age | active threat and cadence; distinguish previous emitted beep | ABSENT → AMBIENT | RETAIN / 3 | HUD-01, TIME-01; W05 | [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |
| **HUD-03**: HUD ring, message expiry, score popup value and timer | presentation policy explicit; true score independently owned | ABSENT → MIXED | CHOICE / 5 | PLY-01, TIME-01; W05 | [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md); — |
| **HUD-04**: Palette flash, fade phase and visual cloak pulse | presentation not automatically independent; DOS random coupling | ABSENT → MIXED | CHOICE / 5 | RNG-01, PLY-03; W15 | [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md), [Boss Clock Arithmetic](D1_BOSS_CLOCK_ARITHMETIC.md); — |
| **HUD-05**: Current logical loop/voice phase versus consumed sound/event and backend buffers | rebuild desired persistent emitters only; never replay consumed request | ABSENT → MIXED | CHOICE / 5 | WALL-08, AI-14, RCT-05; W10 | [World State Restore Contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md), [Player Restore Contracts](D1_PLAYER_RESTORE_CONTRACTS.md), [Boss Clock Arithmetic](D1_BOSS_CLOCK_ARITHMETIC.md); — |

## Deferred witness families

| ID | Controlled experiment | Acceptance focus |
| --- | --- | --- |
| W01 | Context / rule identity | Verify signed level, resource/rule identity and all old/saved difficulty and cheat-policy pairs; reject unsupported phase before candidate construction. No external pilot mutation on failure. |
| W02 | Non-interfering capture | Compare same menu interaction with and without capture, including active morph, prior render observations, automap and RNG. Preview cannot publish a gameplay observation. |
| W03 | Clock and input boundary | Compare completed ticks, partial accumulator policy, logical pending inputs and timed work, with pause/focus changes and no loading elapsed time; record raw DOS clocks separately. |
| W04 | Player / progression | Compare pickup and rescue before/after, protection equality/expiry, respawn survivor set, actual score and already credited events. |
| W05 | Weapons / feedback | Compare first primary/secondary/flare, Fusion held and canceled, alternating phases, energy accounting, warning and real score vs popup across cold/warm restores. |
| W06 | Identity, order and geometry | Exercise free holes, slot reuse, pending death, equal-distance ties, first movement and reconstructed chains; compare geometry/caller results only at reached phases. |
| W07 | Delayed effects and copies | Before/at/after release and deletion, compare live attachments, occupied debris including pending removal, admitted children, rewards and next impulse. Do not replay a committed blast. |
| W08 | Live projectiles | Compare owner after death, reused target, Homing launch versus retention, Proximity age equality, persistent contact, Smart draw/order and active impact slots. |
| W09 | Walls, triggers and effects | Compare active linked door order/reversal, obstruction, one-shot flag, stuck flare, monitor destination, blast timer at 3/4 s, side textures and first passage query. |
| W10 | Reactor / death / exit | Compare physical reactor and boss handoff, countdown, already emitted cues, pending transition and new ship; reject unsupported death/escape phases explicitly. |
| W11 | Robot AI | Compare local clocks, awareness delivery, eight shared cloak memories, path span/cursor/frontier, replan and next attempt, animation and first reached sight. |
| W12 | Published observations | Compare ordered bounded candidate list and full drawn set, stale generation, before-first-render launch, danger warning and explored rooms; vary rendering cadence separately. |
| W13 | Boss | Compare gate success/failure, teleport destination and order, cloak hit and firing clock, death cue and reactor handoff before/after boundary. |
| W14 | Factories | Compare in-progress morph, pending birth, creation and allocation failure, capacity, disable/lives, producer count and creator reference; capture must not finish morph. |
| W15 | Random streams | Compare each stream's state and next consumer, including short-frame palette draw and no-effect cases, without substituting a common seed. |

Every family remains open for complete engine continuation evidence, even where individual older source/model or runtime fixtures exist.
