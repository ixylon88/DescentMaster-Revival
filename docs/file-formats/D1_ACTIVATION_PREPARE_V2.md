# Native preparation of an experimental schema-2 receipt

Part of #54; extends the portable [384-byte codec](D1_ACTIVATION_RECEIPT_V2.md)
with a Win32-only preparation diagnostic. The existing schema-1
recovery reader, confirmation and archival code remain unchanged.
This is **not** a new editor write path or a rotation/activation call.

## Boundary and inputs

The caller explicitly supplies save directory, game installation,
three canonical leaves (original slot, rotation backup, already staged
file) and either a raw independent Save intent or a selected Restore
source path. The Save request is copied before opening any stream.
The Restore path is normalized and the actual parent/source observed
before validating the candidates. The caller must have captured the
original request independently before planning/copying. This adapter
uses an already prepared Stage; it does not establish the timing of
that earlier selection, create the Stage, flush its earlier writer,
or provide continuity across an earlier preparation scope.

Three canonical distinct ASCII leaves are checked using the codec's
existing rules, before path construction. The reserved active receipt
leaf DMSRCV.BIN is never a permitted slot/backup/Stage leaf. Both
directory paths (and the Restore source parent) must be bounded local
Win32 paths and their ordinary directory leaves pinned/observed.
An existing or unobservable active receipt blocks preparation; no
schema detection, automatic replacement, cleanup, or upgrade.

![Exclusive native receipt preparation, held inputs and no activation](../research/figures/d1-activation-prepare-v2.svg)

## Sequence

1. Use the existing strict read-only recovery scope (up to 12 cached
   bindings, 13 for Restore). Require a genuine absent rotation backup,
   and distinct ordinary single-link O and S. Do not hash an occupied
   backup. Keep open the acquired O/S streams. The reserved receipt
   is deliberately not cached as an absent stream: CREATE_NEW is
   the separate namespace operation. In Restore additionally hold B,
   independent of O/S, and observe its parent and full fingerprint.
2. Use the existing DGSS pair/integrated resource validator on those
   same streams. Save requires the same context; Restore may cross
   level/mission contexts. Best pair result remains INCOMPLETE with
   both pending bits. Verify actual staged bytes with the independent
   Save verifier or the complete Restore copy comparison, not a
   comparison derived from the Stage or a hash-only relationship.
3. Encode the schema-2 receipt only after the independent comparison
   passed. Rehash held O/S (and B on Restore) and compare full object
   fingerprints. Recheck directory IDs, resource paths, metadata and
   the cached absence. Any hold prevents receipt creation.
4. The **only write** is to the reserved receipt leaf: CreateFileA
   GENERIC_READ | GENERIC_WRITE, share zero, CREATE_NEW,
   FILE_FLAG_OPEN_REPARSE_POINT. The earlier absence observation is
   advisory; CREATE_NEW is the actual no-clobber operation, including
   a race with another writer. Check exact 384-byte WriteFile,
   FlushFileBuffers, seek to zero, read up to 385 bytes and require
   exactly 384, compare every byte, decode and re-encode canonically.
   Keep this same writer handle open. Verify ordinary single-link
   disk file, exact length, volume, distinct object identity and
   observed active leaf binding by a metadata-only handle.
5. Check directories and all cached bindings again and finish scope
   while the receipt remains held. Close/check the handles. Any
   created receipt, complete or partial, stays in place even if any
   later operation fails. Do not remove it, truncate it or fall back
   to schema 1. No slot, backup, Stage, resource or source is changed.
   Do not invoke any rename. No capability survives return.

A normal result is INCOMPLETE (7), **not** an activation token. The
diagnostic reports status, raw pair and scope results, actual
intent-comparison status, evidence flag and receipt=created/readback.
Readback indicates the byte/codec check, not authorization; a later
scope or binding/close failure still holds. No receipt is created for
an earlier failed check. A failed creation may be a competitor;
the caller must not assume ownership of the name.

| Status | Meaning |
|---:|---|
| 0 | argument held |
| 1 | native scope/directory held |
| 2 | initial namespace held (missing O/S, occupied backup/receipt, etc.) |
| 3 | integrated candidate/pair held |
| 4 | independent intent/source or encoding held |
| 5 | repeated fingerprint evidence held |
| 6 | exclusive receipt creation/write/flush/readback/binding/close held |
| 7 | receipt observed complete, all current checks passed, still INCOMPLETE |

The reserved leaf is shared with V1, whose discovery deliberately
rejects the 384-byte version. Earlier receipt readers do not recover
or archive it. Fresh schema-aware recovery/confirmation is a separate
next step. No claim about full historical provenance, malicious
rewrites, mapped writers, complete ancestor binding, persistent directory
metadata ordering, power loss, OS crash, DOS/Win16 equivalence or the
remaining semantic/resource-identity checks. Flush/readback do not
prove stable storage and do not permit a move.

## Reproduction and tests

Use the existing modern native diagnostic built by
[modern-win32.yml](../../.github/workflows/modern-win32.yml), not an
editor build. Commands use the three leaves and explicit operations:

    modern/out/dms-activation-win32-tests.exe --prepare-v2-save SAVE_DIR GAME_DIR SLOT BACKUP STAGE GROUPS LIVES ENERGY SHIELDS PRIMARY SECONDARY INVENTORY VULCAN AMMO0 AMMO1 AMMO2 AMMO3 AMMO4 CLOAK INVULNERABLE LASER
    modern/out/dms-activation-win32-tests.exe --prepare-v2-restore SAVE_DIR GAME_DIR SLOT BACKUP STAGE BACKUP_SOURCE
    python modern/tools/verify_d1_prepare_receipt_v2.py modern/out/dms-activation-win32-tests.exe

CLI exits 3 (INCOMPLETE), 1 (hold), 2 (syntax/count). The synthetic
driver compares all 384 persisted bytes to an independent Python
struct/hashlib/zlib encoder using actual file identity queries;
compares pre/post bytes and file IDs; verifies exactly one new receipt,
no rename, refusal of a second preparation and of legacy recovery.
All eight Save modes, wrong and unrequested changes, invalid intent,
candidate/resource/context holds, independent Restore across contexts,
wrong/short/extended copies, source alias, hardlink, lock, directory,
junction, invalid path, occupied rotation backup, existing legacy or
foreign receipt, absent/locked inputs and invalid leaves are covered.
Two concurrent preparation processes must produce precisely one
complete receipt and one held result (initial absence or CREATE_NEW).
No injected device failure, short write, flush failure or mid-write
termination in this test; failed-write path is conservative by design
but not a measured durability or fault-injection claim.

Locally on Linux GCC 14.2, strict C89/UBSan: unchanged 2922/2922 V1
and 7059/7059 V2 codec checks, 1558/1558 recovery and 16034/16034
archive model checks. Python syntax checked.

[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50073230032)
for code commit `cb5275bbb5ef5b013776203aeb32524abb79398a`
passed GCC/Linux and MSVC/x86. The native preparation matrix passed
**84/84 observations**: 13 INCOMPLETE with exact oracle-verified
receipts, 13 existing V2 receipt holds, 13 legacy-reader V2 holds,
1 competing-process hold, 42 direct holds and 2 CLI argument rejects.
405/405 native activation capability checks (2 new missing-request
checks); 40/40 existing receipt-pair, 43/43 Save and 34/34 Restore
cases. Both platforms passed 53/53 edit/copy, 332/332 structure,
1558/1558 review and 16034/16034 archive checks; 106/106 Linux and
89/89 Windows scope checks. V1/V2 codec counts: Linux 2922/7059,
Windows 2921/7056 (wide-host-only tests omitted).
[Experimental Open Watcom/x86 build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50073230164)
passed, not executing the new Win32 diagnostic.
No new private save data or game-load testing.

**Continuation:** [Read-only schema-2 recovery](D1_RECOVERY_RECEIPT_V2.md).
