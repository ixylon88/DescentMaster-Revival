# First native logical-delta field contract: three-room flight

Follows [#368](https://github.com/ixylon88/DescentMaster-Revival/pull/368)
and its [documentation follow-up #369](https://github.com/ixylon88/DescentMaster-Revival/pull/369).
[86-group classification](D1_LOGICAL_DIFF_CLASSIFICATION.md) ·
[logical contract](D1_LOGICAL_DIFF_CONTRACT.md) ·
[acceptance gates](D1_NATIVE_DIFF_ACCEPTANCE.md) ·
[member-level table](D1_THREE_ROOM_FIELDS.tsv) ·
[source pins](D1_THREE_ROOM_EVIDENCE.json) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).

**Status:** source-reviewed, narrow proposed portable field contract.
The existing source fixture and its in-memory comparison are prior
evidence. The new checker examines catalog coverage, pinned source files
and independent arithmetic/identity controls, not Win64 or the disk
codec. Names in the table identify native members or logical obligations,
**not future JSON keys**. No real-mine save support, editor write support
or native disk trial is claimed.

## 1. Register two small profiles, not an arbitrary three-segment mine

Inspect the pinned native
[flight continuation test](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/tests/flight_continuation_tests.cpp#L36-L70)
and its corridor, ship, weapon and comparison helpers. The fixture
constructs every input independently in C++; there is no stock mine
resource or external pilot file.

| Obligation | A: existing Run | P: proposed pickup variant |
| --- | --- | --- |
| Provenance | Exact known synthetic recipe at the source pin; use actual test entry path | New independently registered recipe variant; no execution yet |
| Geometry / rules | Corridor with 3 rooms, radius 1, difficulty 2, auto levelling off, original fixed kernel, no weapon/door/material extensions | Same |
| Ship recipe | Mass 3, drag 1/16, thrust 12, rotational thrust 1/4, wiggle 1/32 in native fixed units, identity start in segment 0 | Same |
| Entry pilot E | Default pilot with energy/shields 100, lives 3, flags/score/kills 0; Laser level 0 (L1), primary flags 1, secondary flags 3, selected Homing (1), secondary ammo [6,2,0,0,0] | Same |
| Launcher | Four Laser definitions, Concussion and Homing using the fixture's missile definition; Run's own flare definition, fixture guns, one-second appearance and cue 73 | Same |
| Robot definitions | Prefix extent 2; slot 0 empty, slot 1 stationary guidance target in room 2. Run uses position (6,0,79) in world units; near-target control uses x=4 and shifted invalid baseline x=5 | Same ordinary x=6 recipe; don't substitute near-target for normal baseline |
| Placed pickup definitions | Empty | Add active blue key (ID 4) at the initial ship position in room 0 and active red key (ID 5) at room 2 center; radius one, count 1, kind Powerup; placed slots 0 and 1. Qualify through actual contact, not injected removals |
| Excluded owners | No doors, triggers, effects, wall-pixel adapter, factories, bosses, reactor, generated robots, drop pool, animation owner or automap; no active death/escape/respawn, impact or debris; no alternate controls | Same, with fixed pickup placement definitions only |
| Capture horizon | Select admitted returns after at least one completed tick, through tick 40. A latched input after a zero-tick return is legal; capture is never inside dispatch | First actual blue pickup; before and after the cue, with second key untouched; run a comparable input sequence through tick 40 if qualified |

The recipe ID and compatible rules must be registered by the receiving
test harness independently of the untrusted file. The native commit is
the provenance for all fixture definitions/dependencies, not a byte
digest of arbitrary resource files. The PIN list identifies reviewed
sources; it is not a full build-dependency manifest. A near-target
control is a separate recipe, not an editable target position.
P's exact source construction, first successful contact and continuation
must be implemented/tested before P is admitted by any reader.

The profile covers ordinary single-player flight from this entry,
without earlier death, campaign settlement or damaging material
history. It must not be accepted just because segment count is 3 or
because the live pilot has returned to an ordinary state. Known recipe,
permitted capture path and all profile predicates are required. If a
trace goes outside the profile (for example a live impact appears),
reject that checkpoint; do not strip the owner. The first disk trial can
still compare future events after one successfully admitted capture.

For stock mines, resource identity and campaign history remain mandatory
work: native CampaignCheckpoint binds mine/population, original entry,
completed totals, map presence and optional resources. In a real disk
contract the absence of a fixture file identity cannot be used to
bypass matching level, mission and gameplay resources. Do not invent a
stock name, an empty campaign ledger, a pilot association or an absent
map for a real mine. This trial uses FlightCheckpoint, **not** a partial
stock CampaignCheckpoint.

## 2. Typed logical domain and ownership

The [TSV](D1_THREE_ROOM_FIELDS.tsv) lists 150 clauses covering 257 named
members of 31 record families, including conceptual recipe/envelope and
derived/excluded obligations. A named member of a repeated record is
specified once: PlayerResources and WeaponInventory apply to both entry
and live pilot, FlightState applies to ship and placed robot motion,
and LaserBolt applies to each ordered bolt. Record-family counts are
not byte counts or JSON field counts. The table maps all 86 catalog
groups to actual field duties, basis/derivation, exclusion or a strict
profile gate; **not all 86 are admitted**.

| Domain | Meaning |
| --- | --- |
| bool | Exact boolean; 0, 1, null and omitted are not booleans. |
| i16 / u8 / u16 / i32 / u32 / u64 | Exact signed or unsigned width. Range-check before narrowing; no wrap, rounding or floating conversion of file values. |
| fix | Signed i32 raw 16.16, 65536 per unit; unit depends on field (energy, world position, relative duration, rotation rate, gain). |
| time64 | Signed i64 in same fractional units per second; absolute times are not truncated to signed fix. Expired and negative values stay exact where permitted. |
| angle | Signed i16 with 65536 per revolution; native wrapped angle, not a floating degree. |
| vec3fix / mat3fix | Exact 3 components or 3 columns × 3 components, right/up/forward; no float, normalization or transpose. |
| enum / option | Named semantic alternatives; no C++ ABI ordinal or sentinel guessing. Translate to native sentinel only in the explicit receiving adapter. |
| index / extent | Logical bounded integer; never host size_t or pointer bytes. Room IDs 0..2, robot placement slots 0..1, actual target only slot 1. |
| sequence | Exact declared order; prefix length and membership checked; no sort by ID unless a field's native semantics require canonical increasing order. |

Native validations and stricter **first-profile** limits are both
recorded in the table. For example, the native secondary capacities
are [20,10,10,5,5], but this profile owns only Laser/Concussion/Homing.
Restrict energy and shields to [0,100] raw-scaled for A/P because neither
contains shield/energy powerups. This is not a global pilot limit:
legitimate other regimes can exceed it. Do not clamp a rejected value
or normalize an invalid orientation into an accepted one.

A native int used for a bounded field is given an explicit logical i32
or smaller verified extent; the receiving adapter must check
representability independently of its platform. Exact u64 sequence or
time64 values must survive beyond 2^53; this is a semantic requirement,
not a choice of number/string wire syntax.

### Field actions

- CONTEXT and BASIS establish the independently matched construction;
  they cannot be mutated as live patches. Native repeated placement
  checks are reconstructed from that recipe.
- ANCHOR values are explicit even when equal to the initial value.
  Examples: original entry, completed tick and fractional remainder,
  the current words of independent random streams, launcher frame,
  shot frontier and pending warning.
- PATCH replaces an **absolute** typed live value against fresh B. A
  missing patch means the proven reference value; explicit 0, false,
  absence of a nullable target and an empty collection are different.
- NEW supplies a complete typed initialization for each new identity.
  Fixed restrictions still apply; initial values must not be populated
  from an outgoing object sharing a pool slot.
- LIFE removes a particular original active placement once. A missing
  tombstone leaves it present; restoring a tombstone must not call a
  pickup or replay a score/resource award.
- ORDER preserves the semantic sequence as a value, including exact
  empty, distinct from canonical file record sorting.
- FIXED means the adapter checks the predicate on the captured native
  state, not "ignore field". An inactive option differs from an active
  owner whose contents happen to be empty. GATE prohibits unsupported
  phase or state. OUTSIDE is not a logical authority for this profile.
- DERIVE has one identified authority and must reconstruct native mirrors
  before first consumer; no independent editing. The table specifies
  derived clocks, duplicated selection, used slot count, collision-body
  projections and the candidate pilot radius dependency. The native
  restore already stages some mirrors; silent omission is conditional
  on the independent disk validation, not yet a tested encoding.

### Exact time and first actual consumer

With n completed ticks,

    T(n) = floor(n/60)*65536 + floor((n mod 60)*65536/60).

The native exclusive tick limit is
(floor(INT64_MAX / 65536) - 32768) * 60; the first trial further restricts
capture to 1..40. The remainder r is in [0,10^9), scaled ns*60.
For admissible active elapsed h in ns,

    (q,r') = divmod(r + 60*h, 10^9),  n' = n+q.

This arithmetic is for ordinary scheduler dispatch; it is not an
advance on save or a substitute for suspend/finish/death behavior.
The actual initial control in A buffers fire during 8 ms; 12 ms after
release completes tick 1. T(1)=1092, r=200000000. The missile tap in a
13,333,333 ns zero-tick call leaves r=999999980. A subsequent 1 ns
commits tick 2 with r=40. Discarding a tap or using r=20 may yield
similar later visible values but changes the next dispatch.
Native keyboard ramps also survive (pitch ±546, heading ±1093,
cruise 0..100). Keep launcher frame, last/next shot clocks, flare
deadline, next missile deadline and alternating side port independently.

### Identities, free slots and observation

![Independent placed-pickup, robot and projectile namespaces](../research/figures/d1-three-room-field-contract.svg)

Level slot 0 is not a valid robot reference merely because 0 is in
range. Level slot 1 is the placed target, distinct from placed pickup
slot 1 in proposed P. In this profile the identity of a new direct
pilot bolt is (pilot, pilot_shot); its mutable allocation slot is a
separate pool index. Do not generalize this key to generated robot,
hostile, Smart-child or impact objects. Their owner domains are deferred.

Let O be the set of occupied pool slots and F the **ordered** sequence
of available slots. In this profile impacts are prohibited, but the
native pool boundary remains 128 bolt places plus 128 impact places:

    |bolts| <= 128
    O intersect set(F) = empty
    O union set(F) = {0,...,255}
    |F| = 256 - |O|.

All slots are unique and the next allocation takes F[0], not min(F).
The order of live direct pilot bolts follows strictly increasing
positive shot IDs, each <= shot_sequence; a historical danger/pending
warning may refer to a past shot and is not translated to a free-slot
index. Zero life is an admitted live projectile until the appropriate
future rule; it does not mean absent. Initial goal and current tracking
are separately nullable references. Native -1 means none for the two
target fields, but **pilot** for owner_robot. These different types
must not share one ambiguous numeric sentinel in the logical contract.

The prior bounded Homing candidate order (max 50) and full drawn set
(first-seen order) remain independent. Store the active candidate
prefix and derive count from its length; inactive array storage is not
a logical record. Validate every referenced identity. The full draw
list must not be generated from the shortened candidate list or from
a new thumbnail render. For P, slot 0/ID4 tombstone is only accepted
with the actual matching blue key bit; slot 1/ID5 remains present.
Before contact both are present. No drop extent or generated record
is admitted. Restoring is not contact execution.

### Private state is not a struct dump

The current in-memory checkpoint copies some native classes by value.
For an independent portable contract these need explicit checked
access/construction in the future adapter:

- D1Flash: authoritative combat palette, optional mixed palette,
  pickup-specific RNG and the pending Fusion draw. At the admitted
  completed boundary the pending Fusion draw must be false, not
  fabricated as false if a mid-fade capture were attempted.
- RenderedRobots: bounded active prefix and full drawn list, independent.
- HomingWarning: quiet elapsed clock (0..one) advances even without a
  threat; for A/P distance=-1 and pending=false. Preserve elapsed.
- D1Debris: no pieces and pristine breakup seed in this narrow trial;
  not a generic proof to disregard breakup RNG.
- All launcher random words from CaptureLauncher, equipment and factory
  streams, cloak stream and pickup palette stream: exact current u32,
  not original seeds. D1Flash's visible RGB equality does not establish
  stream equivalence. Prior source controls produce different flare life
  (131796 vs 87476 raw units) after equal visible pickup/combat tint.
- Flight/robot collision and control mirrors: rebind from recipe and
  restored authoritative values; explicitly check their first consumer.
  The native path arrays are retained as typed values for now rather
  than declaring unread tails reconstructed without a first-consumer
  proof. No observer/callback/pointer/GPU state, padding or raw arrays
  from freed pool records in the package.

**New native audit:** [Win64 #307](https://github.com/ixylon88/Descent-Win64/issues/307).
The damaging-wall scrape path advances an independent random stream
and owns a quarter-second hiss limiter. The actual native members
lava_random_ and last_lava_hiss_ are initialized on reset but absent
from LauncherCheckpoint/CaptureLauncher/RestoreLauncher. After fresh
restore the next eligible scrape can read different state. This is a
static omission; the actual divergence needs the real scrape comparison
specified in the audit. A/P have no wall adapter (the scrape returns
before reading these members); do not broaden admission to damaging
walls until their continuity is qualified. This is not a newly found
historical DOS bug.

## 3. Candidate validation and editor boundary

The adapter to be implemented must enforce the profile before relying
on native RestoreCheckpoint. A trusted in-memory checkpoint's current
validators do not constitute a portable untrusted-file parser.

1. Bound all member types, lengths, nesting and total allocation before
   construction; reject unknown required semantic alternatives and
   ambiguous duplicate owners/keys. Match registered recipe, rules,
   entry and owner presence. No fallback to another level.
2. Independently construct a fresh unplayed B; E is the original entry.
   Overlay absolute live fields once; stage removed placements, full new
   bolt records and ordered pool/observations; validate references
   against this candidate, never the active outgoing flight.
3. Validate complete profile and native prerequisites. Check ship/robot
   room containment and orientation, active record identity, current
   vs entry credit, selection mirror, timer predicate, pool partition,
   pickup/flag consistency, event queues, each RNG and all fixed/gated
   predicates. Inspect private member adapters, not only public visible
   fields. Bounds shown in the TSV are not a blanket proof of reachability.
   Use actual independent fixture projections as the trial oracle.
4. Materialize the native checkpoint and invoke staged restoration on
   a fresh candidate. Verify exact logical projection at R0 *before*
   activation. No drawing, physics, RNG, sound delivery, pickup award,
   external profile/highscore writes or implicit rearm during validation.
   Reject without replacing the active session or last good file; retry
   the original candidate after each mutation.
5. The reader/encoder are independent of DescentMaster validation.
   DescentMaster initially inspects all typed fields, supports a
   validated no-op roundtrip, and withholds write permission by default.
   A separate proposed **test-only** edit is live pilot.energy to an
   exact raw value within the first-profile bound (e.g. 98*65536 to 99*65536 raw
   units of energy), leaving entry and all other
   authorities intact. Compare against a separately edited in-memory
   control at the same boundary. This is not permission to ship that
   editor feature, clamp values, rewrite E or amend prior campaign
   credit. No map flags in this profile; the existing Full Map edit
   belongs to a later map-enabled trial.

## 4. First disk experiment: actual anchors and controls

The prior native source test checks two in-process fresh restores after
the source was destroyed, then compares per tick through 40. Keep the
existing oracle; its Read tuple compares selected observations only,
not every private member. Our proposed independent logical projection
expands all relevant typed members and records the actual first
consumer. No made-up pose, RNG word or slot order is inferred from
a final screenshot.

| Actual source anchor | Required disk witness |
| --- | --- |
| Tick 1, 20 ms | 98*one energy, two live Laser bolts, two Homing rounds, previous candidate slot 1, appearance pending; remainder 200000000. Also independently capture complete typed projection. |
| Tick 1 after cue / buffered missile | Cue 73 returns once, then -1; after the zero-tick host call remainder 999999980 and pending secondary; restored must not replay cue. |
| Tick 2 | After 1 ns, exactly one Homing and one ammo debit; three live bolts, goal 1. Capturing a launch report cannot consume or persist it as a new launch. |
| Tick 12 | Actual tracking enters slot 1; compare motion, target refs, frame and RNG. |
| Ticks 13/14 | Restore during flare cooldown, next accepted flare retained, no premature launch. |
| Tick 31/32 window, through 40 | At tick 31 side-port count still one; final side-port count two, both Homing rounds spent, eight live bolts, 94*one energy. No duplicated input or rearm. |
| Additional source controls | Previously no-target path (local search 9/13/17), near-target danger warning, reordering free slots, separate tint origins, menu vs focus residual. Match each independently; no new native run here. |
| Proposed P | Actual blue contact and retained red placement, before and after pickup sound delivery. Explicit tombstone and flag, no award/contact on read, independent no-op/edit validation. Run required before claiming P. |

Use the five [D06 disk lanes](D1_NATIVE_DIFF_ACCEPTANCE.md#3-first-disk-roundtrip-deliberately-narrow):
A uninterrupted/menu-matched; B capture/write/continue; C destroy source
and load from actual identical bytes in a fresh process; D load same
file after unrelated play and repeat; E rejected mutation/late failure
then valid retry. (The acceptance lane letters are independent of fixture
profile A/P.) Compare P0/P1, R0, and actual T0/D/T1 with the same input,
sampling and delivery schedule. Separate capture at tick 1 and
pre-dispatch capture after buffering; no held callback or elapsed host
loading time in logical state.

Negative cases include wrong recipe/target slot 0, malformed rotation,
tick/remainder/boolean overflow, missing anchor, duplicate direct
identity, same pool set with reversed order (valid differentiated
continuation, not rejection), free slot already occupied, out-of-range
goal, false-omission ambiguity, unknown variant, missing draw history,
pre-/post-consumption event mismatch, altered stream, P wrong-kind/
wrong-slot tombstone, key without removal, unseen red tombstone,
unsupported phase/owner, and late failure. Use actual native admission
and the native continuation comparison, not solely encoder self-roundtrip.

## 5. Reproduction and limits

From the repository root, Python 3.12.16 (standard library):

    python3 modern/tools/verify_d1_three_room_fields.py --self-test
    python3 modern/tools/verify_d1_three_room_fields.py --win64 /path/to/pinned-Win64 --self-test

The second independent checkout is optional for the table-only check.
The local full check passed 150 clauses, 257 named members, 31 records,
86 group dispositions, 4 research input blobs and 43 native
source/test blobs. Fourteen Unit tests passed: six catalog mutation
controls and eight abstract logical tests (several include multiple
invalid cases). The source pins are Git object identities of code and
research documents, not hashes of supplied game archives. The checker
does not parse arbitrary C++, verify an engine's implementation, assert
runtime domain completeness beyond the narrow review, execute the
three-room C++ fixture, or write/read native disk saves. It does not
test P. The previous #226 in-memory tests are prior evidence only.

Next: implement the **explicit native adapter/extraction and independently
validated logical projection for A**, register/run the proposed P fixture
with actual contact, and qualify their first consumers. Then decide a
versioned wire representation and run the actual first disk lanes with
an independent DescentMaster reader/editor control. #177's larger
baseline/mutable-state and disk acceptance criteria remain open.
