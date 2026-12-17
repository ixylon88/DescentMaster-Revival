# Continuous D1 schema-2 Stage and receipt preparation (experimental Win32)

Refs #54; PR #219. Combines the [retained Stage writer](D1_GUARDED_STAGE_PREPARATION.md)
and [schema-2 receipt preparation](D1_ACTIVATION_PREPARE_V2.md).
The previous read-only verification of an already prepared Stage remains
available. Neither path is wired to the production editor.

## Boundary

The caller chooses save/game directories, three distinct canonical leaves
and an independent Save intent plus bounded plan (at most 64 byte triples),
or an independent Restore source. A newly created Stage must end in
`.tmp`. The caller supplies its name; there is no name search or fallback.
The Save request and triples are copied before acquiring input streams.
The adapter does not generate a plan from the request and is not a
full write gate.

A strict preparation scope is explicitly configured for exactly one
Stage path. Ordinary read-only recovery scopes still reject stage creation.
There is no DELETE request, rotation handoff or confirmation-evidence
export. The scope retains the existing 12/13-entry upper bound.

## Sequence

1. Bind the selected directories and require the active receipt, Stage
   destination and rotation backup to be absent. Cache only the
   backup absence; the two exclusively created leaves must not be
   cached as misses. Acquire and fingerprint the original; for Restore
   also acquire/fingerprint the selected distinct ordinary source and
   verify its parent. All data streams are held continuously.
2. **Preflight before any file creation:** Save uses the existing
   integrated input/independent plan review, including exact planned
   old/new bytes. Restore validates both original and selected source
   as a pair in the selected installation, permitting different valid
   mission/level contexts. Check every held resource binding, directory
   and cached absence, and re-observe absence of receipt and Stage.
3. The shared bounded 4096-byte copy helper uses the held original with
   the frozen plan or the held Restore source with zero patches.
   Exclusive CREATE_NEW creates the designated Stage (read/write,
   share zero); no preexisting file is truncated or replaced. Old
   bytes and total patch consumption are checked during copying.
   Flush/commit and rewind the very same stream, seal it for parser
   read borrows, and fingerprint the actual Stage. Strict scope checks
   enforce distinct ordinary single-link objects. The existing
   sealed-writer last-write-time exception applies only to that Stage.
4. Independently validate the actual original/Stage pair with resolved
   resources, and compare the complete actual Stage against the independent
   Save intent or selected Restore source. Rehash held O/S (and B for
   Restore); checkpoint all remaining bindings again. Use the same exact
   schema-2 receipt creation, flush/readback, canonical codec, identity
   and final scope checks as PR #208. No receipt is created before
   these checks pass. Both outputs stay held through the final check.
5. Finish closes handles. The active slot is unchanged and the rotation
   backup remains absent. Any created Stage or receipt stays in place,
   even on failure. No delete-on-error, second attempt, rename, rotation
   or lease is supplied.

![Continuous preparation with both creates in one held scope](../research/figures/d1-continuous-prepare-v2.svg)

The two creation operations are not atomic together. A process exit
between them may leave an orphan Stage with no active receipt; a later
preparation refuses the occupied Stage. An interrupted receipt may be
partial; never truncate or silently replace it. An INCOMPLETE receipt
and Stage may subsequently be observed as ORIGINAL_IN_SLOT by the
separate recovery diagnostic; no automatic disposition follows.
The same ancestor/path, resource-content, historical identity, pending
semantic, power-loss and legacy-platform limitations remain.

## Diagnostics and reproduction

Existing receipt statuses 0–7 retain their meanings; new status 8 is
preflight held, 9 is Stage creation/copy/seal/fingerprint held. Sticky
scope failure still takes precedence. `stage=created/retained` and
`preflight=SaveReview/RestorePair` report separate phases. Stage retained
does not mean post-write validation passed; status 7 remains INCOMPLETE
(pending 3/3).

Use disposable synthetic inputs with the MSVC diagnostic in
[modern-win32.yml](../../.github/workflows/modern-win32.yml).

    modern/out/dms-activation-win32-tests.exe --create-v2-save SAVE_DIR GAME_DIR SLOT BACKUP STAGE GROUPS LIVES ENERGY SHIELDS PRIMARY SECONDARY INVENTORY VULCAN AMMO0 AMMO1 AMMO2 AMMO3 AMMO4 CLOAK INVULNERABLE LASER [OFFSET OLD NEW ...]
    modern/out/dms-activation-win32-tests.exe --create-v2-restore SAVE_DIR GAME_DIR SLOT BACKUP STAGE BACKUP_SOURCE
    python modern/tools/verify_d1_prepare_receipt_v2.py modern/out/dms-activation-win32-tests.exe --create

Exit codes: 3 incomplete prepared, 1 held, 2 malformed CLI. The shared
Python oracle compares Stage bytes, all 384 receipt bytes, file IDs and
directory snapshots; repeat preparation and fresh V2 recovery are
tested after success. The matrix includes all eight Save modes,
invalid triples and intent, occupied namespace, missing/invalid
resources, aliases/locks, malformed Restore sources, different
level/mission contexts, concurrent creation and an independently
byte-correct but resource-invalid quarantined Stage. Native scope tests
check exclusive creation, same-pointer reading and refusal of stage
creation in a read-only receipt scope. No injected device/flush failure,
power-loss or original-game execution is claimed.

Local GCC 14.2 strict C89/UBSan with workflow sources/flags plus
`-fsanitize=undefined`: 332/332 structure, 112/112 native Linux scope,
2842/2842 recovery review/return, 22122/22122 archive model.
The original guarded-stage synthetic matrix (8 prepared, four invalid
plans, two source/context holds, existing destination/alias, active
slot refused, one quarantined semantic hold), 33 review differentials
and 27 pair observations passed. Python syntax checked.
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50111737266)
for code commit `057435eb0de71200653a60e4f4ea0cb97ffe6c93`:
GCC/Linux and MSVC/x86 passed. **74/74 native continuous-preparation
observations**: 9 Save and 4 Restore prepared, 13 repeat holds, 13
fresh V2 recovery observations, 1 competing-process hold, 31 before
creation holds, 1 quarantined Stage without receipt and 2 CLI argument
rejects. All 13 actual Stage/receipt pairs matched the independent byte
oracle and preserved preexisting path/identity snapshots. Native Win32
scope 111/111 (18 more than #214), handle capability 615/615, review
2842/2842 and archive 22122/22122. Previous V2 preparation 84/84,
recovery 89/89, gap confirmation 49/49, read-only archive 66/66,
archive execution 70/70 and return execution 53/53 passed again.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50111737255)
passed (without native V2 diagnostic execution). No private samples or
original-game execution.
