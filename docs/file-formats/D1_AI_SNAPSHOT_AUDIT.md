# D1 Registered: AI snapshot contract audit

[PR #278](https://github.com/ixylon88/DescentMaster-Revival/pull/278),
follow-up to [#277](D1_ROBOT_CREATION.md) and research issue
[#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
Scope: ordinary in-level DGSS v7, the explicitly selected matching
installation, historical single-player source at
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`,
editor baseline `2d672d1ed8c3469b9f8fb8b933874e0df7915f0a`.
No production C89 changes, no engine patch, no new write permission.

## 1. What exactly is persisted?

The following is the packed disk layout, not the host C ABI.
The [original writer and reader](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3771-L3815)
have the same order of 18 read/write calls:

| Offset relative to AI block | Bytes | Contents |
|---:|---:|---|
| 0 | 8 | Ai_initialized, Overall_agitation (two i32) |
| 8 | 64,400 | 350 local records, 184 bytes each |
| 64,408 | 40,000 | 2,500 path entries, 16 bytes each (segment i32, xyz fixes) |
| 104,408 | 128 | eight shared cloak records (time and xyz fixes) |
| 104,536 | 52 | nine boss times/intervals and four flags (13 i32) |
| 104,588 | 0 | end of AI block |

Each occupied CT_AI object's 30-byte ai_static begins at +158 in
its **separate** 264-byte object record. The local record is selected
by physical object slot, not robot type, signature or dense robot
ordinal. The cloak record belongs to a shared eight-slot table, not a
particular robot. Stations and robot-center descriptors are saved
elsewhere. Resource robot definitions and boss placement candidate
lists are not additional payloads in the AI block.

Neither the path allocation frontier nor last GC frame is in the
18 transfers. Likewise awareness events, render caches, random
stream history and ordinary next-frame scheduler context are not
made replay-complete by saving the AI arrays. The preceding level
initialization and later reads matter. Do not invent missing ownership,
RNG state or a historical installation hash. See
[observation boundary](D1_SAVE_OBSERVATION_BOUNDARY.md),
[restore clock](D1_RESTORE_TEMPORAL_STATE.md),
[object order](D1_RESTORED_OBJECT_ORDER.md),
[attachments](D1_RESTORED_ATTACHMENTS_AND_DEBRIS.md) and
[path lifecycle](D1_PATH_CURSOR_LIFECYCLE.md).

![Persisted bytes, external context and qualified validation](../research/figures/d1-ai-snapshot-boundary.svg)

## 2. Traceability: current implementation versus research

“Checked” means the current reader actually enforces the stated
predicate. It is not a promise that the original engine can never
subsequently enter a bad state. “Open” means it is not established by
that predicate; it does not mean every such snapshot is malformed.
The shape reader alone consumes the block without interpreting AI.
The stronger layers use the actual resource/geometry context.

| Contract and research | Checked today (reference, integrated or spatial layer) | Not implied / remaining work |
|---|---|---|
| [Observation and restore](D1_SAVE_OBSERVATION_BOUNDARY.md) | Object count, occupied versus unused slots, record union discriminators; stream consumes full fixed AI arrays. | Exact continuation, historical allocation frontier, cached render order, RNG or event queue reconstruction. |
| [State transitions](D1_ROBOT_STATE_TRANSITIONS.md), [movement modes](D1_ROBOT_MOVEMENT_MODES.md) | Active CT_AI behavior 0x80–0x85; physical gun 0–9; global current/goal 0–6; local mode 0–7 and awareness 0–4. Inactive object/local bytes ignored. | No equality between behavior, mode, current/goal, resource attack type, or initialization map. WANDER and FOLLOW_PATH_2 remain declared values; actual switch fallback and conditional accesses need their own contracts. |
| [Paths](D1_AI_PATH_GEOMETRY.md), [cursor lifecycle](D1_PATH_CURSOR_LIFECYCLE.md) | With non-sentinel start and nonzero length: start, span, relative cursor and signed direction ±1; referenced point segment IDs only. | Sentinel start −1 OR zero length accepted without cursor/direction check. No unique owner or allocation frontier inferred from pool bytes. Overlapping spans are not rejected by this reader; this is not proof that later GC handles overlap. |
| [Construction, doors and retries](D1_PATH_CONSTRUCTION.md) | Geometry layer checks each referenced successive point pair: equal segment or reciprocal neighboring segments; spatial layer checks location or exact all-owner portal witness. | Not a current-open-door reachability proof, shortest path proof or live BFS execution. The all-owner witness is a location exception, not an ownership proof. Conditional endpoint and door-side consumers remain open. |
| [Aiming](D1_ROBOT_AIM.md), [fire](D1_ROBOT_FIRE_CLOCK.md), [animation](D1_ROBOT_ANIMATION_STATES.md) | Physical gun/state bounds above; integrated robot identity, model/joint and resource graph checks. | Actual gun count is a different domain: ROBOT.C:169–193 maps a gun >= n_guns to zero. Do not equate physical slot and declared gun count. Joint completion, angular steps, clocks, aim and gun count transition arithmetic not collectively established. |
| [Awareness](D1_AWARENESS_EVENT_HISTORY.md), [cloak memory](D1_CLOAK_BELIEF_HISTORY.md) | Local awareness byte range; all eight cloak records consumed. | No per-robot cloak record, no requirement that remembered positions equal the player or belong to an individual robot's current segment. Clock delta and random drift arithmetic open; omitted event queue stays omitted. |
| [Rendered danger caches](D1_RENDERED_TARGET_AND_DANGER_CACHES.md), [relative movement](D1_ROBOT_RELATIVE_MOVEMENT.md) | Object/resource structure predicates, including physical danger-cache index in the shared object validator (correction below). | A saved cached slot may be stale despite valid type/signature checks later; next movement arithmetic and actual visit remain open. Render candidate list is not saved. |
| [Far jumps](D1_ROBOT_FAR_JUMPS.md) | Current active path span/cursor, point segments and spatial checks. | Next-visit probability depends on FrameTime, speed, scheduling and random draw; it is not an extra snapshot invariant. |
| [Brain and boss](D1_SPECIAL_AI.md) | Resource-defined CT_AI boss flags 0,1,2, reject unsupported flag; if an active resource boss exists and dying is nonzero, bounded GameTime−dying_start and dying_start+6Q (Q=65536), signed 32-bit. | No resource boss means historical boss tail values may be stale. Death rotation and cloak/gate/teleport time arithmetic and placement list generation remain open. |
| [Robot producers](D1_ROBOT_CREATION.md) | Integrated mask: declared/physical robot IDs, all 13 distinct super-boss gate types, recursive paging closure, morph clip/sound (also zero mask); geometry binds station/descriptor identities. Occupied CT_MORPH or RT_MORPH rejected; stale unused slots exempt. | Not phase/Timer/Disable_time/Capacity simulation, no creator-tag count equality, no requirement for nonempty mask, no saved morph-context reconstruction, no guarantee every future placement/allocation succeeds. |

Current code anchors (baseline): [dms_d1_ai.c](../../modern/core/dms_d1_ai.c)
`dms_d1_ai_object/local/point`, `dms_d1_ai_proof_count`;
[dms_d1_structure.c](../../modern/core/dms_d1_structure.c)
`objects`, station/descriptor checks, `boss_state`, `ai_state`;
[dms_d1_resources.c](../../modern/core/dms_d1_resources.c)
`dms_d1_resource_robot_set`;
[dms_d1_object.c](../../modern/core/dms_d1_object.c);
[dms_d1_geometry.c](../../modern/core/dms_d1_geometry.c);
[dms_d1_validation.c](../../modern/core/dms_d1_validation.c).
The integrated API must not be conflated with the resource-only or
reference-only API. In particular, adjacency is not known to the
reference-only reader. Location diagnostics can hold a structurally
accepted candidate; availability/identity and timing remain independent.

## 3. Historical defect inventory: KI-01–18

The names and classifications retain their meanings from the
[chronological research journal](../research/DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md).
This table separates file-level validation from source-level defects.

| Findings | Current snapshot implication |
|---|---|
| KI-01 enum-domain mismatch | Valid behavior/mode ranges do not correct the runtime handler. No new file reject. |
| KI-02 invalid cursor; KI-03 read before validation | Nonempty active spans/cursors are checked at rest, mitigating that subset only. Later transitions and pathless consumers not proven. |
| KI-04 stale pre-clamp distance | Runtime intermediate, not a stored equality. |
| KI-05 station endpoint read | Open conditional consumer: pathless sentinel can pass the current reader. |
| KI-06 lost allocation frontier / GC history | Historical persistence omission, not corrupt bytes; no fabricated frontier. |
| KI-07 cloak-bit test; KI-08 signed shifts | Original logic/portability defects, not evidence that a valid saved flag is corrupt. |
| KI-09 random threshold domain | Per-visit probability and FPS, not snapshot legality. |
| KI-10 BFS empty queue; KI-11 missing wall sentinel (EDITOR); KI-12 depth overwrites goal | Future construction behavior; KI-11 scope explicitly editor-only, no inferred retail crash. |
| KI-13 duplicate boss origin; KI-14 capacity; KI-15 placement mismatch | Runtime list construction / placement, not persisted list content. |
| KI-16 signed matcen tag; KI-17 station namespace; KI-18 phantom robot counter | Exact source-level defects; do not infer invalidity from count/tag mismatch alone. |

See Win64 [#156](https://github.com/ixylon88/Descent-Win64/issues/156)
and [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
for the already tracked source/port comparison and frame/visit timing.
The audit does not assert that the port exhibits these defects.

## 4. Remaining prerequisites, in proposed dependency order

1. **Bound active consumers before arithmetic.** At
   [AI.C:1618–1666](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1618-L1666)
   the danger slot is used before the type/signature condition.
   **Correction in [PR #279](D1_AI_CONSUMER_REFERENCES.md):** the
   narrow AI helper does not check the signed slot at object +186,
   but the shared object helper already enforces sentinel −1 or the
   physical array domain 0–349. Do not demand a matching signature
   or saved high-water prefix. This is now exhaustively tested;
   no duplicate check is needed.
   At [AI.C:3362–3382](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3362-L3382),
   reached OPEN_DOOR uses GOALSIDE (+164), a signed byte, as a side
   index (0–5) when computing a center. The stored mode alone does
   not prove reachability: earlier branches may return or rewrite it.
   Do not check every stale side byte or infer release identity
   from a debug assertion. Revisit KI-05's station FOLLOW_PATH
   endpoint with the same reached-branch discipline. Treat nonproved
   cases as open rather than globally invalid. Other segment fields
   need actual-consumer analysis, not universal target equality.
   PR #279 adds conditional saved-mode diagnostics for the two
   consumers, but deliberately no new rejection rule.
2. **Bound arithmetic in its real phase.** Nine i32 local times at
   local +8..+40 mix relative clocks and absolute timestamps.
   In [AI.C:2778–2783](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2778-L2783)
   the fire and processing counters have different guards and directions.
   At [AI.C:1836–1842](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1836-L1842)
   cloak drift uses GameTime minus the shared slot time and a factor
   of eight. Overall_agitation is restored as i32 and shifted in
   AI.C:1024; ordinary initialization/cap 100 does not establish a
   bound for arbitrary restored arithmetic. Qualify actual signed
   intermediates, frame and visit bounds, boss and producer clocks
   independently. No blanket nonnegative-timer rule. PR #280 proves
   the guarded local steps and models shared age and agitation in
   [reached phases](D1_AI_TIME_ARITHMETIC.md); remaining clocks and
   branch qualification are still open. PR #281 adds the
   [awareness, perception and fire-producer phases](D1_AI_AWARENESS_TIMESTAMPS.md)
   without new structural rejection or candidate acceptance.
3. **Finish integration.** Reassess the existing independent spatial,
   resource identity, controller and timing holds together. Validate
   source, independent byte intent and staged output in a held
   installation context before activation/recovery. Run actual
   original load/play/save/reload on disposable positive specimens,
   with separately selected matching original resources; test all
   supported platforms. The experimental candidate API always
   initializes both pending bits (identity and semantics). It does
   not provide a production success state.

These are priorities, not new rejections or a promise to model every
possible future frame. The historical analysis phase is substantially
consolidated; qualification for editor writing remains unfinished.

## 5. Executed regression

`modern/tools/verify_d1_ai_snapshot_audit.py --source SOURCE --replay`
builds the existing C89 validator and unit tests independently, verifies
source hashes, exercises synthetic snapshots through reference-only,
integrated location and candidate APIs, and invokes the 18 preceding
source/model probes without copying historical code into this repo.
See the [tool guide](../../modern/tools/README.md#d1-ai-snapshot-contract-audit).

With GCC 14.2.0, Python 3.12.16: 15,686 C89 assertions/checks across
structure, native scope, AI, objects, PIG, resources and position
policy (all zero failures); 21 cross-layer cases (13 incomplete,
8 rejected), three resource-only factory masks; 37 existing portal,
boss, index and morph-state synthetic cases; 18 replayed probes.
All inspected synthetic inputs are byte-identical after validation.
The negative adjacency case passes reference-only inspection but
fails with geometry; the successful candidates preserve both pending
bits. The factory cases deliberately do not claim a matching RDL
descriptor. Source fragments and bounded models are not a build or
execution of the original engine; expected isolated historical probe
diagnostics are explained in their respective reports. No private save,
original asset, genuine gameplay, Win/DOS runtime or port test here.
