# D1 schema-3 receipt-bound read-only recovery

Refs #54; PR #225. Continuation of [V3 preparation](D1_ACTIVATION_PREPARE_V3.md)
and [V2 recovery](D1_RECOVERY_RECEIPT_V2.md). Explicit modern Win32
diagnostic, not a production write path.

![Fresh dependency comparison with the persisted receipt](../research/figures/d1-recovery-receipt-v3.svg)

The read-only V3 entry point accepts exactly the canonical 948-byte
receipt at DMSRCV.BIN. All older entry points remain schema-specific.
Check the pinned save directory, receipt ID (including aliases with
the game directory and all recorded resource objects), and original
and staged identities, lengths and complete digests. Only the same
three physical layouts as V2 are eligible:

| Slot | Rotation backup | Stage leaf | O/S indices |
|---|---|---|---|
| O | absent | S | 0/2 |
| absent | O | S | 1/2 |
| S | O | absent | 1/0 |

Check the current pinned game-directory ID against the recorded ID
before pair validation. Reject potential overlap between save/source
roles and resource extensions as during preparation. Independently
resolve and validate both current DGSS installation contexts, replay
the recorded Save intent or check the explicit Restore source parent,
ID, size, hash and complete source/Stage bytes. Repeat the receipt,
role and source observations in the same held scope, not from a
previous process snapshot.

Derive the fresh resource manifest **from the actual cache keys of
the resolver**, not from recorded resource leaves. Share the
preparation manifest builder: exclude only exact, present/absent
verified role keys (three candidate leaves, the active receipt and
optional explicitly selected Restore source); canonicalize and sort
direct game-directory leaves, retain all absence probes, reject
ambiguous duplicates and hash all present resources via the same
held streams. Compare the fresh observed metadata with the full
fingerprints. Re-encode the record using the already verified pair
and intent plus the fresh game-directory ID and fresh manifest,
then compare all 948 bytes with the final reread receipt. Thus
the exact current set, presence, identity, size and SHA-256 must
match; a different but independently valid level selection cannot
waive the resource binding.

Finish rechecks the held scope and directory bindings. No UI offer
or move is issued for *any* V3 result. The V2 offer/confirmation,
execution and archive adapters do not accept this schema.
Status 10 (RESOURCE_HELD) distinguishes a different installation ID,
role overlap or nonmatching persistent manifest from an invalid
pair/status 5 and the other existing holds. Scope failures take
precedence. CLI `resources=checked/matched count=N` is diagnostic:
count reflects the actual canonical set when built, not a stored
claim; a failed scope clears matched. Status 6 = INCOMPLETE,
not writable (both candidate pending masks remain 3). Exit 3 =
incomplete, 1 = held, 2 = argument syntax.

The snapshot binds resources to the **preparation** observation,
not to the historical origin of a DGSS. A CRC-consistent coordinated
replacement is not authenticated history. No full ancestor
anchoring, mapped-writer exclusion, power-loss durability, legacy
filesystem proof, activation or production UI is added.

## Reproduction

    modern/out/dms-activation-win32-tests.exe --bound-v3-recovery SAVE_DIR GAME_DIR
    modern/out/dms-activation-win32-tests.exe --bound-v3-recovery SAVE_DIR GAME_DIR BACKUP_SOURCE
    python modern/tools/verify_d1_bound_recovery_v3.py modern/out/dms-activation-win32-tests.exe

Build via [modern-win32.yml](../../.github/workflows/modern-win32.yml).
The portable model enumerates all 125 role observations per operation,
explicit schema isolation, wrong directories, receipt/role aliases,
and exact evidence comparison; it is not a native I/O test.
The native fixture driver creates real V3 receipts with an independent
wire oracle, uses a new process for every observation, and verifies
unchanged bytes and IDs. All three layouts, eight Save modes,
same/different Restore contexts, eight dependencies, missing priority
probes, changed resources including same-metadata mutations, wrong
IDs/CRC-valid manifests, source changes and old reader isolation
are covered. No original-game assets or private saves are included.

Local GCC 14.2 strict C89 + UBSan: 2922/2922 V1 codec,
7059/7059 V2 codec, 17757/17757 V3 codec, 3624/3624 review
and 22122/22122 archive model checks. Python syntax and SVG XML checked.

**CI (code commit `09a183de013f8bdce9cd0a967b85129ea02cdd49`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50142084049)
GCC/Linux and MSVC/x86 passed. **185/185 new native observations**:
46 V3 INCOMPLETE (24 Save, 6 Restore across levels, 3 maximum
eight-dependency Restore, 3 shared-directory, 3 absent alternate
HOG, 3 unconsulted file changes, 3 restored bytes, 1 renamed
source); 47 V3 holds (including 18 same-metadata resource changes,
3 byte-identical replacements, 9 changed priority/absence probes,
1 different installation directory, 2 CRC-valid wrong manifests
and 14 other holds); 92 V1/V2 reader holds. The driver verifies
each 948-byte preparation independently and compares the full
fixture tree's bytes and object/directory IDs before and after
every observation; successful V3 reads also verify the exact
resource count and data-open/missing counts. No mutation by recovery.
Both modern hosts: 3624/3624 review and 22122/22122 archive model.
V3 codec 17757/17757 Linux, 17754/17754 MSVC; Windows scope 111/111.
The earlier V2 suites remained green (84 preparation, 74 continuous
preparation, 78 activation, 145 interruption, 89 recovery, 57
confirmation, 82 archive confirmation, 86 archive execution,
61 return execution observations).
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50142084006)
also passed, without V3 runtime support.

**Continuation (PR #226):** [Continuous schema-3 forward activation](D1_ACTIVATION_ROTATE_V3.md).

**Continuation (PR #228):** [Read-only schema-3 gap confirmation](D1_RECOVERY_CONFIRM_V3.md).
