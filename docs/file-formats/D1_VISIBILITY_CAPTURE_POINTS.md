# D1 runtime visibility comparisons: concrete capture points

Refs #54, [PR #288](https://github.com/ixylon88/DescentMaster-Revival/pull/288),
[PR #289](https://github.com/ixylon88/DescentMaster-Revival/pull/289).
This is a source-qualified measurement plan, **not an implemented tracer**.
It extends the [observation-v1 contract](D1_VISIBILITY_OBSERVATIONS.md),
[AI/FVI geometry](D1_AI_FVI_VISIBILITY_CONTRACT.md) and
[restored context](D1_RESTORED_VISIBILITY_CONTEXT.md).
No runtime observation, new gameplay fix or native-save change is implied.

Follow-up: [first implemented Win64 caller observer and executed synthetic engine case](D1_VISIBILITY_CALLER_OBSERVER.md). This earlier plan remains the reference for the unimplemented inner FVI and DOS capture sites.

## Reference contexts and alignment

- DOS: [Registered D1 source](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN),
  revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
- Win64: [dev source](https://github.com/ixylon88/Descent-Win64/tree/4aeaec9d1e4cc07ff8a14881414dd2e1468e0a88/src),
  revision `4aeaec9d1e4cc07ff8a14881414dd2e1468e0a88`.
- Explicitly record build profile (including debug/release), rule profile,
  mission/resource manifest digest, difficulty, input schedule, starting
  state, render policy, diagnostic configuration and external case/anchor
  plan. Start single-player, uncloaked, no special modes or demo playback.
  Reuse identical inputs and compare uninterrupted vs restored within each
  implementation before cross-engine comparisons. Do not equate frames.

| ID | DOS source | Win64 source | What to record at the actual boundary |
|---|---|---|---|
| T0 | GAME.C:3969–3997, 4012–4047 | core/flight_simulation.cpp:184–206, 245–257, 292–314, 348–360 | External step, native raw clock before/after update, actual FrameTime, render/input flags, early return, actual order of reached phases. |
| T1 | OBJECT.C:1901–1952, 2034–2062 | core/d1_robot_contact.cpp:220–275 | Object update order, live identity/slot, control/guard state, body pose before local AI, and pose published to subsequent queries. |
| R0 | RENDER.C:827–839, 1763, 2010–2016; LASER.C:565–595 | core/flight_simulation.cpp:197–206; core/d1_homing.cpp:102–127 | Render-list reset/append and native render counter in DOS; consumed ordered render list at Win64 launch scan, with source/candidate identity. Record whether a new list was actually published; Win64 list producer hook still to be qualified in implementation. |
| D0 | GAME.C:4012–4023, FVI.C:1151–1169 | core/d1_doors.cpp:253–298; core/d1_doorway.cpp:21–38 | Before/after door dispatch: active identity, directional side, phase, timer and relevant flags; at use record the actual doorway decision, not a predicted saved mask. |
| A0 | AI.C:2703–2778, 2990–3010, 3388 | core/d1_robot_ai.cpp:243–339, 383–389 | Reached local AI, skip/death/morph/interval guards; state/mode, urgency, prior visibility and native timing. A skip needs the actual guard that executed. |
| A1 | AI.C:1829–1905, 993–1016 | core/d1_robot_ai.cpp:395–409; core/d1_collision.cpp:550–557 | First computation or memo reuse, muzzle candidate, actual origin and segment after fallback, physical and believed target, direction estimate, query radius and object-check policy. Win64 muzzle sweep is a separate call. |
| A2 | AI.C:1016–1036, 1854–1905 | core/d1_collision.cpp:524–535; core/d1_robot_ai.cpp:130–136, 405–416 | Actual result, accepted target test, dot/threshold only if evaluated, visibility label, previous visibility and immediately selected state changes. |
| H0 | LASER.C:534–600, 611–669, 827 | core/d1_homing.cpp:102–127 | Launch render-list scan vs full scan; candidate ordering, type/eligibility, cloak/dot/distance gates, whether sight called, winning launch goal. |
| H1 | LASER.C:458–484, 510–527, 681–729, 948–965 | core/d1_homing.cpp:96–100, 129–172; core/d1_collision.cpp:517–522 | Stored goal vs local retained/reacquired choice; actual native fourth-frame/tick gate and chosen guidance target. Do not write the local choice into the launch field. |

DOS rendering can precede `calc_frame_time`, then `ReadControls`,
`GameTime += FrameTime`, walls/triggers and a mixed object-slot walk.
Win64 has a fixed simulation tick (raw 1092/1093 increments at 60 Hz)
and separate robot, reactor, projectile and materializer phases; early
exits may finish a tick without later phases. The native Win64 widened
clock is not DOS's signed 32-bit GameTime. In v1, export an actual value
only if representable; otherwise null plus separate diagnostic context.
Never truncate or wrap for comparison. DOS render FrameCount and Win64
homing `frame_` are not interchangeable. Preserve raw native counters
in the implementation-specific record; leave a v1 field null if there
is no observation of the corresponding clock. Step/anchor identifiers
come from the agreed plan, not from either clock or a global call ordinal.

The DOS `compute_vis_and_vec` memo flag suppresses a second calculation:
a reused label is not a second FVI. Observe the existing flag branch and
link the reuse to the first calculation; do not emit a fake reached FVI.
The fallback in AI.C changes the ray origin after computing direction;
Win64 computes direction from its chosen origin after sight, with muzzle
sweep and cloak handling of its own. Record the estimate and actual ray
endpoint independently rather than replacing one with the other.

Win64 actually builds the contacts in d1_robot_contact.cpp:234–263:
pilot (index 0), other melee bodies only for melee AI, reactor and live
nonhostile shots for sight; restores the hull list for movement. Contact
index is not a DOS object slot or permanent identity. Capture association
while constructing the list, as well as native contact order and fields.
Do not invent signatures or dereference a stale candidate just for logging.
DOS uses linked segment object lists and the reached filter chain.
Special boss sight (Win64 d1_robot_ai.cpp:367–373), reactor sight
(d1_collision.cpp:537–548), muzzle checks (550–557) and the separate
point ray `TraceSight` (504–515) must not be aligned to routine AI sight.

## Inside a reached FVI

All recursive observations share one external call anchor and local
producer call ID. The first and retry passes, depth, entered segment and
entry segment are separately labeled; use a monotonically appended event
sequence within that call, not a sorted set. The recursive exploration
list and returned path are different data structures.

| ID | DOS FVI.C | Win64 core/d1_collision.cpp | Capture |
|---|---|---|---|
| F0 | 881–918 | 573–581 | Actual query and already-evaluated start membership; bad-start/invalid branch vs first pass. Do not read untouched output fields. |
| F1 | 1022–1110 | 386–409 | Segment entry, candidate order, reached eligibility checks and effective radius, reached contact and nearest-candidate selection. |
| F2 | 1148–1187 | 410–431 | Face/side and actual gate after intersection, child, visit decision/limit. DOS raw WID only where evaluated; port uses Child, Transparent or Allows (scene/projectile_walls.cpp:196–205). Null for absent raw mask. Do not reconstruct a WID mask from boolean passage. |
| F3 | 1187–1249, 1275–1310 | 433–466 | Local candidate result, nearest selection/rejection, returned field writes and optional path-prefix provenance, no comparison of uninitialized fields. |
| F4 | 918–945 | 582–619 | First-pass type/point/segment, membership recovery, actual radius-zero retry reason with reused visit state, retry result and which fields were retained/replaced. |
| F5 | 947–957, 990–1001 | 620–632 | Final returned result with per-field lineage; path count and known initialized prefix only if requested. Invalid in Win64 may also mean exhaustion or failed membership, not necessarily DOS BAD_P0. |
| F6 | AI.C:1016–1036; LASER.C:473–484 | 517–535 and respective callers | Which value the caller actually consumed and resultant decision; field availability is not field use. |

Robot sight: DOS radius F1_0/4 with FQ_TRANSWALL | FQ_CHECK_OBJS; accepts
HIT_NONE or HIT_OBJECT for the player slot. It copies Hit_pos/Hit_seg,
but immediate visibility decision reads type and (conditionally) object,
then compares the original dot strictly greater than the adjusted FOV.
Win64 RobotSight also uses a quarter-unit sweep; active pilot contact
is required and object contact index 0 can be accepted. On the other hand
homing visibility only asks for radius 0x10 and no object contacts; DOS
accepts HIT_NONE only, Win64 ObjectVisible tests None. Homing launch
ranking may use a different origin from its sight ray. Retention uses
a time-dependent dot limit and reacquisition uses a different scan.
The render list does not prove a wall query has passed.

The observation-v1 result can carry known raw facts and their first/retry/
live origin, but not every field is meaningful for every hit kind. Unknown
values and unknown provenance remain null/unknown. For example, BAD_P0
does not write normal or requested path length in DOS. Global side/normal
metadata can be stale; track writes on the selected lineage without reading
unwritten memory. Never initialize engine output to make diagnostics easy.
Optional separate local capture metadata: caller branch outcomes, depth,
contact association, memo linkage, consumed-field mask, native clock outside
v1 range, returned-path prefix and loss reason. This metadata is a future
collector design, **not v1 added keys or a new guaranteed export format**.
Only write existing v1 keys to its strict comparator. Use unknown coverage
if an entire call was missed, prefix for a provably captured visit prefix.

## First four bounded observation runs (proposed, not executed)

Choose a locally available, legally held reference scene with one identified
robot, pilot and adjacent doorway; match resources, poses and rule profile
before promising an aligned call. Avoid injection or edits to historical
game assets. Use normal movement and shooting, bounded recording windows
and only independently validated starting saves where applicable.

| Case and preassigned anchor(s) | Stimulus / observed endpoint | Acceptance |
|---|---|---|
| A: `A.robot.sight.closed`, `A.robot.sight.open` | Same identified robot/pilot; natural opaque-door and open-door phases, at actual reached routine sight | Compare query start, direction, radius/contact context; wall gate and labels; if pose/gate differs, report it before comparing label. Never demand a door state at an unobserved call. |
| B: `B.robot.sight.guard`, `B.robot.sight.resume` | Naturally reached local-AI interval/skip gate then resumed update | Explicit skipped guard differs from missing data. Compare actual later call separately; memo reuse is not another call. |
| C: `C.bolt.launch.robot-A`, `C.bolt.retain.robot-A`, `C.bolt.reacquire.robot-B` | Single player homing launch, retained target, natural loss/reacquisition on reached gate | Trace native list order, per-candidate identity and eligibility, raw rank dot/origin, actual sight result, launch field vs local guidance. If planned candidate absent, unknown unless explicit guard observed. |
| D: `D.physics.path` | Ordinary player movement requesting a path, separate from AI/homing visibility | First/retry/enumeration vs returned initialized path; qualify FVI-07 under an independent path contract. Not an AI-sight observation-v1 record. |

One aligned query per predeclared candidate/phase occurrence; if multiple
rounds occur, assign distinct plan anchors before capture. Compare context
before values. A difference with independent unknowns remains a difference;
missing data is not evidence of equality. If engines diverge earlier,
retain the earliest mismatch instead of forcing equal poses or re-running a
query with fabricated input. Later feedback from a genuinely corrected
profile is a separate experiment, not silently compared as original.

## Observer non-interference acceptance (future implementation)

1. Read/copy only existing initialized scalar values at natural execution
   boundaries. Log branch outcome inside the branch, not by evaluating
   its expression twice. Never trigger extra FVI, containment, doorway/
   transparency/paging, RNG, AI update, render or target scans.
2. Use fixed preallocated bounded diagnostic storage (including recursion
   metadata), no heap allocation, console/disk I/O, timer reads or blocking
   within traced hot paths. Flush after a completed measured window; fail
   closed on full storage: mark loss/prefix out of band and stop recording,
   not the engine. Unrecorded calls are unknown, not skipped.
3. Compare same initial state and inputs with observer compiled out,
   compiled in but disabled, enabled and deliberately capacity-limited.
   Compare authoritative simulation state, existing RNG state/call counts,
   gameplay-relevant ordering, door state, object identities, clocks and
   actual branch path. Any divergence fails non-interference; a finite test
   does not establish mathematical equivalence for all executions.
4. DOS wall-clock frame measurement means even otherwise passive recording
   can change FrameTime and timing-dependent behavior. Quantify overhead
   and record natural raw steps with an explicit input/timestep replay
   experiment as a separate profile. No artificial FrameTime patch in the
   historical baseline, no claim of timing neutrality from source inspection.
5. Capture locally; export bounded, de-identified numeric observations only
   by deliberate action. Never commit original resources, saves, memory
   dumps or runtime screenshots containing private information.

## New source finding and existing audits

**FVI-07** — [DOS #49](https://github.com/ixylon88/Descent/issues/49),
[Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178).
DOS FVI.C:1177–1207 has a recursive hit-path copy condition based on the
unchanged visited-scan index, not its advancing copy index. If the
condition is false at entry, a valid child path can be omitted; if true,
only the destination limit stops the copy, not the logical child count.
The adjacent NONE-result path uses its advancing index. This is a
source-level logical-prefix defect, not proof of a physical array
overrun or runtime crash. The final trim cannot reconstruct the omitted
intermediate route. Win64 d1_collision.cpp:433–445 explicitly retains
the historical gate, but bounds each copy by actual child-vector length;
no uninitialized prefix read from that loop. A full corrected path rule
would require a separate compatibility decision. DOS fix target patch15a
in a separate PR. No production fix in this research step.

Pinned Win64 source also checks failed ClosestLines (FVI-03, 373–383),
selects the whole WallHit (FVI-04, 433–435), clears path on entry
(FVI-06, 573–581), and retains first-pass type with qualified retry
fields (FVI-05, 606–619); historical numerical contact arithmetic is
retained (FVI-01/02, 281–301). The retry constructs a fresh Search with
the old visit list and without an explicit melee argument; qualify actual
effective policy, not presumed equivalence. Doors explicitly retain
DW-01 inherited wait time and DW-04 skipped successor; active admission
has a capacity check. Linked-part behavior is not established by this
inspection. Tracked in [#182](https://github.com/ixylon88/Descent-Win64/issues/182).
These are source qualifications, not demonstrated runtime faults.

Runtime comparison [Win64 #97](https://github.com/ixylon88/Descent-Win64/issues/97)
and restoration [#177](https://github.com/ixylon88/Descent-Win64/issues/177)
remain distinct. Further work: implement a minimal actual caller-side
collector first; qualify render publication and clock mapping before
adding per-FVI recursion tracing; test a controlled ordinary single-player
case. The planned runs and non-interference acceptance are still open.

## Verification

See [tool instructions](../../modern/tools/README.md#d1-visibility-capture-points).
Local source check: 14 exact Git blobs, 84 source anchors (39 DOS, 45
Win64). Local synthetic checks: 10 capture-policy assertions and 49 v1
comparison/schema controls. Source hashes and bounded anchor ranges
are in the verifier. These checks do not build, instrument or run either
engine, verify runtime non-interference, or authorize native save edits.
