# D1 Smart bursts: event order, target admission and identity

Research #306 continues [radial exposure](D1_RADIAL_EXPLOSION_EXPOSURE.md)
and revisits the already established snapshot contracts in
[Smart ancestry and creation](D1_EXPLOSION_TARGET_UNION.md#smart-child-selector-and-weapon-ancestry)
(#169/#170), [target references](D1_EXPLOSION_TARGET_UNION.md#weapon-target-and-last-hit-references)
(#180), and [Homing retention](D1_HOMING_RETENTION_WINDOW.md).
The focus is the dynamic relationship between these contracts, not a new
save admission rule or an implementation of the original engine.
Static source and finite data-free controls; no original game run.

DOS historical pin:
[`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Win64 dev pin:
[`ac14123a565537dce205edb17b2e3e2b62ab06df`](https://github.com/ixylon88/Descent-Win64/tree/ac14123a565537dce205edb17b2e3e2b62ab06df).

## 1. Radial damage and split are sequential, not simultaneous

[FIREBALL.C 147–259, 274–301](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L147-L301):
the outer badass-explosion wrapper first requests the fireball and, if
successful and damage is positive, performs the radial traversal. Then,
if the source pointer is non-null, it calls the Smart selector whether
or not the fireball request succeeded. The inner constructor may itself
create other effects, change shield values, start deaths and consume
object slots. These actions precede the candidate scan. There is no
atomic snapshot of targets before damage. For weapon-robot contact
(COLLIDE.C 1302–1346), the radial call (and its split) precedes the
additional direct-hit branch and weapon retirement. That later step
must not be treated as already applied at selection time.

For ordinary weapon-triggered explosions, the source position and
segment are the blast inputs. A volatile wall explicitly supplies the
wall contact point and hit segment (COLLIDE.C 895–909). The Smart
selector and child constructor instead use the source weapon's current
position and linked segment (LASER.C 1245, 1253, 1306–1310). Physics
ordinarily installs its hit position/segment before the wall callback
(PHYSICS.C 807–835, 901–917), but can restore the old position/segment
for backwards travel (847–861). Record both origins, not an assertion
that these differ at every contact.

The existing [EXP-02 / DOS #48](https://github.com/ixylon88/Descent/issues/48)
has two dispatches on the normal negative-lifetime expiry path;
each can invoke the selector (up to twelve requests if both reach it).
A normal single dispatch makes six requests only for SMART_ID (17).
Successful births depend on available slots, valid starting geometry
and normal return from allocation/initialization. A duplicate dispatch
is not itself a guarantee of twice the observed damage or children:
the first call changes the state used by the second.

The selector is called for any non-null source and checks ID, not
object type. The generic negative-life routing's weapon-table overlay
on nonweapon objects was discussed in #167/#168; known finite pickup
resources suppressed the additional payload in that profile. This
remains audit-only, separately from EXP-02 and EXP-03. Do not infer
ordinary nonweapon Smart creation from an ID alias alone.

## 2. Eligibility, bounded ordering and a killed-but-present target

[LASER.C 1270–1324](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1270-L1324)
walks the current object records in increasing slot order. Candidate
rules are:

- Player or uncloaked robot, excluding the stored owner slot.
- A player-owned producer in cooperative mode excludes players; team
  mode also checks the live parent slot's player ID in the team predicate
  (no independent signature validation there). A robot-owned producer
  excludes robots. The selector does not independently test player cloak.
- Strict quick distance below 150 world units; a positive whole-wall
  FQ_TRANSWALL result. The selector evaluates from the **weapon**, not
  the fireball. The visibility wrapper requests 16 raw units
  (LASER.C 458–482); weapon-to-wall collision is enabled, so the
  fireball-specific override in FVI.C 1094 does not itself zero this
  query. Preserve other FVI retries, as in #305.
- Capacity 30, stop on reaching it. The list stores distance but the
  choice does not weight or sort by it. Render membership is irrelevant.
  Exactly 30 is a bounded normal result, not a demonstrated overflow.

**SMT-02: admission after lethal damage.** COLLIDE.C 1233–1272
reduces shields and, for an ordinary robot that crosses below zero,
calls the delayed explosion path. When the placeholder is allocated,
FIREBALL.C 954–1018 sets OF_EXPLODING and CT_NONE, leaving the robot
type present. The selector does not check negative shields, exploding
or pending-deletion flags. A just-killed, still-present robot qualifying
by cloak, geometry and owner can therefore be selected (even six times)
or displace a later live candidate. This is a same-identity, state
admission defect, not stale-target retention. Zero shields are not
negative in the original damage gate. Boss and multiplayer death
policies require separate observations.
[DOS #63](https://github.com/ixylon88/Descent/issues/63), patch15a.
No measured retail incidence.

Current Win64: d1_laser.cpp 674–707 completes radial application and
adds the impact before SplitSmart. d1_smart.cpp 24–37 uses ordered
robot slots, the same cap, distance and cloak tests; its Targetable
(d1_robot_hits.cpp 168–171) requires nonnegative shields for
initialized robots, so the just-killed negative-shield case is
excluded. This does not establish every exploding-state criterion.
The source is player-oriented single-player SplitSmart, not a general
multiplayer/robot Smart parent implementation. Its existing documented
synthetic tests keep robot shields at 100 during the fixture to avoid
death sequences (tools/reference/dos_smart_trace.c setup); they do
not alone establish this new boundary. Tests were inspected, not rerun
against Win64.

## 3. Randomness is ordered; six requests need not produce six targets

Let N be the retained candidate count, M=32768, and u an observed
15-bit nonnegative draw. For N>0, the chosen list position has

    j = floor(u N / M),   0 <= j < N.

For an ideal equally likely raw input, bucket j has

    ceil((j+1) M / N) - ceil(j M / N)

preimages. At N=30, 8 buckets have 1093 and 22 have 1092
preimages. Selection is with replacement; e.g., a one-element list
sends every requested child toward that same target. This cardinality
does not assert independence or actual RNG distribution, nor a
specific observed target sequence.

Source: LASER.C 1235–1265, 1277–1355; AI.C 1693–1700.
Each attempt selects a target (one draw if N>0, none otherwise),
then requests three component draws for the random vector. The
first raw component is made odd so the input cannot be all zero.
With a target, the quick unit direction toward it is combined with
a quarter of the random direction, then quick-normalized again.
Without one, the random direction is used alone. These give 24
versus 18 **direct** draws for six normally returning attempts,
before accounting for other callers, nested effects, debug stops,
fallback resources or invalid source state. The direction draws
precede allocation success, so capacity rejection need not save
random draws. First attempt alone has make_sound true, even if it
fails; sound mapping, allocation and playback are separate events.

A noteworthy multiplayer detail: the shared random stream is reset
to 8321 at entry to create_smart_children **before** its SMART_ID
test. Thus even a non-Smart non-null badass source can reset the stream
without any child requests. This is a documented source behavior and
cross-system determinism concern, not a new defect ticket on its own:
the intended multiplayer synchronization policy and retail sequencing
have not been established. A null environmental source does not call
the selector; ordinary single-player has no such reset here.

Win64 d1_smart.cpp 39–68 consumes one target draw conditionally and
three direction draws before its 128-projectile capacity check.
d1_random.h documents independently owned Watcom-style streams and
docs/smart.md explicitly distinguishes whole-game DOS RNG from the
weapon preview stream. Same per-attempt draw count does not imply the
same state at entry, especially across other explosion effects,
save/reload or an altered eligibility policy. Port saturation uses
128 projectile and 128 impact limits with shared slot bookkeeping,
not the 350-record DOS world pool (d1_laser.h 376, 543–544).
Impact eviction/allocation differs too (d1_robot_hits.cpp 173–182).
Compare event counts and capacities by logical identities, not matching
raw slot numbers or assuming exact replay.

## 4. Owner chain and retained target are different references

**SMT-01** ([DOS #61](https://github.com/ixylon88/Descent/issues/61)):
the conditional parent hazard recognized in #169/#177 is now tracked as
a distinct source defect. LASER.C 243–251 allocates a weapon before
305–320 initializes and follows the owner chain. It reads the live
parent slot type and signature, rather than validating the saved
owner tuple before following an edge. In OBJECT.C 1246–1285,
1417–1431 and 1549–1556, allocation reuses free slots, sets a new
signature and deletion clears type/signature. A graph may originally
terminate at an old owner index but be changed by intervening
allocation. If a stale edge reaches the just-allocated child, updating
the child's own parent field to the reached child slot makes a
self-edge; the loop has neither a generation guard nor a bound.
An unrelated live nonweapon terminal can also give incorrect
attribution. Source-level conditional failure, not a witnessed hang
or proof of a stock robot's Smart-parent weapon loadout.

In the inspected Win64 d1_smart.cpp child construction does not walk
live ancestor slots. LaserBolt defaults owner_robot=-1 (pilot);
SplitSmart is the player Smart path. Separate robot owners are
represented explicitly for robot projectiles. This avoids that
specific ancestry walk; it is not evidence that every hypothetical
hostile Smart producer or save restore is valid.

**HOM-01** ([DOS #62](https://github.com/ixylon88/Descent/issues/62)):
OBJECT.H 359–366 stores the launch target index without a signature.
LASER.C 491–528 tests -1, cooperative mode, current cloak, dot
threshold and sight, but not occupancy, generation, pending deletion,
or general permitted type. OBJECT.C deletion leaves stale position
until reuse; in a supplied visible and aligned configuration even an
empty or differently typed slot can pass the retention predicate.
The scheduled search can also derive its permitted type from the
current old goal slot (681–734), including the nonplayer branch
without a player/robot whitelist. Keep separate from VIS-01 #40
(render-list acquisition), COL-03 #55 (last-hit suppression), and
SMT-02 (post-blast same-identity admission).

Win64 d1_homing.cpp 129–150 uses Targetable with the robot list;
d1_robot_offspring.cpp 77–85 appends instead of recycling robot
slots, and dead initialized robots fail the shield predicate. The
specific vacant/recycled target route is structurally avoided during
ordinary single-player flight. Future slot reuse/restore must preserve
this invariant; Targetable assumes a valid internal index (do not
treat it as an arbitrary-input bounds validator).

No patch implementation is included. All three tickets target separate
patch15a fixes; compatibility, save layout and observed behavior must
be qualified. [Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#178](https://github.com/ixylon88/Descent-Win64/issues/178),
[#177](https://github.com/ixylon88/Descent-Win64/issues/177).

## 5. Birth frame, bounce and retained versus effective goal

Source anchors: OBJECT.C 1470–1474, 1901–1953, 1988–2005,
2034–2060; GAME.C 3995–4038; LASER.C 278–281, 382–400,
911–1026; LASER.H 222; PHYSICS.C 901–958; COLLIDE.C 876–877.

The outer DOS object loop visits increasing physical slots up to the
**current** Highest_object_index, skipping empty/pending slots. A
newborn in a later slot can receive the entire FrameTime decrement,
controller and movement in the same pass, while a newborn in a
previously visited slot waits until the next pass. It receives
creation_time=GameTime even though no time has advanced inside that
pass (GameTime is advanced before object_move_all). This distinguishes
birth time, first update time, first movement and first guidance.
A newborn generated outside the pass requires its own phase anchor.
An early slot can miss a movement visit without extending the
absolute creation-time deadline. No promise of a single identical
first-flight phase for six children.

For nominal nonnegative speed S, start scalar S/4 (truncated), and
a further /2 when thrust is nonzero; source parent velocity is not
inherited for Smart children. PF_BOUNCE is set. Homing-enabled children
clear it iff a reachable controller visit has G > C+8192 (strict
0.125 s, no signed-overflow assumption). Wall handler returns early
for PF_BOUNCE; the subsequent physics response can reflect normal
velocity, including on volatile walls. Object contacts are not
globally disabled by this flag. Exact start speed, due visit and
full-frame velocity reconstruction must not be conflated.

Post-bounce, an old trackable goal is reused; otherwise the local
search is eligible when frame and slot have equal residues modulo 4.
The controller does not persist the local replacement to track_goal.
Non-polygon children apply the stronger direction blend and retain
launch orientation (earlier #170/#180, #253–#255); the actual selected
target, steering, speed and turn cost depend on cadence/geometry.
Coop rejects old-goal retention before direction even for robots,
though periodic searches can still select robots. Record this
historical behavior; intent/revision policy remains open.

Win64 d1_laser.cpp 749–825 reserves and traverses an appendable
projectile vector. It can visit newly appended children on the
split tick regardless of their recycled numeric projectile slot.
The child's bounce gate checks accumulated age <= one/8 before
incrementing; track code then uses separate goal/tracking fields
(d1_homing.cpp 129–150, 174–195), preserves local-only retargeting
and non-polygon launch orientation. The port's fixed tick and slot
mapping are not necessarily the DOS cursor, frame phase or clocks.
Its initial child speed uses S/4 (d1_smart.cpp 58); qualifying
nonzero-thrust/alternate child resources and timing need explicit
comparison rather than a blanket parity claim.

## 6. Reproduction and follow-up

With Python 3.12.16 and Node v24.24.0, from the research checkout:

```sh
python3 modern/tools/verify_d1_smart_runtime_contracts.py --historical /path/to/dos-historical --win64 /path/to/win64-dev
python3 modern/tools/verify_d1_radial_exposure.py
python3 modern/tools/verify_d1_wall_response.py
python3 modern/tools/verify_d1_wall_materials.py
node modern/tools/verify_d1_object_contacts.mjs
inkscape docs/research/figures/d1-smart-runtime-contracts.svg --export-filename=/tmp/dmr306.png
```

The two optional paths verify raw Git blob bytes; omit them for
data-free checks. 13 DOS and 11 Win64 blobs verified. New model PASS:
960 admission rows, 6 ordering/post-blast state controls, 983040
raw bucket indices (N=1..30), 192 attempt-result masks, 8 wrapper gates,
56 birth-order controls, 20 age, 16 launch-speed, 64 search-phase
and one local-update control, 8 identity and 3 ancestry checks.
No unsafe memory operation or unbounded traversal is executed.
The four preceding local data-free collision/radial witnesses also
passed; no rebuild of the historical/Win64 executable, no private
reference archive or existing Win64 replay executed this turn.
The new SVG was rasterized with Inkscape 1.4 and visually inspected.
Public CI executes the new data-free model. No private workflows.

For [runtime ledger #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
record wrapper request/actual fireball allocation and radial effects
before each scan; source position/segment vs blast position/segment;
each admitted/rejected slot with type, signature, shields, flags,
cloak, mode, owner tuple/current identity, range, FVI flags/radius
and result; ordered cap/list, RNG state/reset and direct draw order,
goal, attempt and actual child allocation/signature, sound request,
creation time, scan cursor, first update/movement, bounce flag,
launch and local goal, search phase and velocity/lifetime.
Include zero/one/many/over-cap candidates, post-blast lethal vs
surviving, all/partial/no allocations, fresh/reused slots before and
after cursor, exact age boundary, ordinary/volatile/expiry and
multi versus single mode (where supported). Keep original DOS
witness [DOS #50](https://github.com/ixylon88/Descent/issues/50) open.
Native differential save planning #177 must preserve gameplay-relevant
ordered references, owner identity, clocks and random streams, with
no format decision or write admission here.

Next: delayed explosion object lifecycle, target deletion, attachment
chains, debris and dropped items; establish ownership and allocation
ordering before considering snapshot restoration guarantees.

### Verified input blobs

See the DOS and Win64 dictionaries in
[`verify_d1_smart_runtime_contracts.py`](../../modern/tools/verify_d1_smart_runtime_contracts.py)
for the exact 24 Git object IDs. Source paths and original bytes above
were checked against both pinned Git trees using Git blob hashing.
