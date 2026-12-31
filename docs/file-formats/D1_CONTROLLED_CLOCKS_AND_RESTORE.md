# Controlled DOS I1 timing and I2 restore: clocks, effects and campaign accounting

Research follow-up to [#360](D1_I1_REPLAY_ALIGNMENT.md) and
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
Two private archives were independently read and checked: controlled
I1/I2 (8 routes × 3 process captures), then I1 timing (12 roles × 3).
This is a fixed-cycle DOSBox experiment with a virtual host clock, not
released retail playback or native Win64 gameplay. The two packages
overlap in the reference/witness routes and are cross-qualified at the
earlier observation granularity; do not treat 60 captures as 60
independent statistical observations of one effect.

## 1. Provenance and observation contract

- DOS historical source
  [f6fb1c30a067](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1),
  reference dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac, experiment
  [01ef2ff74fb4](https://github.com/ixylon88/Descent/tree/01ef2ff74fb410b65e70b702272f0219043c19e6),
  original DMR decoder 6c8e276c5858486366aece2051455518288ad5e9.
  All three I0 reports byte-identical across the two packages and
  the earlier I1 replay. Seed bytes, reported executable/resource
  identities and configurations match the earlier role-specific inputs.
- Producer checkout
  [Win64 44d638ab6d45](https://github.com/ixylon88/Descent-Win64/tree/44d638ab6d457beef34e65719570ccefd025d6dc).
  See [complete capture instructions](https://github.com/ixylon88/Descent-Win64/blob/44d638ab6d457beef34e65719570ccefd025d6dc/docs/dos-comparisons.md#controlled-dos-clocks-and-restore-i1-and-i2)
  and [timing relinks](https://github.com/ixylon88/Descent-Win64/blob/44d638ab6d457beef34e65719570ccefd025d6dc/docs/dos-comparisons.md#separating-i1-timing-effects).
  Linux x86-64, Node 24.24.0, Python 3.12.16, emulators 8.5.3,
  pngjs 7.0.0, UTC, fixed 32000 cycles.
- [Virtual clock](https://github.com/ixylon88/Descent-Win64/blob/44d638ab6d457beef34e65719570ccefd025d6dc/tools/diagnostics/dosbox/guest_clock.cjs):
  eight backend clock reads per virtual ms. Wait triples contain
  requested delay, virtual endpoint and backend wake count.
  [External sampler](https://github.com/ixylon88/Descent-Win64/blob/44d638ab6d457beef34e65719570ccefd025d6dc/tools/diagnostics/dosbox/dos_samples.cjs)
  records changed projected guest values at backend yields, not
  every read/write/instruction or settled state. No guest-memory
  writes by the sampler. Link-map offsets and player anchor locate
  the data group. Equal declared virtual waits are not necessarily
  equal native step sequences or polling events.
- For each role/route both sampled runs have identical complete
  exports; sampling-disabled (blind) captures match all shared
  exported files, including schedules, saves, screenshots, trace
  and score files where present. Blind suppresses only external
  sampling, not the internal witness. This supports read-only
  observation repeatability **under this test clock and exported
  fields**. It does not prove complete hidden-state equivalence,
  general non-interference or wall-clock overhead.
- The two I1 roles in the earlier controlled I1/I2 package are exact
  matches for the timing package at the original projection: remove
  only the extra timing subrecord, coalesce unchanged observations
  preserving the first timestamp, compare all other exports and
  shared map offsets. Independent DMR checker regenerates all
  2352 rows of the supplied frame table; missing render labels are
  not filled. Identity is not inferred from sample ordinal.

## 2. I1: isolate where native clock divergence starts

[GAME.C:1254–1297](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1254-L1297)
reads timer difference, optionally doubles it for turbo, assigns
RealFrameTime, then limits the release FrameTime. In this positive,
turbo-off release case, with Q=65536,

    step = max(floor(Q/150), min(raw, floor(Q/5)))
         = max(436, min(raw, 13107)).
    GameTime(after) = GameTime(before) + step

([GAME.C:3984–3995](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3984-L3995)).
The first raw difference is masked by the upper limit. The second
advance already differs, before the selected AI caller at rendered
frame 11. All first 12 observed advance rows have neutral controls;
the first nonzero selected control projection is at frame 27 in
each role. Later controls and positions need not remain equal.

| Role (module substitutions) | raw 1 | step 1 | step 2 | GameTime 11 | step 12 |
|---|---:|---:|---:|---:|---:|
| ref / alias | 13676 | 13107 | 3379 | 199640 | 2796 |
| link / game | 13675 | 13107 | 3381 | 199644 | 2796 |
| ai / ai-game | 13675 | 13107 | 3381 | 199644 | 2795 |
| fvi / fvi-game | 13675 | 13107 | 3384 | 199662 | 2798 |
| ai-fvi / idle | 13675 | 13107 | 3384 | 199662 | 2797 |
| armed / wit | 13675 | 13107 | 3384 | 199662 | 2806 |

Interpretation of paired controls:

1. **Name only**: original reference bytes reported equal under
   both filenames. All sampled states and saved bytes equal.
2. **Link only**: adapter linked, original AI/FVI/game objects.
   First difference raw 1 (one unit), applied step 2 (two units).
   No internal caller capture needed for divergence.
3. **Eight module subsets**: changing only FVI changes first
   raw/step/game at frame 2 in all four pairings; changing only
   AI yields first raw/step/game difference at frame 12 in all
   four pairings. Game/exit-export substitution preserves every
   sampled row in all four pairings. These are associations with
   the whole build variant and emulator scheduling, not
   instruction-level costs or a decomposition into additive costs.
4. **Matched selector**: idle/armed have equal program sizes and
   symbol maps; manifest reports exactly two binary offsets
   changing from slot 7 to 8. The initial typed objects are pickup
   7/7 and robot 8/8. All sampled rows through frame 11 agree;
   four export-enabled pickup variants yield explicit IDLE with no
   records, armed and wit yield complete 19-record traces. Their
   entire data-record/footer bytes agree, header selector differs
   (8 versus -1). Internal caller selection frame 11, robot 8/8,
   FVI HIT_WALL, segment 8 unqualified, as before. Both exact
   trace contexts/time and target coordinates agree with their
   external frame-11 sample. The matched pair first differs
   in raw/step/game at frame 12: 2797 versus 2806 raw step
   (9/Q s ≈ 137 µs simulation time). The original auto-selector
   and explicit armed variant first differ at frame 21.
   An idle reference cannot establish its internal visibility decision.
5. The ordinary ref/wit time difference at frame 2 is 5 raw
   (~76.3 µs), at frame 11 is 22 raw (~335.7 µs), and at the
   later save is +167 raw (~2.548 ms); shield delta -36 raw.
   This is a fixed-clock repeatable difference, not a measured
   elapsed overhead. Link claims and selector byte-difference
   report are not independently rebuilt from absent executable/
   object bytes; earlier intermediate-build provenance remains open.

The key constraint has improved from #360: same virtual input schedule
and reproducible projected results, but baseline/witness native
alignment fails at frame 2. The matched selector pre-boundary is
qualified, not the unmodified baseline. Do not compare later internal
decisions as if their earlier native states were identical.

## 3. New independent bug: noncanonical DGSS title bytes

Across the four game-module-only pairs all sampled rows agree.
The entire endpoint save byte differences are:

| Compared pair | Differing absolute file offsets |
|---|---|
| link / game | 24 |
| ai / ai-game | none |
| fvi / fvi-game | 24 |
| ai-fvi / idle | 25 |

All nonempty differences lie strictly after the common NUL in the
20-byte description field [8,28); the visible title and all other
bytes are unchanged. This is a real serialization defect, separate
from the actual timing differences. [STATE.C:331–385](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L331-L385)
uses strcpy to copy the selected description. [STATE.C:567–620](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L567-L620)
uses an uninitialized automatic 21-byte buffer and writes 20 bytes.
The trailing bytes are not initialized by the title copy; the
specific origin of their observed contents is unknown. No gameplay
effect or actual disclosure of personal data established.

[DOS #127](https://github.com/ixylon88/Descent/issues/127): target
a bounded canonical NUL-terminated title field in patch15a while
preserving layout/load compatibility. Do not silently normalize
unrelated unknown legacy bytes or old saves in the editor.
[Win64 #284](https://github.com/ixylon88/Descent-Win64/issues/284):
preventive audit linked to [logical-DIFF #177](https://github.com/ixylon88/Descent-Win64/issues/177);
current native file format is still open, not a demonstrated port bug.

## 4. I2: the old cooldown is not the restored cooldown

All six I2 routes use the reference binary only, external sampling
with blind controls. Independently link the actual arrival save
byte-for-byte to R2b A/N.SG4 and the late score save to Mine02-AB
C.SG4 (both private retail archive manifests also verified).
B writes a new slot; C mounts it as its first slot, D mounts it
as the second beside the arrival and restores over later play.
D and F readback slots equal the supplied target bytes. No new
internal AI hooks. A/B share the same sampled history up to
the saved clock and state. B adds one render (23 → 24) without
advancing the saved clock. The retained object/weapon projection
is independently decoded from exact mine-2 DGSS v7 layout.

Initial arrival score and entry 12075, 2 lives, counts local/campaign
kills 0/7, initial robots 64/103, rescues/initial hostages 0/4.
At save T=4342677, two player laser bolts born at T identified by
slot/signature/birth and matching parent identity. The saved
energy is lower by Q/2; next deadline A=T+Q/4=4359061.
A cancels; B writes and continues. C cold-loads B; D warm-loads B.
[STATE.C:1037–1043](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1037-L1043)
explicitly resets Next_laser_fire_time and Last_laser_fired_time to
GameTime, rather than restoring these independent clocks from disk.
[GAME.C:2269–2283](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2269-L2283)
blocks an alive player's future primary deadline within two seconds;
[LASER.C:1062–1094](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1062-L1094)
updates last call time, advances deadline by the weapon wait, and
debits energy on dispatch.

| Lane | First step raw | Old deadline minus actual press raw | New bolts | Energy delta raw |
|---|---:|---:|---:|---:|
| A cancel | 3051 | 10309 | 0 | 0 |
| B save-through | 3051 | 10305 | 0 | 0 |
| C cold restore | 13107 | 3277 | 2 | -32768 |
| D warm restore | 3193 | 84 | 2 | -32768 |

All four actual resolved primary presses are *before* the original
deadline; C/D accept the shot, A/B do not. In C/D the birth times
of both new bolt identities equal the observed press time, with
the old pair still present at that sample. The next deadline then
agrees in all four lanes. Thus comparing only the post-shot deadline
would miss the extra shot. This is measured confirmation of the
already documented historical reset contract
([temporal state](D1_RESTORE_TEMPORAL_STATE.md)), not a newly
discovered independent engine defect. Preserve pending logical
deadline and prior dispatch clocks for native DIFF continuation;
do not infer them from DGSS player record or infer missed shots
from deadline equality.

Warm restore D also shows a sample of saved GameTime with zero
entry/current score before the settled player projection. F shows
the same partial-publish pattern. In both, the first advance uses
the already sampled outgoing FrameTime and frame label. This
supports separating the restore transaction and its first
consumer from an intermediate sample. It does **not** show that
a gameplay consumer runs on that transient partial state; keep
existing [RST-09 / DOS #120](https://github.com/ixylon88/Descent/issues/120)
distinct.

![Clock divergence and cooldown restore](../research/figures/d1-controlled-clocks.svg)

## 5. Campaign accounting (I2 E/F)

E starts with the late mine-2 slot; F loads the same bytes from
the arrival. Entry score 11530 remains distinct from current
20530, local/total kills 16/24. First steps 12791 (cold) and 2870
(warm/outgoing). Settled restore sample matches the independently
decoded player/bolt fields, first native time increment and the
subsequent matching local/campaign accounting increment checked.
After idle to last-life loss, disposable DHS v1 file has score
20530, starting mine 1, ending mine 2, skill 2, kill ratio
floor(100×24/103)=23%, rescued ratio 0%, and seconds 248/249
respectively. [SCORES.C:409–428](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L409-L428)
uses campaign denominators and accumulated seconds, not entry score
or current-mine ratio. E/F terminal elapsed times are not equal;
same score is not a full terminal equivalence. Prior cumulative
projections and source-defined accounting are supported at these
specific conditions. No new score bug.

## 6. Reproduction (offline, no gameplay executable required)

The two new archives plus earlier I1 replay, R2b and Mine02-AB
must be provided privately. Do not commit any package, private
digests, images, traces, paths or pilot IDs. Separately checkout
the two original decoder files from DMR 6c8e276c5858 and the Win64
producer offline readers at 44d638ab6d45 (exact Git blob pins
checked in the DMR checker). Actual local Python 3.12.16:

```sh
python3 modern/tools/verify_d1_controlled_clocks.py \
  --timing "$PRIVATE_TIMING_ZIP" --clock "$PRIVATE_I1_I2_ZIP" \
  --replay "$PRIVATE_I1_REPLAY_ZIP" --r2b "$PRIVATE_R2B_ZIP" \
  --mine02 "$PRIVATE_MINE02_AB_ZIP" --pinned-tools "$PINNED_DMR_TOOLS" \
  --win-tools "$PINNED_WIN64_DOSBOX_TOOLS" --negative-controls
```

Actual PASS: 471+300 new manifest payloads and 48+12+11 earlier
anchor payloads; 36+24 run captures, repeat/blind checks, 2352
observed advance rows, six selected/idle dual-decoder checks
(one per export-enabled role, including four explicit idle
and two complete), four I1 endpoints, separate I2 byte anchors,
four cooldown consumers, two final score rows, five negative
controls and artificial title-tail positive. Pinned Win64
`clock_trials.py ZIP` and `i1_timing.py ZIP --previous ZIP`
also executed offline; reports independently agree. No executable
rebuild or fresh flight carried out in this review.

For further I3–I6: maintain separate common diagnostic epochs,
use matched native advances where established, qualify new
observer field reach and identity, retain external-only blind
comparison, report native schedule differences rather than
forcing equality. Reuse the proven fixed virtual schedule for
bounded comparisons, not a claim of retail timing or instruction
cost. References: [DOS #50](https://github.com/ixylon88/Descent/issues/50),
[Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).
