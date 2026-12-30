# Native campaign restart, abort and high-score transaction observer

## Scope and pins

DescentMaster base `c4194d042e1691bbea1d2cf2c3da136684d2f713` (#346,
both public workflows passed). Historical Descent source
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. Win64 pin
`8acd52752e614436f62d3a4d76a9c81d4ad20245` (0.0.118-15).
[Manifest](D1_NATIVE_CAMPAIGN_RESET_EVIDENCE.json): five changed blobs
from the previous campaign pin (CMakeLists, flight checkpoint cpp/h,
matcen checkpoint, robot checkpoint), 18 additional blobs, total 126;
same 50 core compilation units plus four scene and three format units.
The actual AbortDialog, LevelResults, HighScoreScreen, ScoreProgress,
high-score codec, and staged user-file owner are linked using GNU
section garbage collection, retaining the selected portable functions.
The observer constructs synthetic corridor, robots, glyphs, palette,
labels and result metadata only. The real application coordinator, SDL,
D3D, archive loader, original art/data, Windows I/O and retail DOS game
are not executed. The application call sites are pinned separately as
static source evidence.

## Historical lifecycle and score submission

- [GAMESEQ.C:479–510](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L479-L510):
  New Game zeros cumulative score, times/hours, kills and initial
  denominators, hostage count, flags; restores three lives and basic ship.
  [582–617](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L582-L617)
  resets resources and ammunition, disarms secondary weapons except the
  difficulty-dependent Concussion supply.
  [996–1017](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L996-L1017)
  resets statistics, starts the requested level, includes signed starting
  slot and disables cheats; ResumeSavedGame is separate (1019–1033).
- [GAMESEQ.C:1410–1504](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1410-L1504)
  loads level, clears HUD/visited map, initializes player and mine-local
  AI, morphs, factories, palette and effects. Pilot progression
  set_highest_level is a separate persistent operation, not a New Game
  statistics field. [1630–1675](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1630-L1675)
  handles ship/start position, transient objects, paths, appearance and
  Fusion. Same-mine respawn must not apply new-game counters.
- [MGLOBAL.C:187–191](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MGLOBAL.C#L187-L191)
  declares process FrameTime, GameTime and FrameCount. Neither the reviewed
  StartNewGame nor init_player_stats_game resets that process epoch;
  [GAME.C:1248–1252](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1248-L1252)
  resets the timer reference, [3954–3995](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L3995)
  advances the game clock. Campaign statistics and process simulation
  clocks are distinct. Include repeated campaigns in the existing
  GameTime overflow [DOS #29](https://github.com/ixylon88/Descent/issues/29);
  this is not a new independent overflow defect.
- [GAME.C:3463–3466](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3463-L3466)
  requests menu; [3558–3566](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3558-L3566)
  requests process exit. [2790–2829](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2790-L2829)
  confirms voluntary abort (only choice zero leaves), stops audio/demo
  and disables cheats. The generic post-loop scores_maybe_add_player call
  is commented out. Game_aborted is set before confirmation but the
  commented score consumer is not active; no scoring bug inferred from
  that stale flag. Cancelling leaves the live game; abort does not
  add a high-score row even if the score would place.
- [GAMESEQ.C:670–680](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L670-L680),
  [1174–1205](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1174-L1205)
  and [1336–1387](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1336-L1387)
  explicitly submit built-in mission Game Over, successful final and
  failed final with remaining lives respectively, then leave the game.
  Only the terminal campaign goes to high scores, not an intermediate
  result. Last-life Game Over gets no level bonus.
- [SCORES.C:432–480](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L432-L480)
  ranks using strict > (ties follow existing equal entries); no placing
  row stores Last_game for presentation only. The dormant abort_flag
  would suppress only nonplacing display, not a placing insertion, so
  voluntary abort policy follows reachability of the caller, not that
  parameter's name. The first-place prompt precedes table insertion
  and write. [630–650](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L630-L650)
  explicit Ctrl+R reset is allowed only in normal table viewing, with
  confirmation; unrelated to new campaign.

## Port boundaries, static application evidence

[main_menu.cpp:241–250,283–314](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/scene/main_menu.cpp#L241-L250)
returns a new LevelEntry with default pilot and separate persistent
pilot progress. [main.cpp:670–680](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/app/main.cpp#L670-L680)
constructs mine owners with the supplied pilot;
[2785–2798](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/app/main.cpp#L2785-L2798)
clears progress and return-to-menu on RunCampaign, iterates distinct
RunLevel owners. Window, device, screenshots and preferences span the
session; pilot name/settings/unlock state and existing score board are
not gameplay counters to reset. [2856–2889](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/app/main.cpp#L2856-L2889)
obtains a fresh entry on New Game, allows ordinary board view separately.
[1678–1758](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/app/main.cpp#L1678-L1758)
maps AbortDialog Resume to timing rebase and continued live owner,
Leave to return (no Finish/ShowHighScores), window close separate.
The live dialog suppresses flight input; minimization/focus and
Suspend have separate semantics, not tested as a paused application.
[1886–1893](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/app/main.cpp#L1886-L1893)
diagnostic local reset calls FlightSimulation::Reset, not RunCampaign.
[1942–1964](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/app/main.cpp#L1942-L1964)
clears stale result/escape owner on reset from terminal state.
[2197–2222](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/app/main.cpp#L2197-L2222)
calls progress.Finish only on terminal result confirmation or a consumed
next entry. FinalScoreConfirmed and GameOverConfirmed are level
predicates, not one-shot messages; return ensures the app leaves that
owner after submitting. Finish itself remains additive, and a duplicate
coordinator call would be incorrect.

[ShowHighScores:420–496](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/app/main.cpp#L420-L496)
loads a fresh table owner; invalid load selects display-only fallback,
no writable baseline. Close before confirmation does not trigger TakeSave;
confirmation inserts, consumes TakeSave, and calls Save before the later
board-dismissal loop. A write already confirmed is not undone by leaving
the board. A nonplacing game and ordinary table view cannot signal Save.
A confirmed score belongs to the persistent high-score transaction, not
to an active flight checkpoint.

## Native run (synthetic coordinator, actual owners)

Skill 4, fresh basic ship, four separate phases. The observer loads an
initial missing-file baseline as a test control, not because the real
app loads scores on abort. No file is created by that load.

| Phase | Observed |
|---|---|
| First mine 10, normal exit | 61 flight ticks, native LevelResults one bonus, score 12500, consumed next entry. Aggregate 61 ticks. |
| Next mine 11, active | 90 ticks, 13623 score, one robot death, one aboard, first hostage/key removed, one generated robot, 4 slots, open/active door phase 1, 5 bolts. |
| No or Escape | actual AbortDialog returns Resume; frozen completed ticks/pose/pilot and retained fractional pending value 499999980 (denominator 1e9). Complementary time resumes to tick 91. |
| Yes | actual AbortDialog returns Leave; observer treats active owner as abandoned (retained only for the diagnostic-reset control), no new Finish, aggregate remains 61 ticks, no high-score file. |
| Diagnostic local reset control | restores entry score 12500, not zero; aggregate still 61. Direct reset owners match fresh entry owner: restored placements, removed/dropped objects gone, factory/door/reactor state, RNGs, combat allocations, feedback, cleared next deadlines. Tick-zero CaptureCheckpoint refused by design; check 9 ms does not consume an old fractional tick. 90 paired replay ticks. |
| Fresh New Game | explicit aggregate zero and new pilot (0 points, 3 lives, 0 deaths); 90 paired against a separate fresh native owner. |
| Independent fresh final-level run 27 | actual normal exit, one final ending step and one bonus, 42500 total points, no next entry; final confirmation stable, correct signed level/result row. |
| Winner unconfirmed | actual HighScoreScreen fades in; edit without confirmation and destroy owner; original table unchanged, no file. |
| Winner confirmed | first-rank text edit with backspace, one TakeSave edge, actual HighScoreFile Save, 294 bytes verified; second Save without Load rejected, board dismissal no duplicate. |
| Another fresh run 11, controlled last life | initialize one life for fixture, actual countdown GameOver, zero award, 1000 score still earned from hostage contact, no rescue, no next entry. Nonplacing row and ordinary table view leave file byte-identical; exact bottom tie separately rejected. |

The result owner is exercised with actual synthetic indexed page
painting, not manual calculation of its bonus or confirmation. No
application rendering or platform/modal input dispatch execution. The
reset comparison checks the enumerated native owners, baseline fields
and paired follow-up, not bytewise equality of all engine state or
complete campaign/application integration. Neither an aborted active
owner nor the already confirmed result can be restored by this study.

## New-ship weapon timer boundaries

Historical [LASER.C:1375–1389](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1375-L1389)
sets Next_missile_fire_time; [GAME.C:2298–2307](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2298-L2307)
rejects when 0 < deadline-GameTime < 5Q. The reviewed New Game/start
path anchors primary fire and clears Fusion but not this process
deadline. Existing disk restore explicitly rebases missile
([STATE.C:1038–1043](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1038-L1043)).
**RST-08** covers an outgoing future secondary deadline influencing a
different new campaign, even with freshly initialized ammunition:
[DOS #118](https://github.com/ixylon88/Descent/issues/118), Win64
[#141](https://github.com/ixylon88/Descent-Win64/issues/141).
No claim that a real retail restart reaches the short window.

Existing [RST-05/DOS #98](https://github.com/ixylon88/Descent/issues/98)
(flare deadline), [RST-06/DOS #99](https://github.com/ixylon88/Descent/issues/99)
(spread alternation), [RST-07/DOS #100](https://github.com/ixylon88/Descent/issues/100)
(missile muzzle parity) receive New Game boundary cases, not duplicate
issues. Compare [GAME.C:2285–2295](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2285-L2295),
[LASER.C:1028–1084](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1028-L1084)
and [1366–1409](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1366-L1409).

Actual separate native fixture triggers a real missile and flare on the
first tick, records deadlines 32768 and 16384 in raw Q16 time, side
port 1, two projectiles and secondary ammo 2. A second request before
the deadlines cannot consume more ammunition. Full FlightSimulation
Reset clears both deadlines, side port and projectiles, restores three
missiles; first shots after Reset reproduce the previous deadlines
and side port. [D1Laser::NewShip:241–262](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/core/d1_laser.cpp#L241-L262)
clears local deadlines and spread phase; [Reset:184–208](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/core/d1_laser.cpp#L184-L208)
also clears projectile state and side port. Distinguish ordinary
respawn NewShip from full mine reset (side port reset verified only
for full reset). No native Spreadfire alternation sequence in this step.

## High-score file transaction and historical defects

Native actual HighScoreFile uses an isolated private temporary
directory generated by the observer; all files are synthetic. Valid
table survives stale load/save conflict and pre-existing staging
directory; staging lock not removed by refused save; valid retry after
lock removal, separate diagnostic file. Nine distinct malformed
originals are denied by Load and Save and preserved byte-for-byte:
empty, one byte too short, one extra byte, wrong signature/version,
unterminated name, invalid difficulty/signed level, unterminated saying.
Invalid proposed statistics are denied with valid original preserved,
then valid retry succeeds. Optimized and UBSan output identical.
No filesystem fault injection at the write/close/rename edge, power
loss, Windows host, concurrent external write after baseline check, or
retail DOS file test. Do not equate staging verification with absolute
durability/atomicity under all filesystems and processes.

| ID | Historical source and issue | Win64 disposition |
|---|---|---|
| SCO-05 | [SCORES.C:317–361](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L317-L361), [432–480](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L432-L480): invalidate/zero table but continue positive score insertion and replacement; unchecked read. [DOS #115](https://github.com/ixylon88/Descent/issues/115). | Structurally avoids tested invalid-table write via revoked baseline, strict codec and app disables writable on load error. |
| SCO-06 | [SCORES.C:363–379](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L363-L379): wb truncates existing table, unchecked fwrite/fclose. Failure after open can destroy prior table. [DOS #116](https://github.com/ixylon88/Descent/issues/116). | Direct truncating write structurally avoided by staged checked write/re-read/rename. Native conflict/invalid/retry checks; actual I/O interruption unmeasured. |
| SCO-07 | [SCORES.C:630–641](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L630-L641): explicit confirmed reset ignores remove failure and reopens screen. [DOS #117](https://github.com/ixylon88/Descent/issues/117). | Unchecked deletion path absent; explicit original Ctrl+R reset feature not implemented in current view. Desired compatibility still open. |

[Win64 #264](https://github.com/ixylon88/Descent-Win64/issues/264)
tracks all three dispositions; actual [user_file.cpp:10–53](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/formats/user_file.cpp#L10-L53)
and [d1_high_scores.cpp](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/formats/d1_high_scores.cpp).
Historical findings concern source-level failure paths, not measured
DOS data loss. Each independent issue is a targeted patch15a task;
no automatic behavior/ABI change. Preserve malformed existing data
unless deliberate user-approved reset/repair; explicitly separate
a new game, abort, and deletion of a ranking.

## Implication for differential saving

Owner boundaries: active mine L (including entry pilot, local flight
clock/fraction, doors/robot identities/local random streams/pending
cues); committed campaign ledger C; profile P (identity, preferences
and unlocks), persistent ranking H, and transient result/confirmation
owner R. Cancel keeps C,L, pending policy and existing H. Abort drops
L and abandons C for that run, never commits an unsubmitted H.
Diagnostic reset constructs L from its existing entry baseline, not
from fresh campaign zero. New Game discards old C/L/R, creates new
pilot and route while preserving P/H. An intermediate settlement consumes
the next entry once; terminal settlement commits once before the score
screen; a ranked result submits once after confirmation. A save/load
implementation must not resurrect an already consumed next-level
handoff or high-score submission. No new terminal, tick-zero,
death or result-page capture admission. Persist exact numeric ledger
only in supported active flight; high-score files and profile remain
separate. [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#8](https://github.com/ixylon88/Descent-Win64/issues/8), [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).

## Reproduce

From repository root, trusted Win64 source tree at recorded revision
outside the editor checkout, Python 3, GNU C++17 and linker:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --series campaign-reset --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --series campaign-reset --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --series campaign-reset --jobs 8 --sanitize
```

GCC 14.2.0, Linux x86-64: all 126 exact blobs checked, optimized and
fail-fast UBSan execute successfully, identical output including
`CAMPAIGN RESET PASS`. Ten previous series pass check-only on their
own recorded pins (not re-executed). SVG is rendered using
`inkscape docs/research/figures/d1-native-campaign-reset.svg --export-filename=/tmp/campaign-reset.png`
and visually inspected. Isolated temporary file writes only, cleaned by
observer; no user or original game data. Public DMR CI checked
separately, no private GitHub Actions requested. No app/game/format
change. The native scope does not establish a complete DOS or Windows
campaign restart.
