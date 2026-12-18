# D1: directory ancestry in experimental schema-3 transactions

Refs #54. This increment integrates the isolated
[root-first probe](D1_DIRECTORY_ANCESTRY.md) into Win32 schema-3
Save and Restore preparation, forward activation, read-only recovery,
confirmation, gap return and receipt-only archival. Schema 1/2
retain their leaf-only binding and existing path normalization.
The production editor is not connected to this experiment.

![Held directory chains across the transaction](../research/figures/d1-directory-ancestry-v3.svg)

## Contract

- The raw selected Save and Game directory paths and the raw
  Restore source path must satisfy the explicit absolute ASCII
  drive-path model before any normalization. A Restore source is a
  file; its parent has a separate chain. Rejected spelling is not
  silently normalized or resolved.
- Acquire chains root first before opening preparation data. In
  recovery, acquire Save and Game chains before receipt discovery;
  for persisted Restore, acquire the selected source-parent chain
  after decoding the operation and before validating the candidates
  or observing the selected source. If a prefix cannot be held or
  a repeated observation does not match, refuse completion.
- Reuse the held selected directory's volume/file index from a
  whole-chain observation, rather than opening it again as an
  independent persistent leaf handle. Existing identity comparisons
  now check every prefix. Separate roles can share the same actual
  ancestor; separate compatible handles are intentional. At most
  258 persistent directory handles for Save, 387 for Restore, within
  the supported path depth. These are separate from the data-stream
  accounting. No directory enumeration is added.
- Keep the chains across Stage creation, receipt persistence,
  forward rotations and final data-scope closure. A recovery offer
  releases its chains; positive confirmation acquires fresh chains.
  Return and archive retain these through the native no-replace
  move and subsequent observation. Recheck after diagnostic seams
  preceding Stage creation or a recovery move, as well as the
  existing binding checks around forward moves and receipt checks.
- No changes to the schema-3 948-byte wire, resource manifest or
  file ID/byte/CRC comparisons. No ancestor identities are
  persisted, and an offer does not constitute a continuous lease.
  The remaining semantic and historical-identity bits stay
  **pending 3/3**. No new automatic repair, retry or write permission.

The native test driver uses only synthetic files, an actual
intermediate junction whose selected leaf has the same file ID,
competing ancestor DELETE handles, compatible readers, fresh offer
confirmation, and held forward/return/archive checkpoints. Byte
snapshots and file IDs detect unexpected mutations. The existing
native tests continue to exercise schema 1/2 and schema 3.

## Boundaries

This is an observational and sharing contract for ordinary local
fixed-drive paths, not handle-relative namespace resolution.
Drive mapping changes (including SUBST), transient namespace
changes between observations, malicious reparse mutation,
filesystem-specific aliases and durability on power loss remain
outside the proof. The contract does not establish historical
ancestry across independent invocations. Unsupported paths remain
held; normal user-facing Unicode and legacy path support are not
asserted. The production shared validation/write gate and
original-game round-trip qualification are still open.

## Reproduction and evidence

Build the diagnostic with the MSVC/x86 commands in
[modern-win32.yml](../../.github/workflows/modern-win32.yml)
(the activation diagnostic now links the portable prefix model
and native chain adapter). Run:

    python modern/tools/verify_d1_directory_ancestry_v3.py modern/out/dms-activation-win32-tests.exe

Local GCC 14.2 strict C89/UBSan: prefix model 3,803/3,803,
receipt codec 2,922/2,922, recovery review 4,140/4,140, archive
model 30,286/30,286 (41,151 assertions; zero failures).
The new driver's Python syntax was checked locally.
Native qualification, [PR #234](https://github.com/ixylon88/DescentMaster-Revival/pull/234),
commit `1dc5f1d7aabf819ed8f851c1b9af3069f7418858`, 18 December 2026:
[modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50253215038)
(GCC/Linux and MSVC/x86) and
[legacy Win32](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50253215043)
passed. The [native log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50253215038/job/154993398394)
reports 51/51 new observations:

| Observation | Passed |
|---|---:|
| Preparation or activation held | 12 |
| Junction recovery held | 3 |
| Unsafe recovery move unavailable | 6 |
| Pre-existing ancestor DELETE held recovery | 3 |
| New ancestor DELETE makes offer stale | 6 |
| Competing DELETE denied | 9 |
| Compatible directory reader | 9 |
| Completed held recovery move | 2 |
| Completed held activation | 1 |

The previous native capability test remains 805/805. Existing
schema-3 preparation (130), activation (155), interruption (383),
read-only recovery (185), confirmation (75), archive confirmation
(118), archive execution (214) and return execution (123) matrices
also passed. No original assets or private saves were used.
