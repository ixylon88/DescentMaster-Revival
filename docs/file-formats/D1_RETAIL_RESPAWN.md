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
