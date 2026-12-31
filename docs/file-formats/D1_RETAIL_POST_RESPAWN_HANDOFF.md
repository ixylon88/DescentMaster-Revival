# Registered DOS 1.5: successful ordinary handoff after respawn (R2b)

## Scope and evidence tiers

Continuation of [R2a #355](D1_RETAIL_RESPAWN.md#actual-registered-dos-15-r2a-observations-pr-355)
and [R1 #353](D1_RETAIL_NORMAL_HANDOFF.md). Base
`79b24d799f4e0ea72d7779d86a21b774c697e6d9`; case R2b, 31 December 2026.
The independent Win64 research session supplied a private ZIP containing
the actual **retail DOS** runs, not Win64 gameplay. The previous quiet
R2a archive was supplied separately. No fresh DOS, compiler, emulator or
Win64 run in this review. Both manifests (16 + 12 members) matched all
member bytes, including screenshots and notes. No original bytes,
individual private digests, screenshots or routes are published.

Reported environment as in #355: original Registered 1.5 (5 January 1996),
stock mission, Hotshot (d=2), single-player, Linux x64, emulators 8.5.3
(DOSBox), Node 24.24.0, pngjs 7.0.0, normal core, 32,000 fixed cycles,
32 MiB, SVGA S3, keyboard, disposable separate installations; diagnostic
pin [Win64 3281748c808c](https://github.com/ixylon88/Descent-Win64/tree/3281748c808c59d747f54e8cc720b6e6dcbb4954).
The reported game/config/resource/pilot input digests match those in the
quiet R2a notes. Original executables/resources and live input events
were not available to rehash or replay here.

## Qualified anchor and routes

- R is byte-identical to the already qualified quiet R2a A/R. Both prior
  quiet respawn branches pass again, including four selected snapshot
  witnesses. The R2b record contains the matching private prior archive,
  R and C fingerprints.
- A reportedly restored R in a fresh disposable session, immediately
  captured C, then flew without loading C or any intermediate save.
  B reportedly loaded that byte-identical C in a new game process.
  C is a new capture, not merely a renamed R. R and C have identical
  decoded player/ledger fields, exact player position, intact reactor
  snapshot and four selected witnesses; both clocks are equal, at
  1122163 raw. This does not certify complete world equality.
- Independently chosen successful flights from separated attempts; other
  deaths/aborts were excluded, not evidence of universal success. The
  routes and input sequences differ, so no frame or AI/RNG equivalence.
  Each made six further kills, acquired the red key, destroyed the
  reactor and escaped normally; no reported additional death or extra
  life pickup. X is the last valid save before exit, N the first save
  in mine 2 without new flight/fire input. One redundant B export was
  reportedly byte-identical to X; it is not an extra observation.
- Both X contain reactor flag 1, each N flag 0 and a live reactor.
  Player segment 0 at R/C, 69 at both X, 326 at both N. Full bounded
  counted-layout and exact EOF checks used segment counts 285 then 403.
  Not a complete semantic validator. Both result images and both arrival
  images were viewed independently (320x200); the bonus rows below were
  manually read, then checked against the archive transcription.
  The final flight was in enemy proximity; matching whole resource
  bonus units do not rule out unobserved sub-unit damage after X.

![Retained ledger and independent branches after the same post-respawn anchor](../research/figures/d1-retail-post-respawn-handoff.svg)

## Settlement and continuing campaign ledger

| Decoded field | R and C | A/X | B/X | A/N | B/N |
|---|---:|---:|---:|---:|---:|
| Entry score | 0 | 0 | 0 | 12075 | 12000 |
| Current score | 200 | 6800 | 6800 | 12075 | 12000 |
| Lives | 2 | 2 | 2 | 2 | 2 |
| Kills local / total | 1 / 1 | 7 / 7 | 7 / 7 | 0 / 7 | 0 / 7 |
| Robots local / total | 39 / 39 | 39 / 39 | 39 / 39 | 64 / 103 | 64 / 103 |
| Hostages local / total | 2 / 2 | 2 / 2 | 2 / 2 | 2 / 4 | 2 / 4 |
| Passengers / rescued | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| Shields (16.16 raw) | 6553600 | 1734989 | 1714602 | 6553600 | 6553600 |
| Energy (16.16 raw) | 6553600 | 4816896 | 4489216 | 6553600 | 6553600 |
| Concussion | 5 | 0 | 0 | 5 | 5 |
| Key flags | 0 | 4 | 4 | 0 | 0 |

Original-resource counts (285 segments, 39 robots, 2 hostages in mine 1;
403, 64, 2 in mine 2) are reported independently counted by
DescentMineIndex in the separate session. The checker uses them as input,
not counts inferred from N. This is not a new local count of the HOG/PIG.

| Observed bonus row | A | B |
|---|---:|---:|
| Shield | 780 | 780 |
| Energy | 1095 | 1020 |
| Hostage | 0 | 0 |
| Skill | 3400 | 3400 |
| Full rescue | absent (0) | absent (0) |
| Total bonus | 5275 | 5200 |
| Total score | 12075 | 12000 |

At d=2 both have skill
`100 floor((6800-0)/200)=3400`, rather than the
counterfactual common-save rebase `100 floor((6800-200)/200)=3300`.
A globally zeroed entry baseline would be indistinguishable here;
the nonzero-entry #353 result separately discriminates that case.
Both have floor(shields)=26, so 26*30=780. Energy is 73.5 versus 68.5
units, floored before multiplication by 15: the *entire* 75-point
difference is explained by the energy term. Each new entry equals its
own final score. Do not equate compatible ledgers with matching total
scores in two distinct flights. Neither path crosses 50,000 or awards a
ship; the original loss is not debited again. New mine reset/floors
apply only after bonus settlement; original key bit clears, ammo floors
to five, selection/ownership and laser index are preserved. No positive
passenger-credit or natural life-award evidence in these actual runs.

The cumulative denominators add the new level once:
103-64=39 and 4-2=2; the local kill count resets but seven total kills
remain. The two clocks advance independently per branch:

| Raw 16.16 | R and C | A/X | B/X | A/N | B/N |
|---|---:|---:|---:|---:|---:|
| Local time | 1122163 | 4209009 | 4175690 | 49742 | 50311 |
| Total time | 1122163 | 4209009 | 4175690 | 4268539 | 4315016 |

All hour bytes zero. Transition projection total(N)-local(N) =
4218797 / 4264705 (A/B), compared to X residuals 9788 / 89015 raw
(about 0.1494 / 1.3583 s); new local time ~0.759 / 0.768 s.
The differences are not evidence of a clock bug or a matched-tick
experiment. No claim about the LVL-01 nonzero-hour case.

Pinned original sources (same revision as previous studies):
[GAMESEQ.C:1336–1392](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1336-L1392)
ordinary death;
[1059–1107](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1107)
bonus;
[1147–1195](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1147-L1195)
successful exit/credit;
[514–577](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L514-L577)
new mine initialization;
[GAUGES.C:1177–1247](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L1177-L1247)
life-credit thresholds. Save layout from the existing DGSS v7 model.

## Reproduce

Python 3.12.16; no game data is needed for artificial fixtures. The
earlier offline preparation files were not recovered in this workspace;
the checked, narrower ordinary-route verifier is reconstructed against
merged #355 and the actual supplied archive, reusing existing helpers.
A secret route must be separately qualified, not coerced into this checker.

```sh
python3 modern/tools/verify_d1_retail_post_respawn_handoff.py --self-test
python3 modern/tools/verify_d1_retail_post_respawn_handoff.py \
  --archive "$PRIVATE_R2B_ZIP" --respawn-archive "$PRIVATE_R2A_ZIP" \
  --respawn-branch A --level 1 --difficulty 2 \
  --segments 285 --next-segments 403 --old-counts 39 2 --next-counts 64 2 \
  --retain-slot 20 --retain-slot 25 --retain-slot 34 --retain-slot 35 \
  --a-bonus 780 1095 0 3400 0 5275 12075 \
  --b-bonus 780 1020 0 3400 0 5200 12000
```

Actual checks passed, 28 manifest entries and both branches, with the
prior quiet pair separately revalidated. Artificial layout pair with
positive passenger credit and 12 negative controls passed. Unchanged
bonus-pair (7 negative), normal handoff (29 + 4 negative), respawn
(25 + 4 negative) and layout (11 synthetic checks) self-tests passed.
The negative cases include wrong prior bytes, report linkage,
recapture score change, invalid phase, further ship loss, wrong kill or
denominator, truncation, missing PNG header, pilot mismatch and differing
independent oracles. No image recognition is claimed. No new DOS bug
or Win64 defect established. No save writer or game logic changed.

## Disposition

R2b ordinary route agrees within stated capture conditions; the
signed secret route, positive rescue/life-credit and later-mine
post-death nonzero entry witness remain **unobserved**. These can be
combined with other natural runs rather than mandating a repeat death
now. Preserve the existing #353 nonzero-entry evidence separately.
R3 (disposable pilot, menu transactions, new campaign/high-score) is
the next independent retail priority; R4 and I1 alignment/I2–I6 remain
open. For the editor and Win64 logical-difference plan, preserve the
mine-entry score until successful settlement, independently of
ship resets and checkpoint capture; carry campaign totals once at
new-mine admission. No new DOS bug issue; continue
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
and [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177);
[Win64 #233](https://github.com/ixylon88/Descent-Win64/issues/233) remains
the separately tracked collateral phase, not retested here.
