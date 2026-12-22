# D1 Registered: robot state transitions and phase ordering

Research continuation of [#268](https://github.com/ixylon88/DescentMaster-Revival/pull/268) and [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54), in PR #269.
Scope: published Registered D1 source at
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. No original
assets or game execution required. Related contracts:
[awareness history](D1_AWARENESS_EVENT_HISTORY.md),
[gun clocks](D1_ROBOT_FIRE_CLOCK.md),
[joint animation](D1_ROBOT_ANIMATION_STATES.md).

## The transition table is a partial controller, not an entire AI

The three axes are current awareness A (1–4), global current
state C, and global goal state G (each 0–6). Awareness 0 bypasses
the lookup. The table changes **G**, not the movement mode,
and not necessarily the actual joint pose. Source:
[AISTRUCT.H:121–125,159–175](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L121-L175),
[AI.C:480–534](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L480-L534).

| Value | State |
|---:|---|
| 0 | NONE |
| 1 | REST |
| 2 | SRCH (search) |
| 3 | LOCK |
| 4 | FLIN (flinch) |
| 5 | FIRE |
| 6 | RECO (recoil) |
| 7 | ERR (output sentinel, not a legal input index) |

All 196 cells were extracted from the source, independently
compared against the following ordered decision rules:

1. G=NONE: ERR, regardless of A or C.
2. A=4: FLIN for every remaining input.
3. C=FLIN: G=FLIN gives LOCK; otherwise A=3 gives FLIN;
   A=2 gives FLIN for FIRE/RECO, LOCK otherwise;
   A=1 and G=REST gives REST.
4. C=FIRE: A=1 and G in REST/SRCH/LOCK gives FIRE;
   A=2/3 and G=REST gives REST, G=FLIN gives LOCK.
5. C=RECO and G=RECO gives FIRE.
6. Otherwise G in REST/SRCH/LOCK gives LOCK; retain other goals.

![Four extracted transition matrices](../research/figures/d1-robot-state-table.svg)

| Awareness | ERR | REST | LOCK | FLIN | FIRE | RECO |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 7 | 1 | 18 | 6 | 11 | 6 |
| 2 | 7 | 1 | 22 | 7 | 7 | 5 |
| 3 | 7 | 1 | 19 | 10 | 7 | 5 |
| 4 | 7 | 0 | 0 | 42 | 0 | 0 |
| Sum | 28 | 3 | 59 | 65 | 25 | 16 |

These are cell counts, not gameplay probabilities. NONE and
SRCH are valid inputs but never raw outputs. SRCH can instead
be written by initialization, the later NONE dispatcher or
the chase mode random branch (AI.C:3124–3133, 3442–3448).
The first four current-state rows are identical across A=1–3.

## One reached visit: ordered state changes

Let Q=65536, F=FrameTime, T=awareness timer and N=next_fire;
all times are in raw signed 16.16 units where applicable.
This is the selected phase order, not a full implementation
of do_ai_frame. Early exits and intervening routines matter.

![Selected state updates and exits](../research/figures/d1-robot-state-order.svg)

- Initial skip counter: decrement and return before the fire
  clock and awareness aging. If G=FLIN and pre-tick N<0,
  G becomes FIRE; then decrement N by F only when N>−8Q.
  See [AI.C:2721–2730,2780–2785](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2721-L2785).
- Aging: if A was zero at entry to the aging block, set G=REST.
  Otherwise subtract F for T>0, and when expired (including
  T<=0 already), decrement A once and set T=2Q. A transition
  1→0 in this block does not simultaneously set G=REST.
  With A>=3, eligible behaviors are switched to chase
  (not STILL, FOLLOW_PATH, RUN_FROM or brain); this occurs
  before the later synthetic visibility promotion.
- When C=G=FLIN, set G=LOCK. At distance <100Q perform joint
  setup/animation; a completed gun-zero latch can copy G
  to C (zero guns do not execute that setup). At distance
  >=100Q copy G to C, mark nonanimating. Both boss classes
  separately replace existing FLIN labels with FIRE after
  this phase. This does not forbid a later FLIN goal.
  [AI.C:2920–3018](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2920-L3018).
- Ordinary distance time-slicing occurs **after** clock aging
  and animation. In normal execution, A>=3 bypasses it.
  For A<3, return when d>250Q and S<=2Q. Unless station
  behavior is returning on a FOLLOW_PATH mode to a different
  hide segment, also return when d>150Q and S<=Q, or d>100Q
  and S<=Q/2. S is time_since_processed at this phase; the
  debug-selected object can bypass slicing. The station
  exception does not bypass the 250Q condition. On passing,
  reset S to −((objnum & 3)*F)/2. Boss 1 temporarily divides
  and multiplies distance; do not assume the input to slicing
  preserves every original low bit.
  [AI.C:3023–3045](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3023-L3045).
- Mode/visibility routines may change labels and awareness
  (next section); reaching the tail is conditional.
- At the tail, V=2 and A=0 sets A=3, without setting T.
  If not animating, copy G to C again. If A>0 look up
  table[A−1][C][G]; A=4 is consumed to A=3 and T=3Q
  even if lookup returned ERR. Normalize ERR→REST and
  C=NONE→REST, then write G.
- G=FIRE sets the local goal of each actual gun, not the
  remainder group. If N<0 and G=FIRE, force C=FIRE without
  waiting for physical animation.
- If G!=FLIN and not brain, dispatch C: NONE and G=REST
  with forward dot>=Q/2 yields G=SRCH; REST and G=REST
  with N<=0 and nonzero visibility yields G=FIRE. These
  writes are **after** the gun-label update. SEARCH and
  LOCK may turn, FIRE invokes the firing dispatcher,
  RECO may turn when (objnum xor FrameCount)&3 is zero,
  FLIN has no action in this switch. Exact called routines
  and multiplayer authority exits are separate.
  [AI.C:3384–3533](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3384-L3533).

## Awareness is not a recorded collision history

The following local writes are independent of global event
propagation. V is supplied visibility class (0,1,2), and
D is the fixed-point forward dot product.

- In do_firing_stuff, V>=1 and (D>=7Q/8 or cloak), with
  G in NONE..LOCK, requests FIRE and sets (A,T)=(1,3Q) if
  A<=1. Even equal awareness 1 refreshes T, unlike global
  delivery, which requires higher awareness. Otherwise
  V>=1, D>=Q/2, G in NONE/REST/SRCH can request LOCK
  without changing T. A goal request is not a fired shot.
  [AI.C:1754–1789](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1754-L1789).
- In ordinary uncloaked visibility calculation, a transition
  from previous visibility other than 2 to V=2 can set both
  C and G to FIRE if either was REST (AI.C:1868–1870).
- RUN_FROM_OBJECT with nonzero visibility and A=0 assigns
  A=4 without setting T. Its goal selection prefers LOCK
  except when G=FLIN and C!=FLIN. Proximity mine placement
  is a separate branch; neither a hit nor a mine is needed
  for the awareness assignment.
  [AI.C:3182–3218](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3182-L3218).
- The reached tail's V=2 promotion from A=0 to A=3 also
  leaves T intact. The saved field comment at AISTRUCT.H:239
  saying a zero timer indicates no awareness does not hold
  generally: positive awareness with zero timer is reachable.

Explicit bounded witnesses (no full simulation):

| Starting phase/input | Observable selected result |
|---|---|
| Before age: A=4, C=G=LOCK, T=F=1092 | A→3 by aging, T=2Q, table gives LOCK |
| Same except T=F+1 | A=4 at lookup, FLIN, A→3 and T=3Q |
| Reached tail: A=T=0, V=2, C=G=LOCK | A=3, T=0, G=LOCK; next reached aging can make A=2, T=2Q |
| Visible fleeing mode promotes A=0 to 4, valid LOCK goal | Table gives FLIN then consumes A=4 to 3, T=3Q |
| Boss suppression, then reached A=4 with nonzero G | Later G=FLIN is possible; no proof of an actual flinch animation |
| Reached tail with C=G=NONE, A=4 | ERR normalizes to REST for both, A→3, T=3Q |
| REST dispatcher, A=0, V=1, N=0, C=G=REST | G=FIRE written after gun labels, which need not yet be FIRE |

## Save contract and validation

The current/goal labels occupy object record offsets +160/+161,
the local awareness byte +0 and timer +24, per-group goal
and achieved bytes +164/+174 in the existing Registered
layout. The source persists ai_local array data (AI.C:3771–3811)
as part of the save. Do not equate state labels with actual
angles, awareness codes with hit history, local gun labels with
the global goal or a timer sign with a state invariant.

**Static boundary discrepancy:** AI.C uses AIS_MAX=8 for
upper-bound assertions, but the table dimensions are seven
states each. Value 7 can pass those assertions and is not
a legal table index. The assertions also do not explicitly
lower-bound the signed byte indices. Normal ERR output is
normalized before storing it; this is not evidence that
ordinary valid gameplay writes invalid indices. The existing
C89 object validator rejects 7 and all higher raw byte values;
the active local awareness validator rejects values above 4.
No new validation restriction, edits, or engine changes.

Reproduction: [tool instructions](../../modern/tools/README.md#d1-robot-state-transition-table-and-phase-ordering).
Eight exact source blobs and working files checked; all 196
cells versus reduced rules; 52,920 reached-tail combinations
comparing the two lookup implementations; explicit ordered
witnesses, 810 time-slice and 1,260 local request boundaries.
Optional strict C89/UBSan cross-check is against the existing
validator: 65,536 state byte pairs and 512 active/inactive
awareness cases with unmodified input data. Synthetic local
models are not a differential run of the full historical AI,
pathfinding, FVI, animation, RNG or live game. No live save
or port has been exercised.
