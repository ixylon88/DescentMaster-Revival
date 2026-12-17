# D1 schema-2 recovery confirmation (read-only)

PR #210, continuation of [receipt-bound recovery](D1_RECOVERY_RECEIPT_V2.md)
and of the gap-only schema-1 [recovery review](D1_RECOVERY_REVIEW.md).
This increment separates the two observations across a human decision.
It adds no actual recovery move and no production UI or writer.

## Offer and explicit choice

The native Win32 `dms_d1_bound_v2_offer` obtains an opaque heap-owned
`DmsBoundV2Offer` only after the existing V2 bound diagnostic finishes
with INCOMPLETE and the exact gap O in backup, missing slot, S at
stage. The stored Save edit or Restore source contract must pass in
its entirety. Terminal states, malformed/missing receipts, incomplete
candidate evidence and all other holds never produce this offer.
The raw V2 namespace classifier continues to offer nothing, and V1
confirmation and archival are still schema-1-only.

The snapshot stores the exact 384 receipt bytes and receipt identity,
save directory identity, observed three names and full fingerprints,
game directory identity, plus a bounded record of every read-scope
binding: at most 13 exact paths (including missing paths), and for
present files volume/index, 64-bit size, creation/last-write times,
link count and attributes. Restore's actual source observation is
bound to its recorded source/parent fingerprint; its exact selected
path is also among the scope entries. Metadata excludes last-access
time (reading may change it). The strict scope also checks unchanged
attributes against held and named observations. No extra full HOG/PIG
data pass is introduced.

All handles are closed before presenting the offer. Unlike a lease,
a snapshot cannot prevent modification while the user decides.

`dms_d1_bound_v2_confirm(&shown, choice, save_dir, game_dir,
backup_source, &report)` consumes the offer in every outcome
(including invalid choice), clears the pointer, and frees all
evidence. Discarding an unconfirmed offer is also possible with
`dms_d1_bound_v2_discard`. The caller is responsible for exclusive
ownership and not copying the opaque pointer.

- CANCELLED (0): no new I/O, irrespective of whether an offer exists.
- UNAVAILABLE (1): no valid selection or no previously issued offer;
  no new I/O.
- STALE (2): fresh acquisition, evidence or independent validation
  failed or differed from the shown evidence; no action.
- MATCHED (3): a separate fresh read scope successfully repeated the
  existing bound diagnostic and all captured evidence still matches.
  Both candidates remain INCOMPLETE, pending 3/3.

During fresh acquisition, reject a changed game directory before
opening data. Compare the receipt and its ID before consulting
receipt-derived names, then compare the observed O/S/absence and
repeat independent resource/candidate/intent verification. Compare
all held scope evidence after the fresh checks; a byte-identical
replacement resource with a new file ID, changed last-write time
or newly present higher-priority resolution path is stale. An
equivalent newly selected source spelling/leaf is conservatively
stale if it differs from the shown snapshot, even when a new
offer could accept the same object in its original source parent.
An exact comparison never grants a move. A subsequent activation
must keep freshly acquired appropriate handles through no-replace
execution, not consume a closed read-scope snapshot as a capability.

The snapshot is intentionally metadata-based for resources;
independent fresh parsing is not a full-resource content hash.
A rewrite preserving all observed metadata and parsed values, file
ID reuse, unobserved ancestors, mapped writers, historical receipt
authentication, directory durability and power-loss behavior remain
outside this guarantee. No deletion, archive or production activation
is added. No normal UI changes.

## Reproduction

With the modern MSVC/x86 diagnostic built by
[modern-win32.yml](../../.github/workflows/modern-win32.yml):

    modern/out/dms-activation-win32-tests.exe --confirm-v2-recovery SAVE_DIR GAME_DIR [BACKUP_SOURCE]
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe

The synthetic CLI prints its initial offer and releases its handles;
then it waits on stdin for a line `return` or `cancel`. It emits the
confirmation, final diagnostic status and a second no-I/O attempt
demonstrating that the offer was consumed. CLI exits 3 for MATCHED,
0 for CANCELLED, 1 for unavailable/stale, 2 for input termination or
argument count. It performs no filesystem writes. The test driver
creates disposable fixtures through the #208 preparation API,
simulates the gap itself, changes inputs between actual observations,
checks file bytes and IDs before/after each read-only call, and verifies
both terminal-state exclusion and cancel/unknown/second-use behavior.
The matrix includes all eight Save modes, Restore across contexts
(including maximum 13 bindings), changed CRC-valid receipt and
byte-identical receipt replacement, moved/missing/foreign/locked
candidates, source identity/content/absence/lock/hardlink, resource
replacement, timestamp, priority and installation directory change.

Local Linux GCC 14.2 strict C89/UBSan: 332/332 structure, 106/106
scope, 2332/2332 review, 16038/16038 archive checks. Python syntax
checked.

[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50083542566)
for code commit `c856fac96cec55c9365bcc3fab0a2a9f97118cd1`
passed GCC/Linux and MSVC/x86. Native confirmation **49/49**
observations: 8 Save matched, 3 Restore matched, 1 maximum-scope
Restore matched, 2 cancelled, 10 unavailable, 25 stale.
407/407 native activation capability checks (two new no-I/O cases),
89/89 prior V2 recovery and 84/84 preparation observations; prior
40/40 recovery-pair, 43/43 Save and 34/34 Restore cases. Both hosts
332/332 structure, 53/53 edit/copy, 2332/2332 review, 16038/16038
archive. Scope GCC 106/106, MSVC 89/89. V1/V2 codec counts GCC
2922/7059, MSVC 2921/7056 (wide-host-only cases omitted).
[Experimental Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50083542489)
passed without executing this modern Win32 diagnostic. The first
MSVC /WX build flagged possible uninitialized game-directory evidence;
explicit initialization fixed the warning before the successful run.
No private save files or original-game execution in this increment.

**Later increment (PR #222):** [Complete held resource-content evidence](D1_RECOVERY_RESOURCE_EVIDENCE.md) closes the metadata-only gap between offer and fresh confirmation/execution; historical identity and persistent resource evidence remain separate.
