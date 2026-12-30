# Registered DOS 1.5: observed final-mine save/reload bonus pair

Continuation of [#349](https://github.com/ixylon88/DescentMaster-Revival/pull/349)
and [#350](https://github.com/ixylon88/DescentMaster-Revival/pull/350) (R1,
[historical runtime priorities](D1_HISTORICAL_RUNTIME_PRIORITIES.md)).
DMR base `be8c0c1b985646d5c6e04a25f9aebbe2544c057f`; both public workflows
for #350 passed. The execution was reported and recorded in the separate
Win64 project session using the supplied original Registered DOS game,
not Win64 gameplay. This research session independently inspected the
private archived run record, screenshot pixels and three save prefixes;
it did not launch the original game. Historical static source is still
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`, not a claim that the retail
executable is byte-identical to the reproducible Watcom reference build.

## Reported run conditions, provenance and limits

The private record reports `DESCENTR.EXE` with Registered v1.5 Jan 5, 1996
banner, SHA-256 `7940375a9e5ed4d097842290523b14edff984235d43f1f71a6db6e223bcf940e`,
matching HOG `83d76ff0c46bb2e7348a49bdd287ad764abeda0d851bfb16b42c1ede93b21052`
and PIG `093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe`.
The executable and asset bytes were not independently read in this research
session. Reported DOSBox through emulators 8.5.3, normal CPU core, 32,000
fixed cycles, 32 MB, sound disabled, independent virtual drives, original
keyboard/menu interaction, no runtime hooks or external memory modification.
The existing suitable save was in final mine 27, difficulty 4 (Insane),
cheat flag 0. For this trial the unusually high shields/energy, 145 lives,
and ammunition were already present in the supplied starting state of
unknown provenance. They do not prove an unmodified campaign or a
natural stock-capacity run. No claim about how these values arose.

A created the common in-flight save with the boss still alive and reactor
intact, then proceeded without reloading. B reportedly exited DOSBox fully
and started a separate process with duplicate pilot and the byte-identical
saved slot. Both ran from the boss arena to the exit and showed Level 27
Complete; the separate load-choice screenshot and the two control saves
support the reported procedure. Control saves were created before the
exit in each branch and reportedly never reloaded. Their additional capture
operations mean this is a save-through/reload pair **with control captures**,
not a no-save non-interference experiment. Different manual movement,
combat, boss teleports and damage are expected; exact inputs and first
post-restore ticks were not matched. B reportedly reached the high-score
screen after confirmation, but its final row was not included as evidence.
The screenshot is an ending bonus, not a subsequent level handoff.

All ten member digests independently matched the private archive's checksum
inventory; all three separately supplied files matched the corresponding
archive member bytes. The archive, save and image fingerprints remain in the
private evidence record rather than the public repository. No private bytes,
game graphics, names or traces are copied into Git.

## Independent score and settlement arithmetic

The packed 116-byte Registered v7 player prefix is at `0x13BD` (DMR
[dms_fields.c](https://github.com/ixylon88/DescentMaster-Revival/blob/be8c0c1b985646d5c6e04a25f9aebbe2544c057f/modern/core/dms_fields.c)).
Historical [PLAYER.H:206–255](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L206-L255)
separates entry score (packed +68) and current score (+72), time and
counts. [STATE.C:657–682](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L657-L682)
writes the full player; [899–903](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L899-L903)
restores it after level initialization in the ordinary in-flight branch.
[GAMESEQ.C:537–555](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L537-L555)
sets entry score and accounts initial mine denominators at entry;
[1059–1107](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1107)
calculates and displays the actual bonus. No arithmetic overflow in the
positive domain of these samples. For difficulty 4 the skill component
is floor(1.5 × (score − last_score) / 100) × 100, shields × 50, energy × 25
(using the whole portion of each positive 16.16 value), passengers × 2500,
full rescue passengers × 5000 only if all rescued, and final ships × 10000.

| Value | Common save | A: continued | B: fresh load |
|---|---:|---:|---:|
| `last_score` | 60,765 | 60,765 | 60,765 |
| `score` | 106,865 | 135,565 | 126,565 |
| Newly earned after common save | — | 28,700 | 19,700 |
| Earned since mine entry | 46,100 | 74,800 | 65,800 |
| Whole shields | 27,635 | 25,355 | 27,361 |
| Whole energy | 31,763 | 31,605 | 31,703 |
| Lives | 145 | 145 | 145 |
| Passengers / initial mine hostages | 0 / 0 | 0 / 0 | 0 / 0 |

Independently transcribed from the 320 × 200 result images and reproduced
from the respective pre-exit controls:

| Bonus row | A | B | B − A |
|---|---:|---:|---:|
| Shield | 1,267,750 | 1,368,050 | +100,300 |
| Energy | 790,125 | 792,575 | +2,450 |
| Hostage | 0 | 0 | 0 |
| Skill | 112,200 | 98,700 | −13,500 |
| Full rescue | 0 | 0 | 0 |
| Ships | 1,450,000 | 1,450,000 | 0 |
| Total bonus | 3,620,075 | 3,709,325 | +89,250 |
| Total score | 3,755,640 | 3,835,890 | +80,250 |

All rows and the reconstructed pre-bonus score (`total score` minus
`total bonus`) agree separately with the saved controls. The 80,250
higher score in B does **not** show restore inflation: the 89,250 larger
bonus combines 102,750 more energy/shield points with 13,500 less skill
bonus, offset by 9,000 fewer combat points. No need for identical manual
combat outcomes to discriminate the baseline in this bounded test.

| Candidate baseline | Skill A | Skill B | Outcome |
|---|---:|---:|---|
| Actual entry 60,765 | 112,200 | 98,700 | matches both absolute observations |
| Zero | 203,300 | 189,800 | rejected |
| Common save score 106,865 | 43,000 | 29,500 | rejected |

The absolute values are decisive. The difference alone (−13,500) cannot
discriminate those three baselines. This confirms the historical behavior
for this actual retail pair and supports the independent B/C/L ownership
obligation established in #349; it is not evidence that the whole Win64
or historical restore implementations are equivalent.

![Entry score stays separate from live score and the bonus in the two retail observations](../research/figures/d1-retail-bonus-pair.svg)

## Additional independently checked campaign aggregate projection

The two control saves are immediately before the final exit, not the
high-score record. Both absolute historical counts and clocks are in the
player record; previous accumulated values can be projected by subtracting
the active-mine counts/time within these observed non-wrapping intervals.
No assumption that the unusually configured initial counts are natural
campaign values. Values explicitly retain hours (a separate signed byte).

| Field | Common | A | B |
|---|---:|---:|---:|
| `num_kills_level` | 55 | 89 | 65 |
| `num_kills_total` | 2626 | 2660 | 2636 |
| `num_robots_level` | 70 | 106 | 85 |
| `num_robots_total` | 2565 | 2601 | 2580 |
| Total − level kills | 2571 | 2571 | 2571 |
| Total − level robot count | 2495 | 2495 | 2495 |
| Rescue total / hostage total | 107 / 107 | 107 / 107 | 107 / 107 |
| `GameTime` raw fixed | 1046616145 | 1053886525 | 1049678205 |
| `time_level` raw fixed | 22507195 | 29777575 | 25569255 |
| `time_total` raw fixed | 102687930 | 109958310 | 105749990 |
| Total − level time raw | 80180735 | 80180735 | 80180735 |
| Hours level / total | 0 / 4 | 0 / 4 | 0 / 4 |

In A, the increase `GameTime = time_level = time_total` (deltas, not
absolute values) is 7,270,380 raw fixed units, about 110.937 s; in B,
3,062,060, about 46.723 s. Prior time projection is four hours plus
80,180,735 raw units (1223.461 s). Earlier kill and robot denominators
stay separately recoverable in both branches. The live robot counts
increased, as did kills, by different amounts. Without a per-birth
observer, their cause/order is not established by the saves alone.
Do not enforce a ratio ≤100% or recompute past denominators from current
objects; #349 already distinguishes correct counts from misleading ratios.
This observation is not the final high-score time, actual rescue credit
or a proof of exact per-tick clock continuity: the snapshots precede
exit/ending and no high-score row was acquired. No direct observation
of entry into mine 27 or of the following normal mine. The first R1
later-mine score/aggregate/settlement objective is covered for this final
mine only; the normal exit handoff, ordinary quantities, other skill
levels, fresh natural campaign and actual instrumented I0/I1 remain open.

## Reproduction and tests

[Independent read-only checker](../../modern/tools/verify_d1_retail_bonus_pair.py)
uses Python stdlib ZIP reading without extracting or executing archive
contents. Use the private archive and optional three individual files
from the same trial. It verifies all ten member digests, the optional
three byte identities, bounded fixed-format prefixes with matching pilot
identity, positive domain, observed bonus arithmetic and prior aggregate
projection. It is not a full save structural/resource validation or
write-admission rule. It compares a transcribed table, not automated OCR.
Private files remain outside Git; pass authorized paths only.

```sh
python3 modern/tools/verify_d1_retail_bonus_pair.py --self-test
python3 modern/tools/verify_d1_retail_bonus_pair.py --archive "$PAIR_ZIP" \
  --standalone-save "$COMMON_SAVE" --standalone-a "$IMAGE_A" --standalone-b "$IMAGE_B"
# Expected rejection for an unrelated file in place of the common save:
python3 modern/tools/verify_d1_retail_bonus_pair.py --archive "$PAIR_ZIP" --standalone-save "$IMAGE_A"
```

Executed Python 3.12.16 locally: self-test PASS (synthetic positive bonus,
seven rejected prefixes); actual private input PASS (10 member digests,
3 identical standalone files, both absolute bonuses and campaign
projections); wrong standalone rejected. The source math and v7 offsets
were independently reviewed; private report/bundle's included verifier
was not executed. No new DOS source bug or Win64 defect is established.
Win64 [#177](https://github.com/ixylon88/Descent-Win64/issues/177) and
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
retain their remaining scope; no new file format or write policy.
