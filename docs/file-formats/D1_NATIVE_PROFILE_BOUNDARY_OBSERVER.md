# Native save/load boundary, pilot progression and separate file transactions

Continuation of [#347](https://github.com/ixylon88/DescentMaster-Revival/pull/347). DMR base
`ffc3dcaa0c8595e33a6900133e95df6c7e4e794c`; Win64 0.0.118-16
`afe7f2a7fe556fcb136ded457caa33139c37bbb5` (merged #263); historical DOS source
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. The [evidence manifest](D1_NATIVE_PROFILE_BOUNDARY_EVIDENCE.json)
pins 88 portable Win64 blobs (18 compiled implementations), five further
static Win64 blobs and six static DOS blobs. The two public CI runs for
#347 completed successfully. This section does not implement a file format
or change gameplay. No proprietary assets or real user files are used.

## Historical owners and ordering

* [GAME.C:3568–3577](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3568-L3577):
  Registered in-flight save/restore vs unavailable Shareware shortcut.
  [MENU.C:281–286](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L281-L286):
  main-menu restore has no outgoing game to confirm. Normal single-player
  v7 save sets between-level flag zero; the ordinary between-level save
  call is commented out in GAMESEQ.C:1142. Multiplayer is a distinct path.
* [STATE.C:331–457](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L331-L457):
  names are selected using the current callsign and slot; header,
  description and load thumbnail are presentation, not complete validation.
  Cancellation returns without choosing a slot; selection can change the
  remembered slot even before in-game restore confirmation.
* [STATE.C:567–768](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L567-L768):
  timer paused during save selection, restored upon cancellation/completion.
  Actual writer records mission, both level indices, absolute game time,
  player, weapon selection, difficulty/cheats and mine arrays; invokes
  render for preview and finishes live morphs before writing objects.
  These established non-read-only capture effects are not a new finding
  (see [persistence consolidation](D1_PERSISTENCE_CONSOLIDATION.md)).
* [STATE.C:771–923](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L771-L923):
  active demo recording is stopped **before** slot selection/confirmation;
  cancellation does not restart recording. Record this as a historical
  ordering/compatibility question, not an additional confirmed bug.
  Following acceptance, mission and GameTime are read, new game state
  initialized, level constructed, saved player installed; original active
  callsign is restored over the embedded callsign. Difficulty and cheats
  read after level construction. [RST-01 DOS #82](https://github.com/ixylon88/Descent/issues/82)
  and [RST-02 DOS #85](https://github.com/ixylon88/Descent/issues/85) already
  track difficulty and unlock policy, respectively. RST-03 is separate.
* [GAMESEQ.C:1455–1493](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1455-L1493)
  calls set_highest_level after construction under single-player and
  cheats-disabled guards. Consequently an outgoing cheat flag can decide
  a profile write before the saved policy is read. PLAYSAVE.C:498–555:
  per-mission highest-level table, maximum rather than historical rewind,
  bounded entry list with last-entry replacement when full, special
  Saturn compatibility. MENU.C:615–636 limits selectable start levels
  to mission's last level. Secret negative numbers do not lower an
  existing positive high. Neither highscore history nor campaign score
  is the profile's unlock table.

## Actual Win64 owners, and what is not implemented

[main.cpp:548–564](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/app/main.cpp#L548-L564):
Viewer owns ScoreProgress C across mines. CampaignMenu borrows MainMenu,
PreferenceFile and PilotFile; one mine has its own flight and resources.
[1150–1163](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/app/main.cpp#L1150-L1163):
unlock only after briefing and when actual registered campaign flight
exists; direct diagnostic starts do not own a campaign menu.
[2785–2798](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/app/main.cpp#L2785-L2798)
resets progress on New Game; a future resume must not accidentally use
this zeroing path on previously committed progress.

[FlightCheckpoint](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/core/flight_checkpoint.h#L254-L274)
is trusted in-process state for an identified mine, not a file schema.
[Capture/Restore](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/core/flight_checkpoint.cpp#L545-L634)
requires completed live tick and matching fresh owner graph, reconstructs
candidate items/doors/effects/triggers before committing; no app-level
file transaction. Active death/terminated flight and unsupported owners
remain excluded. The current record has player, clock, remainder and
logical mine delta but no ScoreProgress, full entry pilot or entry score.
[EntryScore/EntryKills](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/core/d1_pickups.h#L175-L177)
read the constructor's initial_ owner; [implementation](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/core/d1_pickups.cpp#L88-L114)
keeps initial_ for local reset. RestoreLauncher checks entry kills against
the saved cumulative count and deaths at flight_checkpoint.cpp:205–206.
It does not check the initial score. [LevelResults:143](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/scene/level_results.cpp#L143)
uses that score, not the current score, to calculate the skill bonus.
This is a caller baseline obligation, not a verified failure of an
implemented game-slot loader.

Native calculation control: same current 13,623 points on difficulty 3;
entry 12,500 -> 1,100 skill bonus, entry zero -> 13,600 (12,500 excess).
Actual CalculateBonus in d1_bonus.cpp:33–59, not a substitute formula.
Actual ScoreProgress starting with 91 committed ticks and adding 90
gives 181 ticks / 3 seconds / first level 4; without history 90 ticks /
1 second / first level 7. Both have the same last level. These are native
owner calculations, not a paired full-mine restore test. The next
campaign-checkpoint integration needs the distinct entry basis **and**
committed aggregate, not just current PlayerResources or score-table row.

[MainMenu:169–216](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/scene/main_menu.cpp#L169-L216)
has only display rows with description/preview; confirming save/load
reports unavailable, no checkpoint/file action. MainMenu::EnterLevel
(246–251) is the independent registered-entry progress owner.
[SavePending:350–366](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/scene/main_menu.cpp#L350-L366)
consumes both one-shot save flags, performs independent operations,
warns on either failure. [PilotFile:215–233](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/formats/d1_pilots.cpp#L215-L233)
revokes baseline before reading, validates canonical roster, then stages
replacement; [PreferenceFile:62–93](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/scene/preferences.cpp#L72-L99)
preserves shared migration defaults; [user_file.cpp:11–48](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/formats/user_file.cpp#L11-L48)
checks original baseline, writes separate staging file, closes, reads back
and renames. No multi-file atomic commit or absolute durability guarantee.

## Actual native observer

Synthetic fonts, indexed colors and slot preview, isolated temporary
files. Actual MainMenu, PilotFile, PreferenceFile, HighScoreFile,
ScoreProgress and CalculateBonus. Not app, SDL, Windows file replacement
or any proprietary inputs. Temporary directory removed on exit.

| Case | Observed |
| --- | --- |
| Missing three stores | Load does not create files. |
| Occupied preview row 3, save draft, load confirm | Reports unavailable; no queued profile/settings save; active roster, options and 294-byte scoreboard unchanged. |
| ALPHA highest 5, BETA 1 | Registered entry 7 emits one save; secret -1, earlier 4 and nonregistered 27 do not advance; BETA and other files unchanged. |
| Personal staging blocked | One poll edits both personal auto-level and global effects. Profile: disk 7, session 8. Shared effects commit 7 -> 6. Warning; same entry and SavePending do not retry once pulse consumed. Explicit owner Save after blocker removed commits 8. |
| Shared staging blocked | Personal progress 9 and alignment commit; shared effects disk 6, session 5; warning. Explicit shared retry commits 5. |
| Stale roster | Independent old writer refused after progress 10. Entry 7 cannot rewind. Score ledger (91 ticks) and scoreboard remain unchanged. |
| Five malformed pilot files | All rejected, no writable baseline, original bytes retained (including empty). |
| Actual numerical control | Same 13,623 score yields skill 1,100 vs 13,600 with different entry bases; 181/90 aggregate ticks give 3/1 seconds. |

Explicit retry in observer is a direct owner call, **not** evidence of
automatic GUI retry or a production retry button. The warning and
session-only semantics are intentional current behavior; a later
personal edit can persist the session state. Test staging contention
and stale baseline, not actual power-loss/partial-device writes,
concurrent hostile external mutation, or DOS retail disk errors.

## New DOS issue ledger

All are distinct source findings, not claims of a DOS runtime crash or
user file loss. Separate patch15a fixes; preserve historical/dev behavior.

| ID | Source and failure | Win64 disposition |
| --- | --- | --- |
| [SAV-01 #119](https://github.com/ixylon88/Descent/issues/119) | STATE.C:593–768 direct truncation, unchecked writes/close and success return. | Game writer absent; #177 requires staged verified file commit. |
| [RST-09 #120](https://github.com/ixylon88/Descent/issues/120) | STATE.C:811–1065 read/activation interleaved, late read failure not propagated. | No game loader; #177 requires validate/candidate/publish. In-process fresh restore is a different boundary. |
| [PLR-01 #121](https://github.com/ixylon88/Descent/issues/121) | PLAYSAVE.C:560–645 truncates original, errors can leave incomplete or delete file. | Staged owner structurally avoids direct truncation, tested conflict control, #265. |
| [PLR-02 #122](https://github.com/ixylon88/Descent/issues/122) | PLAYSAVE.C:476–495 ignores v4 slot conversion outcome; STATE.C:459–563 can fail; v7 writer omits old embedded slots. | DOS migration not implemented; #4, separate conversion transaction. |
| [PLR-03 #123](https://github.com/ixylon88/Descent/issues/123) | PLAYSAVE.C:389–433,438–474 incomplete reads mapped to errno, ordinary EOF need not set it; return can be success. | Strict codec and revoked write grant; tested malformed roster originals, #265. |
| [CFG-01 #124](https://github.com/ixylon88/Descent/issues/124) | CONFIG.C:333–390 truncates CFG, unchecked fputs/fclose. | Staged checked shared options file; direct path structurally absent, #265. |
| [CFG-02 #125](https://github.com/ixylon88/Descent/issues/125) | PLAYSAVE.C:567,595 drops the WriteConfigFile result, even explicit open error; independent from CFG-01. | Actual per-file failed commit warning and independent success; #265. |

Related [Win64 #265](https://github.com/ixylon88/Descent-Win64/issues/265),
[#177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#4](https://github.com/ixylon88/Descent-Win64/issues/4).
No inference of compiler exploitation, crash or actual DOS error from
static input/output return paths.

## DIFF contract proposal (not schema)

Let B be the verified resource/rule identity and mine entry basis,
C the settled campaign ledger, L the completed-tick delta, P the
independently stored profile, O machine options, H rankings. Keep
short-lived result/UI intents R out of supported live captures.
A candidate is (B,C,L), identified to the selected pilot; do not
copy old P/O/H or replay an already consumed settlement or entry
transition. Construction from original resources must use saved
rule/difficulty/alignment and entry values, then restore the complete
delta and ledger before one publication of the candidate. Validate
resources, file identity, complete fields, allowed phase, ownership
and ordered continuation before publication. A refused/cancelled
load preserves outgoing campaign, profile, options and scores.
After accepted publication, decide any eligible monotonically
increasing unlock under the saved policy, not the outgoing session
policy. Do not silently restore a lower profile record or automatically
submit a score. A separate profile-write failure is not grounds to
replay or revert a successful mine publication; report persisted vs
session progress. Save itself must not mutate gameplay and must
preserve previous slot on failure; preview may be discarded, not
treated as authoritative gameplay state.

Next practical research: compare uninterrupted later-mine settlement
to actual fresh owner restore with correct/wrong entry baselines and
aggregate, including secret routes, candidate rejection and one-shot
transitions; then rank the still-outstanding DOS witness comparisons
in #301. No new format/write admission.

## Reproduction

From DMR root, with separately supplied exact Win64 and DOS source
exports (not game assets):

```sh
python3 modern/tools/verify_d1_native_profile_boundary.py --win-root /path/to/Win64 --dos-root /path/to/DOS --check-only
python3 modern/tools/verify_d1_native_profile_boundary.py --win-root /path/to/Win64 --dos-root /path/to/DOS --jobs 6
python3 modern/tools/verify_d1_native_profile_boundary.py --win-root /path/to/Win64 --dos-root /path/to/DOS --jobs 6 --sanitize
```

GNU-compatible C++17, GNU section GC, Python 3, Linux x86-64, GCC 14.2.0.
Reuses existing blob_id helper; exact graph only, no full game build.
Expected final line `PROFILE BOUNDARY PASS`, same output in optimized and
fail-fast UBSan. No rerun of previous full-flight series in this step.
Public DMR CI separate; no Win64/DOS private Actions.
