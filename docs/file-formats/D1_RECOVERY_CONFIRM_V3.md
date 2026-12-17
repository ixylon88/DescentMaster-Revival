# D1 schema-3 recovery confirmation (read-only)

Refs #54, PR #228. Continues [V3 read-only recovery](D1_RECOVERY_RECEIPT_V3.md)
and [actual process interruption](D1_ACTIVATION_INTERRUPT_V3.md).
The shared [V2 confirmation](D1_RECOVERY_CONFIRM_V2.md) mechanism now
also supports a separately typed V3 gap offer. No V3 move, archive
offer, archive execution, normal editor UI or write authorization.

## Offer and fresh confirmation

`dms_d1_bound_v3_offer` returns an opaque, exclusively owned
`DmsBoundV3Offer` only if the independent held V3 diagnostic returns
INCOMPLETE with ORIGINAL_IN_BACKUP: slot absent, O in backup, S at
Stage. Pair, persisted Save intent or separately selected Restore
source, and the complete current resource manifest must all match.
Initial and terminal layouts can be inspected but never issue a
gap offer. Missing, invalid or other-schema receipts and resource
mismatch do not issue one either.

![Independent reobservation across a human decision](../research/figures/d1-recovery-confirm-v3.svg)

The offer includes the exact 948 receipt bytes and ID, save directory
ID, roles and full object fingerprints, game directory ID, and exact
bounded read-scope observation (up to 13 keys, including absence).
Present entries include identity, size, creation/last-write times,
link count and attributes. Source identity/content/parent is bound
in the receipt and selected exact path in the scope snapshot.
All handles are released before asking the user; evidence is not a
lease or a move capability.

`dms_d1_bound_v3_confirm` consumes and clears the caller's pointer on
every outcome. `dms_d1_bound_v3_discard` releases an unused offer.
A separate explicit Return Original choice causes a new read scope,
with game directory identity checked before data acquisition, then
receipt size, bytes, directory and receipt ID checked before any
receipt-derived name is opened. Repeat independent pair, intent,
source and resource resolution/validation. Both observations must
match the persistent manifest in its entirety. Compare the fresh
scope paths, absence and present-file metadata to what was shown.
A newly coherent receipt with changed resource fingerprints is still
stale; metadata-only changes can also be stale even if the manifest
still matches. The expensive full resource hashes need not be
computed twice in a single held scope; V2 retains its separate
volatile resource digest comparison.

| Confirmation | Meaning |
|---|---|
| CANCELLED (0) | Explicit cancel, no fresh I/O |
| UNAVAILABLE (1) | No offer or unsupported selection, no fresh I/O |
| STALE (2) | Fresh acquisition, validation or comparison failed; no action |
| MATCHED (3) | Same independently verified gap and evidence; still INCOMPLETE, pending 3/3 |

No old snapshot can be used twice. The older V2 confirmation, return
and archive adapters remain schema-2-only; the V3 type has no move
entry point. The subsequent move must independently reacquire and
validate held handles; a closed read scope can never authorize a
later mutation. The receipt is not historical authentication and
does not account for unobserved ancestor changes, malicious/mapped
writers, transient changes that are exactly restored, OS crash or
torn writes/power loss.

## Reproduction and test matrix

Build the modern MSVC/x86 diagnostic using
[modern-win32.yml](../../.github/workflows/modern-win32.yml).
On native Windows, Python 3:

    modern/out/dms-activation-win32-tests.exe --confirm-v3-recovery SAVE_DIR GAME_DIR [BACKUP_SOURCE]
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --schema3

Reuse the actual stdin decision boundary of the V2 test. The child
prints its released offer and resource comparison, waits for
`return` or `cancel` (any other choice is unavailable), then prints
fresh confirmation and result of a repeated no-I/O consumption
attempt. Exit codes: 3 matched, 0 cancelled, 1 unavailable/stale,
2 invalid invocation or EOF. Full-tree snapshots compare bytes and
file/directory IDs, including when expected changes are made by
the disposable fixture driver between the two observations.

The matrix reuses the 57 V2 confirmation cases (with appropriate
V3 manifest holds and independently generated V3 receipts), plus
14 V3-specific observations and four CLI rejections. Save includes
all eight modes, Restore from identical and different data, and
eight probes in a two-mission maximum-scope fixture. Negative
cases include the receipt, slot/backup/stage, Restore source,
directory binding, resource identity, content with identical
metadata, newly present probes, changes before the initial offer,
coherently rewritten V3 manifest, changed schema and old reader
isolation. Also test actual point-6 process terminations for Save and maximum-scope
Restore, then confirm the resulting gap without any fixture rename.
Also cover missing alternate HOG, restored resources,
unconsulted file, metadata-only stale while a fresh V3 read still
matches, and read-only sharing. No original game assets or private
save files. Observed 75 V3 observations; V2 confirmation remains 57,
archive confirmation 82, archive execution 86 and return execution 61.

Local GCC 14.2.0 strict C89/UBSan: same Linux CI compile commands for
sequence, review, archive and V3 codec with
`-fsanitize=undefined -fno-sanitize-recover=all`:
1673/1673, 3624/3624, 22122/22122, 17757/17757 respectively.
Python 3.12.16 syntax checked. Native execution requires CI.

SVG XML checked; rendered with Inkscape 1.4 via:

    inkscape docs/research/figures/d1-recovery-confirm-v3.svg --export-filename=/tmp/dms-confirm-v3.png

The rendered diagram was visually compared with the read-only contract.

**CI (code commit `4b6b0e47d35b7331157eeafd2788079905019fef`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50154160727)
GCC/Linux and MSVC/x86 passed. [Native job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50154160727/job/154659460923)
**75/75 V3 observations**: 20 MATCHED (8 Save, 3 Restore, 1 maximum-scope
Restore, 1 unconsulted file, 1 restored bytes, 1 missing alternate HOG,
2 actual point-6 interruptions, 3 shared readers), 35 STALE (25 inherited
stale cases, 6 same-metadata resource/dependency edits, 2 new priority
probes, 1 coherently rewritten manifest, 1 schema change), 14 UNAVAILABLE
(including 2 pre-offer manifest holds and 2 schema-isolation cases),
2 CANCELLED and 4 CLI rejects. All full-tree byte/ID and receipt oracle
checks passed. The native handle capability suite passed 791/791
(two new no-I/O cases), read scope 111/111. Both modern hosts
1673/1673 sequence, 3624/3624 review, 22122/22122 archive; V3 codec
17757/17757 Linux, 17754/17754 MSVC. V2 confirmation 57/57,
archive confirmation 82/82, archive execution 86/86 and return 61/61
remain green; previous V2/V3 interruption 145/383 and V3 recovery 185
also passed. [Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50154160819)
passed without native V3 runtime execution.

**Continuation:** [V3 experimental return](D1_RECOVERY_RETURN_V3.md) adds a separate consuming move API; this read-only confirmation remains unchanged.
