# D1 research ZIP: native receipt recording

Related contracts: [fresh held-stream review](D1_RESEARCH_FRESH_REVIEW.md),
[research D1RX wire](D1_RESEARCH_RECEIPT.md),
[native preparation](D1_RESEARCH_FILE_PREPARATION.md).
This is a research-only Win32 operation, not production admission.

## Single held transaction

The caller supplies an independent pre-preparation request (including the
original and basis sizes and SHA-256; Restore additionally the historical
source size and SHA-256). The selected trusted private directory and five
distinct leaves (six on Restore) are supplied explicitly. All names are
canonical ASCII, at most 63 bytes, case-fold distinct, no device names,
traversal or short-name aliases; Stage ends in `.tmp`, Backup in `.bak`,
Receipt in `.d1rx`. The latter two must not exist. Directory ancestry is
pinned using the existing Win32 chain. The source, basis, sealed Stage and
optional Restore source are opened ordinary, single-link, non-reparse,
read-only, denying concurrent write and delete access. No user-chosen
path is interpreted as a file identity.

1. Reconstruct the independent Save plan or validate the Restore history
   and exact staged copy over the retained streams. Full bounded SHA-256
   and fresh semantic review are prerequisites. Observe volume serial,
   file index and extent on **those same stream handles**, and the selected
   directory ID from its held chain. No content hash is supplied by the
   native metadata helper.
2. Combine the exact native extents and IDs with the freshly reviewed
   complete fingerprints. Convert the independent canonical signed
   decimal old values into unsigned 32-bit wire words without signed
   overflow; new values are in the established resource range. Save
   permits energy/shields only, in either request order. Restore has
   no Save intent. Encode the existing **584-byte D1RX v1**; no wire
   layout change. The independent request is not reconstructed from
   the Stage. Invalid input leaves the portable builder's output unchanged.
3. Recheck held bindings, Backup and Receipt absence. For absence use
   non-following metadata opens and accept only FILE_NOT_FOUND. Create
   a new Receipt via CREATE_NEW, exclusive data access, no DELETE.
   Write exactly 584 bytes and FlushFileBuffers. Verify the Receipt is
   an ordinary single-link object on the same volume with an identity
   distinct from the directory and all payloads. Compare the held handle
   with the named metadata observation. Seek, independently decode,
   re-encode, and compare the entire readback including exact EOF.
4. While the Receipt handle and every payload/ancestor handle are still
   held, repeat the complete semantic review and native ID observation,
   rebuild the wire and compare it byte-for-byte to the first wire.
   Recheck Receipt content and binding, Backup absence and retained scope.
   Close Receipt first, then finish the held payload/ancestry scope.

The high-level entry point is
`dms_research_record_receipt` in
`modern/platform/dms_research_receipt_files.c`. Its status and flags
distinguish precreation refusal, attempted/created, flushed, readback and
rechecked. `RECORDED_ONLY` means a closed diagnostic observation, **not**
a lease, activation token, proof of historical provenance or guarantee
that directory metadata survives a power failure. The selected directory
must be trusted; absence is observed at checkpoints, not held as a lease.
Any failed operation after creation leaves the possibly partial Receipt
quarantined without deleting, overwriting or retrying under the same name.
Existing receipts and backups are never opened for writing. Nothing moves
or deletes a payload or changes a slot. The Receipt filename/identity
is external to the unchanged wire; its identity is observed in the live
report, not encoded into its own bytes. POSIX does not fabricate native
Win32 IDs, and the public high-level recording operation returns UNSUPPORTED.
The portable builder alone has no authority to record.

## Reproduction and limits

`python3 modern/tools/verify_d1_research_record.py --cc gcc` tests the
portable binding against an independent Python fixed-byte oracle and
negative cases, including i32 boundaries, canonical ordering, aliases,
stale expectations, mismatched lengths and Restore content. Use
`--sanitize` for ASan/UBSan (the common runner controls LSan).
The public MSVC lane additionally opens distinct synthetic native files,
tests the low-level exclusive writer and independently parses its bytes,
refuses existing names and hardlinks, and tests the high-level refusal of
non-archive inputs. The synthetic writer is **not** a semantic admission.
For an authorized holder of the separate registered reference package,
the optional Windows-only positive high-level test on distinct private
directories is:

```bat
python modern/tools/verify_d1_research_record.py --cc cl --evidence C:\path\to\authorized-reference.zip
```

The test constructs the expected Save via the separate Python oracle and
uses a different verified history for Restore. No private fixtures or
generated receipt bytes belong in Git. Neither these tests nor this API
changes the editor GUI, legacy compatibility target, DGSS recovery or
live Win64 save mechanism. Native positive registered evidence, closed
receipt reopen/recovery, actual write-admission policy, independent capture
before preparation and guarded no-overwrite rotation remain separate gates.
