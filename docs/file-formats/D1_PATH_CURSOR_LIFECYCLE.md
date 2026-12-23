# D1 Registered: path cursor, pool frontier and restore lifecycle

Continuation of [movement modes](D1_ROBOT_MOVEMENT_MODES.md) and
[issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54), PR #271.
Pinned historical source `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
Read-only research; no new editor write permission or engine patch.

## Pool allocation and persistence

A path owns the half-open interval [s,s+L), where s=hide_index and
L=path_length. The cursor i=cur_path_index is relative; POINT_SEGS
capacity is 2500, not the current allocation frontier F. The
historical global Point_segs_free_ptr points at that frontier
([AI.C:352–353](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L352-L353)).
For a nonempty, valid allocated path, 0 <= s <= s+i < s+L <= F <= 2500.
The packed object offsets are +172, +174, +176 (signed 16-bit each);
direction is signed byte +162. Local movement mode is at +3.

The original AI section contains 8 bytes of header, 350*184 local
bytes, 2500*16 waypoint bytes, 8*16 cloak bytes and 13*4 boss/timing
bytes (104,588 bytes total). The pool is written in full, irrespective
of ownership. Neither F nor Last_frame_garbage_collected is written
or restored ([AI.C:3771–3815](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3771-L3815)).
The bound max(s+L) of valid live spans is only a minimum possible
historical frontier: obsolete allocations in the suffix cannot be
distinguished from unused/stale storage by examining point bytes.
No path has a valid owner simply because its contents look plausible.

In an ordinary in-level single-player restore, the level is initialized
before overwriting the objects and AI block:
[STATE.C:898–937,1033–1065](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L898-L937),
[AI.C:696–706](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L696-L706),
[GAMESEQ.C:1485–1506,1630–1664](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1485-L1506).
init_ai_objects sets F=0; StartLevel resets all paths. The subsequent
object and AI data reads restore the bytes but do not reconstruct F.
This is a historical persistence omission, not evidence that the file
itself is corrupt. It is not a replay-complete snapshot.

![Restored path pool and lost allocation frontier](../research/figures/d1-path-pool-restore.svg)

The follower tests s+L>F for positive L and calls ai_reset_all_paths.
That routine clears only hide_index and path_length on every CT_AI
object, then garbage-collects, making F=0. Direction, cursor, local
mode and the actual pool bytes remain. The short-path branch in the
follower then either requests a new flee path or puts the caller in
STILL and returns. If the restored frontier is still zero when a
positive-length path reaches this guard, the global reset occurs
before its cursor fetch. This can mask a previously invalid cursor,
but is not a guarantee of safe loading: new allocations can overwrite
restored entries, a compaction can change F, and some callers read
an endpoint before this guard. The guard checks the end of one span,
not its cursor or ownership.

The release garbage collector sorts nonempty CT_AI robot paths by
start, copies them toward the start of the pool, updates each start
and sets F to the sum of their lengths. It does not repair cursors,
directions or modes; it also leaves old bytes beyond F. This description
assumes disjoint valid spans, and excludes debug-only validation.
[AIPATH.C:847–870,1134–1251](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L1134-L1251).

## Read before clamp: two independent checks

[AIPATH.C:878–966](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L878-L966).
The follower reads the point and segment at s+i and computes its
distance before checking i. A physically in-bounds foreign entry
is not an owned point. An absolute index outside [0,2500) would
instead be an invalid C array access; do not execute that access
in the research harness. The fleeing branch also can inspect a
path suffix before the clamp (and can replan or return).
In the ordinary near, non-flee branch the cursor is clamped, then the
point is reloaded, but **not** the segment or the distance. The first
advance predicate still compares the old distance against the new
threshold 2*fixmul(speed,FrameTime)+2Q, Q=65536. The stale segment is
not itself used by the near-loop predicate.

![Cursor read before correction](../research/figures/d1-path-cursor-read.svg)

With s=10, L=4, i=4 (or i=-1), the raw read is at 14 (or 9),
the corrected read is at 13 (or 10). At zero speed the threshold
is 2Q. On a one-dimensional test axis, foreign distance Q and
owned endpoint distance 10Q produces a premature first advance;
foreign 10Q and owned Q suppresses an otherwise eligible advance.
These are fragment witnesses, not gameplay observations.

Beyond 200Q from the player (single-player only), the earlier far
branch can call move_object_to_goal using the raw point/segment
and returns without the clamp, even if it did not move. The call
is unconditional for distance <2Q; otherwise time/speed and RNG
decide. The source also changes HIDE mode to STILL at the end of
that branch. Probability calibration, full movement, collision
and FVI remain outside this investigation.

## Endpoint asymmetry

For ordinary nonstation paths of L>=2, the isolated far cursor
update uses j=i+d, d in {-1,+1}:

| j | Near advance / reached endpoint (ordinary patrol) | Far move |
|---|---|---|
| j<0 | Try opposite endpoint; on HIT_WALL reverse direction and leave j=-1 | i=0, reverse |
| j=0 | Normal in-range point | i=0, reverse (even when arriving from 1) |
| 0<j<L | Normal in-range point | i=j, unchanged direction |
| j>=L | Try opposite endpoint; on HIT_WALL reverse direction and leave j=L | i=L-1, reverse |

The near branch's successful circular decision accepts any fate other
than HIT_WALL; its subsequent break also leaves the old goal point
for the current velocity update (see #270). The far branch advances
the cursor before writing the passed goal into position. At j<=0
or j>=L a station instead calls create_path_to_station and returns
before the position assignment; the observed cursor then depends
on that helper's result. The harness stops at this call and does
not simulate replan. HIDE, FLEE and nonpatrol FOLLOW_PATH have their
own near-end behavior, not the table's patrol rule.
[AIPATH.C:765–814,969–1051](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L765-L814).

Separate defect: [AI.C:3233–3235](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3233-L3235)
checks a station's final path segment in FOLLOW_PATH mode **before**
calling ai_follow_path. It has no missing-path or length guard.
The normal reset sentinel s=-1,L=0 gives index -2 if that dispatch
is reached with mode still FOLLOW_PATH. Earlier visibility, awareness,
time-slice or replan decisions can prevent the read, so this is a
source-level unsafe access, not an observed crash. The near station
replan branch also reads the last point without a guard; the new
path must actually have been established. No out-of-bounds execution
is performed.

## Snapshot contract and evidence

Keep the existing independent C89 checks: nonempty live paths must have
an owned cursor, direction ±1 and valid bounds and resource references;
accept legitimate pathless encodings without interpreting inactive
cursor/direction/pool fields. A historically generated out-of-span
cursor is still incompatible with conservative editing. Do not repair
it automatically, relax validation, infer a historical frontier or
claim runtime safety from a successful structural check. The station
pre-read is a distinct runtime defect even for a normal pathless
encoding. Full resource-dependent validation and actual original-game
tests remain independent prerequisites.

Reproduction: [tool instructions](../../modern/tools/README.md#d1-path-cursor-and-pool-lifecycle).
Six source blobs and working file hashes checked; original save/restore,
guard, reset, release compaction, near read/clamp and far advance
fragments compiled with C89/UBSan. Stubs model 32-bit DOS record widths,
one-axis distance, a station replan call and isolated object fields;
the synthetic object copy supplies load order, not a DGSS file or
full engine execution. The original source itself is extracted at
runtime. A byte-exact AI stream roundtrip, global reset, retained
cursor/mode/pool, non-reset end guard, compaction, four stale-distance
witnesses and 1,856 far cursor cases passed.

Five private reference return saves from the earlier round (#193,
previously confirmed loadable in the original game) were inventoried
read-only: 240 active AI object observations, 230 pathless and 10
with a path; 76 distinct owned point observations summed across
files. No cursor/direction violations, overlaps, or pathless station
FOLLOW_PATH observations. Four files have a minimum frontier of 17,
one of 8; no holes below these minima. These are repeated snapshot
observations, not 240 distinct robots. The unique layout candidates
have 403 segments. Equal file bytes checked after reading. The layout
probe alone does not establish resource identity or repeat prior
full validation; no new original-game reload or port test took place.

## Explicit historical defect classification (PRs #270–271)

The following identifiers are scoped to this research increment, not
global defect IDs. See the [German research continuation](../research/DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md#fehlerklassifikation-der-beiden-untersuchungen-270-und-271)
and [movement-mode reference](D1_ROBOT_MOVEMENT_MODES.md) for context.
The pinned line references and reproduction commands above and in #270
are the evidence; this addendum introduces no new runtime tests.

| ID | Classification | Historical defect |
|---|---|---|
| KI-01 | Logic / enum domain | Direct hit handler switches on behavior (AIB) with movement-mode (AIM) cases; both are dead for legitimate behavior. |
| KI-02 | Cursor/state invariant | Near blocked reversal leaves an out-of-owner cursor; HIDE can return after advancing out of span. |
| KI-03 | Unsafe read order | Raw waypoint/segment and possible flee suffix read before cursor validation; far branch can return before correction. |
| KI-04 | Logic / stale intermediate | Corrected near point paired with old distance in initial advance test. |
| KI-05 | Missing endpoint guard | Station FOLLOW_PATH pre-read and post-replan endpoint read assume an established nonempty path. |
| KI-06 | Persistence omission | Allocation frontier and last-GC frame not restored with the owned spans and pool; valid saved paths may be reset or overwritten depending on subsequent operations. |

Historical comment/control-flow defects are separately recorded in #270:
the argument −1 initialization comment, the unreachable nested
multiplayer retry check, and the distant HIDE comment. The latter is a
comment/behavior contradiction without proof of which semantic was
intended. Neither the near/far index asymmetry, stale goal after a
successful near wrap, nor the unused direct dispatcher labels alone
establish a further unintended gameplay defect.

[Descent-Win64 issue #156](https://github.com/ixylon88/Descent-Win64/issues/156)
tracks the six runtime/persistence findings for a future port audit
with safety, deterministic regression cases, original defined semantics,
and optional behavior-altering Extensions distinguished. This is not a
claim that the modern port reproduces the defects. Invalid physical
memory access is not a compatibility requirement. Original DGSS
format compatibility is separately tracked by port issue #4.
No port code, editor validation gate or original save byte layout
changes are made here.
