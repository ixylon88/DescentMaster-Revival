# Registered Descent DOS 1.5: staged runtime comparison priorities

Continuation of [#349](https://github.com/ixylon88/DescentMaster-Revival/pull/349)
and the deferred research backlog [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
DMR base `554071de56c6c02b6ea492ff0db3df7314ad4f79` (both public CI
workflows for #349 passed). Historical source
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`, reference-build recipe
`dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac`. The merged Win64 dev at
planning time is `a487a59ffb987c3fb9008ec49c7a1a6fe1b1ce1d` (#266);
#349 executed the exact prior and candidate heads separately, not that
merge commit. Pin the actual Win64 build anew for each later comparison.

## 1. What is outstanding and why there are two lanes

The five historical round-trip saves and actual original-game reload
confirmations of [#193](https://github.com/ixylon88/DescentMaster-Revival/pull/193)
/[#194](https://github.com/ixylon88/DescentMaster-Revival/pull/194) remain
valid within their own scope; they are not a measured first-tick or
campaign-settlement comparison. The many host-native Win64 witnesses
are real runs of selected port owners, not runs of the retail DOS binary.
The static source bugs and independent arithmetic witnesses are not
unobserved hypotheses merely because retail reachability has not been
established. Do not equate any of these evidence levels.

Run two independent lanes. **R** uses the authorized, unchanged retail
Registered 1.5 game in the existing DOS/Windows VM; it needs no toolchain,
GitHub access, or source overlay. It can establish observed save/reload,
bonus, route, visible state and behavior. **I** uses the isolated
reference and instrumented DOS/4G executables and can only establish
observations actually exported by a qualified observer. Start R while
I is blocked; do not make a user-visible confirmation depend on the
private build environment. Retain the prior 86-group persistence matrix
and [15-family continuation projection](D1_CONTINUATION_PROJECTIONS.md)
as the authority for semantic dependency closure. The IDs below are
execution work packages, not new persistence-group IDs or a save schema.

![Two independent paths to historical runtime evidence](../research/figures/d1-historical-runtime-priorities.svg)

## 2. Order of work

P0 qualifies evidence, P1 informs campaign/checkpoint work with the
least extra machinery, P2 expands coverage of high-impact consumers,
P3 addresses cases needing specialized geometry, resource sets or long
boundary experiments. This is an execution priority, **not** severity or
an order to fix DOS bugs. The initial priorities are a research decision;
reorder when a prerequisite fails or a currently relevant port feature
needs a case. Each batch can stop at its first unexplained difference.

| ID | Priority / prerequisites | Controlled case and earliest discriminating observation | Existing research / tracking |
|---|---|---|---|
| Q0 | P0; none | Establish per-run binary and authorized resource identity, skill, emulator/cycle/input profile, initial pilot/save identity and isolation. Qualify output/observation limits. | [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [continuation protocol](D1_CONTINUATION_PROTOCOL.md), [Win64 #97](https://github.com/ixylon88/Descent-Win64/issues/97), [#141](https://github.com/ixylon88/Descent-Win64/issues/141) |
| R1 | P1; Q0 | Later normal mine, nonzero entry score, nonzero earlier kill/hostage totals. Save through and continue vs fresh reload of exact save, then normal exit and settlement. First compare saved entry/current score and active state at anchor, then actual bonus rows and handoff. | [#346](https://github.com/ixylon88/DescentMaster-Revival/pull/346), [#349](https://github.com/ixylon88/DescentMaster-Revival/pull/349), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| R2 | P1; Q0, R1 fixture | Repeat ordinary death/respawn before exit with intact reactor; then normal and secret transitions and separate final-mine control if reachable. Compare destroyed vs retained ship/mine state, actual passengers, bonus, route and time. Do not infer frame timing from UI. | [#343](https://github.com/ixylon88/DescentMaster-Revival/pull/343)–[#347](https://github.com/ixylon88/DescentMaster-Revival/pull/347), [#349](https://github.com/ixylon88/DescentMaster-Revival/pull/349), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| R3 | P1; Q0, disposable profile | Save selection/cancel, load cancel/confirm, game abort no/yes, new campaign; successful load/reload, profile unlock and high-score result with separate file identity. Compare filename/hash and UI before/after, do not introduce I/O faults in a real profile. | [#347](https://github.com/ixylon88/DescentMaster-Revival/pull/347), [#348](https://github.com/ixylon88/DescentMaster-Revival/pull/348), [DOS #115](https://github.com/ixylon88/Descent/issues/115)–[#125](https://github.com/ixylon88/Descent/issues/125), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#264](https://github.com/ixylon88/Descent-Win64/issues/264), [#265](https://github.com/ixylon88/Descent-Win64/issues/265) |
| I0 | P0; Q0; x64 Linux/WSL2 | Exact source staging, actual Watcom packed ABI, isolated relink, reference/witness startup, baseline graphics, five data-free target adapter cases. Separate manifests and executable hashes, no private Actions. | [DOS #50](https://github.com/ixylon88/Descent/issues/50), [#296](https://github.com/ixylon88/DescentMaster-Revival/pull/296), [#297](https://github.com/ixylon88/DescentMaster-Revival/pull/297) |
| I1 | P0; I0, Q0, matching data | Repeat the ordinary Level 1 AI visibility boundary capture; reference without trace, witness with structurally complete trace and actual caller identity. Alignment and non-interference qualification before extending hooks; compare reachable observations only. | [#288](https://github.com/ixylon88/DescentMaster-Revival/pull/288)–[#297](https://github.com/ixylon88/DescentMaster-Revival/pull/297), [Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178), [#185](https://github.com/ixylon88/Descent-Win64/pull/185) |
| R4 | P2; Q0 | Simple open/close/reverse door, collected key/hostage, optional robot generator, save/reload when stable. Observe presence/appearance and subsequent legal passage or interaction; no exact phase/timer claim from a screenshot. | [#321](https://github.com/ixylon88/DescentMaster-Revival/pull/321)–[#342](https://github.com/ixylon88/DescentMaster-Revival/pull/342), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183) |
| I2 | P2; I1; new scoped observer required | First completed save/restore consumer: absolute game clock, pending weapon deadline, current/entry score, previous campaign aggregates and capture side effects; isolate outgoing save/restore state and distinguish first observed consumer from first divergent field. | [persistence matrix](D1_PERSISTENCE_MATRIX.md), [W01–W05](D1_CONTINUATION_PROJECTIONS.md), [#346](https://github.com/ixylon88/DescentMaster-Revival/pull/346)–[#349](https://github.com/ixylon88/DescentMaster-Revival/pull/349), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| I3 | P2; I1; new ranked phase/identity observer | Fixed/raw time, draw publication vs AI consumption, awareness/cloak/path, ordinary collision and subsequent AI movement at matched inputs and controlled cadence. Distinguish frame-dependent behavior and actual state gates from defects. | [#259](https://github.com/ixylon88/DescentMaster-Revival/pull/259)–[#295](https://github.com/ixylon88/DescentMaster-Revival/pull/295), [Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141), [#150](https://github.com/ixylon88/Descent-Win64/issues/150), [#156](https://github.com/ixylon88/Descent-Win64/issues/156), [#175](https://github.com/ixylon88/Descent-Win64/issues/175), [#176](https://github.com/ixylon88/Descent-Win64/issues/176), [#178](https://github.com/ixylon88/Descent-Win64/issues/178) |
| I4 | P2; I1; scoped state/identity/clock observers | Door/trigger/factory/refire, explosions, morph, delayed death/drop, boss creation/teleport/death, reactor and countdown/escape. Compare phase, timer and actual consumer, stable identity/order, quota and lifetime including failed/no-op cases. | [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [native research #321–#345](README.md), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183) |
| I5 | P3; I1; qualified nested/field observer and independent geometry fixture | FVI-01–07, FVI-08 tilted transparent face, FVI-09 folded side: record actual nested candidate, provenance, retry, field-validity mask and caller consumption; then motion/impulse/retry response for that contact. Start with synthetic target cases before stock-mine reachability. | [#296](https://github.com/ixylon88/DescentMaster-Revival/pull/296)–[#300](https://github.com/ixylon88/DescentMaster-Revival/pull/300), [DOS #7](https://github.com/ixylon88/Descent/issues/7), [#34](https://github.com/ixylon88/Descent/issues/34)–[#39](https://github.com/ixylon88/Descent/issues/39), [#49](https://github.com/ixylon88/Descent/issues/49), [#51](https://github.com/ixylon88/Descent/issues/51), [#52](https://github.com/ixylon88/Descent/issues/52), [Win64 #138](https://github.com/ixylon88/Descent-Win64/issues/138), [#178](https://github.com/ixylon88/Descent-Win64/issues/178) |
| I6 | P3; I1; case-specific fixture and resource identity | Long or exceptional timing/count/overflow boundaries, resource/texture/audio compatibility, original shared RNG or full allocation limits. Prefer controlled target fixture or approved disposable test rather than hours of uncontrolled play; retail reachability separate. | [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [DOS #29](https://github.com/ixylon88/Descent/issues/29), [Win64 #175](https://github.com/ixylon88/Descent-Win64/issues/175), [#184](https://github.com/ixylon88/Descent-Win64/issues/184) |

All ten deferred groups in #301 are covered: build I0/I1; alignment Q0/I1/I3;
AI/timing I3/I4/I6; visibility/render/identity I1/I3; FVI provenance
and actual contact I5; movement response I3/I5; doors/lifetimes R4/I4;
resource/visual I6; save/restore R1–R4/I2/I4. The #343–349 follow-ups
(refill/respawn, score/campaign, reset, result and file owners) are explicit
in R1–R3/I2/I4. Preserve individual issue obligations; a passed batch
cannot close a whole group or every DOS issue. Priority I2–I6 needs new
case-specific instrumentation, not a wider claim for the existing I1
boundary observer. Movement and FVI numerical/root issues can be treated
in isolation if a verified target fixture is available; full gameplay
qualification remains separate. These priorities do not postpone an
already proven source fix if the patch and regression can be safely
validated independently on `patch15a`.

## 3. First concrete retail run R1 (no new build)

A short normal level after completing an earlier level is sufficient; do
not require a full campaign, a particular mission path, or a
change to a save file. Use Registered DOS 1.5, difficulty 2–4 (the skill
bonus is active; use the same difficulty in all branches). Prefer a mine
with readily accessible exit and a manageable repeatable route. If a
suitable authorized existing save is used, provenance must include the
actual level and that the entry basis and cumulative counters are
nonzero; otherwise start naturally from a preceding level. A read-only
analysis of a compatible save is allowed after the applicable format
and resource checks; no new editor admission or guessed offset. If an
internal field is not accessible, label it unavailable rather than
setting it to zero. See [PLAYER.H:233–255](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L233-L255),
[STATE.C:671,899–903](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L899-L903),
and [GAMESEQ.C:1059–1094](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1094).

1. Work with a disposable copy of the game directory or VM snapshot,
   including pilot and save slots; keep an untouched copy outside every
   run directory. Establish actual retail binary/data hashes privately;
   record VM/emulator, version, settings, control setup and difficulty.
   No altered score, handicap, cheats, demo playback or debugger.
2. Enter the later mine, collect or earn points in a stable ordinary
   live flight state; note current score, lives, weapons/shields, energy,
   hostage count and level where visible. Avoid an active morph, death,
   briefing or exit for the first ordinary comparison. Save once. Wait
   for completion; copy the **actual resulting slot bytes** outside the
   run and hash them. Capture visible post-save status; historical save
   may change live state through thumbnail/morph processing. This is the
   shared save-through boundary.
3. **A (SAVE-CONTINUE)**: continue without loading, performing a simple
   route to the normal exit. Record visible score prior to exit and all
   actual bonus rows, final score, route and next mine. Record any newly
   killed robot/collected hostage, damage, death or other deviation.
4. **B (FRESH-RELOAD)**: run the unchanged retail program from an
   independently copied installation and pilot, restore the exact slot
   from step 2; verify its SHA-256 before restore. Record visible state
   immediately, repeat A's route/actions as closely as possible and the
   same milestones, then the actual result rows and next mine. No
   overwriting A's or the reference slot. If a VM snapshot instead
   controls the process, separately document whether it resets process
   state; snapshot resume alone is not a game-file reload.
5. If practical, repeat B once from the same immutable bytes; for precise
   non-interference add a distinct **C (NO-SAVE)** run starting before
   capture with matching state and controls, but no save. A vs B measures
   restore after capture; C vs A concerns capture itself. C is not
   necessary for initial R1 and is not interchangeable with A. Do not
   create extra in-game saves solely to inspect intermediate state while
   making an exact claim about no added capture effects.
6. Record field availability and source (screen, validated read-only
   save data, actual instrumented event, inference). If the two manual
   flight paths earn different points or alter damage/passengers, compare
   each eligible bonus row against that path's own inputs; mark between-run
   comparison incomparable or incomplete for affected rows. Do not call
   a difference at the menu a first-tick discrepancy. Compare the skill
   component when both entry and prebonus score are independently known;
   integer formula from #349, not elapsed minutes or Win64 tick count.
   Save/high-score changes, if any, stay in the disposable directories.

Requested minimum observations (one record per branch):

| Anchor | Record | Limit |
|---|---|---|
| Before / after the save | Slot hash only after completed save, level, visible score/ship/passenger state; validated entry score, initial and cumulative counts/time only when available | Recording a screen is not observing all player fields or proving capture non-interference |
| After B load | Slot identity, level, current score, ship/hostage and other visible state; source for each value | No first-tick AI/clock equivalence claim |
| Before normal exit | Score, shields, energy, hostages, lives, new kills/awards, notable events and route | A and B have independent hand-executed inputs |
| Bonus screen | Skill, shield, energy, hostage, full rescue, ship bonus when present, total bonus and total score; absent row vs unknown | Match against own known inputs first, not an assumed Win64 result |
| After confirmation | Next level identity or ending, current score, lives if visible | Actual handoff; no claims about internal ledger continuity beyond observed fields |

The first run is successful as evidence if it establishes both actual
save/reload paths and recordable bonus outcomes, including an explicit
limited/incomparable result when necessary. It is not a product test
requiring the two manual flights to agree. Exact raw tick/provenance and
full numerator/denominator checks require I2 or other independent
observations. The plan benefits the native DIFF implementation by
qualifying the historical meaning of entry score, live state and
already accounted statistics, not by defining a file layout for Win64.

## 4. Instrumented lane I0/I1: qualification and current blocker

Rechecked the existing narrow C89 witness locally. The original host
verifier failed with relative reference input (`git apply` changes cwd
to the temporary overlay), but succeeded with absolute input. Normalize
both input roots in `reference_sources` and assert that relative source
roots yield exactly the same normalized source bytes for same-volume
paths; no change to diagnostic C code, selector, event schema or overlay
behavior. The pinned earlier DOS runner is unchanged; its instructions
already supply absolute paths. This is a research-tool path bug, **not**
a DOS engine fault or a new historical patch15a ticket.

Reproduce the amended host test with exact raw Git exports of the two
pinned source trees. Source export must preserve CRLF and control bytes,
not a copy/paste of web-rendered code. No game files are required.

```sh
python3 modern/tools/verify_d1_dos_ai_witness.py --historical "$HISTORICAL" --reference "$REFERENCE"
# Same directories supplied relative to the invocation cwd, on the same volume:
python3 modern/tools/verify_d1_dos_ai_witness.py --historical relative/historical --reference relative/reference
```

Executed on Debian 13 x86-64, Python 3.12.16, GCC 14.2.0, Git 2.56.1:
14 pinned input blobs plus six current DMR helper blobs checked; both
invocations PASS, three game-module overlays staged in memory, ten
native optimized/UBSan adapter/decoder scenarios, ten truncation and ten
no-overwrite tests per invocation; same normalized bytes for relative
roots. Actual OpenWatcom `wcc386` / `wlink` and DOSBox are not installed
here. No actual Watcom ABI, target build, DOS run or paired Level 1
result in this step. No private GitHub Actions, upstream toolchain downloads, game assets,
private saves, traces or executable. Use the existing [private runner
instructions](https://github.com/ixylon88/Descent/blob/research/d1-ai-boundary-witness/docs/ai-witness-research.md)
and [DOS #50](https://github.com/ixylon88/Descent/issues/50) on the
available x64 Ubuntu/WSL2 machine when convenient. Its required public
research checkout is still `6c8e276c5858486366aece2051455518288ad5e9`.

I0 must pass actual ABI assertions and isolated link/startup/graphics and
five synthetic target cases before I1. I1 requires separate clean runs,
same authorized assets and conditions, qualified input/phase/identity,
normal cleanup, and a valid trace through the pinned decoder. `IDLE`
valid footer = selected call not observed; incomplete prefix is not a
completed capture; absent/invalid file is not proof of skip or crash.
Even a complete boundary trace has only effective input, actual context,
first/retry scalar kind/room and reached caller result. It cannot certify
hit point, normal, wall/object/side identity, nested candidate or list
provenance. Do not infer exact equivalence from similar frames or displayed
images; measuring non-interference and extending capture remain explicit
steps. See the [actual boundary contract](D1_DOS_AI_BOUNDARY_WITNESS.md).

## 5. Evidence handoff and completion rules

Keep a simple local record, not a new file-format/schema or a requirement
to upload private files. For every run, record:

- case ID and distinct trial ID/branch; evidence tier (retail observation,
  uninstrumented reference, instrumented target, host-native, synthetic
  oracle or source-only); source pin if known, executable/config/data and
  starting-slot hashes; no personal names or private absolute paths;
- environment, difficulty, mission/level identity, input schedule or
  manual route with differences, starting/capture/restore boundaries;
- each actually reached anchor, field value/unit/provenance and validity
  (`observed`, `not reached`, `not applicable`, `unknown/unavailable`),
  then expected, actual and earliest observed difference;
- outcome `blocked`, `not reached`, `incomplete`, `agrees in stated scope`,
  `differs` or `not comparable`, and reproducible procedure. Distinguish
  source diagnosis, observed behavior and correction decision.

Keep raw runs, screenshots, manifests, scores, binaries and traces in
the private environment. Public PRs contain only anonymized aggregate
results and permitted source references. If an independently new
historical source defect is established, follow AGENTS.md with linked
DOS `bug`/`patch15a` and current Win64 audit; no new DOS defect in this
planning step. No action on historical or reference branches, no
implementation or save-write admission. Update existing #301 rather than
creating a duplicate research backlog. **Next executable step: R1**;
**next instrumental step: I0** when the qualified WSL2/toolchain is
available. Both can proceed independently.

## 6. Progress after #355 (31 December 2026)

- R1 final and normal entry/settlement completed within observed scope
  ([#351](D1_RETAIL_BONUS_PAIR.md), [#353](D1_RETAIL_NORMAL_HANDOFF.md)).
- R2a ordinary death/respawn at intact reactor observed in two retail
  pairs: quiet plus collateral, and three unpaired supplements.
  [Evidence and scope](D1_RETAIL_RESPAWN.md). Key retention and positive
  death-interval score/kill increments observed; no passenger loss or
  nonzero earlier-mine entry ledger. R2b, R3 and R4 remain open.
- I0 actual target build/ABI/startup/graphics/synthetic gates reported
  passed on Linux x64 with local Watcom environment workaround. I1
  first selected actual boundary reached and complete twice;
  [independent archive and trace validation](D1_DOS_AI_BOUNDARY_WITNESS.md#6-first-actual-isolated-dos4g-build-and-gameplay-exports-pr-355).
  WSL2 is not a necessary prerequisite for these already delivered
  runs. I1 reference alignment/non-interference is not qualified,
  I2–I6 remain separately deferred. Do not equate reported equal
  external inputs with matching raw input/tick schedules.
- No new DOS engine fault established. Track the existing DOS #50,
  DMR #301 and Win64 #177/#178/#233; do not close individual audits
  solely on these observations.

## 7. Progress after #356 (31 December 2026)

- R2b ordinary mine 1 → 2 observed and independently checked against the exact prior quiet R2a A/R bytes. Both two-life routes retain seven total kills, settle with branch-specific actual energy bonuses, preserve the original entry-score basis, and add mine 2 denominators once. [Evidence, checker and limits](D1_RETAIL_POST_RESPAWN_HANDOFF.md). No positive hostage, natural life award, later-mine post-death entry-score or signed secret witness; these remain targeted extensions, not completed cases.
- R3 is the next independent retail priority (disposable pilot, save/load and cancel/confirm, abort/new campaign and high-score file identity). R4 and I1 alignment/I2–I6 remain open. No new historical defect, no changed native port implementation, no private Actions run.

## 8. Progress after #357 (31 December 2026)

- R3 ordinary menu/storage and pilot lifecycle observed twice:
  [retail transactions](D1_RETAIL_PROFILE_TRANSACTIONS.md). Primary and
  compact supplemental repeat (four processes in total) independently
  rechecked: 108 checkpoints and 1,404 file observations, source slots
  exactly linked to R2b, actual monotonic load-triggered unlock, HI
  created after the Game Over first-place prompt and preserved through
  fresh campaign, restart and old-slot load. New campaign resets player
  clocks/counters but not process GameTime. Successful paths only;
  I/O-failure and mismatched cheat cases remain separate. No new bug.
- R4 archive delivered, semantic review next. Supplemental H/T
  (especially real passenger credit following respawn) separately
  delivered but not yet qualified; R2b extension and signed secret
  route remain open. I1 alignment and I2–I6 separately outstanding.

## 9. Progress after #358 (31 December 2026)

- R4 stable environment scope observed and independently qualified:
  [R4 evidence and checker](D1_RETAIL_ENVIRONMENT.md), eight separate
  processes and 30 saves. Two prior anchors and four exact intra-R4
  seed links, paired door open/close/reopen and legal passage, denied
  access without key and retained pickup, symmetrical blasted grate
  with positive residual HPS, first hostage retained and second
  collected after fresh load as well as uninterrupted continuation.
  A reverse passage without new shot confirms destruction is not merely
  a stable picture. No campaign hostage credit before exit, no new
  independently established DOS defect.
- Optional factory, active moving-wall restore/timing, independently
  linked death with key, H/T passenger settlement, signed secret
  route and I1 alignment/I2–I6 remain distinct. Next review the
  supplemental H/T evidence before treating the positive hostage
  settlement extension of R2b as complete.

## 10. Progress after #359 (31 December 2026)

- H/T supplemental R2b extension evaluated:
  [hostage settlement and shield-interval evidence](D1_RETAIL_HOSTAGE_SETTLEMENT.md).
  H Hotshot reaches mine 2 twice from the same destroyed-reactor
  state after the earlier collateral respawn; no passengers. T Trainee
  has one actual ordinary death with retained red key, then rescues both
  hostages, saves after destroying the reactor, and exits both directly
  and after exact reload. Both branches credit two campaign rescues
  exactly once and clear local passengers. The screen-implied final
  integer shield is bounded rather than independently known from X;
  all other projection/settlement checks pass. No new defect.
- Positive passenger credit after an ordinary death now demonstrated
  on Trainee; no positive passenger-loss-on-death or quiet-Hotshot
  positive-passenger pair, no signed secret route. I1 reference alignment
  and I2–I6 separately outstanding; inspect the delivered I1 replay next.

## 11. Progress after #360 (31 December 2026)

- [I1 replay alignment](D1_I1_REPLAY_ALIGNMENT.md): independently
  checked four additional real processes, same exact initial save,
  matching declared 12 host action groups, same input/config claims.
  Four complete selected boundary traces in total, one byte-identical
  cross-series pair and only two varying records. Later endpoint
  clocks/shields/positions still differ; coarse selected object
  identities agree. Native tick alignment/non-interference/overhead
  remain unqualified. Final executable digests are reported stable
  despite 82 of 83 intermediate link-input digests differing; track
  separately under DOS #50. No new historical bug.
- Next: case-specific I2 evidence if delivered, explicitly exploratory;
  shared observation boundary and native input/time alignment are
  a separate qualification task, not implied by replay repeatability.
  Outstanding retail cases from #359 remain distinct.

## 12. Progress after #361 (31 December 2026)

- [Controlled I1/I2](D1_CONTROLLED_CLOCKS_AND_RESTORE.md): two
  sampled and one blind run per role/route, fixed virtual time
  and exact shared exported bytes within each. 12 I1 timing roles
  separate filename, relink, module subsets and selection; native
  reference/witness difference begins frame 2, matched selector
  agrees through frame 11 then differs at frame 12. General native
  alignment/overhead still open; stronger scoped read-only observer
  qualification under this test clock. I2 demonstrates cancel/save
  vs cold/warm primary-clock reset and shot effects, and late-score
  restore/accounting. Two exact retail seed links. New separate
  deterministic title-writing defect DOS #127 / Win64 #284.
- Next I3: qualify a specifically shared phase/identity projection
  with fixed/raw time, render publication/AI consumer ordering;
  preserve observed native step divergence and blind controls.
  I4–I6 and outstanding retail cases still separate.

### I3 actual external view and motion observations

- I3 view and motion complete for the bounded source-built reference cases:
  [observations and RST-10](D1_I3_EXTERNAL_OBSERVATIONS.md). Thirteen routes,
  39 captures, exact matched blind exports, save and producer provenance
  verified. Separate frame/advance and rendered list/AI warning/collision
  evidence. Actual paired nonlethal contacts, path replacement and shared
  cloak estimates; cold/warm movement loss before the next step
  ([DOS #128](https://github.com/ixylon88/Descent/issues/128),
  [Win64 #288](https://github.com/ixylon88/Descent-Win64/issues/288)).
  No proof of precise internal consumers, retail equivalence or complete
  AI coverage. Next I4: scoped door/visibility phase probes; no new
  witness build needed for these offline captures.

### I4 external lifecycle and checkpoint observations

- Five scoped source-built reference packages verified:
  [doors, factories, explosions, boss and reactor](D1_I4_EXTERNAL_LIFECYCLES.md).
  126 captures, 60 DGSS anchors; DW-01 runtime confirmation (existing
  DOS #44 / Win64 #182), explicit save-side morph completion,
  pending random-drop divergence, boss gate/death-clock boundaries,
  raw countdown versus bounded simulation. Native-only #291 fixed in
  Win64 #293. No new historical bug issue; retain the existing audit
  and differential-save requirements. These are not retail or
  tick-aligned native equivalence tests; unsampled internal consumers,
  nested FVI, other lifecycle cases and I5/I6 remain open.

### I5 nested sight and player movement

- [Two scoped I5 packages](D1_I5_NESTED_OBSERVATIONS.md): 36 captures,
  18 DGSS projections; actual FVI-02 finite false contact (DOS #35),
  FVI-04 18 mixed-wall returns (DOS #36), FVI-07 four skipped child
  copies (DOS #49, not an observed overread). Current Win64 #178:
  FVI-02 retained, FVI-04 structurally avoided, FVI-07 bounded
  read with historical omission retained. Compiled native strict sight
  expected differences; separate lineage check and player sweep/path
  comparisons pass. Distinct from broad AI scheduling, object-contact
  reactions, other FVI clients and I6. No full runtime closure.
