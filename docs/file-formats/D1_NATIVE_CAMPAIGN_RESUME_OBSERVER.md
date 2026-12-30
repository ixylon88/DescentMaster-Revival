# Native later-mine continuation and final settlement

Continuation of [#348](https://github.com/ixylon88/DescentMaster-Revival/pull/348),
whose two public workflows passed. DMR base `dec06da209d10195b2251204f4aa2891dbc72773`.
This is host-native evidence against two distinct Win64 revisions, not a
registered DOS executable run, a Windows application run, a game-save file
round trip, or an implementation of a new format.

## Evidence and owners

| Scope | Revision | Manifest |
|---|---|---|
| Merged Win64 dev (0.0.118-16) | `afe7f2a7fe556fcb136ded457caa33139c37bbb5` | [dev](D1_NATIVE_CAMPAIGN_RESUME_DEV_EVIDENCE.json) |
| Win64 [PR #266](https://github.com/ixylon88/Descent-Win64/pull/266) candidate (0.0.118-17; open at initial inspection) | `593a94c3b8d83f4e97bcf5bc4d42c6d731a357e5` | [candidate](D1_NATIVE_CAMPAIGN_RESUME_CANDIDATE_EVIDENCE.json) |
| Historical Descent source | `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1` | static only |

Each manifest pins 126 exact blobs: 50 core, four scene and three format
implementations plus their declarations and required synthetic fixture.
Eight blobs differ between the native pins (`CMakeLists.txt`, `d1_endlevel.cpp`,
`d1_pickups.h`, `d1_robot_hits.cpp`, `flight_checkpoint.cpp`, `high_scores.cpp`,
`level_results.cpp`, `level_results.h`). The app coordinator is not linked;
its two separately inspected `src/app/main.cpp` blobs are
`d9a7f2977cb45bb9ed08b1331f5b4c243b26b054` and
`cc64729d2a5405995d9be110410439d7c53b1744`, respectively.

* Historical [PLAYER.H:233–255](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L233-L255)
  distinguishes `last_score`, current score, level and total time, hours,
  robot numerator/denominators and hostage totals/current passengers.
  [GAMESEQ.C:537–555](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L537-L555)
  sets entry score and accumulates the new mine's initial denominators.
  [STATE.C:671,899–903](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L899-L903)
  writes the player and, on the ordinary in-flight restore path, loads the
  mine before overwriting the player record; active callsign is restored
  separately. Thus saved entry score and historical totals are not derived
  from the restored current score. The restored difficulty ordering and
  unchecked-read boundary remain existing RST-01/02/09 findings, not new bugs.
* [GAMESEQ.C:1059–1094](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1094)
  computes the skill bonus from current minus entry score, multiplied by
  difficulty minus one and divided by two (integer arithmetic, truncation
  to a multiple of 100). Other bonus components use shields, energy, hostage
  passengers, full-rescue and final-mine lives. [1153–1204](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1153-L1204)
  credits rescued passengers and preserves the final/non-final result order.
  [SCORES.C:409–428](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L409-L428)
  consumes the cumulative values and signed level numbers. Ratios and
  seconds are derived outputs, not sufficient continuation data.
  Static blob IDs: PLAYER.H `a5c8dd4d9a9d9036637b49c754f66189bec873dd`,
  GAMESEQ.C `5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f`, STATE.C
  `49acde87f394f336ab9167b3970d701ad7494204`, SCORES.C
  `e829ff93aef45d599981a840ccedd635fac4003f`.
* Both native pins: [FlightCheckpoint](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/core/flight_checkpoint.h#L254-L274)
  includes current player and live-mine continuation but not the entry
  score or already committed campaign ledger. `D1Pickups::EntryScore()` and
  `EntryKills()` derive from the independently constructed initial player
  ([dev](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/core/d1_pickups.h#L175-L177),
  [candidate](https://github.com/ixylon88/Descent-Win64/blob/593a94c3b8d83f4e97bcf5bc4d42c6d731a357e5/src/core/d1_pickups.h#L184-L185)).
  Launcher validation checks current cumulative kills against entry kills
  and recorded deaths; the candidate uses the 32-bit saturating helper.
  It does not validate entry score. Actual `LevelResults::Begin` consumes
  `EntryScore()` ([dev](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/scene/level_results.cpp#L126-L145),
  [candidate](https://github.com/ixylon88/Descent-Win64/blob/593a94c3b8d83f4e97bcf5bc4d42c6d731a357e5/src/scene/level_results.cpp#L126-L145)).
* The merged app [main.cpp:2190–2215](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/app/main.cpp#L2190-L2215)
  calls `ScoreProgress::Finish` after result completion using flight ticks;
  the candidate [main.cpp:2195–2208](https://github.com/ixylon88/Descent-Win64/blob/593a94c3b8d83f4e97bcf5bc4d42c6d731a357e5/src/app/main.cpp#L2195-L2208)
  delegates to [LevelResults::CommitScore](https://github.com/ixylon88/Descent-Win64/blob/593a94c3b8d83f4e97bcf5bc4d42c6d731a357e5/src/scene/high_scores.cpp#L27-L39),
  refusing premature or repeated commits and adding normal escape ticks.
  The underlying `Finish` accumulator is still additive. This is separate
  from the future file-admission and live-mine checkpoint contract.

## Reproduction

Run against separately supplied trusted source trees. The public DMR CI
is independent; no Win64 private workflow is requested.

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/merged --series campaign-resume-dev --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/merged --series campaign-resume-dev
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/merged --series campaign-resume-dev --sanitize
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/candidate --series campaign-resume-candidate --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/candidate --series campaign-resume-candidate
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/candidate --series campaign-resume-candidate --sanitize
```

[Observer](../../modern/tools/d1_native_campaign_resume_observer.cpp).
GCC 14.2.0, Linux x86-64: all six invocations passed; optimized versus
fail-fast UBSan stdout byte-identical **within each pin**. Historical
series are not re-executed. The probe builds actual owner implementations
with synthetic corridor, robot, pickups, fonts and palette; no original
level, image, audio, score file or pilot is needed.

Each mine uses skill 4, one kill and one of two hostage placements. A
real secret exit from synthetic slot 10 at tick 61 produces one bonus
and consumes one handoff into slot −1. The next mine is interrupted at
completed tick 25, after the current score has increased from 12,698
by 1,123 to 13,821, with cumulative kills 2 and one passenger. A fresh
owner graph restores the actual `FlightCheckpoint`. Compare the measured
pilot resources/inventory, pose, exit, robot counts, bolt/impact counts,
placed pickups and feedback projection at tick 25 and every following
tick through exit 61. The observer retains the original graph as the
uninterrupted comparison, not as the restored graph's source of owners.
Variation of only entry kills is rejected; a modified checkpoint kill
count is rejected before tick/item changes, and a valid retry on that
receiver succeeds. A wrong entry score is accepted, and the measured
flight projection stays identical through exit; no save-file admission
is being tested. The separate campaign ledger is provided to the result
owner, not to the flight restorer. Actual `D1Endlevel` advances for 748
steps after the normal exit, while flight stays frozen at 61. Real result
page transitions, bonus award, handoff consumption, final confirmation
and (candidate) commit guard are exercised. Attempted checkpoint capture
after each terminal flight is refused.

## Observed results

| Trial | Score | Skill bonus | Total bonus | Kills / initial robots | Rescued / initial hostages | First / last | Merged ticks (s) | Candidate ticks (s) |
|---|---:|---:|---:|---:|---:|---|---:|---:|
| First secret exit | 12,698 | 1,600 | 11,575 | 1 / 1 | 1 / 2 | 10 / 10 | 61 (1) | 61 (1) |
| Later mine uninterrupted | 25,396 | 1,600 | 11,575 | 2 / 2 | 2 / 4 | 10 / −1 | 122 (2) | 870 (14) |
| Later mine restored | 25,396 | 1,600 | 11,575 | 2 / 2 | 2 / 4 | 10 / −1 | 122 (2) | 870 (14) |
| Valid restore after rejection, prior ledger deliberately omitted | 25,396 | 1,600 | 11,575 | 2 / 1 | 1 / 2 | −1 / −1 | 61 (1) | 809 (13) |
| Wrong entry score 0 | 44,496 | 20,700 | 30,675 | 2 / 2 | 2 / 4 | 10 / −1 | 122 (2) | 870 (14) |
| Final mine control | 68,094 | 1,600 | 41,575 | 3 / 3 | 3 / 6 | 10 / 27 | 183 (3) | 1,679 (27) |
| Final mine restored | 68,094 | 1,600 | 41,575 | 3 / 3 | 3 / 6 | 10 / 27 | 183 (3) | 1,679 (27) |

The later result hands off to level 11 once. The final-mine comparison is
a **separate synthetic slot-27 control**, with the same carried player
and prior aggregate, not a route that skips levels 11–26 and not a full
campaign playthrough. Both final branches move through one ending and
award the 30,000 ship bonus exactly once, with no following mine. The
candidate refuses `CommitScore` before completion and on a second call;
merged dev is driven by the existing one-call application convention.
The candidate's two normal escape phases increase the final total by
1,496 ticks, without changing score, ratios or flight ticks.

The two negative controls deliberately isolate the missing information:

* At difficulty 4, 1,123 newly earned points give `trunc(1123*3/2/100)*100 = 1600`.
  Treating the 13,821 live score as earnings gives 20,700 instead. The
  incorrect reconstructed entry score increases the total by **19,100**
  even though the entire measured continuation agrees until settlement.
* Omitting the prior ledger retains 25,396 points and two lifetime kills,
  but the high-score numerator is now divided by only one initial robot,
  producing 200% rather than 100%; the first level becomes −1 and time
  falls. The hostage ratio happens to stay 50% although its numerator and
  denominator are both wrong. A ratio above 100% is not intrinsically
  invalid (generated robots can legitimately produce it), nor does a
  correct ratio prove the ledger is intact.

## Implications for the logical-difference proposal and editor

The negative controls demonstrate caller obligations, not a claim that
Win64 has a released game-file restore bug. The prior [profile boundary](D1_NATIVE_PROFILE_BOUNDARY_OBSERVER.md)
identified the arithmetic risk; this witness now reaches it through an
actual in-memory restoration, exit and real result owner. Keep three
independently validated logical groups: B = mine identity, rules, initial
pilot/entry score/entry kills and resources; C = already committed
campaign statistics (first/last signed slots, exact tick sums, original
robot/hostage denominators, rescued numerator); L = current player and
live mine delta, including clock remainder. Construct B and validate C
alongside L before any publication. Preserve separate pilot/profile,
settings and high-score file owners; do not capture terminal result or
menu state as live flight. Do not book the active mine into C early or
consume the same result twice. Candidate escape accounting is evidence for
version-specific clock policy, not license to silently change a saved
clock or infer the missing total from a displayed rounded time.

For the historical editor, `last_score` and current `score` are separate
serialized values; do not silently reset the former to zero or current
score, or synthesize denominators from surviving objects or displayed
percentages. An intentional score edit can affect the later skill bonus;
that is a semantic consequence of the historical algorithm, not a new DOS
bug. Preserve unedited statistics byte-for-byte, and require independent
format/identity validation and explicit change intent before any future
edit policy. No offsets, repair rules, UI or write admission are changed
here. Existing DOS tickets [#82](https://github.com/ixylon88/Descent/issues/82),
[#85](https://github.com/ixylon88/Descent/issues/85),
[#120](https://github.com/ixylon88/Descent/issues/120) remain separate.
No additional historical defect is established in this step.

Tracking: [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[Win64 PR #266](https://github.com/ixylon88/Descent-Win64/pull/266).
Next: prioritize actual historical runtime observations and original-save
round trips, including a later-mine save with nonzero entry score,
nonzero campaign denominators and a final settlement; keep retail DOS,
instrumented DOS and host-native result labels distinct.
