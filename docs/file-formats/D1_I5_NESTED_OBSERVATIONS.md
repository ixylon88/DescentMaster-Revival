# I5: nested FVI sight, player movement and trigger dispatch

Follow-up to [I4](D1_I4_EXTERNAL_LIFECYCLES.md), [I3](D1_I3_EXTERNAL_OBSERVATIONS.md),
[research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
and the earlier static FVI investigation. Two private archives with
six routes each, two observed runs and one blind run per route.

![I5 finite segment, recursive wall identity and path publication](../research/figures/d1-i5-nested-observations.svg)

## Provenance and qualification

- Historical Registered source
  [f6fb1c30a067](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1),
  unchanged I0 source-built DESCREF.EXE SHA-256
  `bcac1725cc9b20a6e78b1fbbdebad795c7a0c335ba225a5fe66322e261d2cf66`.
  Producer documents the DOS research build
  [01ef2ff74fb4](https://github.com/ixylon88/Descent/commit/01ef2ff74fb410b65e70b702272f0219043c19e6).
  Not the retail EXE, nor a newly guest-instrumented program.
- Sight producer [Win64 #295](https://github.com/ixylon88/Descent-Win64/pull/295)
  pin `77977de818096a800da3fe90b598ae5715cb49e9`: I4 Reactor
  idle/intact/after/easy and I3 Motion cloak/sham. Player producer
  [#296](https://github.com/ixylon88/Descent-Win64/pull/296)
  pin `fe8e160bbc416aae6fde9be4f58695a506a4d31d`: I3 view,
  I3 Motion coast/bump/bend, I4 Factory idle/through. The factory pose
  was already adjusted on a disposable copy in I4, not a fresh retail
  arrival. Cloak uses the cheat with a misspelled sham.
- Same I0 metadata, runtime and seed bytes verified against four earlier
  archives. Fixed 32000 cycles, Node v24.24.0, Python 3.12.16,
  emulators 8.5.3, pngjs 7.0.0, UTC, eight clock reads/ms.
  Process-local host normal-core instruction-boundary reader
  (no change to guest and ordinary unobserved blind emulator).
  Profiler core SHA-256
  `b33afba80de1a420c123086e5952d135de041f9e85d4444170e29d9249ec049c`.
  Repeated observed bytes and all common blind/external checkpoint
  bytes agree. The producer's second complete archive captures are
  reported, not separately available in this review.
  No conclusion about real-time overhead, arbitrary emulation speed,
  or other builds.
- 125 exact Git blobs from the integrated Win64 #296 pin verified,
  including all offline Python dependencies, targeted producer tests
  and portable core sources/headers. The historical FVI.C, PHYSICS.C,
  OBJECT.C and AI.C local source blob IDs also match the historical tree.
  No DOS guest or Windows binary run; native headless C++ replays were
  actually compiled and executed here.

## 1. Nested AI sight: caller, search and return fields

Ordinary caller [AI.C:993–1034](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L993-L1034):
radius Q/4 (Q=65536), flags 3 (FQ_TRANSWALL | FQ_CHECK_OBJS),
robot source slot/signature, requested origin, actual origin and
believed player position kept distinct. 304 queries target a point
different from the true pilot centre, all on the cloak route.
The six special edge queries omit affected point/room/identity fields.
No bad start, radius-zero retry or visibility value 1 observed here.
Clear rays or a hit on the actual player reach the cone comparison:
dot(raw forward, raw direction) shifted by 16, strict greater than
FOV minus agitation*512 gives 2; equality gives 1; blocked yields 0.
The equality/intermediate case is synthetic only.

| Route | Calls | Visits | Losing returns | Mixed wall | Visibility 0 | Visibility 2 |
|---|---:|---:|---:|---:|---:|---:|
| idle | 127 | 276 | 1 | 0 | 60 | 67 |
| intact | 123 | 351 | 1 | 0 | 27 | 96 |
| after | 96 | 235 | 1 | 0 | 18 | 78 |
| easy | 148 | 328 | 1 | 0 | 30 | 118 |
| cloak | 367 | 751 | 4 | 2 | 290 | 77 |
| sham | 553 | 1191 | 22 | 16 | 464 | 89 |
| Total | 1414 | 3132 | 30 | 18 | 889 | 525 |

Across calls: 1598 nearer, 90 clear child returns, 30 restore;
six calls with siblings, maximum depth five, thus 4960 bytes of
incremental recursion stack in this specific executable. Visit ordinal
and nesting depth are not interchangeable. The independent rewalk
checks entry order, linkage, field producer, competing squared distance,
object restoration, actual caller value, and 3371 finite sphere decisions.
The producer additionally checks ordinary plane offsets and portal
crossings. These are geometry slices and observed candidates, not a
full mine or generic AI reproduction.

### FVI-04: correct point, wrong wall owner (18 runtime witnesses)

Example cloak query 32 (frame 21, clock 753953, robot slot/signature 10/10):
the selected wall is room 19 side 1, distance approximately 45.268
mine units from the origin. A discarded descendant returns room 16 side
3 at approximately 85.036 units. The root keeps the nearer point,
returns wall hit and room 19, but publishes side identity 16/3.
Caller returns visibility 0. No selected normal was independently
measured here; source defines the restore of its global.

[FVI.C:1166–1212](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1166-L1212)
restores wall normal and object index after a losing child, but not side
and side-segment; [1230–1260](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1230-L1260)
writes those global fields, [990–996](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L990-L996)
publishes them. Existing [DOS #36](https://github.com/ixylon88/Descent/issues/36)
is now supported by actual source-built executions.

[Win64 D1Collision::Visit:424–455](https://github.com/ixylon88/Descent-Win64/blob/fe8e160bbc416aae6fde9be4f58695a506a4d31d/src/core/d1_collision.cpp#L424-L455)
keeps the entire winning result. All 18 cases confirm that structural
avoidance; no LOS decision changed. Strict native comparison must
retain the differences. Two other hit centres (easy-134/135) are accepted
by both adjacent open rooms at identical points; membership
difference is not classified as a new FVI defect.

## 2. Player physics: FVI-02 actual false contact

725 movements, 826 sweeps, 101 retries, 33 rollback branches,
one nudge, four object contacts, 338 sphere tests; 1026 visits.
One false-positive finite contact in bump frame 29, first attempt,
robot slot/signature 8/8.

Let a and b be the measured endpoints, c the target centre,
r the sum of radii, u=b−a, w=c−a, L=u·u, t=u·w,
D=t²−L(w·w−r²). For L>0 and t>L, the first infinite-line
root is (t−sqrt(D))/L in normalized segment parameter. The exact
integer inequalities 0 < D < (t−L)² imply root > 1, hence there is
no hit in the finite segment. The independent checker tests these
inequalities (displayed distances are rounded afterwards).

| Quantity | Mine units |
|---|---:|
| Attempt length | 1.890154 |
| First infinite-line contact distance | 2.055499 |
| Gap beyond endpoint | 0.165345 |
| Combined radius | 9.570831 |
| Endpoint centre distance | 9.726954 |

DOS returns distance 1 raw and hit point a. This is the exact
historical FVI-02 branch, not an actual overlap or tangency.
[FVI.C:682–720](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L682-L720)
groups an entry beyond the endpoint with a negative entry and returns
the start sentinel. This upgrades [DOS #35](https://github.com/ixylon88/Descent/issues/35)
from source/analytic evidence to runtime confirmation, in **player
movement**, not demonstrated AI obstruction. The collision was consumed
as an object hit; post-contact combat causality is not isolated.

[Win64 IntersectObjectSphere:280–299](https://github.com/ixylon88/Descent-Win64/blob/fe8e160bbc416aae6fde9be4f58695a506a4d31d/src/core/d1_collision.cpp#L280-L299)
intentionally retains the historical start sentinel. Confirmed by
both the measured portable sweep and data-free negative/probe controls.
It is an inherited compatibility behavior, **not structurally avoided**.
Keep the correction decision in [audit #178](https://github.com/ixylon88/Descent-Win64/issues/178)
and 1.5a fix in `patch15a`; do not change it during research.

## 3. FVI-07: visited rooms, returned path, joined movement

Four observed child-copy gates (two bump, two bend) have
visited index i=1, child length=1, copy index ii=0 and false
condition. The bug in [FVI.C:1177–1207](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1177-L1207)
tests i rather than ii. For bend frame 38, attempt 1:
visited [15,24], raw path [15], recovered membership 24, wrapper
appends [15,24], then trims to first final membership. Other three
skips do not require an append. No read beyond the child array
observed; the recorder refuses out-of-bounds accesses.
Existing [DOS #49](https://github.com/ixylon88/Descent/issues/49)
now has runtime evidence for the omission, not for the overread.

[Win64:436–443](https://github.com/ixylon88/Descent-Win64/blob/fe8e160bbc416aae6fde9be4f58695a506a4d31d/src/core/d1_collision.cpp#L436-L443)
deliberately retains the gate but bounds the copy by actual child
length and destination 99. [622–628](https://github.com/ixylon88/Descent-Win64/blob/fe8e160bbc416aae6fde9be4f58695a506a4d31d/src/core/d1_collision.cpp#L622-L628)
recovers membership without using visited as a route.
Overread structurally avoided; omission compatibility retained.
The native replay matches the published path, not an assertion that
every historical multi-room list is correct.

The visited list differs from the returned path in **182 of 826**
sweeps. Physics concatenates each published list, eliminates the
shared endpoint, bounds to 99
([PHYSICS.C:765–773](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L765-L773)).
Player trigger dispatch only after final room differs from the starting
room, checking each consecutive connecting side
([OBJECT.C:2007–2023](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2007-L2023)).
18 actual room changes, only factory route has a trigger:
frame 37, T=16381192, crossing 320→319 through side 5, trigger 0,
player 0, flag 64 (MATCEN). Both linked stations 213 and 214
called in order, activation 0→1, remaining uses 3→2, timer
−1→65536000 per callback. The idle control searches the neighbour
but dispatches neither. See [SWITCH.C:238–248, 328–372](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SWITCH.C#L328-L372)
and [FUELCEN.C:444](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L444).
[Win64 D1Triggers::Crossed:217–234](https://github.com/ixylon88/Descent-Win64/blob/fe8e160bbc416aae6fde9be4f58695a506a4d31d/src/core/d1_triggers.cpp#L217-L234)
consumes its actual movement path; portable MoveShip replay
produces both callbacks itself. A speculative query or visited room
must not trigger anything.

## 4. Independently executed tests and interpretation

[Verifier](../../modern/tools/verify_d1_i5_observations.py) uses six
private archives, bounded full manifests, same seed and environment,
exact packed-player DGSS projections (12 starts + six new saves),
and compares observed samples, time advances, real nested event
ordering and final movement consumers. It runs both pinned producer
readers with their earlier archives and pinned archive/synthetic probes.

| Scope | Results |
|---|---|
| New archive payloads | 242 sight + 237 player = 479 |
| Captures | 36 (24 observed, 12 blind) |
| DGSS projections | 18 |
| Positive steps | 1193 (468 sight routes, 725 player routes) |
| Earlier identical shared files | 204 sight, 201 player |
| Independent mutation controls | 3, plus finite segment control |
| Producer archive negative controls | 12 sight + 20 player |
| Producer unit tests | 6 sight + 4 player |
| Producer native synthetic negative controls | 10 sight + 9 player |

Compiled the pinned portable sight and player probes with GCC 14.2.0,
C++17, warnings as errors, using producer commands (the player
source list selected by exact blob pins). Actual results:
strict sight exit **1**, 1404 eligible rays, 3371 sphere tests,
18 wall identities and two room assignments differ, zero LOS,
point or sphere differences; lineage-aware exit **0**, 18 proven
losing wall writes and two qualified shared memberships. The 10
excluded rays are six special-edge and four contacted-door cases.
Player exit **0**, 725 frames/826 sweeps/338 sphere distances,
721 full movements without object hit, 18 room changes, two
callbacks, zero differences in all compared fields. Stops at object
hits; the four contact frames do not establish later combat response.
No comparing dynamic door movement, arbitrary ties, missed candidate
discovery, all collision clients, retail executable or Windows UI.

No new independent historical defect beyond runtime evidence for
existing DOS #35/#36/#49; FVI-07 dangerous overread remains unobserved,
FVI-01/03/05/06/08/09 and visited-bound #7 not closed.
For [logical DIFF #177](https://github.com/ixylon88/Descent-Win64/issues/177)
keep completed tick as the persistence boundary: actual owner state,
object identity, ordered trigger effects and remaining uses. A
transient search visit list is not a traversed path, and replaying
trigger side effects upon load is not rebuilding a derived field.
Further I5 clients and I6 remain independently scoped.
