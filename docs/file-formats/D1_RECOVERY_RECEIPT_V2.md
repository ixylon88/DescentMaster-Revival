# D1 schema-2 receipt-bound read-only recovery

PR #209, continuation of [native preparation](D1_ACTIVATION_PREPARE_V2.md)
and [schema-2 wire format](D1_ACTIVATION_RECEIPT_V2.md).

The explicit modern Win32 entry point
`dms_d1_bound_v2_recovery(save_dir, game_dir, backup_source, report)`
reads exactly the 384-byte schema-2 receipt at `DMSRCV.BIN`. It does
not fall back to schema 1. Existing schema-1 discovery, confirmation
and archival remain schema-1-only. **No V2 recovery offer or write
authorization exists**, even for the recoverable gap.

The shared review code verifies the reserved leaf, receipt object
identity, directory identity, canonical record and three role names
before inspecting those names. Receipt identity may not alias either
recorded candidate, directory, or Restore source/parent. The only
eligible namespace patterns are:

| Slot | Rotation backup | Stage leaf | Original/staged role indices |
|---|---|---|---|
| O | absent | S | 0/2 |
| absent | O | S | 1/2 |
| S | O | absent | 1/0 |

The selected physical objects must match the recorded identities,
64-bit lengths and SHA-256 fingerprints, not merely their names or
content. The integrated candidate pair is independently validated
against the explicitly selected installation, on the same held
streams. The original/staged names are obtained from the receipt;
the operation is obtained from it, not a CLI mode switch.

- Save: replay the persisted raw edit intent using the independent
  complete output verifier. A supplied source locator is rejected.
  Unrequested bytes must be identical and EOF must match.
- Restore: require an explicitly selected current source locator.
  Its parent directory identity and ordinary single-link source
  object's identity, length and digest must match the recorded
  Restore intent. A byte-identical replacement or a move to a
  different parent is not accepted. A different leaf of the same
  object within the same parent is allowed (the record stores no
  source path). Compare actual source/Stage bytes and EOF independently
  of hashes. The source may not alias O, S or the active receipt.

Repeat the complete receipt observation (all 384 bytes and receipt
ID), original/Stage fingerprints and missing/occupied names; do not
consult changed receipt names. Reobserve the selected source and
verify directory names and every cached data/resource binding before
releasing the scope. The `record` CLI field is the raw observation of
the Restore parent/object match, not a final authorization. As in
schema 1, the final status is authoritative: 0 argument held, 1
discovery held, 2 namespace held, 3 scope held, 4 repeated evidence
held, 5 pair held, 6 INCOMPLETE, 7 edit held, 8 Restore held.
INCOMPLETE retains pending 3/3.

A CRC-consistent rewritten receipt is not authenticated historical
evidence. Neither fingerprints nor leases after return establish
historical provenance, all-ancestor anchoring, directory durability,
crash/power-loss semantics or remaining semantic validation. No file
move, cleanup, archivization, confirmation, editor integration or
legacy-platform runtime support is added.

## Reproduction

Use the diagnostic built by [modern-win32.yml](../../.github/workflows/modern-win32.yml):

    modern/out/dms-activation-win32-tests.exe --bound-v2-recovery SAVE_DIR GAME_DIR
    modern/out/dms-activation-win32-tests.exe --bound-v2-recovery SAVE_DIR GAME_DIR BACKUP_SOURCE
    python modern/tools/verify_d1_bound_recovery_v2.py modern/out/dms-activation-win32-tests.exe

Exit 3 = incomplete, 1 = held, 2 = CLI syntax/count. The first command
is sufficient only for a valid Save receipt. The second selects the
Restore source; it is not an alternative Save intent.

The Python driver uses the previous preparation diagnostic and
independent wire oracle, rotates only disposable synthetic files to
the three possible states, and checks bytes and IDs before and after
the read-only command. It covers eight Save modes, Restore across
matching and different resolved contexts, source replacement/movement,
wrong bytes/size, missing or aliased source, lock, hardlink, invalid
locator, V1/V2 isolation, missing/malformed/altered receipts,
inconsistent O/S evidence and resource failures. Portable model
tests enumerate all 125 namespace observations per operation and
reject V2 confirmation and V1 archive offers for V2.

Local GCC strict C89 with UBSan: 2922/2922 V1 codec, 7059/7059 V2
codec, 2332/2332 recovery review and 16038/16038 archive checks.
Python syntax checked.

[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50079128930)
for code commit `1adfa4652d49d9cc5707e4e0663e590972c68d74`
passed GCC/Linux and MSVC/x86. Native schema-2 recovery: **89/89
observations** (24 Save INCOMPLETE, 6 Restore INCOMPLETE, 1 renamed
source in the same parent INCOMPLETE, 31 legacy reader holds and
27 direct holds). Both hosts: 2332/2332 review, 16038/16038 archive,
53/53 edit/copy, 332/332 structure checks. V1/V2 codec counts
Linux 2922/7059, Windows 2921/7056 (wide-host-only cases excluded).
Scope Linux 106/106, Windows 89/89. Win32 405/405 activation
capability checks, 40/40 older pair, 43/43 Save and 34/34 Restore
observations, 84/84 schema-2 preparation observations.
[Experimental Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50079129088)
passed without running the modern native diagnostic. The initial
MSVC /WX run rejected a potentially uninitialized local struct;
explicit initialization fixed it before the successful code commit.
No private save data or original-game execution.

**Continuation:** [Explicit schema-2 recovery confirmation](D1_RECOVERY_CONFIRM_V2.md).
