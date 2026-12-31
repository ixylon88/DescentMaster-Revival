# I4: external lifecycle and checkpoint observations

Follow-up to [I3](D1_I3_EXTERNAL_OBSERVATIONS.md) and
[research tracker #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
Five complementary packages, 42 routes, two sampled repetitions and a
sampling-disabled control per route. Distinguish the live state before
saving, any mutation caused by saving, the DGSS projection, the restored
state before positive simulation, and the first subsequent consumer.
Identical input schedules do not establish native tick equality.

![Five lifecycle observations and their checkpoint boundaries](../research/figures/d1-i4-external-lifecycles.svg)

## Provenance and scope

Historical source pin [f6fb1c30a067](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
All observations use the same source-built I0 reference program
(SHA-256 `bcac1725cc9b20a6e78b1fbbdebad795c7a0c335ba225a5fe66322e261d2cf66`),
not the retail executable, with a read-only external observer at emulator
yields. Node 24.24.0, Python 3.12.16, emulators 8.5.3, pngjs 7.0.0,
fixed 32000 cycles, UTC, eight virtual clock reads/ms.

| Package suffix | Producer PR | Exact producer commit | Retail / earlier seed |
|---|---|---|---|
| Door | [#287](https://github.com/ixylon88/Descent-Win64/pull/287) | `5f9d7a5aa2d61d0bf80fcc6696866444a8cbf742` | R2b/B/L15.SG1 |
| Factory | [#289](https://github.com/ixylon88/Descent-Win64/pull/289) | `92c27031bdec2f3985d389cd7ebc3cf324d4f4e5` | Mine02-AB A/N.SG4 (mine 3 arrival; pilot pose adjusted on disposable copy only) |
| Explosion | [#290](https://github.com/ixylon88/Descent-Win64/pull/290) | `e94dc272ab20a53d42cb004d7d61f96bf7e2c399` | I3 TURN.SG0 |
| Boss | [#292](https://github.com/ixylon88/Descent-Win64/pull/292) | `bb5e16b35219ce05d458eb7094392975b79d6d75` | Mine27-AB start.SG1 and A/B exit.SG2 |
| Reactor | [#294](https://github.com/ixylon88/Descent-Win64/pull/294) | `16dc45c6a9ddd88765c71afcd830b2bef99cb67b` | R2b/A/L20–22.SG2 and T/A/reactor4.SG9 |

The integrated offline reader set at the last pin retains the previous
readers; all 26 tool blob IDs checked before execution. Private input
files and guest binaries are not included. No guest or native C++
executable was rebuilt or run during this offline review.

All times below are raw signed 16.16 units, Q = 65536 per second, except
explicit displayed seconds or converted durations. A warm route can
contain both outgoing and restored epochs. The first positive step may
belong to an outgoing frame; a restored field observed before advancing
is not evidence that a consumer used an intermediate restore state.

## 1. Automatic door: actual historical DW-01

Walls 2/3 (segments 30/201), 11-frame clip, Q opening duration.
Activation T=3362222, save T=3388044 (elapsed 25822); both sides opening,
clip frame 4. Cold projection retains the opening timer exactly before
the first positive step. First steps through/save/cold/warm:
4829/4831/13107/4704, respectively.

Uninterrupted elapsed time from activation:

| Observed boundary | Elapsed raw |
|---|---:|
| Passage flag (frame > 5) | 40396 |
| Waiting | 60472 |
| Front enters closing | 329500 |
| Both closing | 331309 |
| Passage blocked | 365819 |
| Closed | 390190 |

At entry to waiting, the timer is already 60472 (0.923 s); the elapsed
wait until the observed front transition is 329500 − 60472 = 269028
(4.105 s), not a fresh five seconds. Other observed entry timers:
59660, 61997, 62185. The strict comparison is > 5Q.
[WALL.C:601–635](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L601-L635)
writes zero to the next active-door slot rather than the current timer.
This is the existing [DW-01 / DOS #44](https://github.com/ixylon88/Descent/issues/44),
now independently supported by runtime evidence; not a new issue.
[Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182) tracks
the corresponding audit. The temporary front/back closing asymmetry
matches [WALL.C:948–968](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L948-L968).
No obstruction or linked multi-part door test here.

## 2. Two robot factories: saving changes the living world

Stations 213/214, crossing 320→319 at T=16381192, first update 2683;
grid checkpoint 16391617. Both robots born at 16415019 uninterrupted
(33827 after activation, strict > Q/2). Both complete by 16528806.
Checkpoint-route births 16415160 (save), 16416155 (cold), 16415504
(warm). First object 129/signature 154; second slot 131/130/132,
signature 155. Creator tags 0/1 identify the distinct stations; robot
denominators 79/182→81/184, capacities independently 5Q→4Q.
The warm route generates the pair, rewinds, and produces it again in the
restored epoch, not four credited robots on one timeline.
See [FUELCEN.C:647–765](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L647-L765).

At the exact same GameTime 16426101, before save both children have
(type, control, render) = (11,1,6); after save both (1,1,1).
Identities, station timers and counters remain the same; the unsaved
control still has the morph state at this time. The state transition
occurs without a positive simulation step.
[STATE.C:687–708](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L687-L708)
explicitly completes active morphs in the live object array before writing
it. This is a legacy save-side effect, not a new accidental source
defect. Likewise the boss helper 311/9555 finishes morphing on its save
at unchanged time. For a logical DIFF, retain the morph phase, context
and object identity, and avoid implicit completion on merely saving.

## 3. Delayed explosion: pending random decision differs after restore

One salvo is nonlethal, two kill robot 8; score +200 exactly once and
both kill counters +1 before the item decision. Uninterrupted:
kill 752886, breakup 768774, retire 798128, hull gone 801168, expire
825941, fireball gone 828313. Saves: pending delay 758456, visible
fireball 774343, after hull 804364. Restore of the pending-delay save
(cold and warm) yields an additional energy item (ID 1, signature 135,
slot 62/66). All other routes (including visible and after-hull
restores) do not yield that item. No duplicate score or kill credit.

[FIREBALL.C:1046–1132](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1046-L1132)
separates delayed breakup, random item choice, hull retirement and
effect removal. The global RNG state is not serialized by the legacy
[save routine](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L658).
The observed difference is compatible with this limitation; no
isolated seed or draw-by-draw causal comparison is available.
No general claim about the probability of drops after loading.
A differential save must preserve pending decisions and their
appropriate random stream, not replay already credited kills.

## 4. Boss: independent clocks and a terminal edge

Mine 27, Insane: teleport interval 8Q, cloak interval 10Q,
duration 7Q, gate interval 3Q. Teleport only in the strict middle third
of cloak, hit advances the teleport clock by 2Q and the firing clock
credit by 4Q (inferred from clock changes). Direct: two jumps
44→38→37, four births, one retry; cloak route includes 44→44 with a reset
teleport clock (same segment need not mean no jump), four births,
two retries. Counts differ after restore.
[AI.C:2490–2518](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2490-L2518);
[AI.C:2548–2578](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2548-L2578).
A failed gate sets Last_gate_time = GameTime − 3*interval/4
(remaining interval/4); a success sets it to the current time and
increments both robot denominators
([AI.C:2115–2188](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2115-L2188)).
Do not infer unique internal callers solely from externally sampled clocks.

Two existing retail death checkpoints have saved ages 376186/334806.
First destruction brackets death ages 389293→395201 and
390816→396152 (6Q = 393216); countdown 30→29 and no additional boss
score. The deathB route has three other credited kills, not necessarily
boss kills. The terminal roll and Q/4 explosion scheduling are separate
([AI.C:2423–2440](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2423-L2440)).
Sound flags already set in the saved roll; sound disabled, no audio test.

A **separate native** checkpoint validator defect
([Win64 #291](https://github.com/ixylon88/Descent-Win64/issues/291))
was identified by producer #292 (late roll crosses obsolete cloak
deadline; rejection at tick 601), fixed by [#293](https://github.com/ixylon88/Descent-Win64/pull/293)
at `148f8399466fa081067c77e73be93c2a398bd016`, merged
`2d745b41856150efafd2c806015f61bafbdfb6ea`. The producer reports VS 2026,
52 CTests on package 0.0.118-30. Not a new historical DOS bug,
not a new native execution in this review.

## 5. Physical reactor: two clock domains, one destruction credit

Reactor identity 70/70 (type 9, subtype 25). Direct route fires two
additional pilot bolts; idle fires none but existing projectiles kill
the reactor; intact route with two volleys does not destroy it.
Score 1800→6800 (+5000 once), unchanged kill counters. The live save
at 4054896 retains two in-flight bolts and next-fire value 27126;
the destroyed/opening save at 4091583 has countdown station elapsed
26447, door elapsed 21269.

At destruction in direct (T=4066011), countdown station already 5242
while the exit door elapsed is 0. The station uses raw RealFrameTime;
the door, reactor firing and GameTime use bounded FrameTime.
[GAME.C:1263–1289](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1263-L1289),
[FUELCEN.C:808–810](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L808-L810),
[CNTRLCEN.C:286–340](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L286-L340).
Six selected countdown advances have unequal raw/bounded steps:

| Example first step | Raw | Bounded | Station before→after | Door before→after |
|---|---:|---:|---|---|
| After | 15537 | 13107 | 30783→46320 | 25679→38786 |
| Late | 15680 | 13107 | 26447→42127 | 21269→34376 |

For the nonautomatic exit both faces have the opened flag at terminal
frame 14 while state remains Opening and active-door entry disappears.
This matches [WALL.C:623–626](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L623-L626);
the phase alone is not authoritative. No harmful consumer demonstrated.
Countdown display: 50 − 5*skill − floor(timer/Q), Hotshot 40→39,
Trainee 50→49, Insane boss 30→29. No escape or expiry witnessed here.

## Independent verification and limits

[Verifier](../../modern/tools/verify_d1_i4_lifecycles.py) checks bounded
manifest membership/hashes, exact reader blobs, earlier anchors, per-route
sample repeats and blind endpoint exports, independent little-endian DGSS
projections and clock epochs, phase transitions and ownership effects.

| Package | Manifest payloads | Captures | DGSS anchors | Positive steps |
|---|---:|---:|---:|---:|
| Door | 197 | 15 | 7 | 1045 |
| Factory | 275 | 21 | 10 | 631 |
| Explosion | 388 | 30 | 15 | 771 |
| Boss | 350 | 27 | 13 | 961 |
| Reactor | 425 | 33 | 15 | 164 |
| Total | 1635 | 126 | 60 | 3572 |

Anchors: 42 initial, eight rewinds, ten newly saved endpoints; positive
steps count one sampled route, including outgoing warm epochs.
All five producer offline readers PASS; independent check PASS, six
negative controls reject mutated blind export, door pair, factory
generation, duplicate kill credit, gate time, countdown time.
See [reproduction command](../../modern/tools/README.md#i4-external-lifecycles).

Native producer reports (not independently executed here): 729 door
states, 46 paired factory states, 400 explosion restores, 843 boss
restores (11 teleports, 21 gates, four retries, 14 death timer samples,
23 negative controls), 169 measured reactor endpoints and 120 fresh
native trigger/door restores per difficulty. Time subdivision in the
native models is not one-to-one trace alignment (door long opening
intervals; explosion five long intervals per set and 40 adjusted ages
per set). No DGSS import or Windows UI equivalence established.
Neither these runs nor the external samples prove all internal FVI
calls/consumers, all lifecycle variants or full I4 coverage. No new
independent historical bug identified beyond the already tracked DW-01
confirmation. Existing [Win64 #176](https://github.com/ixylon88/Descent-Win64/issues/176),
[#177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182) and
[#183](https://github.com/ixylon88/Descent-Win64/issues/183) provide
the relevant audit/continuation context. Keep the editor's byte-level
validation distinct from a native differential persistence contract.
