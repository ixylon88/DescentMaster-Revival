# Receipt-bound recovery candidate validation (modern Win32 research)

This diagnostic extends [the independent pair review](D1_RECOVERY_VALIDATION.md)
with [receipt evidence](D1_ACTIVATION_RECEIPT.md) and
[namespace classification](D1_RECOVERY_REVIEW.md). It performs **no writes,
renames, deletions, archiving, or recovery actions**. It is not linked into
the editor. Its best result is INCOMPLETE, never DMS_ARCHIVE_VALIDATED.

## Derive roles from actual observed files

Pin the explicitly selected local save and game directory leaves. Read the
only active receipt leaf DMSRCV.BIN through a strict read scope. Verify its
format, CRC, directory identity and permitted names before probing any
decoded candidate. Observe each of the three names as absent, unknown, or
an ordinary single-link object with its own complete fingerprint.

| Namespace (slot, backup, temporary) | O: original | S: staged |
|---|---|---|
| O, absent, S | slot | temporary |
| absent, O, S | backup | temporary |
| S, O, absent | backup | slot |
| anything else | HOLD | HOLD |

Both roles match the receipt by native volume/file index, exact 64-bit
length and SHA-256 over every byte, not merely by file name or DGSS header.
Save (1) or Restore (2) comes from the verified receipt, not caller choice.
A same-ID object with changed length/digest is UNKNOWN, not a replacement
candidate. A distinct-ID object with equal bytes is not the expected object.

![Receipt-bound validation flow](../research/figures/d1-recovery-binding.svg)

The CNG helper dms_win32_fingerprint reads in 4096-byte blocks from the
held FILE, compares native metadata before/after, verifies exact EOF,
and rewinds. It also replaces the old one-byte fingerprint implementation
in the synthetic Win32 activation probe (which still requires one byte
in those legacy fixture tests). Hashing is independent of DGSS parsing.

## One continuously held read scope

The strict Windows-only scope denies ordinary competing data writers and
deleters through FILE_SHARE_READ. Require non-reparse ordinary files,
nonzero file index, one hard link, and distinct physical object identities.
Only ERROR_FILE_NOT_FOUND constitutes a cached miss. Acquisition and
metadata failures are held, not interpreted as absence. Normal and
rotation scope capacities and semantics remain unchanged. Strict capacity
is 12: the existing 10 pair bindings plus receipt and third save name.
No DELETE request, staging, move, or terminal rotation handoff.

After classifying the names, checkpoint the scope. Borrow those same two
streams (not reopened pathname data) for the installation-bound pair
validator. Resource selection is independent per DGSS. Then re-read the
same receipt stream and rehash the two same held file streams. Reject
changed receipt bytes or identity before reading any newly specified
names; compare exact known recovery evidence. Check all held bindings
and cached absences, directory identity, metadata, and stream close.
Directory metadata handles are separate from data-stream acquisitions.

The directory handles deny deletion of their directory leaves; directory
identity is compared to each selected pathname before/after. This is
an observed local directory-leaf binding, not complete ancestor
anchoring, a remote filesystem guarantee, or protection against every
mapped writer or privileged modification. No handle lease survives
return. The two observations occur within one diagnostic scope; they
are NOT separate UI confirmation and do not implement recovery execution.

A valid receipt is not authenticated. Repeated hashes do not prove
historical resource provenance, which backup was originally selected,
or that a planned edit produced exactly these changes. Resource streams
are scoped but their full bytes are not SHA-256 hashed here. Both DGSS
reports retain pending=3 (identity and remaining semantics). No gate for
writing, activation, rollback, archiving or archival deletion is inferred.

## Diagnostic and reproducible tests

Build the native test executable using the exact MSVC invocation in
[modern-win32.yml](../../.github/workflows/modern-win32.yml), with CNG
bcrypt.lib and Windows Vista+ native API. The tool prints only numeric
diagnostic fields and returns 3 for INCOMPLETE, 1 for any hold. It never
makes changes, including to malformed receipts. Use explicit directories
accessible by the ANSI Win32 path API; no UNC/device path support.

```powershell
modern/out/dms-activation-win32-tests.exe --bound-recovery SAVE_DIR GAME_DIR
python modern/tools/verify_d1_bound_recovery.py modern/out/dms-activation-win32-tests.exe
```

| Status | Interpretation |
|---:|---|
| 0 | Invalid arguments |
| 1 | Receipt discovery held |
| 2 | Namespace / role classification held |
| 3 | Directory or native scope held (overrides other observations) |
| 4 | Repeated evidence held |
| 5 | Candidate/context held |
| 6 | INCOMPLETE; matched evidence and existing pair checks only |

Raw intermediate status fields may remain visible when the final native
scope holds; evidence is reset in this case. Use final status, not a raw
candidate result. Scope statistics count data acquisitions and misses,
not metadata-only opens.

The Python driver independently packs the 320-byte receipt using
ctypes native file IDs, Python hashlib and zlib CRC32. It creates only
disposable synthetic files and exercises all three states with both
operations, exact byte/identity substitutions, foreign and absent names,
malformed receipts, resource and DGSS failures, independent SHA-256
expectations across 4096-byte boundaries, sharing conflicts, hard links,
Save/Restore context mismatch and the full 12-binding capacity. File
contents are compared before and after each invocation. The portable
role model tests all 125 namespace combinations for each operation.
Private reference files are not part of CI.

Locally on Linux (GCC 14, strict C89, UBSan role model): 1558/1558
recovery model checks; 332/332 structure, 106/106 native scope and
27/27 earlier synthetic pair cases (46 component comparisons). The
earlier guarded review and stage preparation regression drivers passed.
The Python driver syntax was checked locally. Native execution in
[modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50045194847)
on code commit e89d62c2e7db838d613b768c9a832147e2c3fa68 passed all 40
new cases (9 INCOMPLETE, 31 held); 401/401 previous Win32 activation
checks and 89/89 Windows scope checks passed. The Linux CI confirmed
1558/1558 recovery model checks, 332/332 structure checks, 106/106
scope checks and 27/27 pair cases (46 comparisons); Windows also passed
the model, structure and pair checks. Both platforms passed 16034/16034
archive model checks. The
[legacy build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50045194806)
passed without executing the modern Windows diagnostic. No new private
DGSS reference or original-game execution was performed in this increment.

## Subsequent Save intent review

[The independent Save-intent extension](D1_RECOVERY_SAVE_INTENT.md)
adds a mandatory externally supplied intent for its separate API;
it does not alter the original pair-only contract or enable writes.

[The independent Restore-source extension](D1_RECOVERY_RESTORE_SOURCE.md)
adds one separately selected, physically distinct source stream (13 bindings
for Restore only), exact byte comparison and independent source reobservation.
It does not infer historical selection or authorize any move.
