# D1 Registered: awareness propagation, agitation and pending event history

Research for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
This is a read-only source/model increment, not a game simulation or a
new write gate. Scope: the published Registered source path at
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; packed DGSS v7 candidate
as established in [D1_REGISTERED_VALIDATION.md](D1_REGISTERED_VALIDATION.md).
The source witness checks both Git blobs and working file hashes.

## Source anchors

| Pinned source | Relevant lines |
|---|---|
| [AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3549-L3649) | 322 cap; 419–434 queue; 651–652, 696–723 initialization; 1021–1034 visibility; 1393 robot discharge; 2721–2724 early return; 2818–2825 agitation/path; 2919–2933 decay; 3388–3419 visibility and transition; 3549–3649 cloak, queue, propagation and delivery; 3732–3815 initialization/read/write |
| [AISTRUCT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L121-L125) | 121–125 event types; 228–248 local fields |
| [AI.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.H#L147) | 147 initial timer |
| [SEGMENT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SEGMENT.H#L117-L151) | Six sides, IS_CHILD uses nonnegative index |
| [COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L657-L682) | 657–682 player wall impact; 915–937 weapon wall; 1052–1057 player/robot; 1302–1317 weapon/robot |
| [GAME.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4034-L4084) | 2158–2168 random range; 3576 in-game restore; 3990–3997 controls/time/audio; 4034–4084 movement, global delivery, Fusion warmup |
| [GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1397-L1513) | Level init including AI; 1630–1674 StartLevel |
| [STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L890-L924) | 752 save AI; 771–809 restore entry; 890–924 level init; 1032–1036 restore AI |
| [LASER.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.H#L190), [OBJECT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L264), [FIX.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L99) | Vulcan ID 11, CT_AI 1, fixed-point unit Q=65536 |

## Discrete events, not acoustic simulation

The awareness queue holds at most 64 entries: a segment number, type
and absolute three-dimensional position copied from the supplied object.
The propagation routine reads **segment and type only**, not that
position, volume, sound playback, Euclidean distance or wall state.
The audio system is separate; these are symbolic AI inputs.

| Type | Designation | Example of reached producer |
|---:|---|---|
| 1 | Nearby robot fired | AI.C after robot weapon creation call |
| 2 | Weapon/wall collision | Local non-silent player weapon wall branch; sufficiently strong local player collision with wall |
| 3 | Player collision | Local player touches robot |
| 4 | Weapon/robot collision | Local player's weapon hits nonexploding robot (preceding guards apply); also Fusion warmup |

These are examples, not an exhaustive substitute for the producers'
guards. In particular type 4 is **not proof** of an actual robot
being struck. A warmup event is emitted from the player object in the
lower-charge Fusion sound branch. It occurs *after* global awareness
delivery in the normal game loop (GAME.C 4046, 4076). A subsequent
frame can therefore start with an event not yet delivered. Direct
robot-hit behavior and local visibility changes also occur independently
of this queue (COLLIDE.C 1056, 1313; AI.C 1792–1805, 1771–1773,
3388–3391).

## Four-hop max propagation

On a valid segment graph let d(s,v) be the shortest directed child-edge
distance, infinity if unreachable. For one event of type t in segment s:

    F(s,t,v) = t         if d(s,v) = 0
               min(t,3)  if 1 <= d(s,v) <= 4
               0         otherwise

For the admitted event set E, the field is the pointwise maximum of
F over E, with maximum of an empty set defined as zero.

Reason: the initial visit uses level 1; children are visited whenever
the current level is at most 4. Thus level 5 is written but cannot
recurse. Only type 4 loses one at the first edge; 1, 2 and 3 remain
unchanged. IS_CHILD checks nonnegativity; a closed door with a
nonnegative child does not block this algorithm. Other navigation,
visibility and sound routines may still respect that door.

The recursive implementation has no visited check. Maximum over all
bounded walks equals the shortest-distance formula, because a walk
cannot recover type 4 once diminished. In a cycle back to the source
the original type 4 remains the maximum. Repeated events do not
increase the per-segment value; for an already admitted multiset the
field is independent of order. Queue admission itself is not order
independent. For a graph with at most six children/segment, one
event has at most 1+6+36+216+1296=1555 visits, or 99520 for 64
events. The dense seven-node six-neighbor *abstract* graph attains
this counting bound; not a claim that such geometry is a valid RDL.

![Awareness levels and snapshot boundary](../research/figures/d1-awareness-history.svg)

## Admission and agitation are separate

For all reached types 2, 3 and 4, `ai_do_cloak_stuff` runs before
capacity and random filtering. It copies current player position and
GameTime into all eight cloak records and updates Believed_player_pos.
The comment refers to a cloaked player, but this call is not conditioned
on the cloak flag. Thus a dropped event can still refresh the
AI's last-known location.

If there is space, types 2 and 4 with supplied object ID 11 pass
only if the first 15-bit random draw r satisfies r <= 3276.
No object-type check is performed in this ID comparison.
Exactly 3277 of 32768 possible draws pass (10.0006% if uniform).
A full queue executes an assertion and does not append; **if execution
continues** the function returns success, so no filtering draw occurs
but the agitation draw still does. The model excludes assertion aborts.

On success the global agitation A can rise by one, then is capped at
100. For the valid nonnegative domain the reached draw u satisfies:

    floor(u * (t+4) / 32768) > 4
    iff u >= ceil(163840 / (t+4))

| t | Minimum draw | Successful draws / 32768 | Uniform-draw fraction |
|---:|---:|---:|---:|
| 1 | impossible (32768) | 0 | 0% |
| 2 | 27307 | 5461 | 16.6656% |
| 3 | 23406 | 9362 | 28.5706% |
| 4 | 20480 | 12288 | 37.5% |

These are counts over a single enumerated 15-bit draw, not measured
event frequencies or an assertion of independent random draws.
Type 1 can affect local awareness without increasing agitation.
The visible cone test (after required intersection result) widens by
A/128 in dot threshold, from `field_of_view` to
`field_of_view - 512*A` in raw Q16.16 units. The path creation
branch also depends on A, distance and random values (AI.C 2818–2825).
A is reset in init_robots_for_level and explicitly serialized.

## Local delivery, decay and transition

After object movement and station update, do_ai_frame_all builds the
field on the current topology and empties the queue. Every CT_AI slot
in the scanned object prefix receives its segment's field only if
it strictly exceeds the previous awareness type a. In that case
a becomes the new value and the timer T becomes 3Q. Equal or
smaller values do not refresh T. For example, (3,1 raw tick) receiving
3 stays (3,1); a reached decay with FrameTime=1 changes it to (2,2Q),
and a later type 3 promotes back to (3,3Q).

In a reached decay block with a>0, positive FrameTime f, bounded
arithmetic and no other AI changes:

    if T > f: (a,T) -> (a,T-f)
    otherwise: (a,T) -> (a-1,2Q)

The latter also covers T<=0. At most one level is lost per reached
call; overshoot is discarded. At a=0, the block sets GOAL_STATE
to rest instead of modifying T. SKIP_AI_COUNT and other early returns
can bypass this block, and later visibility/firing decisions can
alter the result. If type 4 reaches the transition lookup it is
consumed to type 3 and timer 3Q, after lookup with the original
type 4. This avoids repeating the strongest transition every frame.
Neither the timer nor the type alone determines the complete behavior.

## Restore boundary: same bytes, different event histories

In the candidate packed v7 AI block (not a fixed absolute offset):

| Field | Relative location |
|---|---:|
| Ai_initialized | +0, 4 bytes |
| Overall_agitation | +4, 4 bytes |
| Ai_local_info[i] | +8 + 184*i, 350 entries |
| player_awareness_type within local record | +0, byte |
| player_awareness_time within local record | +24, signed Q16.16 |
| Ai_cloak_info | +8 + 350*184 + 2500*16, eight 16-byte entries |

The local timer and type, global agitation and cloak snapshots
are saved. The pending queue count/records, computed field and
Believed_player_pos are not in the explicit AI writer/reader.
The source search finds only AI.C referencing these three queue/
field globals in MAIN. `Num_awareness_events` begins at zero
at process startup and is zeroed on processing; neither
`init_robots_for_level`, `init_ai_objects` nor
`ai_restore_state` resets it. STATE.C loads the level through
StartNewLevelSub, initializes AI and then reads the saved AI state.
Consequently missing queue state does **not** imply zero at every
restore:

- A fresh process with no intervening producers has an empty queue.
  A pending event from the original save instant cannot be recovered.
- In a running process, if the queue is nonempty at restore and no
  intervening processing consumes it, the old process queue survives
  this path. Its numeric segment IDs are interpreted with the restored
  level's topology at the next global delivery. A valid old index
  need not represent the same place in the restored level.
- A stale index outside the restored active range requires separate
  investigation: pae_aux does not validate it against
  Highest_segment_index. Do not infer a deterministic crash, or
  exercise invalid memory in this witness.

Example: saved robot in segment 0 has (a,T)=(1,Q), saved A=30.
Supply no new producers, no local change before the observation,
and either an empty queue or pending type 4 at segment 0.
The next global delivery yields (1,Q) versus (4,3Q) respectively,
without any difference in saved bytes. The field is rebuilt at
each global delivery, so it is not independently persistent history.
This is a conditional source-level counterexample to reconstructing
the exact successor from DGSS alone, not a reproduced in-game bug.

The current C89 local validation checks active awareness type 0..4
and mode 0..7, not a history-dependent timer value. The active
transition state is separately checked in the object record.
Existing read-only validation must not pretend to know the omitted
event queue or impose a single reconstructed timer/history.
No change to the validator, editor or port is proposed here.

## Reproduction and limits

PR [#264](https://github.com/ixylon88/DescentMaster-Revival/pull/264).
Use a separate checkout of the original source at the pinned revision
above. The exact blob IDs are embedded in
[verify_d1_awareness_history.py](../../modern/tools/verify_d1_awareness_history.py).
On Linux from the repository root (choose a writable temporary directory):

```sh
src=/path/to/pinned/descent-source
out=$(mktemp -d)
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined \
    -fPIC -shared modern/core/dms_d1_ai.c -o "$out/ai.so"
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=undefined \
    modern/tests/test_d1_ai.c modern/core/dms_d1_ai.c -o "$out/test_ai"
"$out/test_ai"
python3 modern/tools/verify_d1_awareness_history.py --source "$src" --ai-library "$out/ai.so"
# Python-only alternative (no C89 comparison):
python3 modern/tools/verify_d1_awareness_history.py --source "$src"
```

Local tools: Python 3.12.16 and GCC 14.2.0, strict C89 with UBSan.
Expected: 11 source files verified, 20,480 single-event cases across
all 1,024 simple undirected five-node graphs; 409,600 ordered event
pairs checked in both orders against shortest-hop oracle. Six-node
chain cutoff, sentinel sides and abstract dense six-degree visit bound.
131,072 agitation draw evaluations, 32,768 gate draws, 1,152
admission/cap cases, 800 local timer cases, identical-prefix/different
queue witnesses, 98 focused C89 local-record checks and 66 existing
C89 unit checks. No assets, real savegame, original game execution or
port test. Does not authorize writes. Future work: cloak-record
selection, temporal position drift and the derived global belief
used by the control center.
