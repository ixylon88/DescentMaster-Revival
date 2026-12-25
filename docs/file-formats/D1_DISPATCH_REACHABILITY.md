# Registered D1: state-dependent AI, visibility and render reachability

Research: [PR #285](https://github.com/ixylon88/DescentMaster-Revival/pull/285),
Refs #54. Historical source: [pinned revision](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1)
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. Registered, ordinary non-editor
game path unless qualified otherwise. All stages assume preceding calls
return normally, arithmetic is representable, and indicated consumer
references are valid. A saved snapshot is not a trace of those stages.

This contract supplements [the clock/vector boundaries](D1_GAME_TIME_VECTOR_BOUNDARIES.md),
[AI consumer references](D1_AI_CONSUMER_REFERENCES.md),
[boss clocks](D1_BOSS_CLOCK_ARITHMETIC.md), and
[shared cloak history](D1_CLOAK_BELIEF_HISTORY.md). It does not implement
the original engine, grant write eligibility, or establish that a synthetic
state can be reached in the released binary.

## 1. Independent dispatch clocks and passes

| Gate / phase | Reached operations and distinctions |
| --- | --- |
| GAME.C:3969–3995 | Optional game render precedes new frame duration and GameTime increment. Input, death and sound work are not modeled here. |
| GAME.C:3999–4004 | An already active endlevel sequence returns before ordinary objects and awareness. |
| GAME.C:4028–4046 | Demo playback performs its own frame; normal object movement and awareness are not on that branch. If movement starts endlevel, return before fuel centers and global awareness. Otherwise fuel centers precede global awareness. |
| OBJECT.C:2034–2069 | Delete marked objects before the ascending live-slot scan; active/non-dead is tested when the slot is visited, not once for the frame. The upper index may change during the scan. Newly allocated slots are not guaranteed a same-frame visit. DEMO_ONLY excludes this scan. |
| OBJECT.C:1918–2005 | Lifetime decrement (except immortal) before control; CT_MORPH calls morph, then falls through to CT_AI. Robot suspension returns after morph but before AI and later lifetime/death/movement checks. An internal return from do_ai_frame returns to the caller, not automatically past movement. Negative life is checked after control; then NONE/dead flags guard movement dispatch. |
| AI.C:3637–3649, 3732–3742 | Global event propagation is not a second local-AI iteration. The later CT_AI test and strictly stronger segment event qualify an awareness write. No local skip/suspension or dead-flag check is present here. Respect live slot, segment and local-state prerequisites independently. |

Example: a suspended morph can finish, becoming CT_AI for the later
awareness pass, without performing its local AI or reaching the movement
switch. A suspended CT_AI object may also receive global awareness. An AI
skip return does not suppress physics if other guards admit movement.

## 2. Local AI: consumers are reached in order

References below refer to MAIN/AI.C in the pinned revision.

- 2703–2725: the local memo flag starts clear; nonzero SKIP_AI_COUNT returns
  before the local clocks (and decrements the counter). Debug-only stops
  can also intervene.
- 2775–2814: compute slot/render phase reference, advance eligible clocks,
  update belief for an uncloaked pilot, evaluate distance, then select
  gun origin only for next_fire <= 0, distance < 200Q, nonzero guns and
  non-contact attack. Gun-origin calculation is not a successful visibility
  query; the two are separate obligations.
- 2818–2828: conditional agitation/path return precedes retry processing;
  2889–2894: non-multiplayer robot-maker segment follows a path with
  supplied visibility value 1 and returns, without this local FVI call.
  Awareness decay is later (2919–2933); conditional dead-player authority
  return follows (2936–2949). These returns need not preclude physics.
- Animation (2963–2981) and boss processing precede slicing. Ordinary boss
  processing temporarily quarters distance then multiplies it by four
  (2985–2994); use the resulting operand, not snapshot geometry.
  Registered super boss (2996–3015) reaches the visibility memo before
  evaluating slicing. Its cloak-specific arguments to boss gating may
  differ from the query; the query may mutate shared estimates or local
  sound/visibility state even if the rest of the visit is skipped.

### Time-slice predicate

Let Q=65536, D the actual distance operand at the gate, S the actual
post-clock time_since_processed, L the low-awareness predicate
`player_awareness_type < PA_WEAPON_ROBOT_COLLISION - 1`, and E the
station/FOLLOW_PATH/away-from-hide-segment conjunction at that point.
For ordinary non-debug-bypass execution the early return is:

`L && ((D > 250Q && S <= 2Q) || (!E && ((D > 150Q && S <= Q) || (D > 100Q && S <= Q/2))))`.

The distance inequalities are strict; elapsed inequalities inclusive.
The station exemption applies only to the lower two thresholds. The debug
Break_on_object bypass is separate. Only after passing this gate is S reset
from object-index phase and FrameTime (3023–3046). These operands can have
been altered earlier; no direct raw-save threshold is justified.

### Visibility memo inventory

There are exactly 17 direct compute_vis_and_vec sites in do_ai_frame at
this revision; a reached first call is fresh, later calls share the result
and vector/origin for that visit (1829–1903). A fresh query can precede
an early return, and success of the function requires its own reference
and arithmetic preconditions. Its internal writes include previous visibility
(non-cloaked) and time_player_seen (nonzero visibility); the cloak path
may alter shared history.

| Context | Sites | Conditions / precedence |
| --- | --- | --- |
| Super boss | 3001 | Before time slice; ordinary boss does not imply this call. |
| Brain | 3057, 3074 | Same segment: authority 97 before query. Other segment STILL: query before conditional authority 50. Non-STILL door/path paths need not query here and can return. |
| CHASE, RUN_FROM | 3097, 3181 | At mode entry, before later mode-specific authority gates. |
| FOLLOW_PATH | 3239, 3249 | Station endpoint read precedes first call (existing KI-05); authority fallback can call again. |
| HIDE | 3282, 3288 | Denied authority without fallback: no query; with fallback: query then return. Granted: separate query. |
| STILL | 3302 | Interior distance/difficulty or awareness gate; skipping this site is not skipping the tail. |
| OPEN_DOOR | none | Authority 62 denial can return without a mode query. |
| Common tail | 3388 | Unconditional if reached; first query if no earlier one. |
| Current-state handling | 3439, 3449, 3461, 3470, 3484, 3506 | Common tail already ran; no second fresh query. RECOVER subset uses slot XOR FrameCount. |

The checker labels ordered observed-site examples, not arbitrary
combinations as reachable. There is no assertion that the memo remains
physically current after position, orientation or belief mutations. The
gun selection, query, later consumers, and actual FVI result are distinct.

## 3. Render reachability is neither AI nor line of sight

| Source | Contract |
| --- | --- |
| RENDER.C:1677–1764 | Endlevel render also increments FrameCount, then returns. Ordinary render calls render_mine before increment; no one-to-one simulation tick identity. |
| RENDER.C:2010–2017, 809–872 | Normal mine rendering resets the rendered-object count. Candidate robot/player slot append occurs before self-link return and actual render_object dispatch. Capacity pressure truncates the retained prefix. A candidate is not proof of any visible pixel. |
| OBJECT.C:839–900 | Viewer returns and RT_NONE draws nothing. RT_POLYOBJ and RT_MORPH have distinct consumers. Robot polygon dispatch includes set_robot_location_info after drawing; no general dead-flag exclusion here. |
| OBJECT.C:737–762 | Location warning depends on the last fired laser and view-space gates, not a CT_AI or fresh FVI test. It writes slot/signature. |
| OBJECT.C:640–675, 532–593 | Texture override bypasses normal cloak branch; player flag and robot AI cloak have different domains. Boss resource flag selects cloak times. Pulse is a narrower phase. |
| STATE.C:593–710 | In-level save with allocated thumbnail canvas calls render_frame(0) before serializing GameTime and before finishing RT_MORPH objects. A save is a potential render-only producer, not a simulation tick. The between-levels and allocation-failure branches differ. |

At equal simulation time, a different number of render_frame invocations
can give a different low-two-bit slot XOR FrameCount phase (AI.C:2777,
3505). Counts 0/1/2 or a thumbnail call are diagnostic cases, not measured
FPS or a confirmed port bug. Homing has other FrameCount consumers
(LASER.C:681–734, 911–1026; see earlier homing contract). Track
[Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141);
do not conflate AI FVI with render candidates or rendered pixel coverage.

## 4. Conditional historical defects (not runtime observations)

| ID | Source contract and expected effect | Tracking |
| --- | --- | --- |
| KI-19 | AI.C:993–1035, 1854–1861: non-cloaked direction prepared before the outside-mine gun fallback changes the origin via the same pointer. The FVI origin and direction used for dot/FOV no longer have to agree. On an abstract axis with gun=2Q, center=0 and belief=Q, their directions have opposite signs. This does not establish a realizable mine, orientation, or qualifying intersection. | [DOS #33](https://github.com/ixylon88/Descent/issues/33), [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156#issuecomment-8072062355) |
| KI-20 | MORPH.C:152–168, 455–469, 544–564: absent non-demo context leads through an assert-only guard to a draw consumer. LIB/ERROR.H:93–101 and MISC/ERROR.C:119–125 show the release Assert is a no-op, not an actual runtime guard. Normal save finalization does not establish prior thumbnail safety. | [DOS #31](https://github.com/ixylon88/Descent/issues/31), [Win64 #176](https://github.com/ixylon88/Descent-Win64/issues/176) |
| KI-21 | MORPH.C:326–339 and OBJECT.C:1939–1950: missing context marks the object terminal but unsuspended control falls through to local AI before later death guard. No consequent AI malfunction demonstrated; valid morph fallthrough is intentional. | [DOS #32](https://github.com/ixylon88/Descent/issues/32), [Win64 #176](https://github.com/ixylon88/Descent-Win64/issues/176) |
| KI-22 | RENDER.C:886–900, 1158, 1837–1844; SEGMENT.H:150–151: debug alternative with window_check disabled can evaluate negative sentinel child in visited array before doorway filter. NDEBUG fixes the switch to 1; not a retail gameplay blocker. No actual runtime switch/reproduction established. | [DOS #30](https://github.com/ixylon88/Descent/issues/30), [Win64 #176](https://github.com/ixylon88/Descent-Win64/issues/176) |

Each DOS issue is a candidate for separate patch15a qualification, not a
fix to the historical/reference branches. Win64 items require the actual
port counterpart to be examined. No port behavior or crash has been measured.

## 5. Reproduction and limits

`python modern/tools/verify_d1_dispatch_reachability.py` exercises the
finite diagnostic cases (470 checks). Add `--source-files PATH` for exactly
the ten pinned blobs in the tool; this mode was run with detached source
copies matched to the historical Git tree. `--source PATH` additionally
checks Git HEAD and is provided for future full historical checkouts, not
run here. The source probe checks selected ordered anchors and enumerates
all 17 direct local memo sites. These checks do not compile, mutate or
execute historical source. Python 3.12.16; no game data required. The
model enumerates qualified operands and examples, not a complete control-flow
graph and not proof of all feasible paths. No full C89 regression rerun,
private save, DOS executable or Win64 runtime examination in this step.

Next: qualify the specific consumers' geometry, portal/segment FVI results,
effective origins, vector validity, and render-derived object identities
using explicit independently known runtime context before relating them
to serialized references. Preserve the separation of read-only diagnostics
from edit/write eligibility.
