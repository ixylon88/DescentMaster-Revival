# D1 registered 1.5: supplemental H/T hostage settlement

Research PR #359, 31 December 2026. Refs [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#233](https://github.com/ixylon88/Descent-Win64/issues/233).
Follow-ups to [R2a](D1_RETAIL_RESPAWN.md), [R2b](D1_RETAIL_POST_RESPAWN_HANDOFF.md), [R4](D1_RETAIL_ENVIRONMENT.md). Source pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. Registered 1.5, standard mines 1 → 2, single-player, no cheats, DOSBox as reported, H Hotshot (2), T Trainee (0). Not a new execution.

## 1. Evidence boundaries

The supplemental archive has 307 manifest payloads. The separate prior R2a collateral archive has 28; the supplementary catalog matches its archive hash and payload count. 52 H/T saved snapshots (12 H, 40 T), plus the prior collateral C; other supplementary areas checked only for archive integrity. Reused the previously independently counted stock mine sizes (285/403 segments, 39/64 robots and two hostages each). No new resource extraction. Four byte-exact seed links:

| Destination | Prior bytes |
|---|---|
| H approach | R2a collateral A/R |
| H/A | H approach shoot |
| H/B | H/A C |
| T/B | T/A C |

H approach, H/A, H/B, T/A and T/B are reported distinct processes. The earlier failed or lost approaches are not counted as additional successful flights. T/A begins from a new ordinary game, proceeds through an actual key pickup, death, rescue and reactor destruction; branches only after the reactor has already been destroyed. This is not a two-death A/B pair. T/B loads its exact common state while the evacuation timer is active; it does not repeat the death or collection. H and T have different difficulty and combat histories; do not compare them as a controlled difficulty experiment. Selected first post-C steering instructions match within each pair; T/B has an additional checkpoint and different later instructions. No equal tick schedule or exact position claim.

## 2. Positive death and passenger observation (T)

| Snapshot | Player segment | Score | Lives | Red key bit | On board | Live hostage objects | Campaign rescued |
|---|---:|---:|---:|---:|---:|---:|---:|
| fresh base | 0 | 0 | 3 | 0 | 0 | 2 | 0 |
| before key | 188 | 500 | 3 | 0 | 0 | 2 | 0 |
| after key | 193 | 500 | 3 | 4 | 0 | 2 | 0 |
| R after death | 0 | 500 | 2 | 4 | 0 | 2 | 0 |
| before rescue | 112 | 900 | 2 | 4 | 0 | 2 | 0 |
| first | 213 | 1,900 | 2 | 4 | 1 | 1 | 0 |
| both | 215 | 2,900 | 2 | 4 | 2 | 0 | 0 |
| C (reactor destroyed) | 67 | 8,200 | 2 | 4 | 2 | 0 | 0 |
| N (A and B, mine 2) | 326 | 12,230 | 2 | 0 | 0 | 2 (new mine) | 2 |

The existing quiet ordinary-death projection checker qualifies got → R: score and kills 500/2 retained, life debit 3→2, key bit 4 retained and removed key object not recreated, same two hostage identities and intact reactor, shields/energy restored to 100 and default Trainee ammo 7. Raw local and campaign clock delta both 955,673 (~14.58 s). Screens show key granted, death prompt and respawn; R is before hostage rescue, so **no positive passenger-loss-on-death observation**. The first collection increments score by exactly 1,000 and passenger count by one while removing the corresponding hostage object; second likewise. The two individual identities are retained until their respective removal, and campaign rescue credit remains zero in all mine-1 snapshots.

Source: [GAMESEQ.C:580–607](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L580-L607) resets ship state; [GAMESEQ.C:1305–1392](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1305-L1392) distinguishes ordinary death from destroyed-reactor death; [COLLIDE.C:1364–1377](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1364-L1377), [HOSTAGE.C:340–357](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/HOSTAGE.C#L340-L357) for pickup credit. The ordinary successful exit credits `hostages_rescued_total += hostages_on_board` in [GAMESEQ.C:1147–1153](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1147-L1153); the new mine resets local passengers, increments denominators and clears local keys in [GAMESEQ.C:537–566](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L537-L566). No inference of frame-exact internal ordering from pictures.

H is a separate late hotshot continuation: earlier collateral seed has one life, 1,400 points, six kills, red key, intact reactor and zero passengers (prior C had two lives, 1,200 points and five kills). The observed change is compatible with prior collateral damage; no new causation proof. H approach reaches 1,700/7 kills, then C 7,200/8 kills after reactor destruction. Both H exits take one life into mine 2 without passenger credit.

## 3. Observed result screens and settlement

All four actual bonus screens manually reviewed, both pictures byte-identical within each pair; H full-rescue row absent (not a displayed zero). Other save fields remain independently decoded.

| Row | H/A = H/B (Hotshot) | T/A = T/B (Trainee) |
|---|---:|---:|
| Score before settlement | 7,200 | 8,200 |
| Shield | 240 | 540 |
| Energy | 1,245 | 490 |
| Hostage | 0 | 1,000 |
| Skill | 3,600 | 0 |
| Full rescue | absent / 0 | 2,000 |
| Bonus total | 5,085 | 4,030 |
| Total / next entry | 12,285 | 12,230 |
| Lives | 1 | 2 |
| Total robot kills | 8 | 5 |
| Campaign rescued | 0 | 2 |
| Next-mine passengers | 0 | 0 |

For difficulty d, the source [GAMESEQ.C:1059–1094](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1094) uses shield floor · 10(d+1), energy floor · 5(d+1), P · 500(d+1), full rescue only when P equals the mine denominator, then P · 1000(d+1). Skill is zero when d ≤ 1 and otherwise floor-to-hundreds of (score−entry)(d−1)/2 in the nonnegative bounded domain. Extended the previously positive-skill-only arithmetic helper without changing its strict handoff interface. This is a verifier scope extension, not a bug in the historical game.

### Final shield is interval-valued, not known exactly

The last saved X is before the final exit, not the actual producer of the bonus row. Its integer floor sometimes differs from the later screen. With q=65,536, the observed shield bonus b implies integer shield s=b/[10(d+1)] and raw shield at billing in [sq,(s+1)q−1]. The checker selects this lower endpoint **only as a proxy for the floor** and verifies that the screen is compatible with non-increasing shields and a selected conservative net reduction bound <10 HP; this is a verifier domain, not an independently measured damage bound. All admissible raw values remain below 100, thus the next-mine minimum is independent of the exact raw value. In particular:

| Branch | Last X raw shield | Last X shield (approx.) | Screen floor | Compatible raw net reduction interval |
|---|---:|---:|---:|---:|
| H/A | 609,301 | 9.2972 | 8 | [19,478, 85,013] |
| H/B | 581,785 | 8.8773 | 8 | [0, 57,497] |
| T/A | 3,766,981 | 57.4796 | 54 | [162,502, 228,037] |
| T/B | 3,635,721 | 55.4767 | 54 | [31,242, 96,777] |

The shield row cannot be independently predicted exactly from X, nor can the exact damage producer or timing be recovered. The energy row matches each X (83.5 H, 98.5 T). The remaining bonus rows, sums and all following ledger changes agree with source-derived arithmetic and captured values. New mine shows 100 shields/energy, default ammo minimum, local kills zero, 64/103 robots and 2/4 hostages (local/campaign), retained overall kills and correct rescue credit; score equals entry score. New mine local clock under one second. Last X-to-handoff campaign-clock gaps 128,074/115,620 raw H and 141,342/135,357 raw T; these include unobserved gameplay and transition time, not an isolated endlevel clock measurement.

## 4. Implications and reproduction

An editor or differential save must distinguish a hostage world object, passengers on the ship, campaign rescued totals, score at pickup and deferred rescue bonus/full-rescue credit at successful exit. Loading the destroyed-reactor common state must preserve both passengers and the as-yet-uncredited campaign ledger; it must not repeat pickup points or prematurely credit or clear passengers. Once the actual exit commits, add the two campaign rescues exactly once, settle the bonus and reset the next-mine local passengers. The positive Trainee pair is strong evidence for this transaction including the normal exit after fresh reload; a Hotshot positive-passenger pair directly from the quiet R2a respawn, death while carrying passengers, secret exit and instrumented first-tick/time comparisons remain open.

[Tool instructions](../../modern/tools/README.md#supplemental-ht-retail-hostage-settlement). Python 3.12.16: 335 manifest payloads, 52 H/T save snapshots and one earlier collateral C checked, four seed links and four bounded settlements, existing T ordinary-death projection, ten negative in-memory controls and three skill-gate controls PASS. Manually reviewed private pictures (Pillow 13.0.0). Previous strict normal, R2b and ordinary-death self-tests PASS. No new historical bug, no claim about current Win64 implementation, no private original bytes, digests or images published.

Regression recheck after extending the skill gate: existing R4 actual archive and eight negative controls PASS, existing profile-transaction artificial self-test and 12 negative controls PASS; both altered Python modules compile. No new gameplay run.
