# Registered DOS 1.5: observed menu, pilot and score transactions (R3)

## Evidence and scope

Continuation of [#347](D1_NATIVE_CAMPAIGN_RESET_OBSERVER.md),
[#348](D1_NATIVE_PROFILE_BOUNDARY_OBSERVER.md) and
[#356](D1_RETAIL_POST_RESPAWN_HANDOFF.md).
DMR base `93f5dd4ec894b0abf2cee3c0648b5f4080c88eca`, 31 December 2026.
Two real, separate R3 runs from the Win64 research session: the primary
archive and the compact R3 subsection of the supplementary private
evidence archive. Each uses two clean DOS processes, the second starting
from the first process's final file set. Both use the same reported
unmodified Registered 1.5 DOS game (5 January 1996), Hotshot, stock
mission, no cheats or instrumentation; diagnostic pin
[Win64 3281748c808c](https://github.com/ixylon88/Descent-Win64/tree/3281748c808c59d747f54e8cc720b6e6dcbb4954).
Linux x64, emulators 8.5.3 (DOSBox), Node 24.24.0, pngjs 7.0.0, normal
core, 32,000 fixed cycles, 32 MiB, SVGA S3. Fresh disposable pilot
creation via the menu (no pilot command-line option).

The earlier aborted recording (different outcome) does not have a
complete retained raw data set; do not merge those observations with
these repetitions. The supplemental archive also contains R2b
intermediate snapshots and separate H/T flights, not qualified by
this R3 review. R4 is separate. All 12 R2b, 82 primary and 307
supplementary manifest-member digests verified; the latter includes
members outside R3, whose semantic content is **not** evaluated here.
The supplementary catalog links the exact primary and prior R2b
archives. The two sets of recorded input logs are byte-identical
but describe host key holds and pauses, not matched simulation ticks.
The private inputs and the game identity are report evidence:
this review did not execute DOSBox, the game or the port, or re-hash
absent original assets. No images, individual digests, saves,
score tables, profiles or original game files are published.

![Separate persistent file owners and the two process lifetimes](../research/figures/d1-retail-profile-transactions.svg)

## A repeated file timeline

The neutral test alias owns ten numbered slots, one PLR; HI and CFG
are separate files. The archive has six actual DGSS v7 slot bytes
per experiment; two original seeds are byte-identical to the earlier
R2b C and A/N, respectively. All observed non-configuration file
rows have their payload rehashed and length verified (including
absence markers and exact payload inventory). CFG is explicitly
digest-only. In each trial 44 p1 and 10 p2 checkpoints record 13
file identities: 54 x 13 = 702 observations, 1,404 in total. Step
order, input-record labels, expected writes as changed snapshots,
all other unchanged snapshots, and initial p2 equivalence are
checked independently. The observed points do not prove identical
write calls or the absence of intermediate writes.

| Reached boundary | File-state observation in both runs |
|---|---|
| Boot with two old slots | SG0, SG1 exist; PLR and HI absent; SG2–9 absent. |
| New pilot confirmed | PLR created, CFG digest changes; both old slots untouched. |
| First new flight at Hotshot | Only PLR default difficulty changes (1 to 2). |
| Cancel save selection, cancel description | SG2 remains absent; PLR, HI, other slots unchanged. |
| Confirm save | SG2 created, an actual new mine 1 zero-score game. |
| Refuse abort, cancel restore selection, refuse restore confirmation | Persistent PLR/HI/slots unchanged, live cockpit resumes in viewed images. |
| Confirm restore of SG2 | Live cockpit returns; source slot unchanged. |
| Confirm voluntary abort | Main menu, no HI creation; preexisting slots retained. |
| Main-menu reload of SG2; select and confirm SG1 in flight | SG1 restores mine 2, only PLR unlock byte changes at confirmation. |
| Explicit control capture | Separately created SG3 corroborates restored mine 2. |
| Ordinary death, last life, Game Over and first-place prompt | HI still absent through the prompt. |
| Dismiss first-place text prompt | HI created, one winning row; all slots and PLR retained. |
| New campaign at mine 2 | SG4 newly saved, HI/PLR/older slots unchanged. |
| End p1 / boot p2 | All eight existing file identities match (seven payloads and CFG size/digest). Five unused SG slots absent. |
| High-score view / starting-level selector / load SG2 | HI, PLR and SG0–4 remain byte-identical; CFG reported digest changes at scores checkpoint. |
| Confirm separate control save SG5 | Only this new slot appears; previous files retained through final menu. |

The primary cancel/save/abort/restore and both sets of Game Over,
first-place prompt, ranking, level selector and resumed cockpit
images were viewed privately. The input labels and PNG markers
only identify the observations; screenshot interpretation is manual.
No assertion of unchanged live pose/time from an unchanged file.
No occupied-slot overwrite/cancel, concurrent writers, reset of
the ranking by Ctrl+R, I/O failure injection or malformed-input
behavior tested.

## Profile: loading is an independent progression producer

Source: [PLAYSAVE.C:261–282](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYSAVE.C#L261-L282)
defines the 20-byte versioned header, followed by counted 10-byte
highest-level entries. [523–555](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYSAVE.C#L523-L555)
implements a monotonic maximum and reads progression independently.
[STATE.C:876–921](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L876-L921)
reconstructs the level then installs saved player/policy fields;
[GAMESEQ.C:1484–1493](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1484-L1493)
updates the profile under the current single-player/no-cheat guard.
The actual PLRs are 522 bytes, little-endian RLPD, saved-game version
7, player structure version 16, one mission entry (empty stock name).
Three versions in each process:

| PLR capture | Default difficulty (offset 12) | Highest level (offset 29) |
|---|---:|---:|
| Confirmed new pilot | 1 | 1 |
| New Hotshot flight | 2 | 1 |
| After accepting mine 2 restore | 2 | 2 |

Exactly one byte changes in each transition, all 521 other bytes
remain equal; both preloaded slots retain their bytes. No Mine 1
exit by this new profile is needed to unlock Mine 2. The starting
level dialogue before the new campaign and again after process
restart offers up to 2. Reloading the earlier mine 1 SG2 does **not**
lower the profile or replace its high-score record; disk identity
stays equal. This qualifies the ordinary valid/no-cheat producer
of existing [RST-02 / DOS #85](https://github.com/ixylon88/Descent/issues/85),
not its erroneous mismatched outgoing/saved cheat case. It does
not establish a new bug or a bypass of an intended progression
policy. The correct port policy is to validate the saved state,
then decide eligible monotonic unlock under the saved policy;
a refused/cancelled candidate must never commit a profile.

## Active campaign versus profile and process clock

Both trials decode complete bounded counted layouts (285 segments
for mine 1; 403 for mine 2; counts from the previous independent
resource report), correct live player slot, intact reactor, and
the observed six save roles. No complete gameplay-state validation.

| Slot | Mine | Current / entry score | Lives | Local / total kills | Local / total robots |
|---|---:|---:|---:|---:|---:|
| SG0, old quiet R2b C | 1 | 200 / 0 | 2 | 1 / 1 | 39 / 39 |
| SG1, old R2b A/N | 2 | 12075 / 12075 | 2 | 0 / 7 | 64 / 103 |
| SG2, new campaign | 1 | 0 / 0 | 3 | 0 / 0 | 39 / 39 |
| SG3, restored SG1 | 2 | 12075 / 12075 | 2 | 0 / 7 | 64 / 103 |
| SG4, new campaign directly at mine 2 | 2 | 0 / 0 | 3 | 0 / 0 | 64 / 64 |
| SG5, restored SG2 after restart | 1 | 0 / 0 | 3 | 0 / 0 | 39 / 39 |

Both new campaigns begin with zero rescued/on-board hostages,
basic inventory and current initial hostage denominator 2, not the
outgoing campaign's 4. SG3/SG5 preserve the selected source's
player/ledger fields apart from advancing clocks, same player segment
and intact reactor identity. They are **not** exact first-tick
captures. Mine 2 restore elapsed 107263 or 107459 raw (1.6367 or
1.6397 s) and mine 1 restore 49761 or 52305 raw (0.7593 or
0.7981 s); absolute 16.16 player positions also change within those
segments. The time increments are equal for the local and total
clocks within each branch. The reported capture delays explain why
we must not demand position equality or attribute the displacement
to the restore algorithm alone.

A particularly discriminating actual observation concerns SG4
(the new campaign in the **same** process):

| 16.16 clock, raw | Primary | Repeat |
|---|---:|---:|
| New local and total time (each) | 82516 | 80375 |
| Saved process GameTime | 7163062 | 7159267 |
| GameTime minus campaign time | 7080546 | 7078892 |
| Difference in seconds | 108.040558 | 108.015320 |

The new statistics reset; the process time does not reset to the
new campaign epoch. This is actual non-overflow evidence for the
source distinction in [#347](D1_NATIVE_CAMPAIGN_RESET_OBSERVER.md).
[GAMESEQ.C:479–510](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L479-L510)
zeros player stats; [996–1017](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L996-L1017)
starts the requested mine; the process clock in
[MGLOBAL.C:187–191](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MGLOBAL.C#L187-L191)
has a different lifetime. [GAME.C:3954–3995](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L3995)
advances it by the simulation interval; [DOS #29](https://github.com/ixylon88/Descent/issues/29)
already tracks signed range exhaustion. No overflow or crash observed;
this adds an actual producer/lifetime observation, not a new independent
defect. Save restoration can also replace the process clock, so wall
time since process launch is not an equivalent substitute.

## Terminal ranking, independent file

[GAMESEQ.C:1336–1387](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1336-L1387)
submits Game Over; [GAME.C:2790–2829](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2790-L2829)
does not submit ordinary abort. [SCORES.C:268–289](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L268-L289)
gives the packed DHS v1 table: 4-byte signature/version, 50-byte
message, ten 24-byte rows = 294 bytes. [317–344](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L317-L344)
makes a missing-file default table in memory;
[409–480](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L409-L480)
computes ratios/seconds and inserts by strict score order, then
writes after the first-place message input.

| Row field | Primary | Repeat |
|---|---:|---:|
| Score, independently read from result/retained image | 12275 | 12675 |
| Rank | 1 | 1 |
| Difficulty / starting / ending mine | 2 / 1 / 2 | 2 / 1 / 2 |
| Recorded time, seconds (both images 0:01:48) | 108 | 108 |
| Stored kill percentage | 7 | 9 |
| Stored hostage percentage | 0 | 0 |

The initial slot has 12075 points, seven old total kills, 103 robot
denominator; the repeats have different terminal score and kill
percentage despite identical input logs. No terminal save from which
to independently invert or verify the exact kill attribution or
percentage denominator. The captured ranked row and its preserved
image agree on score, level range, skill and time. The nine remaining
default scores are 10000 down to 2000, one new ranked entry, no
duplicate. No HI before first-place prompt dismissal; the original
dialog explicitly tells the user to finish with Escape, not a
cancellable transaction with a documented discard. Mere file view,
new game and old-slot restore do not replay this submission.
Snapshot identity cannot count internal overwrites of identical bytes.

See existing SCO-05–07 [DOS #115](https://github.com/ixylon88/Descent/issues/115)
–[#117](https://github.com/ixylon88/Descent/issues/117) /
[Win64 #264](https://github.com/ixylon88/Descent-Win64/issues/264):
these successful retail writes do not exercise malformed files,
interrupted writes or delete errors. PLR/CFG failure pathways
[#121–125](D1_NATIVE_PROFILE_BOUNDARY_OBSERVER.md#new-dos-issue-ledger)
and [Win64 #265](https://github.com/ixylon88/Descent-Win64/issues/265)
likewise remain separately tracked. No new historical bug.

## Reproduction and follow-up

Python 3.12.16; the bounded existing archive helper gets an optional
member-count limit (default remains 64; R3 explicitly uses 400,
8 MiB per member and 32 MiB total unchanged). Review images manually,
then pass the two independently transcribed score/time oracles:

```sh
python3 modern/tools/verify_d1_retail_profile_transactions.py --self-test
python3 modern/tools/verify_d1_retail_profile_transactions.py \
  --archive "$PRIVATE_R3_ZIP" --supplement "$PRIVATE_SUPPLEMENT_ZIP" \
  --r2b "$PRIVATE_R2B_ZIP" --pilot-stem COMPARE \
  --scores 12275 12675 --seconds 108 108
```

Actual 401 archive-member digests, 108 checkpoints / 1,404 observations,
profile transitions, DHS row, exact prior seeds, fresh/restore
projections and both input logs PASS. Artificial positive
profile/table/timeline and 12 negative controls PASS; seven private
in-memory negatives per run PASS (wrong observation coverage/digest,
changed seed, bad restored ledger, new-game life debit). Normal
handoff, post-respawn handoff, and respawn self-tests passed with the
changed helper. No original files edited. All tests are read-only
review or artificial fixtures; they are not actual file-failure tests.

For the DIFF plan: distinguish active checkpoint B,C,L from P (pilot),
O (machine options), H (rankings) and transient R (menu/result intent).
Separate cancellation, validated restore publication, eligible unlock,
and high-score submission. Do not rewind unrelated file identity
on older-slot load, rebase earlier score or confuse process and
campaign clocks. The editor must not infer exact file-write success
or full validity from these happy-path observations. R3 agrees within
the stated capture conditions; R4 and supplemental H/T, secret handoff,
I1 alignment and I2–I6 remain separate. Link
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177);
no new gameplay change or write admission.
