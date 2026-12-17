# Continuous native schema-3 preparation

Refs #54; PR #224. Extends the [schema-3 codec](D1_ACTIVATION_RECEIPT_V3.md)
and the [continuous schema-2 preparation](D1_CONTINUOUS_PREPARE_V2.md).
Win32 diagnostic only, explicit Create Save/Restore Stage and Receipt
entry points. No schema-3 rotation, reader, offer, move or editor gate.

![Held preparation with a complete persistent resource set](../research/figures/d1-activation-prepare-v3.svg)

## Capture and persistence

The same strict Win32 scope retains the actual selected input, all
probed resource leaves, the missing rotation backup and the new
exclusive .tmp writer. Restore also retains the independently chosen
source. Freeze the independent intent and plan before acquisition;
validate inputs/plan first, create and seal the Stage, independently
validate the actual O/S pair and compare all bytes against the original
Save intent or selected Restore source. Reobserve O, S and B exactly
as before. Pending validation remains 3/3.

Unlike read-only recovery evidence, the new explicitly designated
preparation evidence adapter accepts only a strict non-rotation
preparation scope with exactly one sealed writer at its designated
Stage key. Both adapters share the bounded metadata export; a recovery
or rotation scope cannot use the preparation entry point. No new native
data handles or raw file handles are exported.

* Exclude only the exact O, missing backup, S, and explicit B cache
  keys; require each to be represented in its expected presence state.
  Before acquisition, when the actual pinned game and save directory
  IDs coincide, reject any of the three save leaves ending in MSN,
  RDL, HOG or PIG. Apply the same conservative rule to B when its
  parent ID equals the game directory ID. This prevents silently
  dropping a resource that shares a cached save/absence key (including
  a missing loose RDL chosen as the rotation backup leaf). It also
  holds currently unconsulted names with those extensions in that
  directory; it is not a restriction on normal SGn/BAK/TMP leaves.
* Every other key must reconstruct exactly from the selected game
  directory and a direct leaf. Canonicalize ASCII lowercase to
  uppercase, retaining all recorded misses. Insert in ascending key
  order. If two distinct exact cache keys canonicalize to the same
  leaf, hold; do not deduplicate. No directory scan or guessed list
  of dependency names.
* Borrow each present resource through its exact cache key; the
  existing CNG SHA-256 routine reads all bytes using bounded 4096-byte
  chunks, verifies length, EOF, identity and live metadata. Require
  the resulting ID and size to agree with the exported observation.
  Missing probes have zero object evidence. Recheck the entire
  held scope and directory bindings after the hash pass. The V3
  codec enforces bounds, classes, canonicality and alias rules.
* Only if all these checks pass, create DMSRCV.BIN with CREATE_NEW
  and exclusive sharing. Write exactly 948 bytes, flush, read up
  to 949 and require exactly 948; compare all bytes, decode and
  re-encode V3. The held receipt must be an ordinary single-link
  disk object of that length, distinct from the directories,
  game files and Restore source. Compare its observed active
  path to the same held handle. The original V2 explicit
  persistence/rotation contract is unchanged.
* Finish the held scope with the receipt writer still held, then
  recheck directory IDs and the receipt's name and bytes before
  closing the receipt and directories. A created Stage and/or
  receipt is retained even if a subsequent check fails. No rename,
  rollback, delete, existing Stage adoption, or V2 fallback.

There is one full resource hash pass after independent staged
validation; O/S/B fingerprints remain independently checked. No
additional native data opens for hashing; the path-metadata checks
still occur. The recorded set is the union of actually consulted
paths in the same preparation scope, not a filesystem inventory.

Status 7 remains INCOMPLETE, never an activation capability. Status 2
also covers the above namespace role overlap. Unrepresentable resource
keys, failed capture or canonical encode hold with status 5 (or scope
status 1 on sticky native failures). A failed receipt write/readback
holds as before. Diagnostic `resources=N` reports the encoded count,
including absent entries, **not** authorization; later checks can
still hold. V1/V2 readers reject the new wire and existing receipts
of any version still block preparation/activation.

This records the resource snapshot at preparation, not at historical
game-save creation. The later fresh-process reader must resolve and
compare the independent current set, including probes that were
missing. Ordinary sharing restrictions and observed metadata do not
prove absence of mapped writers or malicious coordinated rewrites,
complete ancestor anchoring, disk durability on power loss, or
Legacy filesystem equivalence. No original-game compatibility claim.

## Reproduction

Use the same native test executable and fixture driver as V2.
The explicit new modes share the existing independent request/patch
argument syntax (patch triples are offset, old byte, new byte):

    modern/out/dms-activation-win32-tests.exe --create-v3-save SAVE_DIR GAME_DIR SLOT BACKUP STAGE GROUPS LIVES ENERGY SHIELDS PRIMARY SECONDARY INVENTORY VULCAN AMMO0 AMMO1 AMMO2 AMMO3 AMMO4 CLOAK INVULNERABLE LASER [PATCH_TRIPLES...]
    modern/out/dms-activation-win32-tests.exe --create-v3-restore SAVE_DIR GAME_DIR SLOT BACKUP STAGE SOURCE
    python modern/tools/verify_d1_prepare_receipt_v2.py modern/out/dms-activation-win32-tests.exe --schema3

The existing synthetic continuous matrix is reused with the explicit
V3 mode. The independent Python struct/hashlib/zlib oracle constructs
all 948 bytes from the fixture's declared consulted set and actual
native IDs, full data and absence. Compare complete file-tree bytes
and IDs before/after each command, including competing preparation,
repeat holds, and V1/V2 discovery and V2 activation holds. Verify one
native data open per distinct present dependency, correct missing
count, and no moves. Additional V3 cases include mixed-case keys,
loose level overriding populated HOGs, selected alternate HOG, absent
alternate falling back to base, maximum eight bindings for two
missions, game/save/source parent equality, refusal of resource-suffix
role overlap, duplicate canonical absent keys (quarantined Stage, no
receipt), locked PIG and occupied RDL directory. No injected storage
fault or process-abrupt-termination test in this increment.

Local GCC 14.2.0 Linux strict C89/UBSan, using the same source lists
as the workflow's GCC job with `-fsanitize=undefined
-fno-sanitize-recover=all`: 332/332 structure, 113/113 Linux read
scope, 1673/1673 sequence, 2922/2922 V1, 7059/7059 V2, 17757/17757
V3, 2842/2842 review and 22122/22122 archive. Existing guarded review
33 report comparisons, 27 pair observations and Stage matrix passed;
Python syntax and SVG XML checked. Native V3 behavior must be
verified on MSVC/x86 CI, not inferred from Linux.

[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50138869310)
for code commit `c3feb22c0fb54e69adf89fafa1ee94f480b29573`
passed GCC/Linux and MSVC/x86. **130/130 new native observations**:
18 exact oracle-matched preparations (13 Save, 5 Restore), 18 repeated
preparation holds, 36 V1/V2 discovery holds, 18 old V2 activation holds,
1 competing process held, 35 holds before creation, 2 quarantined
Stages without receipt and 2 invalid CLI requests. All expected
resource counts / native data open and missing counts matched; no
move. Native handle capability 747/747 (12 additional checks), read
scope 111/111. V3 codec 17757/17757 Linux and 17754/17754 MSVC.
Existing V2 native observations unchanged: preparation 84/84,
continuous preparation 74/74, activation 78/78, interruption 145/145,
recovery 89/89, confirmation 57/57, return execution 61/61, archive
confirmation 82/82 and archive execution 86/86. Both hosts passed
2842/2842 review and 22122/22122 archive model checks.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50138869325)
passed; it does not execute native V3 preparation.

**Continuation (PR #225):** [Native read-only schema-3 recovery](D1_RECOVERY_RECEIPT_V3.md).
