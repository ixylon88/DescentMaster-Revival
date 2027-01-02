# Descent I/II file formats

Descriptions based on reproducible observations and source references, not redistributed game code.

- [Complete executable version banner inventory (D1/D2)](EXE_VERSION_INVENTORY.md)
- [Historical D1 reference formats, including Test Flight](D1_HISTORICAL_FORMATS.md)
- [Pilot files and save slots](PILOT_AND_SAVE_SLOTS.md)
- [Current independent editor compatibility](../../modern/README.md#supported-pilot-files-and-save-slots)
- [D1 recovery pair validation (read-only diagnostic)](D1_RECOVERY_VALIDATION.md)
- [D1 receipt-bound recovery validation (Win32 research)](D1_RECOVERY_BINDING.md)
- [D1 receipt-bound independent Save intent](D1_RECOVERY_SAVE_INTENT.md)
- [D1 receipt-bound independent Restore source](D1_RECOVERY_RESTORE_SOURCE.md)
- [D1 activation receipt schema 2: independent intent](D1_ACTIVATION_RECEIPT_V2.md)
- [D1 activation receipt schema 3: persistent resource evidence](D1_ACTIVATION_RECEIPT_V3.md)
- [D1 continuous native schema-3 Stage and receipt preparation](D1_ACTIVATION_PREPARE_V3.md)
- [D1 native schema-2 receipt preparation](D1_ACTIVATION_PREPARE_V2.md)
- [D1 continuous schema-2 Stage and receipt preparation](D1_CONTINUOUS_PREPARE_V2.md)
- [D1 continuous schema-2 forward activation](D1_ACTIVATION_ROTATE_V2.md)
- [D1 continuous schema-3 forward activation](D1_ACTIVATION_ROTATE_V3.md)
- [D1 schema-3 activation process interruption](D1_ACTIVATION_INTERRUPT_V3.md)
- [D1 schema-2 activation process interruption](D1_ACTIVATION_INTERRUPT_V2.md)
- [D1 native schema-2 receipt-bound recovery](D1_RECOVERY_RECEIPT_V2.md)
- [D1 native schema-3 receipt-bound read-only recovery](D1_RECOVERY_RECEIPT_V3.md)
- [D1 native schema-3 recovery confirmation](D1_RECOVERY_CONFIRM_V3.md)
- [D1 native schema-3 return from the rotation gap](D1_RECOVERY_RETURN_V3.md)
- [D1 native schema-3 terminal archive confirmation](D1_RECOVERY_ARCHIVE_V3.md)
- [D1 native schema-3 receipt-only archive execution](D1_RECOVERY_ARCHIVE_MOVE_V3.md)
- [D1 experimental Win32 directory ancestry observation](D1_DIRECTORY_ANCESTRY.md)
- [D1 schema-3 transaction directory ancestry](D1_DIRECTORY_ANCESTRY_V3.md)
- [D1 selected resource context and supported snapshot profile](D1_RESOURCE_CONTEXT_PROFILE.md)
- [D1 Lunacy and effective difficulty profile](D1_LUNACY_PROFILE.md)
- [D1 Ghosty, rapid fire and turbo snapshot profile](D1_PHYSICS_TIMING_PROFILE.md)
- [D1 shared reactor countdown station arithmetic](D1_REACTOR_COUNTDOWN_ARITHMETIC.md)
- [D1 countdown rotation-velocity arithmetic](D1_REACTOR_ROTATION_ARITHMETIC.md)
- [D1 ordinary player rotation integration](D1_PLAYER_ROTATION_INTEGRATION.md)
- [D1 cyclic banking and orientation multiplication](D1_PLAYER_BANKING_ORIENTATION.md)
- [D1 orientation normalization prerequisites](D1_PLAYER_ORIENTATION_NORMALIZATION.md)
- [D1 ordinary player linear integration and first destination](D1_PLAYER_LINEAR_INTEGRATION.md)
- [D1 first player FVI wall-mask prerequisites](D1_PLAYER_FIRST_FVI_MASKS.md)
- [D1 ordinary finite-radius face contacts](D1_PLAYER_ORDINARY_FACE_CONTACT.md)
- [D1 player starting-overlap face contacts](D1_PLAYER_SPECIAL_FACE_CONTACT.md)
- [D1 initial player object sphere contacts](D1_PLAYER_OBJECT_SPHERE_CONTACT.md)
- [D1 initial player weapon relation](D1_PLAYER_WEAPON_RELATION.md) — ordered parent/age prerequisite before sphere arithmetic.
- [D1 initial moving weapon sphere prerequisites](D1_WEAPON_MOVER_SPHERE_CONTACT.md) — ordered relation, velocity-preserving controller subset, bounded candidate scan.
- [D1 weapon controller speed and linear prerequisites](D1_WEAPON_SPEED_LINEAR_PROFILE.md) — resource cap before independent saved thrust/drag; exact maximum-frame destination.
- [D1 native schema-2 recovery confirmation](D1_RECOVERY_CONFIRM_V2.md)
- [D1 complete resource-content evidence for schema-2 offers](D1_RECOVERY_RESOURCE_EVIDENCE.md)
- [D1 native schema-2 terminal archive confirmation](D1_RECOVERY_ARCHIVE_V2.md)
- [D1 native schema-2 receipt-only archive execution](D1_RECOVERY_ARCHIVE_MOVE_V2.md)
- [D1 native schema-2 return from the rotation gap](D1_RECOVERY_RETURN_V2.md)
- [D1 robot state transitions and phase ordering](D1_ROBOT_STATE_TRANSITIONS.md) — awareness, goal/current labels, time slicing and boundary witnesses.
- [D1 robot behavior, movement modes and path boundary states](D1_ROBOT_MOVEMENT_MODES.md) — enum defect, path helper side effects and transient cursor reversal.
- [D1 path cursor and pool lifecycle](D1_PATH_CURSOR_LIFECYCLE.md) — omitted allocation frontier, read-before-clamp, endpoint asymmetry and snapshot limits.
- [D1 relative robot movement and evasion](D1_ROBOT_RELATIVE_MOVEMENT.md) — distance bands, world-axis rotations, soft speed reduction, cloak-bit defect and cadence.
- [D1 far-path jump probability and AI visit clock](D1_ROBOT_FAR_JUMPS.md) — probability-domain mismatch, exact draw counts, position helper and time-slice cadence.
- [D1 path construction, door policy and physics retries](D1_PATH_CONSTRUCTION.md) — BFS stop semantics, safety points, door eligibility and reached retry clock.
- [D1 Brain and boss special AI](D1_SPECIAL_AI.md) — dispatch, teleport candidates, cloak/death and gate timing, snapshot boundaries.
- [D1 robot creation and materialization centers](D1_ROBOT_CREATION.md) — boss gate retry, signed creator tags, center phases and cadence, morph lifecycle.
- [D1 AI snapshot contract audit](D1_AI_SNAPSHOT_AUDIT.md) — current checks, historical defects, incomplete candidates and remaining prerequisites.
- [D1 AI consumer references](D1_AI_CONSUMER_REFERENCES.md) — existing danger bounds and conditional door/station observations, distinct from reached dispatch.
- [D1 AI phase arithmetic](D1_AI_TIME_ARITHMETIC.md) — guarded local clocks, shared cloak age and consumer-specific agitation bounds; research-only.
- [D1 AI awareness and perception timestamps](D1_AI_AWARENESS_TIMESTAMPS.md) — relative decay, absolute sound/visibility clocks, chase age and portable burst resets; research-only.

- [D1 persistence consolidation](D1_PERSISTENCE_CONSOLIDATION.md) — historical v7 owners and restore versus proposed Win64 logical continuation; [matrix](D1_PERSISTENCE_MATRIX.md) and data-free verifier, not a save-schema or write-admission change.

- [D1 first continuation tick protocol](D1_CONTINUATION_PROTOCOL.md) — [projection and case index](D1_CONTINUATION_PROJECTIONS.md), independent data-free comparison and known dependency closure; no native save admission.

- [D1 native ordinary tick external witness](D1_NATIVE_TICK_OBSERVER.md) — actual portable Win64 core, geometry-free prefix controls through existing public interfaces, exact evidence pins and local compile instructions.

- [D1 native corridor external witness](D1_NATIVE_CORRIDOR_OBSERVER.md) — open portal traversal, end/side wall contact, report-bound/unbound comparisons and whole-tick committed velocity.

- [D1 native automatic door external witness](D1_NATIVE_DOOR_OBSERVER.md) — actual contact, paired permission, passage, carried timer, phase/cue separation and locked control; no restoration.

- [D1 native closing obstruction and reversal witness](D1_NATIVE_DOOR_OBSTRUCTION_OBSERVER.md) — pre-movement geometry, frozen elapsed/phase/cues, back-side contact and complementary elapsed time; separate cue-consumption control.

- [D1 native active-door order witness](D1_NATIVE_MULTI_DOOR_OBSERVER.md) — six equal-duration activation permutations, first/middle/tail retirement, projection equality followed by divergent stable identities and paired permission masks.

- [D1 native consumers of divergent door permissions](D1_NATIVE_DOOR_CONSUMER_OBSERVER.md) — actual bidirectional geometric queries, movement-induced closing obstruction versus collision-driven reopening, and next-tick feedback; no restoration.

- [D1 native scheduled AI sight observer](D1_NATIVE_AI_SIGHT_OBSERVER.md) — actual ordinary robot decision, retained perception and memory, matched near/far time-slicing controls and disabled AI control; no restore.

- [D1 native AI awareness urgency and object-slot scheduling](D1_NATIVE_AI_ALERT_SLOT_OBSERVER.md) — actual alert delivery, strong/weak time-gate bypass, expiry and local/adjacent Hit rearm distinction, eight sparse slots and matched door-order acquisition.
- [D1 native AI path creation, retention and reacquisition](D1_NATIVE_AI_PATH_OBSERVER.md) — actual path callbacks, unreachable goal fallback, isolated start, active versus retained route, Normal/Station reacquisition and cursor state.
- [D1 native AI firing, muzzle and KI-23](D1_NATIVE_AI_FIRE_OBSERVER.md) — actual shot callbacks, translated valid-origin sentinel defect, blocked muzzle versus sight, burst timing, birth-tick projectile and effects.
- [D1 native projectile contact observer](D1_NATIVE_PROJECTILE_CONTACT_OBSERVER.md) — actual player and wall contacts, persistence, impulse, strict expiry boundary and EXP-02 double dispatch.
- [D1 native radial recipient observer](D1_NATIVE_RADIAL_RECIPIENT_OBSERVER.md) — EXP-02 double damage/push, recipient type/distance/visibility filters, zero shields, delayed hull removal and clip-suppression controls.
- [D1 native pilot radial observer](D1_NATIVE_PILOT_RADIAL_OBSERVER.md) — EXP-02 applied to zero/negative shields, invulnerability expiry, palette, physical push and death-entry phase; DMG-01 dead feedback branch.
- [D1 native pilot death observer](D1_NATIVE_PILOT_DEATH_OBSERVER.md) — actual strict explosion threshold, ghost, ordered equipment drops, fragment motion, one-shot sound, life continuation and missing historical player-owned radial blast.
- [D1 native blast credit and capacity observer](D1_NATIVE_BLAST_CREDIT_OBSERVER.md) — revalidated player blast fix, distinct robot/player kill credit, last-life score crossing, logical allocation estimate and live visual FIFO; no shared DOS allocator or restore claim.
- [D1 native live continuation observer](D1_NATIVE_LIVE_CONTINUATION_OBSERVER.md) — actual fresh in-memory restore, active-door permutation and fractional-tick input counterfactuals, repeat restore and restricted admission; no file-format claim.
- [D1 native blast-wall continuation observer](D1_NATIVE_BLAST_WALL_CONTINUATION_OBSERVER.md) — independent live damaged/exploding-wall restore, held picture versus passage, ordered random consumers and pressure, effect age and cue consumption; no file-format claim.
- [D1 native attached-flare continuation observer](D1_NATIVE_FLARE_CONTINUATION_OBSERVER.md) — actual two-flare collision across a thin room, release boundary, slot-bound light, independent contact-flash expiry and natural slot handover; no file-format claim.
- [D1 native monitor transition continuation observer](D1_NATIVE_MONITOR_CONTINUATION_OBSERVER.md) — actual synthetic opaque contact on either face, identical intermediate picture with distinct oriented destinations, strict zero boundary, busy/reused clip, pending flash/cue and stopped/absolute loop reconstruction; no file-format claim.
- [D1 native reactor and countdown continuation observer](D1_NATIVE_REACTOR_CONTINUATION_OBSERVER.md) — actual hostile fire and player damage, strict zero shields, ordered doors, wreck attachment, fixed countdown clock and independent audio delivery cursor through whiteout; no file-format claim.
- [D1 native wall-trigger continuation observer](D1_NATIVE_WALL_TRIGGER_CONTINUATION_OBSERVER.md) — actual repeat crossing with cleared ON flags, paired and unpaired wall identity, minimal baseline-relative hidden flags, independent door passage and exact timer residue; no file-format claim.
- [D1 native factory, morph and object identity continuation observer](D1_NATIVE_FACTORY_CONTINUATION_OBSERVER.md) — actual flight-activated simultaneous generators, independent morph-point clock, append-order slot identity and grid/bolt pool reuse, explicit factory cue policy; no file-format claim.
- [D1 native factory quota, object budget and morph-context continuation observer](D1_NATIVE_FACTORY_LIMITS_OBSERVER.md) — staggered 6+10 stations, true 15-birth ceiling, five active morphs reused in the completion tick, independent grid expiry and timeout, adjacent 349/350 logical object occupancy and failed-allocation regression.
- [D1 native factory reactivation, occupancy and quota release](D1_NATIVE_FACTORY_LIFECYCLE_OBSERVER.md) — occupied open/sealed rooms, lethal-versus-zero shields, real projectile quota release, retained formation sentinel, three activation lives, historical COL-06 and two reached Win64 checkpoint defects.
- [D1 native generated-robot lifecycle observer](D1_NATIVE_GENERATED_ROBOT_OBSERVER.md) — separate 0.0.118-09 pin; actual damage and zero-shield boundary during morph, delayed death and independent breakup, ordered child/factory provenance and fresh continuation, boss gate competing for the last factory quota; boss checkpoint remains excluded.
- [D1 native random offspring and lineage observer](D1_NATIVE_OFFSPRING_OBSERVER.md) — independent 0.0.118-10 pin, 15-bit threshold and allocation-draw oracle, native zero/partial/full births, three successive descendants with fresh continuation, historical DROP-04 local AI owner defect structurally avoided by Win64.
- [D1 native boss gate and helper-lifetime observer](D1_NATIVE_BOSS_GATE_OBSERVER.md) — same 0.0.118-10 evidence pin, all five helper ceilings, strict retry clock, two real projectile death schedules, capacity/overlap refusals, origin-specific energy suppression and retained-slot budget audit; no boss checkpoint admission.
- [D1 native boss cloak, teleport, terminal death and continuation observer](D1_NATIVE_BOSS_LIFECYCLE_OBSERVER.md) — new 0.0.118-12 pin, simultaneous hit/jump/gate/shot, pre-jump player cloak range, dying helper creation, terminal gate order, alive non-gating boss restores and AUD-02 sound disposition; gate/death checkpoint stays excluded.
- [D1 native boss countdown, escape and level-owner boundary](D1_NATIVE_BOSS_EXIT_OBSERVER.md) — 0.0.118-13 gate restore, transient gate cue, surviving helpers, exact exit/whiteout race, independent escape controller, EL-01.
- [D1 native level settlement, hostage credit and pilot handoff](D1_NATIVE_LEVEL_SETTLEMENT_OBSERVER.md) — same 0.0.118-13 pin, actual hostage identity and feedback continuation, bonus and extra-life oracle, success/failure/last-life routes, handoff invariants and SCO-01 byte-limit audit.
- [D1 native ordinary death, respawn and retained mine](D1_NATIVE_RESPAWN_OBSERVER.md) — unchanged 0.0.118-13 pin, intact-reactor death, persistent pickup/factory/door state, repeated respawn and fresh continuation, retained projectile bug and proximity boundary.
- [D1 native respawn AI routes and boss contact clock](D1_NATIVE_RESPAWN_AI_OBSERVER.md) — independent 0.0.118-14 pin, retained RUN_FROM route and first resumed tick counterfactual, pending boss contact versus separate historical flag, local clock suspension and checkpoint continuation.
- [D1 native campaign statistics across death, secret and final failure](D1_NATIVE_CAMPAIGN_OBSERVER.md) — actual ScoreProgress owner, 10→−1→11, two ordinary deaths, exactly-once denominator/tick accounting, separate escape clock omission, three historical score/statistic range defects and native counter limits.
- [D1 native campaign restart, abort and high-score transaction](D1_NATIVE_CAMPAIGN_RESET_OBSERVER.md) — real abort and result pages, current-mine entry reset versus fresh campaign, fractional tick on cancel, final/GameOver confirmation, one-shot score save, nine preserved malformed originals, secondary/flare deadlines and four distinct historical defects.
- [D1 native save/load boundary, pilot progression and separate file transactions](D1_NATIVE_PROFILE_BOUNDARY_OBSERVER.md) — Win64 0.0.118-16 actual slot previews, monotonic profile entry, independent partial commits, stale/invalid file preservation, entry score and campaign ledger controls, seven historical storage defects; no native game-file admission.
- [D1 native later-mine continuation and final settlement](D1_NATIVE_CAMPAIGN_RESUME_OBSERVER.md) — merged 0.0.118-16 and separate #266 candidate pins; actual live checkpoint after a secret handoff, per-tick comparison, wrong entry score and omitted campaign ledger controls, independent escape ticks, exact-once final settlement, historical editor implications.
- [D1 historical runtime comparison priorities](D1_HISTORICAL_RUNTIME_PRIORITIES.md) — two independent retail and instrumented lanes, concrete later-mine save/reload and settlement case, qualification gates, mapped outstanding coverage and reproducible host-witness path preflight.
- [D1 retail DOS final-mine save/reload bonus pair](D1_RETAIL_BONUS_PAIR.md) — reported real Registered 1.5 run and independent private screenshot/save-prefix verification: same entry score, preserved prior count/time projections, exact but differing per-run skill and final bonuses; normal handoff remains open.
- [D1 retail DOS normal-mine handoff](D1_RETAIL_NORMAL_HANDOFF.md) — source-derived settlement-before-entry and campaign conservation, phase-aware clock projection, bounded two-branch verifier with synthetic controls; actual mine 2 → 3 retail pair independently checked in #353; first-tick and other cases remain open.

- [D1 retail DOS ordinary respawn (R2a)](D1_RETAIL_RESPAWN.md) — intact-reactor saved-state anchors, one-life debit, renewed ship, retained-mine/campaign projections and controlled two-branch procedure; actual quiet and collateral pairs, three supplementary runs, four retained-object witnesses and death-interval score/kill accounting checked in #355.

- [D1 actual DOS/4G boundary build and gameplay](D1_DOS_AI_BOUNDARY_WITNESS.md#6-first-actual-isolated-dos4g-build-and-gameplay-exports-pr-355) — I0 Watcom selector workaround, five target fixtures, two repeated complete actual I1 traces, reference alignment and non-interference still open.

- [D1 retail DOS successful handoff after respawn (R2b)](D1_RETAIL_POST_RESPAWN_HANDOFF.md) — byte-identical prior R2a anchor, independently verified ordinary mine 1 → 2 continuation, branch-specific settlement, retained lives and exact-once campaign denominators; secret and positive rescue cases open.

- [D1 retail DOS menu, pilot and score transactions (R3)](D1_RETAIL_PROFILE_TRANSACTIONS.md) — two separate real repetitions, 108 checkpoints, 1,404 file observations, restore-driven unlock, independent ranking and slot identity, and actual process-clock versus campaign reset.

- [D1 retail R4 environment continuation](D1_RETAIL_ENVIRONMENT.md) — actual stable key, paired door, grate and hostage save/reload and passage witnesses; destroyed wall with positive residual HPS.

- [D1 supplemental H/T retail hostage settlement](D1_RETAIL_HOSTAGE_SETTLEMENT.md) — actual key-retaining ordinary death, two hostage pickups, exact destroyed-reactor reload, positive campaign rescue credit and bounded final-shield settlement.

- [D1 I1 replay alignment](D1_I1_REPLAY_ALIGNMENT.md) — four additional real DOS/4G processes, four repeated selected traces (one byte-identical cross-series pair), later divergence, matched host route but unaligned native ticks, and unresolved intermediate-build provenance.

- [D1 controlled I1 timing and I2 restore](D1_CONTROLLED_CLOCKS_AND_RESTORE.md) — fixed virtual input schedule, module/selector and external-sampling-off controls, native clock divergence, actual pending laser reset and campaign score ledger, DGSS title suffix serialization defect (DOS #127 / Win64 #284).

- [D1 I3 external observations](D1_I3_EXTERNAL_OBSERVATIONS.md) — view publication, weapon-generation warning/velocity/damage contrast, paired contact impulse, allocated path/cursor, shared cloak estimates and exact moving-save cold/warm restore defect (DOS #128 / Win64 #288).

- [D1 I4 external lifecycles](D1_I4_EXTERNAL_LIFECYCLES.md) — five packages, automatic door DW-01 runtime confirmation, save-induced morph completion, delayed random item choice, boss clocks and reactor dual-clock continuation.

- [D1 I5 nested observations](D1_I5_NESTED_OBSERVATIONS.md) — actual nested sight and movement/trigger paths; runtime FVI-02, FVI-04 and FVI-07 omission; strict and lineage-qualified native comparisons.

- [D1 I6 boundary comparisons](D1_I6_BOUNDARY_COMPARISONS.md) — 118 routes, observed signed-clock failures and surviving relative phases, slot and quota invariants, resource aliases, sound delivery and process RNG continuity; independently reviewed private evidence and DIFF requirements.

- [D1 R/I runtime completion matrix](D1_RUNTIME_COMPLETION_MATRIX.md) — synthesis after #365: all 12 planned work packages and supplemental H/T, 34 evidence rows, nine historical defect crosswalks, 15 witness families, ten research backlog groups and project-specific acceptance gates. Not a blanket declaration of runtime parity or disk-save readiness.

- [D1 DOS 1.5a patch and release acceptance](D1_PATCH15A_ACCEPTANCE.md) — ten scoped patch cases (nine new candidate fixes and existing grate regression), five separate file-failure cases, the [121-ticket cutoff inventory](D1_PATCH15A_ISSUE_INVENTORY.tsv) and explicit release decisions; no patch execution.
- [D1 native logical-delta disk acceptance](D1_NATIVE_DIFF_ACCEPTANCE.md) — eleven staged gates, five independent disk trial lanes, fifteen first-consumer cases, independent editor and cost comparison; no new native schema or disk test execution.

- [D1 logical-delta group contract](D1_LOGICAL_DIFF_CONTRACT.md) — explicit initial-mine recipe (effective resources, rules and mine-entry pilot), separate campaign ledger, exact logical operations and omission rules, one authority per overlapping semantic owner; the [86-row classification](D1_LOGICAL_DIFF_CLASSIFICATION.md) ([TSV](D1_LOGICAL_DIFF_CLASSIFICATION.tsv)) joins nine primary storage classes to prior policies, current native sources and first discriminating consumers. Conditional derivations, non-admitted phases and member-level schema work remain open.

  - [Research addendum to PR #368 (German)](../research/appendices/D1_LOGICAL_DIFF_CLASSIFICATION.md) — basis, nine storage classes, consequences for the editor and next field-contract gate.
  - [Verifier reproduction guide](../../modern/tools/D1_LOGICAL_DIFF_CLASSIFICATION.md) — commands, observed results and scope limits.

- [D1 three-room logical field contract](D1_THREE_ROOM_FIELD_CONTRACT.md) — a narrow source-reviewed field contract for the existing synthetic flight A and a proposed separate pickup variant P, with explicit admission gates, member domains, independent identity spaces, ordered pool, private-state adapters and first disk acceptance lanes. [150-clause TSV](D1_THREE_ROOM_FIELDS.tsv) · [research addendum](../research/appendices/D1_THREE_ROOM_FIELD_CONTRACT.md) · [verifier guide](../../modern/tools/D1_THREE_ROOM_FIELD_CONTRACT.md). Not an implemented codec or general save/editor admission.

- [D1 three-room native field projection](D1_THREE_ROOM_NATIVE_PROJECTION.md) — actual isolated native A extraction (207 snapshots, 243,710 typed field rows), independent validation, 164 continuation comparisons and 41 abstract logical-delta reconstructions; [research addendum](../research/appendices/D1_THREE_ROOM_NATIVE_PROJECTION.md) · [reproduction guide](../../modern/tools/D1_THREE_ROOM_NATIVE_PROJECTION.md). No disk codec, pickup profile P or editor write admission.

- [D1 three-room P pickup projection](D1_THREE_ROOM_PICKUP_PROJECTION.md) — actual blue-key contact (red placement unchanged), 212 snapshots, 168 continuation comparisons, 42 independently reconstructed overlays and placement membership; paired A rerun byte-identical to #371, 207 A/P isolation checks. [Research addendum](../research/appendices/D1_THREE_ROOM_PICKUP_PROJECTION.md) · [reproduction guide](../../modern/tools/D1_THREE_ROOM_PICKUP_PROJECTION.md). No native restoration from overlay or editor write admission.

- [D1 three-room native reconstruction](D1_THREE_ROOM_NATIVE_RECONSTRUCTION.md) — 83 actual native loads from independently reconstructed logical authority, 1764 complete-state comparisons over all remaining phases, 166 independent immediate/endpoint readbacks and 29 transactional rejection tests. [Research addendum](../research/appendices/D1_THREE_ROOM_NATIVE_RECONSTRUCTION.md) · [reproduction guide](../../modern/tools/D1_THREE_ROOM_NATIVE_RECONSTRUCTION.md). No persistent disk codec or general editor/write admission.

- [D1 three-room research disk format r1](D1_THREE_ROOM_RESEARCH_DISK.md) — first versioned STORED ZIP/JSON logical-delta files with separate registered basis, bounded independent reader, staged activation and native A/P continuation. [Research addendum](../research/appendices/D1_THREE_ROOM_RESEARCH_DISK.md) · [reproduction guide](../../modern/tools/D1_THREE_ROOM_RESEARCH_DISK.md). Strictly research-only; not production Win64 or editor save admission.

- [D1 three-room independent codec interoperability](D1_THREE_ROOM_CODEC_INTEROP.md) — independent Python and Win64 C++ implementations, 83 exact archive pairs, 120 shared invalid files rejected, six differing legal states, actual native continuation from C++-generated data. [Research addendum](../research/appendices/D1_THREE_ROOM_CODEC_INTEROP.md) · [reproduction guide](../../modern/tools/D1_THREE_ROOM_CODEC_INTEROP.md). No production gameplay/editor admission.

- [D1 Registered stock-placement research fragment r1](D1_STOCK_PLACEMENT_RESEARCH.md) — independently resolved all 30 original mine identities, exact ordinal-to-slot binding, four persisted restricted placement fragments and rejection controls. [Research addendum to PR #376](../research/appendices/D1_STOCK_PLACEMENT_RESEARCH.md) · [reproduction guide](../../modern/tools/D1_STOCK_PLACEMENT_RESEARCH.md). No full original-mine save or native disk activation.

- [D1 Registered combined pilot and placement research r1](D1_STOCK_PILOT_PLACEMENT_RESEARCH.md) — independent 23-leaf pilot overlay on the verified entry recipe, four persisted combined projections, 43 rejection controls and strict whole-resource write policy. [German research addendum](../research/appendices/D1_STOCK_PILOT_PLACEMENT_RESEARCH.md) · [reproduction](../../modern/tools/D1_STOCK_PILOT_PLACEMENT_RESEARCH.md). No full native candidate, write admission or DOS provenance claim.

- [D1 Registered rescue, feedback, clock and ordinary robot-death research r1](D1_STOCK_OWNER_RESEARCH.md) — actual pinned native capture in mine 1 and a separate controlled synthetic ordinary robot death, 22 persisted partial owner projections, 20 native and 19 independent rejection controls. [German research addendum](../research/appendices/D1_STOCK_OWNER_RESEARCH.md) · [reproduction](../../modern/tools/D1_STOCK_OWNER_RESEARCH.md). Not full native disk activation or editor write admission.

- [D1 generated ordinary robot research r1](D1_GENERATED_ROBOT_RESEARCH.md) — five controlled synthetic native release lanes, independent draw-count model including the failed allocation, append identity and movement, 35 persisted partial projections, 9 native and 27 independent rejection controls. [German research addendum](../research/appendices/D1_GENERATED_ROBOT_RESEARCH.md) · [reproduction](../../modern/tools/D1_GENERATED_ROBOT_RESEARCH.md). No stock-mine battle, complete generated lifecycle, disk activation or editor admission.

- [D1 multigeneration ordinary robot identity ledger research r1](D1_ROBOT_LINEAGE_RESEARCH.md) — actual synthetic generated deaths and six-generation append chain reaching logical IDs 350/351 at a separately bounded live-object budget; blocked second birth consumes RNG without retry, 40 persisted projections, 8 native and 27 independent rejections. [German research addendum](../research/appendices/D1_ROBOT_LINEAGE_RESEARCH.md) · [reproduction](../../modern/tools/D1_ROBOT_LINEAGE_RESEARCH.md). No full generated AI, factory/gate, stock-mine battle, disk activation or editor admission.

- [D1 factory production and hierarchical morph research r1](D1_FACTORY_MORPH_RESEARCH.md) — station charge/lives/deadline, independent production and object budgets, factory RNG, immutable generated identities and hierarchical point state; 26 restricted fragments, 10 native and 108 observation-bound reader rejections. [German research addendum](../research/appendices/D1_FACTORY_MORPH_RESEARCH.md) · [reproduction](../../modern/tools/D1_FACTORY_MORPH_RESEARCH.md).

- [D1 boss gate clocks, reinforcements and shared identities research r1](D1_BOSS_GATE_RESEARCH.md) — strict interval/retry arithmetic, ordered RNG arrival, dying helpers and independent effect budget, gate vs factory birth tick and mixed source quota; 71 restricted persisted fragments, 11 native and 437 observation-bound reader rejections. [German research addendum](../research/appendices/D1_BOSS_GATE_RESEARCH.md) · [reproduction](../../modern/tools/D1_BOSS_GATE_RESEARCH.md).

- [D1 boss cycle, cloak and death-roll research r1](D1_BOSS_CYCLE_RESEARCH.md) — 4265 paired ticks, 93 restricted positive fragments, 10 native and 520 observation-bound reader rejections; six quarantined rolling-cloak audit pairs establish Win64 #320. [German research addendum](../research/appendices/D1_BOSS_CYCLE_RESEARCH.md) · [reproduction](../../modern/tools/D1_BOSS_CYCLE_RESEARCH.md).

- [D1 reactor, countdown and escape research r1](D1_REACTOR_ESCAPE_RESEARCH.md) — eight native lanes, 20,011 paired ticks, 231 restricted persisted fragments, 10 native and 1555 reader rejections; four controlled terminal crossings and three quarantined RNG audit records (Win64 #322). [German research addendum](../research/appendices/D1_REACTOR_ESCAPE_RESEARCH.md) · [reproduction](../../modern/tools/D1_REACTOR_ESCAPE_RESEARCH.md).

- [D1 death, rescue and campaign settlement research r1](D1_CAMPAIGN_SETTLEMENT_RESEARCH.md) — six ordinary outcomes, 2822 observed ticks, 42 restricted projections, six native invalid restore rejections, eleven dead/terminal refusals and 294 reader rejections; separately quarantined dying secret-exit audit TRG-04 ([DOS #130](https://github.com/ixylon88/Descent/issues/130), [Win64 #324](https://github.com/ixylon88/Descent-Win64/issues/324)). [German addendum](../research/appendices/D1_CAMPAIGN_SETTLEMENT_RESEARCH.md) · [reproduction](../../modern/tools/D1_CAMPAIGN_SETTLEMENT_RESEARCH.md).

- [D1 signed campaign chain and extra-life palette/weapon causality research r1](D1_CAMPAIGN_CHAIN_RESEARCH.md) — five connected chains, 19 visits, 2016 paired campaign steps and 120 isolated palette steps, 133 restricted fragments, 75 native and 1471 observation-bound rejections. Four structurally possible route aliases are separate; extra-life white combat flash changes the next weapon RNG/shot offset. [German addendum](../research/appendices/D1_CAMPAIGN_CHAIN_RESEARCH.md) · [reproduction](../../modern/tools/D1_CAMPAIGN_CHAIN_RESEARCH.md).

- [D1 integration matrix: all 86 semantic save groups](D1_INTEGRATION_MATRIX.md) — joins the unchanged historical/classification registers and exact Win64 owners with bounded continuation, A/P codec / restricted fragment evidence and next integration obligations. [TSV](D1_INTEGRATION_MATRIX.tsv) · [pinned sources](D1_INTEGRATION_EVIDENCE.json) · [German addendum](../research/appendices/D1_INTEGRATION_MATRIX.md) · [data-free verifier](../../modern/tools/D1_INTEGRATION_MATRIX.md). No product save or editor admission.

- [D1 independent C89 research-envelope check](D1_RESEARCH_ENVELOPE_C89.md) — streaming read-only ZIP, fixed manifest, CRC32, delta SHA-256 and exact registered basis; explicit ENVELOPE_ONLY result, not a save reader or permission. [German addendum](../research/appendices/D1_RESEARCH_ENVELOPE_C89.md) · [reproduction](../../modern/tools/D1_RESEARCH_ENVELOPE_C89.md).

- [D1 independent C89 typed logical-delta gate](D1_RESEARCH_DELTA_C89.md) — exact canonical JSON typed pairs, basis merge-join, ordered owner extents and limited phase relationships; 117 of 120 inherited negatives refused, three still deferred to candidate validation. [German addendum](../research/appendices/D1_RESEARCH_DELTA_C89.md) · [reproduction](../../modern/tools/D1_RESEARCH_DELTA_C89.md). FIELDS_ONLY, not save admission.

- [D1 independent C89 absolute candidate](D1_RESEARCH_CANDIDATE_C89.md) — checked disjoint merge from B and Δ; 166 exact retained authorities, all 120 inherited negatives refused, absolute domains and bounded geometry/identity/cue relations. [German addendum](../research/appendices/D1_RESEARCH_CANDIDATE_C89.md) · [reproduction](../../modern/tools/D1_RESEARCH_CANDIDATE_C89.md). CANDIDATE_ONLY, not a native save or editor admission.

- [D1 independent C89 field inspection and edit plan](D1_RESEARCH_EDIT_PLAN_C89.md) — immutable A/P authority inspection, exact field roles, deliberately allowlisted energy/shield plans and independent prospective validation without cloning the source. [German addendum](../research/appendices/D1_RESEARCH_EDIT_PLAN_C89.md) · [reproduction](../../modern/tools/D1_RESEARCH_EDIT_PLAN_C89.md). PLAN_ONLY, no serialization or editor/write admission.

- [D1 independent C89 canonical plan delta](D1_RESEARCH_ENCODE_C89.md) — authenticated merge against B, scalar omission on return to B and complete owner replacements; 166 exact inverse archives, independent Python and C89 complete readback. [German addendum](../research/appendices/D1_RESEARCH_ENCODE_C89.md) · [reproduction](../../modern/tools/D1_RESEARCH_ENCODE_C89.md). DELTA_ONLY, no C89 ZIP writer or editor/write admission.

- [D1 independent C89 canonical ZIP staging](D1_RESEARCH_STAGE_C89.md) — two-pass measured complete ZIP32 output, exact byte comparison to Python and fresh full C89 candidate comparison after closing and reopening actual staging. [German addendum](../research/appendices/D1_RESEARCH_STAGE_C89.md) · [reproduction](../../modern/tools/D1_RESEARCH_STAGE_C89.md). STAGED_ONLY / VERIFIED_STAGE, not file activation or write admission.

- [D1 native guarded research file preparation](D1_RESEARCH_FILE_PREPARATION.md) — a narrow three-binding scope over one controlled directory, exclusive creation, retained sealed stage, full planned-row readback and final source/namespace checks. REVIEWED is research only, not activation.
- [D1 research ZIP receipt](D1_RESEARCH_RECEIPT.md) — a separate fixed-width identity and independent Save/Restore intent contract, read-only recovery interpretation; no activation authorization. [Independent reproduction](../../modern/tools/D1_RESEARCH_REPRODUCTION.md).
- [Fresh held-stream research review](D1_RESEARCH_FRESH_REVIEW.md) — full-file fingerprints around independent Save plan or exact Restore copy validation; no file changes or activation.
- [Native research receipt recording](D1_RESEARCH_RECORD.md) — fresh held-stream semantic review, native identity and extent binding, exclusive durable-data flush and readback, repeated complete review before closing; RECORDED_ONLY, not activation.
- [Closed research receipt examination](D1_RESEARCH_REOPEN.md) — select original and stage by fresh identity and complete bytes, independently repeat the Save/Restore request, reconstruct the unchanged receipt, verify all bindings and classify a closed observation; no recovery execution.
- [Separate confirmation of a reconstructed transaction](D1_RESEARCH_CONFIRM.md) — one-shot process-local offer, independently fresh exact content/identity/absence/ancestry comparison and closed CONFIRMED_ONLY diagnostic, never recovery or write authorization.
- [Controlled one-step forward rotation](D1_RESEARCH_FORWARD.md) — fresh held action comparison, exactly one no-replace native rename, remapped independent semantic readback and closure; uncertain attempts require fresh reconstruction, never automatic retry or rollback.
- [Interrupted rotation and independent restart](D1_RESEARCH_RESTART.md) — external process termination at explicit action boundaries, fresh receipt reconstruction and separately authorized remaining experimental steps; no power-loss or mid-syscall durability claim.
- [Completed receipt retirement](D1_RESEARCH_ARCHIVE.md) — explicit same-directory active/archive pair, terminal proof, consumed separate offer and one no-replace receipt rename; no payload movement, backup cleanup or new transaction admission.
- [Read-only successor handover](D1_RESEARCH_SUCCESSOR.md) — a disjoint second-generation namespace, simultaneous predecessor/next-candidate validation with the shared exact slot and basis, and an independently derived prospective receipt; no new recording or write permission.
- [Prospective generation association](D1_RESEARCH_GENERATION.md) — a separate fixed-size D1GL edge with both canonical D1RX wires, exact predecessor archive binding, independent comparison, and no new native write gate.
