# Schema-3 activation: actual process interruption (experimental Win32)

Refs #54; PR #227. Continues [native held V3 activation](D1_ACTIVATION_ROTATE_V3.md)
and reuses the [V2 interruption diagnostic](D1_ACTIVATION_INTERRUPT_V2.md).
No production code or recovery mutation API changes.

The same test-only compile definition and explicit `--interrupt-at N`
prefix now accept `--activate-v3-save` and `--activate-v3-restore`.
The actual native path calls `TerminateProcess(GetCurrentProcess(), 0xe0 + N)`
at the selected checkpoint without CRT cleanup, scope finish, rollback
or recovery. The driver requires precisely that exit code and empty output.

| N | Last completed boundary | Slot | Backup | Stage leaf | Receipt | Fresh V3 read-only observation |
|---:|---|---|---|---|---|---|
| 1 | Preflight before create | O | — | — | — | HOLD |
| 2 | Stage CREATE_NEW | O | — | empty | — | HOLD |
| 3 | Stage copy/seal | O | — | S | — | HOLD |
| 4 | Receipt CREATE_NEW | O | — | S | empty | HOLD |
| 5 | Receipt flush/readback and named binding | O | — | S | complete | ORIGINAL_IN_SLOT (2), INCOMPLETE |
| 6 | Native O→backup success | — | O | S | complete | ORIGINAL_IN_BACKUP (3), INCOMPLETE |
| 7 | Native S→slot success | S | O | — | complete | STAGE_IN_SLOT (4), INCOMPLETE |

O = original object, S = distinct Stage object, — = absent.
Equal bytes do not imply equal file IDs. The complete V3 receipt is
948 bytes; moves must not change it. Points 5–7 require both the
persisted independent intent and full resource manifest to match anew.

![Schema-3 interruption and fresh recovery](../research/figures/d1-activation-interrupt-v3.svg)

## Independent fixtures and oracle

Each profile runs all seven checkpoints in a new disposable directory:

- Edited Save; unchanged Save.
- Different-level Restore; byte-identical Restore.
- Custom mission Save with missing alternate HOG and base-HOG fallback.
- Two-mission Restore with distinct mission descriptors, alternate HOGs,
  missing loose levels, shared base HOG and PIG: eight dependency entries.

Each entire fixture tree is checked against independently predicted
bytes and file IDs, including original, physically distinct Stage,
optional independent Restore source, unchanged resources and receipt.
At points 5–7 the independently encoded V3 receipt uses the predicted
rotated leaves and explicitly enumerated dependency probes, not names
read from the actual receipt. Fresh V3 recovery runs in a different
process and must report the precise layout, pending 3/3 for complete
receipts and exact manifest/open/missing counts. Points 1–4 cannot
bind resources. Both V3 and V2 reactivation refuse at points 2–7,
before any new Stage, receipt or move; V1/V2 readers and both explicit
V2 disposition adapters hold or report unavailable at all seven points.
No automatic recovery or cleanup in any observation.

For each complete receipt, after the activation process has exited,
mutate one PIG byte while preserving identity, length and creation/
last-write FILETIMEs; separately add a previously absent higher-priority
loose level. Each fresh V3 reader must retain the verified pair/layout
but report resource mismatch (status 10, resources 1/0), with no changes
to the fixture. Restore the disposable resources exactly and verify
matching fresh recovery again. This tests persistent evidence rather than
a lease surviving in the producer.

## Reproduction and limits

Build the MSVC/x86 native diagnostic using the exact checkpoint-enabled
command in [CI](../../.github/workflows/modern-win32.yml). On native
Windows with Python 3:

    python modern/tools/verify_d1_activation_interrupt_v2.py modern/out/dms-activation-win32-tests.exe --schema3

Without the new flag, the original V2 matrix remains unchanged.
The V3 matrix has 42 actual terminations, 42 fresh observations,
36 V3 and 36 V2 repeat refusals, 84 older reader holds, 84 unavailable
V2 disposition choices, 18 same-metadata resource mismatches, 18
new-priority-probe mismatches, 18 restored resource matches, and five
malformed CLI prefixes: 383 observations in total.

All fixtures are synthetic. Ordinary process termination after these
defined boundaries is not OS crash, interrupted I/O inside a synchronous
call, torn write, device failure or power loss; the OS and caches remain
alive. V3 recovery confirmation, return and archival execution, production
write authorization, full ancestry binding and real-game compatibility
are still outside this test. No Legacy runtime claim.

Local GCC 14.2.0 strict C89/UBSan model tests (same three compile
commands as the Linux CI job, with
`-fsanitize=undefined -fno-sanitize-recover=all` added):
1673/1673 activation sequence, 3624/3624 recovery review and
22122/22122 archive. Python 3.12.16 syntax and SVG XML checked;
native Windows execution requires CI.

The SVG was rendered with Inkscape 1.4 (`inkscape
docs/research/figures/d1-activation-interrupt-v3.svg
--export-filename=/tmp/dms-v3-interrupt.png` on one line) and visually
compared with the state table.

**CI (code commit `4051e327001b03f5c147e0c94b420e5fc52959c4`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50148497950)
passed GCC/Linux and MSVC/x86. [Native job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50148497950/job/154639497220):
**383/383 V3 observations**. All 42 actual terminations matched their
checkpoint exit codes, full predicted layouts, file IDs, and independent
receipt oracles. All 24 unverified receipts held; 18 complete receipts
recovered as exact INCOMPLETE layouts. All 36 V3 and 36 V2 reactivations
held; 84 older reader observations and 84 older disposition choices
held/unavailable. Each of 18 same-metadata resource edits and 18 new
priority probes caused resource mismatch and no mutation. All 18 restored
manifests matched anew. Five malformed prefixes rejected. Scope 111/111,
Win32 handle capability 789/789; both hosts 1673/1673 sequence,
3624/3624 review, 22122/22122 archive.
Existing V2 interruption suite 145/145; V2 preparation 84,
continuous preparation 74, activation 78, recovery 89, gap confirmation
57, archive confirmation 82, archive execution 86 and return 61.
V3 preparation 130, rotation 155, read-only recovery 185 also passed.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50148497862)
passed without executing the native V3 diagnostic.

**Continuation (PR #228):** [Read-only schema-3 gap confirmation](D1_RECOVERY_CONFIRM_V3.md).
