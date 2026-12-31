# Registered DOS 1.5: ordinary death and retained-mine trial (R2a)

Research preparation following [#353](https://github.com/ixylon88/DescentMaster-Revival/pull/353)
and the native comparison [#344](D1_NATIVE_RESPAWN_OBSERVER.md).
Tracking: [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).
Source pin [f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
DMR base 34cd2a21feff0fddebcdecbd28353c20c4a9dd91. **Protocol and
checker tested; no new retail respawn execution.** The previous one-life
mine-3 anchors are not eligible. R2b (subsequent exit and settlement)
remains a separate observation.

![The ordinary death experiment distinguishes the renewed ship from the retained mine and campaign](../research/figures/d1-retail-respawn.svg)

## Source boundary

- [GAMESEQ.C:1336–1392](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1336-L1392):
  one life debit; zero lives terminates, destroyed reactor selects a
  different continuation. The intact branch calls new-ship initialization
  and StartLevel, not LoadLevel or StartNewLevelSub.
- [GAMESEQ.C:580–617](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L580-L617):
  energy/shields 100Q, Q=65536; laser index and both selected weapons zero;
  base weapon ownership (1,1); all primary and non-concussion secondary ammo
  zero, concussion = 7−difficulty; killer −1; passengers zero; cloak and
  invulnerability timestamps zero. Clear flags 1,1024,2048,4096
  ([PLAYER.H:176–193](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L176-L193)),
  not the blue/red/gold key bits 2,4,8. Other flags are retained by this
  operation, not necessarily throughout an arbitrary interval.
- [GAMESEQ.C:1526–1589](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1526-L1589)
  and [1630–1675](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1630-L1675):
  ordinary player start, control/physics, appearance effect, matcen shutdown,
  selective transient removal, AI path reset, boss hit reset and timing
  baseline reset. This is **neither** a frozen mine **nor** a complete mine reset.
- [OBJECT.C:1657–1754](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1657-L1754)
  and [GAME.C:2959–2978](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2959-L2978):
  death explosion/drop when elapsed GameTime strictly exceeds 2Q; first
  explosion flushes input; use a subsequent confirmation. Early abort is
  a distinct reachable path. Normal world updates and death effects can
  change score, kills, objects and other states during this interval.
- [OBJECT.C:2222–2240](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2222-L2240):
  cleanup removes ordinary weapons, fireballs, debris and flagged exploding
  objects; proximity objects are exempt only from the weapon predicate.
  Do not assert no visible effects after StartLevel or that all objects
  remain unchanged.

## Capture protocol (private)

Use the actual unmodified Registered 1.5 stock mission, non-final normal
mine 1–26, single player, cheats off. Prefer mine ≥2 for nonzero previous
campaign credit, but a natural mine-1 case is valid. Choose difficulty
before the experiment; there is no skill-bonus restriction. Start a fresh
campaign if the existing save has only one life. No editor, modified
gameplay files or artificial score/life setup. Record executable/resource
identities privately, release banner, emulator build, configuration, input
mode, difficulty, mine, independent original-resource segment count and
route. Keep save/restore menu time distinct from game time.

1. Prepare C with at least two lives, live controllable ship, intact
   ordinary reactor and preferably nonzero score, an acquired key,
   nondefault weapon/ammo/laser or a passenger. Select a safe respawn area
   and a death location away from the reactor, untouched hostage/powerup
   witnesses and matcens if possible. Save C normally; export its bytes
   once. Preserve common C; never overwrite it.
2. A: continue directly from C without reloading. Let the pilot die once
   from ordinary gameplay while the reactor remains intact. Do not shoot
   after C. Wait for the explosion and then confirm once. Take death and
   respawn screenshots. Immediately after controllable respawn, without
   moving, firing, taking damage or collecting anything, save R_A.
3. B: terminate the game process, launch a new process with the same
   environment and restore an identical copy of C; repeat the same
   experiment. Take the two screenshots and save R_B once. Do not load either R.
4. Record separately for each run: no other deaths, no reactor destruction,
   no points/kill or robot births after C, no pickups, no after-spawn
   damage or equipment changes, whether a hostage was aboard, any visible
   change in door/trigger/factory state, and elapsed/confirmation route.
   Distinguish observed, unknown and not applicable. If collateral
   explosion changes the ledger or other quiet-case prerequisites are not
   met, keep the genuine files and qualify the test; do not edit or discard
   evidence to achieve a PASS. A repeat with a quieter route is optional.
5. Export the three saves and four screenshots privately. Suggested ZIP:
   C.SG0, A/R.SG1, B/R.SG1 (any one slot digit), A/death.png,
   A/respawn.png, B/death.png, B/respawn.png, README.txt (include common
   SHA-256 and capture statements, independent segment count), and
   SHA256SUMS.txt covering every other member exactly once (lowercase
   hex, two spaces, member name). Additional bounded evidence members
   allowed. Do not publish files, screenshots, pilot names or private
   fingerprints.

## Observables and limits

Given C and each R independently, under the quiet-case conditions:

| Projection | Expected |
|---|---|
| Current level, source mission, difficulty and pilot | Same anchors |
| Reactor | Saved destroyed flag = 0, one live control-center object; same slot/signature/type/id/segment |
| Lives | R = C−1, C≥2 |
| Current score and entry score (last_score) | Both unchanged, not rebased to C.score |
| Kills and original robot/hostage denominators (local and total), credited rescues, starting level | Unchanged |
| Local passengers | Zero (a positive loss witness only if C had passengers) |
| Ship-local equipment | Reset exactly as above |
| Keys and other non-cleared bits | Retained under stated conditions |
| Time | Positive Δtotal = Δlevel, so total−level projection unchanged |
| Optional selected untouched object slots | Same signature/type/id in the same slot; valid live segment; movement allowed |

A and B may have different elapsed intervals and positions at capture.
Use absolute clocks hours×3600Q + fractional fixed-point field within
non-wrapping observed hour-byte domain, not raw GameTime equality.
The previous historic hour carry (LVL-01) cancels within a mine.
Frame-phase observations in [#352](D1_RETAIL_NORMAL_HANDOFF.md) remain:
elapsed player time need not be exactly elapsed GameTime. A capture
cannot prove the whole path, instantaneous boundary, continuous identity
lifetime, unchanged AI, exact pose (resource start pose not compared),
every object, or unchanged wall/trigger/factory state. A retained
snapshot signature is not absolute lifetime identity; see [#177](https://github.com/ixylon88/DescentMaster-Revival/pull/177).
Choose optional live witness slots independently before trial. A moved
robot is allowed; its death or recreation is not a quiet retained witness.
An empty witness list is not proof of complete world retention.
Nonzero score/key/equipment/passenger baseline discriminators are printed
independently rather than fabricated. A mismatch is incomparable to this
quiet model, not automatically a DOS or port bug. Even a numerical PASS
requires independent review of the report/screenshots and capture route.

The read-only checker reuses the bounded v7 layout probe with explicitly
supplied independent segment count from the original resource. The full
layout must reach exact EOF; after fixed header 0x143F, skip the counted
object (264 bytes), wall (24), door (16), trigger (54) blocks, then
36 bytes per segment; the next signed 32-bit field is
Fuelcen_control_center_destroyed
([STATE.C:707–742](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L707-L742)).
Read only the bounded object identity fields from OBJECT.H and packed layout.
PNG presence/signature and digest verification are not image interpretation.
No auto-detection of game release from v7, no general save validation or
editor write admission. The checksum manifest is self-consistency, not
a trusted provenance or authenticity certificate.

## Executed preparation checks

Python 3.12.16: positive artificial anchor pair, hour rollover,
25 negative controls and archive positive plus four negative controls
passed. Synthetic bytes are not playable saves. Reused the private
previous #353 handoff archive only for locator calibration: the three
mine-2 outgoing anchors return 1, both mine-3 arrival anchors return 0.
Exact-layout candidates were 403 and 498 segments respectively,
the latter also reported independently by the previous trial. Inferred
counts in calibration are not an independent resource oracle for R2a.
The prior post-arrival anchors each have one life, explicitly ineligible.
No new original DOS respawn, no WSL2 / instrumented DOS execution, no
Win64 execution, no new DOS or Win64 defect established. Existing
[RSP-01/DOS #81](https://github.com/ixylon88/Descent/issues/81),
[KI-17/DOS #26](https://github.com/ixylon88/Descent/issues/26) and
[Win64 #258](https://github.com/ixylon88/Descent-Win64/issues/258) remain
separate; no new status assertion about their fixes.
See [tool usage](../../modern/tools/README.md#registered-dos-15-ordinary-respawn-r2a).
After R2a, continue a separately anchored ordinary/secret exit (R2b),
preferably with positive hostage credit or natural extra life if feasible.

## Actual Registered DOS 1.5 R2a observations (PR #355)

Two private original-game archives, supplied on 31 December 2026 after
#354; neither the retail program nor its assets were run/read again in
this research session. SHA-256 manifest coverage and member integrity
independently verified (16 + 28 members); common-save hashes agree with
each report, and the reported HOG/PIG hashes match the separate I0/I1
input manifest. Actual external binary/resource hashes and fresh-process
events are report evidence, not independently re-hashed files here.
Original Registered v1.5 (5 January 1996), stock mine 1, skill 2,
285 segments reported independently counted from the original resources
with DescentMineIndex. Linux x64, Node 24.24.0, emulators 8.5.3 (DOSBox),
pngjs 7.0.0, SVGA S3, 32 MiB, normal core, 32,000 fixed cycles, keyboard,
no sound/network, diagnostic code pin
[Win64 3281748c808c](https://github.com/ixylon88/Descent-Win64/tree/3281748c808c59d747f54e8cc720b6e6dcbb4954).
Separate disposable installations, direct A continuation and fresh
process B loading identical C according to trial record; R never came
back into a game. No editor or cheats. Images reviewed independently,
including the death prompt and return to the cockpit (briefly retained
SHIP DESTROYED text and appearance effect). HUD extra-ship icons are
not the saved total life byte. The pre-C flight screenshot may precede
the last ammunition expenditure; saved C is the numeric anchor.

![Quiet and collateral respawn outcomes and the separate instrumentation qualification](../research/figures/d1-runtime-evidence.svg)

### Quiet pair: old ship lost, mine retained

The existing #354 strict checker passes unchanged with four optional
witness slots (20 powerup, 25 robot, 34 and 35 hostages) in both branches.
The saved active reactor flag is 0, one same reactor slot/signature/id/
segment in each C/R. All 38 robot snapshot identities are retained; all
four optional witnesses retain slot/signature/type/id, not necessarily
pose. The confirmed ship returns from segment 12 to segment 0. No new
kill/birth, score, or pickup in the reported interval; no ship input
until confirmation. The last missile was already present in C; own
splash damage is consistent with the route, but unobserved as a causal
event. No hostage aboard, no key in this control.

| Saved field | C | A/R | B/R |
|---|---:|---:|---:|
| Lives | 3 | 2 | 2 |
| Score / entry | 200 / 0 | 200 / 0 | 200 / 0 |
| Kill ledger local / total | 1 / 1 | 1 / 1 | 1 / 1 |
| Local / total time (each clock, raw) | 912843 | 1122163 | 1107958 |
| Energy (raw) | 5865472 | 6553600 | 6553600 |
| Shields (raw) | 486683 | 6553600 | 6553600 |
| Concussion | 0 | 5 | 5 |
| Key bits | 0 | 0 | 0 |

Elapsed 209320 and 195115 raw (3.193970 and 2.977219 s),
exactly equal local/total increments separately within each branch.
The base selection/ownership, reset flags/timers/killer, zero passengers,
all other ledger fields satisfy the bounded model. As the entry score
is zero in mine 1, this is not a discriminating later-mine entry-score
or positive prior-campaign test. No natural passenger-loss observation.

### Collateral pair: the death interval is not a frozen world

**Expected rejection** by the unchanged quiet-case checker: score differs.
Do not discard this real outcome. Independent screen observations:
score 1,200 in the dying phase, 1,400 with +200 in the exploded /
confirmation-ready phase, still 1,400 after returning to live flight,
in both A and B. The saved ship starts in segment 133, returns to 0.
The red key bit (4) persists in all three saves. One matched robot
snapshot (slot/signature 18/18, type 2, id 3) is absent at each R;
no new robot identities; 34→33 records of type robot. The local and
total kill counts each increase by one, denominators stay 39/39
and hostage denominators 2/2 (credited rescues 0).

| Saved field | C | A/R | B/R |
|---|---:|---:|---:|
| Lives | 2 | 1 | 1 |
| Score / entry | 1200 / 0 | 1400 / 0 | 1400 / 0 |
| Kills local / total | 5 / 5 | 6 / 6 | 6 / 6 |
| Local / total time (each clock, raw) | 3536509 | 3751754 | 3765274 |
| Shield / energy (raw) | 779433 / 6324224 | 6553600 / 6553600 | 6553600 / 6553600 |
| Concussion | 6 | 5 | 5 |
| Key bits | 4 | 4 | 4 |

Elapsed 215245 and 228765 raw (3.284378 and 3.490677 s).
All four optional snapshot witnesses and the same intact reactor remain.
In the report the nearest robot was about 21 game units from C and
both branches flew backward before dying; this is not the measured
position at the death blast. No shots after C are reported, not an
assertion about every earlier projectile or unseen event.

Three distinct, **unpaired** supplementary controls Q/F/N preserve
the same one-life debit, base ship, intact reactor and mine-local
clock projection. The screenshot score increments and raw endpoint
ledgers agree:

| Case | Score transition | Kills | Lost robot slot/signature, id | Elapsed raw |
|---|---:|---:|---|---:|
| Q | 1200→1400 | 5→6 | 18/18, 3 | 495260 |
| F | 1200→1400 | 5→6 | 16/16, 3 | 221666 |
| N | 600→900 | 3→4 | 43/43, 4 | 199327 |

Each loses exactly one robot snapshot identity and gains none. Q/F
retain red; N has no key and its anchor includes a fired missile, so
the damage producer is particularly ambiguous. Q's return screenshot
still shows the transition; the subsequent actual R save is the live
numeric anchor. Neither endpoints nor screenshots prove exact target
lifetime, instantaneous causality, geometry or all intermediate events.

Source mechanism:
[OBJECT.C:1697–1728](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1697-L1728)
dispatches the player blast at the death transition;
[FIREBALL.C:307–317](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L307-L317)
assigns maximum damage 50Q, radius 40Q, force 150Q and player parent.
[147–215](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L147-L215):
successful effect allocation, eligible recipient, strict range and
visibility before falloff damage/force, robot kill and player score
credit. [COLLIDE.C:1233–1272](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1233-L1272)
subtracts damage and increments both kill counts on the lethal transition.
This explains a reachable producer consistent with the screenshots,
not a traced assignment of the observed death to that producer.
The result supports the existing native [Win64 #233](https://github.com/ixylon88/Descent-Win64/issues/233)
audit and its already documented #234 regression, not a new DOS bug
or a newly tested port result. The important checkpoint obligation:
book death-interval score/kill changes before the later ship reset;
never revert them to the pre-death snapshot or apply the blast twice.

### Independent checks and remaining scope

Python 3.12.16: strict #354 quiet pair PASS, collateral pair deliberately
rejected by that same quiet rule. New
[scoped follow-up checker](../../modern/tools/verify_d1_runtime_evidence.py)
uses independently observed score increments and expected missing robot
snapshot identities, checks increments in **both** kill counts, rejects
a life-credit threshold crossing (outside these runs), and then invokes
the intact #354 ship/ledger/time model on that explicitly projected
baseline, without adjusting or rewriting any game data. Two collateral
branches and three unpaired supplements pass. Artificial positive and
six semantic negatives pass. No unobserved event is fabricated. In all
seven post-death saves the reactor is intact; the returned ship is in
segment 0 with base inventory, full shield/energy and one fewer life.
No positive passenger-loss or later-mine prior-ledger witness in R2a;
R2b ordinary/secret handoff still pending, preferably with naturally
rescued hostage or extra life if practical. No new DOS defect.
