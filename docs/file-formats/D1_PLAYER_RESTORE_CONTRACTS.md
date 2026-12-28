# D1 player state, weapon clocks, input and feedback at restore

Pinned historical Registered Descent 1.5
[f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1);
current Win64 dev
[2239dafe52dcf0454df3cc4b8e5279a7d1c54584](https://github.com/ixylon88/Descent-Win64/tree/2239dafe52dcf0454df3cc4b8e5279a7d1c54584).
Continue [single-player transition contracts](D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md)
and [world-state restore contracts](D1_WORLD_STATE_RESTORE_CONTRACTS.md).
Scope: ordinary single-player mid-level v7 restore and bounded source
witnesses. Distinguish original behavior, deliberate legacy normalization,
unavailable continuation data, outgoing-lifetime leaks, and current port
compatibility policy. Neither original nor Win64 executable was run here.

## Snapshot and clocks

[STATE.C:658–682][save] writes mission and level pair, raw GameTime,
the player record and selected weapons, difficulty, cheat and turbo words.
[PLAYER.H:198–254][player] contains energy, shields, inventory, keys and
other flags, score and counters, start times for cloak and invulnerability,
and homing distance. It is not a serialization of all player-dependent
gameplay state. [STATE.C:868–926][restore] reads the clock before constructing
the level, overlays the player record afterward (the between-level path
has different ordering; see #309), and selects the stored weapons.
At [1038–1043][rearm] the restore explicitly rearms primary, secondary
and Fusion sound clocks relative to GameTime, cancels pending automatic
Fusion release and sets the previous laser call time to GameTime.

| Owner | DOS v7 persistence / initialization | Modern continuation requirement |
| --- | --- | --- |
| Player | Stored resources, selections, source timestamps, cumulative score, flags | Restore logical values without invoking pickup, award or new-ship actions |
| Flight/control | Saved object pose, physics and player; hardware input not serialized; cruise reset by player-position construction | Distinguish resolved tick inputs, pending logical edges, consumed edges, cruise setting and host device queues |
| Primary | Weapon selection stored; deadlines rearmed; Spreadfire toggle process-global | Preserve next and previous dispatch instants and alternation phase |
| Secondary | Weapon selection stored; rearmed; alternating side port process-global | Preserve pending requests, next deadline, side port and selection semantics separately |
| Flare | Separate absolute deadline neither stored nor rebased | Preserve remaining cooldown or explicit legacy neutral state, never outgoing timer |
| Fusion | Charge and pending release not serialized; StartLevel clears both; sound clock rebased | Preserve charge, deadline, pulse state, next self-damage/awareness and owner; do not infer from energy debit |
| Cloak and invulnerability | Stored flags and pickup start times paired with GameTime | Preserve active state, raw time domain and AI memory; distinguish natural expiry and reset |
| Feedback | HUD ring cleared; palette cleared; score popup and warning clock not fully cleared; sounds initialized from mine | Choose explicit logical UI continuation or neutral state, rebuild loops; do not replay consumed sound/score changes |
| Random state | Not serialized as shared C runtime stream; many consumers include presentation | Preserve independent stream states and order of future consumption; seed alone is insufficient |

[GAME.C:1240–1300][time] flushes device queues/Controls separately from
reset_time, which only establishes a new hardware sampling reference.
The sampled raw delta is doubled under turbo; RealFrameTime is assigned
before clamping FrameTime between raw 436 (150 Hz) and 13107 (5 Hz).
GameTime is accumulated, not the hardware stamp. In the ordinary frame
[GAME.C:3954–4049][phase], the previous FrameTime drives palette decay
and player-stat work before presentation. Cloak/invulnerability expiry
uses the current GameTime before the next sampled delta, and
rendering plays the homing warning before input. ReadControls performs
secondary/flare actions at that clock; GameTime advances, then objects,
stations and AI update and primary/Fusion actions dispatch. Hence the
same displayed clock is not sufficient to specify which action boundary
has passed. The previous frame duration is relevant to the former
pre-render work; not every host/render frame equals a fixed simulation tick.

The save hotkey is inside [ReadControls][savekey], before GameTime
increment and primary dispatch. A save is not necessarily a completed
logical tick. The active renderer also makes the thumbnail (STATE.C
625–650); earlier render-derived-state and morph investigations remain
applicable. New modern capture should not change live simulation.

### Input and cruise

[GAME.C:2870–2964][input] distinguishes held state and down-count;
primary/secondary combine held OR press; flares use press; bomb drop
consumes the count and temporarily selects the mine slot. The secondary
count is a queued request, not the number of successfully allocated
missiles, and the direct bomb path does not use the same gate as an
ordinary selected-secondary press. Secondary/fire and primary phases of
one frame observe different clocks. No new stock multi-request
reachability assumption.

[KCONFIG.C:2064–2079][cruise] keeps a logical Cruise_speed separate from
the held input. On a fully held keyboard sample at ordinary speed it
adds five percentage points per read, approximately twenty samples to
100 percent independent of sample duration. The thrust when manual
forward time is zero is proportional to the current percentage and
FrameTime. The ramp is a frame-count dependency (5 Hz -> 4 s, 60 Hz
-> 1/3 s, 150 Hz -> 2/15 s for full samples); at partial sample duration
and turbo the ratio can change. Player-position initialization
[GAMESEQ.C:1582–1590][position] resets cruise. A legacy cold start may
deliberately neutralize it; v7 cannot identify the previous cruise
percentage. That is a persistence/transition policy, not a separately
asserted new source bug.

Win64 [FlightSimulation][flight] tracks resolved and pending input
separately across zero/multiple ticks, caps accumulated drop requests,
and increments cruise per 60-Hz tick. Its [time function][flight-h]
is floor(tick*65536/60) implemented with quotient/remainder. Exactly
44 increments of 1092 and 16 of 1093 complete each logical second.
FlushControls for a menu retains elapsed fraction, momentum and Fusion
charge; Suspend clears queued time/inputs and cancels charge. Distinguish
pause, focus loss and deterministic load rather than using Suspend as
the restore implementation. At a completed-tick save boundary decide
whether unresolved external input is discarded; do not replay already
consumed edges or restore the host's raw keyboard/mouse queues.

## Primary catch-up and energy accounting (WPN-01)

[GAME.C:2270–2308][gate] rejects a future primary deadline only inside
an open interval of 2 seconds (flare: 1 s; secondary: 5 s). This guards
some stale-future times, not all past times. [LASER.C:1037–1108][laser]
captures weapon definition and difficulty-adjusted energy cost E,
sets nfires=1, rearms a sufficiently stale previous call, and loops
while next <= GameTime. For fixed positive wait w and supplied lateness
D >= 0, with no reset, resource shortage, rearm or auto-selection,
the number of due iterations is floor(D/w)+1. Every iteration adds
the firing return to rval and debits

    floor(E * rval / fire_count)

with saturation at zero. Thus, for n accepted returns of one each and
integer-divisible C=E/fire_count, the cumulative historical cost is

    C * n(n+1)/2, versus incremental C*n.

For nondivisible raw E preserve each integer division explicitly; the
triangular closed form is only exact for divisible cost. Ammo is
debited per iteration, not by cumulative rval. Admission conditions,
initial inventory, effective definition, change of selection, positive
wait, exact start/deadline and available energy bound reachability.
Successful bolt creation is not proven by a returned firing count. This
is a source logic defect, not an overflow claim (DOS #29 remains
separate). Ordinary cadence may never reach the same multi-salvo row
for every stock weapon; rapid-fire and lagged scenarios must be qualified
with actual table data.

Earlier Win64 synthetic DOS clock fixture
[CSV row 593][oldlaser] supplies difficulty 0, dt=32768, now=32768,
energy=6553600, previous/next=0, held fire and records three returns
and energy=6160384 (100 -> 94 units). This dt of 0.5 s is outside the
normal DOS FrameTime limiter. It confirms the arithmetic of the
supplied fixture, not a naturally occurring retail 2-Hz flight.
The independent checker re-reads this row among 4500 clock rows
(101 with more than one returned salvo) without running that fixture.
The port's [FireSalvos][wlaser] explicitly preserves cumulative-cost
behavior. Its normal fixed 60-Hz cadence constrains catch-up; choosing a
corrected debit for other modes still requires explicit compatibility
qualification. A new restore should retain the two clocks/phase, not
compensate by injecting ammunition, energy or old shots.

## Fusion: pending action versus resident charge (WPN-02)

[GAME.C:4049–4113][fusion] takes a two-unit start debit only when
Fusion_charge is zero, advances charge and pays FrameTime, clamps
energy at zero, and sets automatic release to GameTime-1 on exhaustion
or GameTime+floor(FrameTime/2)+1 while charging. Release is allowed
when now+floor(FrameTime/2) >= deadline; the extra raw one prevents
releasing in that same ordinary positive-energy charge update.
Tint changes at charge >= 2 seconds, whereas overload self-damage
selects charge > 2 seconds, and warmup/overload pulse gate is strictly
next_sound < GameTime. The sound request may accompany a gameplay
awareness event or self-damage and also advances RNG. Neither audible
PCM nor an already consumed sound request is proof of a pending action.

Switching off Fusion clears the pending release timestamp but not
accumulated charge. [WEAPON.C:312–349][select] rearms selection; the
discharge path [LASER.C:1177–1195][discharge] actually clears charge,
and [StartLevel][start] clears release and charge. Therefore returning
to Fusion may reuse a dormant old charge and skip a new two-unit
initiation debit (the previous initiation energy was already paid).
This is an asymmetric cancellation policy: no assertion that a refund
was intended or that this grants unearned total energy. Define whether
cancel discards charge or retention is an explicit suspended charge;
qualify compatibility. Prior synthetic DOS
[fixture 7 rows 1577–1586][oldfusion] reports raw 10922 charge before
selection change and on return; it was not rerun here.
[Win64 D1Fusion][wfusion] mirrors deadline-only deselection, with a
separate full Suspend and discharge path. Capture/restore needs the
resident charge and deadline as separate logical state together with
pulse timing, player energy, tint affected by charge, random state,
already consumed cues and the pending ship impulse boundary.

## Same bytes, different outgoing history

The following three owners are distinct from the deliberate rearm
policy in STATE.C. Their omitted state can be inherited from a later
part of the very session that is being replaced.

- **RST-05** [GAME.C:2285–2295][flare]: Next_flare_fire_time is not
  serialized or rebased. Given restored clock 10 s, outgoing deadline
  10.25 s blocks, 0 permits and 11 s permits at the exact stale guard.
  A neutral legacy initialization gives a deterministic rule but cannot
  reconstruct the actual cooldown of the original save.
- **RST-06** [LASER.C:1028,1080–1085,1156–1168][spread]: process-global
  Spreadfire_toggle is flipped at each accepted firing iteration;
  it selects one of two perpendicular spread patterns. Same selected
  weapon, energy and pose do not identify the next pattern.
- **RST-07** [LASER.C:1366–1409][port]: Missile_gun advances only on
  Concussion/Homing side-port attempts. Its parity selects a muzzle,
  and [GAUGES.C:1805–1848][reticle] reads this phase for reticle state.
  A successful birth is not required for parity to advance. Other
  secondary slots do not increment the same counter. The next muzzle
  can change FVI admission even if all saved fields are identical.

In Win64 [flare][wflare], [missile port][wport], and [spread][wspread]
are locally owned; runtime reset/new ship behavior and persistence are
different boundaries. Store logical phase rather than render output.
Do not infer either phase from remaining visible projectiles (shots may
hit, expire or fail admission). Legacy reset policy is not exact resume,
and the existing v7 layout cannot encode these missing values without a
separate explicit extension.

## Timed protection, awareness and random stream

[PLAYER.H][player], [POWERUP.C:527–553][powerup] and
[GAME.C:2078–2120][timed] establish separate cloak and invulnerability
flags, each with a start timestamp and a 30-second limit. Duplicate
powerup while active is rejected rather than refreshing the old start.
The condition is strictly GameTime-start > 30Q; equality remains live
even though the displayed remaining time is zero. On expiry the flag
clears and an off-sound is requested. Distinguish natural expiry from
ship/level reset and from activation on pickup. Restoring a saved active
flag/time must not call the pickup handler again (would change score,
timestamp, flags, AI cloak-memory and sound). The saved player
timestamp is not AI's own last belief/awareness state. The signed
GameTime boundary remains covered by DOS #29 and Win64 #175; our
bounded checks deliberately avoid overflow. No new correction to it.

[Win64 timed state][wtimed] pairs timestamps with active flags, retains
the exact 30-second equality and uses a defined native timestamp domain.
Its save plan must qualify where in a tick expiry runs, including last
hit vs expiry and any queued but not presented audio.

At [GAME.C:2153–2184][palette], a small FrameTime (< Q/16) always
consumes rand() even if all three palette channels are zero.
For 15-bit uniform supplied draws, the threshold is 8*FrameTime raw,
so P(decrement one)=8T/32768=16T/Q; expected decay is 16 tint units
per second in that regime before clamping. For larger frames the
integer amount is floor(16T/Q). This is a shared-stream dependency:
discarding a seemingly irrelevant palette draw may shift the next
AI/weapon draw. RNG calls also exist in Fusion recoil and pulses,
Vulcan spread, AI and object births. The save writer does not serialize
the C runtime stream; starting from a known seed does not identify
the number/order of consumed draws. Document this already known
legacy limitation, not a new random algorithm defect. Preserve
subsystem stream state (not just last output) in the native save and
record that cross-owner order is a separate compatibility policy.

Win64 [D1 random][wrng] uses owned streams and [D1Flash][wfade] explicitly
qualifies a clear-frame draw for Fusion. The port does not assert one
global historical stream equivalence. A first post-load matched
decision requires the same current state of every participating owned
stream and the same consumer order; derived cosmetic caches are not
the RNG state. No new DOS CRT or audio-driver execution.

## Feedback ownership

[HUD.C:154–316][hud] has a four-position ring with three usable lines,
duplicate suppression, a shared timer of 3 seconds after arrival
and 2 seconds after each expiry. Time decreases on HUD rendering and
expiry is strict < 0, removing at most one line per call.
**HUD-01**: full admission removes the oldest before duplicate
comparison. For [A,B,C] then C, the historical result is [B,C], not
[A,B,C] with refreshed time. This is separate from rejecting a duplicate
pickup, which might produce no message. The inspected Win64
[Post][wpost], [Queue test][wqueue], and [documentation][wfeedback]
explicitly preserve this ordering while aging messages at tick cadence.
A corrected mode should check duplicate before evict; retain
historical compatibility as a separate policy.

**HUD-02**: [GAUGES.C:806–828][warning] uses the per-render-page last
absolute beep timestamp and strict greater-than half delay. With
distance raw d >= 0, half-delay is floor(clamp(floor(d/128),Q/8,Q)/2);
rough interval 1/16..1/2 s, and the query is guarded by live state.
[init_gauges][gauges] resets draw caches but not last beep clocks,
and [state restore][restore] reads an earlier GameTime. For a restored
10 s and an outgoing last beep at 100 s, the active page can remain
silent until 100 s plus the interval. Cold and in-process load therefore
have different conditional warning requests; actual audible hardware
behavior not measured. Win64 [HomingWarning][wwarning] uses saturating
relative tick time and a pending cue, independent of render page and
host clock; clearing on new ship is implemented. Its native save policy
must decide age and pending-but-not-consumed output, not retain outgoing
renderer state. Saved homing distance is a previously computed query;
compare recomputation after the next weapon update and cloak/death
guards, before presenting sound. Do not equate active threat with
played sample.

**HUD-03**: [GAUGES.C:418–419,674–700][score],
[757–800][score-status], and [1179–1218][award] distinguish popup
score_display/score_time from Player.score and life credit. Adding
points extends the popup up to 4 s; draw paths decay it. Level setup
[GAMESEQ.C:1444–1488][level] clears message ring and palette, initializes
gauges but does not clear the popup accumulator. Loading a previous
player score can leave the outgoing increment visible or accumulate it
into the first later award; this is misleading presentation and not
a change of the saved score. [Win64 reset/feedback][wclear] clears both
popup fields; tick aging differs from draw. Decide whether logical
popup continuation is in the native save or explicitly starts neutral.
Never replay score credit/life award/sound to rebuild a HUD.

**AUD-01**: [POWERUP.C:427–468][keys] requests the pickup sample inside
each first-key case, then [569–575][keytail] requests it again when
used and sound ID is defined (ordinary SP). The network retained-key
branch differs. [DIGI.C:1126–1166][digi] has a commented-out historical
backend in the published source; counting identical calls is not an
audible-mix measurement. Win64 [feedback documentation][wfeedback]
already distinguishes this and requests one defined sample per accepted
key. No additional new bug is asserted for the port. Reconstructing a
key flag from state must not invoke either pickup request.

## Issue linkage

| Finding | DOS issue (patch15a) | Win64 audit |
| --- | --- | --- |
| WPN-01 cumulative catch-up energy | [#96](https://github.com/ixylon88/Descent/issues/96) | [#141](https://github.com/ixylon88/Descent-Win64/issues/141) |
| WPN-02 dormant Fusion charge after cancellation | [#97](https://github.com/ixylon88/Descent/issues/97) | [#141](https://github.com/ixylon88/Descent-Win64/issues/141) |
| RST-05 outgoing flare deadline | [#98](https://github.com/ixylon88/Descent/issues/98) | [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| RST-06 Spreadfire phase | [#99](https://github.com/ixylon88/Descent/issues/99) | [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| RST-07 side muzzle phase | [#100](https://github.com/ixylon88/Descent/issues/100) | [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| HUD-01 duplicate eviction | [#101](https://github.com/ixylon88/Descent/issues/101) | [#141](https://github.com/ixylon88/Descent-Win64/issues/141) |
| HUD-02 stale warning clock | [#102](https://github.com/ixylon88/Descent/issues/102) | [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| HUD-03 stale score popup | [#103](https://github.com/ixylon88/Descent/issues/103) | [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| AUD-01 duplicate key sample requests | [#104](https://github.com/ixylon88/Descent/issues/104) | [#141](https://github.com/ixylon88/Descent-Win64/issues/141) |

Use separate targeted patch15a fixes, with explicit policy and legacy
compatibility review. Changes in effective weapon costs, retained charge,
HUD queue policy and missing phase must not be silently applied to reference
dev/historical or the Win64 original profile. Existing signed clock #29
and previous transition/world-state defects are not duplicated.
A save that omits an entire RNG stream, cruise state, precisely rearmed
primary/secondary clocks or Fusion charge cannot be an exact continuation:
those previously noted deliberate/legacy limitations remain tracked
in the general save-plan audit rather than new independent bugs here.

## Reproducible witnesses and future runtime cases

Python 3.12.16; no game assets or original executable required.
From the repository root:

```sh
python3 modern/tools/verify_d1_player_restore_contracts.py
python3 modern/tools/verify_d1_player_restore_contracts.py --dos-root /path/to/Descent --win-root /path/to/Descent-Win64
```

The optional detached source roots must be the pinned revisions;
13 DOS and 21 Win64 Git blobs (including two previously committed
synthetic traces) are verified before using supplied paths. Read exact
Git bytes, including CRLF/legacy character encoding (KCONFIG.C contains
single-byte high characters; transcoded text exports can fail its
hash). No source files or trace assets are newly copied into the research
repository. Independent bounded cases: 2720 energy debits, 52432 due
schedules, 100 charge cases, 3 tint/pulse and 8 release boundaries,
196609 flare offsets, 16 phase combinations, 27 popup cases,
72 warning boundaries, 5461 HUD sequences (1224 different outcomes),
14 expiry cases, 42 protection cases, 4 cruise rates, 6000 fixed
increments, 8 edge states, 196608 palette samples, 24 symbolic key
cases. The optional Win64 reference read confirms prior fixture rows
only; it does not rerun the previous DOS synthetic harness. No actual
runtime result or new writer admission.

For [Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301):
at a predeclared quiet boundary record raw simulation/hardware clocks,
phase and old/new dt, selected weapon, logical input edges and their
consumption, pending fire counts, energy cost/return count/actual
admitted bolts, spread and side muzzle phase, charge/deadline/pulse,
timed protection and AI belief, RNG owner/state and first later draws,
logical feedback vs consumed audio. Include cold vs in-process repeated
loads with distinct outgoing histories; compare same inputs immediately
and on every following tick. Vary render rate independently of fixed
simulation rate for Win64. If a legacy omitted field makes reproduction
impossible, mark the observation explicitly not comparable or subject
to a chosen neutral policy, not a failed exact check of a field the
format cannot encode.

[save]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L658-L682
[player]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L198-L254
[restore]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L868-L926
[rearm]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1038-L1043
[time]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1240-L1300
[phase]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L4049
[savekey]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3575-L3576
[input]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2870-L2964
[cruise]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/KCONFIG.C#L2064-L2079
[position]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1582-L1590
[gate]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2270-L2308
[laser]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1037-L1108
[fusion]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4049-L4113
[select]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.C#L312-L349
[discharge]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1177-L1195
[start]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1666-L1670
[flare]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2285-L2295
[spread]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1028-L1168
[port]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1366-L1409
[reticle]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L1805-L1848
[powerup]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C#L527-L553
[timed]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2078-L2120
[palette]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2153-L2184
[hud]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/HUD.C#L154-L316
[warning]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L806-L828
[gauges]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L1265-L1288
[score]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L674-L700
[score-status]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L757-L800
[award]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L1179-L1218
[level]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1444-L1488
[keys]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C#L427-L468
[keytail]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C#L569-L575
[digi]: https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/DIGI.C#L1126-L1166
[flight]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/flight_simulation.cpp
[flight-h]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/flight_simulation.h#L86-L95
[wlaser]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_laser.cpp#L47-L82
[oldlaser]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/tests/reference/d1-laser.csv#L593
[oldfusion]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/tests/reference/d1-fusion.csv#L1577-L1586
[wfusion]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_fusion.cpp#L24-L77
[wflare]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_laser.cpp#L362-L375
[wport]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_laser.cpp#L406-L419
[wspread]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_laser.cpp#L889-L901
[wtimed]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_pickups.cpp#L24-L85
[wrng]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_random.h
[wfade]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_explosion.cpp#L116-L159
[wpost]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_pickup_feedback.cpp#L57-L68
[wqueue]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/tests/pickup_feedback_tests.cpp#L89-L105
[wfeedback]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/docs/powerup-feedback.md#L63-L76
[wwarning]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_homing.cpp#L35-L74
[wclear]: https://github.com/ixylon88/Descent-Win64/blob/2239dafe52dcf0454df3cc4b8e5279a7d1c54584/src/core/d1_pickup_feedback.cpp#L23-L55
