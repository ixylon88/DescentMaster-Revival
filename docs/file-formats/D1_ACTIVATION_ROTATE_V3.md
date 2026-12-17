# Continuous schema-3 forward activation (experimental Win32)

Refs #54; PR #226. Extends [V3 preparation](D1_ACTIVATION_PREPARE_V3.md),
[V3 read-only recovery](D1_RECOVERY_RECEIPT_V3.md) and the
[V2 forward rotation](D1_ACTIVATION_ROTATE_V2.md). Explicit diagnostic
only, not a production editor write gate.

![Held schema-3 forward rotation and manifest checkpoints](../research/figures/d1-activation-rotate-v3.svg)

The V2 forward-only sequence is unchanged. Start with a fresh
independent Save request/patch plan or selected Restore source.
Use the strict activation scope: exclusively acquire DELETE
access on the original and new Stage from the first open/create.
All dependency and Restore source streams are read-only and held.
Validate the actual candidates and byte-exact intent, and capture
the V3 resource set from the actual scope before creating the
exclusive receipt. Reject existing Stage/receipt/backup, role
overlap, alias or unverifiable evidence. Write, flush and read back
all 948 bytes before any rename. No adoption of a previous receipt.

The strict activation metadata adapter is separate from both
read-only recovery and non-rotation preparation. It requires one
designated retained original and one sealed Stage. Before handoff
it only accepts the original layout. After handoff it uses the
existing mapped namespace check, which remaps exactly the two
objects and the single rotation-backup absence. All resource
keys and absence probes keep their original meanings. It exports
the original cache keys and metadata, *not* a namespace scan or
new handle. Ordinary preparation and recovery cannot use this
adapter; the activation cannot use their adapters.

For each forward move, and once more at the observed end:

* Check directory IDs, mapped namespace and the same exclusive
  receipt (identity, length, full canonical bytes).
* Rehash O, S and optional B through their retained streams.
* Rebuild the sorted manifest from the actual retained keys.
  Exclude the same three unchanged cache-role keys and optional
  exact Restore source key; the receipt is outside the read scope.
  Rehash every present consulted dependency and retain all genuine
  misses. Check the mapped bindings before and after hashing, then
  compare the full canonical V3 wire encoding with the held receipt.
* Recheck bindings and receipt. Immediately before the native
  rename, check the vacant target. The no-replace native handle
  operation, not that advisory check, prevents clobbering.

The only moves are O: slot → backup, then S: Stage → slot.
Status 11 requires COMPLETE, two successful no-replace moves,
fresh terminal observations plus successful scope finish/receipt
and directory close checks. A failed check or rename remains held;
no automatic second attempt, rollback, cleanup or archive. A hold
can occur after one *or both* moves; counters alone cannot establish
a valid terminal state. The original is retained. The previous
V2 entry points are schema-specific and remain unchanged.

CLI `resources=N resource_rechecks=K` counts the encoded set including
misses, and successful full manifest rechecks during activation.
For an observed completion K = 3 (before each move and at end),
in addition to the initial capture. These are repeated reads of
the same resource handles, not extra data opens or a write lease.
Pending 3/3 remains; status 11 exits 3, holds exit 1.

## Reproduction

Build the existing Win32 diagnostic via MSVC/x86
[modern-win32.yml](../../.github/workflows/modern-win32.yml).
Use disposable synthetic fixtures only:

    modern/out/dms-activation-win32-tests.exe --activate-v3-save SAVE_DIR GAME_DIR SLOT BACKUP STAGE GROUPS LIVES ENERGY SHIELDS PRIMARY SECONDARY INVENTORY VULCAN AMMO0 AMMO1 AMMO2 AMMO3 AMMO4 CLOAK INVULNERABLE LASER [OFFSET OLD NEW ...]
    modern/out/dms-activation-win32-tests.exe --activate-v3-restore SAVE_DIR GAME_DIR SLOT BACKUP STAGE BACKUP_SOURCE
    python modern/tools/verify_d1_prepare_receipt_v2.py modern/out/dms-activation-win32-tests.exe --schema3 --activate

The existing fixture matrix shares its independent V3 wire oracle,
including rotated object IDs, exact file tree bytes and IDs,
resource/open/missing counts and fresh V3 recovery. Older readers
and activation reject a V3 receipt; repeats and conflicts do not
replace files. The native scope tests compare exact cache-key
metadata across all three mappings. A separate synthetic hook
(`--pause-at 5|6|7`, diagnostic-only compile flag) pauses the actual
adapter with all handles held after verified receipt, after the
first move and after the second move. External test process adds
a missing higher-priority level, occupies a rotation leaf, or adds
an unconsulted file; it also verifies an ordinary PIG writer is
denied. Both Save and Restore are tested. Expected holds preserve
the exact observed layout and foreign file; an unconsulted file
does not change authorization. The independent receipt oracle
uses the known absent probe as it was at preparation, not the
injected new file. This is a synchronized native namespace test,
not an abrupt termination or storage-failure test.

Local GCC 14.2 strict C89 + UBSan: 1673/1673 sequence,
3624/3624 review, 22122/22122 archive, 332/332 structure
and 113/113 Linux scope checks. Python syntax
and SVG XML checked. Native behavior is verified separately in CI.

No V3 interruption matrix, return/confirmation, archival, production
editor integration, Legacy runtime guarantee, complete ancestry
binding, malicious/mapped-writer or power-loss guarantee.
No private data or game-load compatibility claim. The receipt
binds the preparation-time resource set, not historical origin.
