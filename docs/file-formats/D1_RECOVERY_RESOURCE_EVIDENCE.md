# Schema-2 recovery offers: complete held resource content evidence

Refs #54; PR #222. Extends [gap confirmation](D1_RECOVERY_CONFIRM_V2.md),
[terminal archive confirmation](D1_RECOVERY_ARCHIVE_V2.md) and the
subsequent explicitly confirmed native moves. This increment hardens
the comparison across the interval when all handles are released
for a human choice. It does not claim historical resource identity.

## Why metadata was not sufficient

The existing opaque offer contains the complete receipt and its
recorded candidates/source fingerprints, current directory IDs,
exact bounded scope paths/absence and file identity/size/creation
time/last-write time/link count/attributes. Fresh parsing also
validates the candidates and independently resolves their
installation. However, a same-length in-place change to a resource
with its last-write timestamp restored can preserve all observed
metadata. A change in an unselected HOG payload, unexamined PIG data,
or ignored mission comment may also preserve all parsed results.
The metadata-only offer comparison could therefore match a different
resource byte sequence.

## New evidence at both observations

1. Preserve the existing receipt, candidate, Restore source, and
   resource-resolution checks. Only where a complete current
   observation would make a gap or archive offer available, obtain
   the existing bounded strict scope evidence (12/13 paths).
2. Iterate that exact scope evidence, in its recorded order. For
   every present dependency not already independently bound as the
   active receipt, one of the three save leaves, or the explicit
   Restore source, borrow the existing stream by its exact cache key.
   No directory scan, new data-stream acquisition, or selection by
   file extension. This includes present consulted fallback HOGs and
   mission descriptors, not just the finally selected RDL/HOG and
   PIG. Cache misses remain absence evidence, not zero-byte files.
3. Compute the complete SHA-256 using the same CNG stream fingerprint
   routine as for save objects (4096-byte bounded read, expected
   native length, EOF, ordinary single-link identity and stable live
   file metadata). Close the cache borrow, not its native handle.
   Store one digest indexed by the exact scope entry; the already
   separately bound files and missing entries have no extra digest.
   The existing full path/metadata comparison binds the digest to
   its exact physical object. Require at least the PIG and level
   dependencies and success for every hashed entry. Any failed hash
   or scope/directory recheck holds; do not issue a partial offer.
4. After the explicit choice, perform the same full current checks
   and same resource hash pass in the fresh scope. Require all
   directory IDs, exact ordered paths, absence/presence, metadata,
   digest count/digests and the existing receipt/candidate/source
   evidence to match. A content mismatch is STALE with evidence
   held (status 4); it never initiates either no-replace move. The
   execute paths retain their fresh scope through the one allowed
   native rename and existing final binding/fingerprint checks.

![Metadata-preserving resource rewrite rejected by full held content evidence](../research/figures/d1-recovery-resource-evidence.svg)

No extra full pass over receipt, original, Stage or Restore source:
their exact bytes/fingerprints are already compared. One full read
per distinct observed present dependency per offer observation is
intentional; a real HOG/PIG may be large, but memory is bounded and
no whole archive is buffered. Ordinary read-only review, continuous
preparation, forward activation and the schema-2 receipt wire do
not change in this increment. The digest set is heap-owned volatile
offer evidence, not a new persistent save/receipt format.

## Test matrix and interpretation

The existing synthetic confirmation driver mutates an already
observed resource in place while the offer is waiting on stdin.
It checks raw Win32 creation and last-write FILETIMEs, file IDs,
size, attributes and link count before/after (same fields as the
scope). It checks the exact changed byte and independently runs
fresh read-only V2 recovery: the current pair still validates as
INCOMPLETE with the same layout. The later confirmation/execute
must be STALE (status 4), with no move attempted and no path,
bytes or IDs changed by the diagnostic.

Cases per admissible layout:
- unexamined PIG bitmap data and an unselected HOG entry;
- across two Restore mission contexts: both MSN comments and both
  consulted alternate HOGs whose selected levels fall back to base HOG;
- positive controls: change an unconsulted file, or change and
  restore the same PIG byte and original metadata. Both still
  match because the offer compares the observed present snapshot,
  not every file or a historical mutation log.

Run all four existing modes against the MSVC/x86 diagnostic:

    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --execute-return
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --archive
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --execute-archive

Eight per gap mode, sixteen per archive mode (two terminal
layouts), 48 additional observations in all (36 content holds and
12 positive controls). Local GCC 14.2 strict C89/UBSan:
332/332 structure, 113/113 Linux scope, 1673/1673 activation model,
2842/2842 recovery review and 22122/22122 archive; previous Stage
matrix, 33 review differentials and 27 pair observations passed.
Python syntax and SVG XML checked.

[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50129247512)
for code commit `9b3097d0a5982696e8d0daba0b7438496195460e` passed
GCC/Linux and MSVC/x86. **48/48 new native observations**:
36 resource-content changes held (12 selected PIG/base HOG, 24
consulted MSN/fallback HOG), 6 unconsulted-file controls matched,
6 restored-byte controls matched. Every metadata/byte comparison
and independent current review passed; no stale case attempted a
rename. Extended matrices: gap confirmation 57/57 (previously
49), return execution 61/61 (53), archive confirmation 82/82 (66),
archive execution 86/86 (70). Existing native receipt preparation
84/84, continuous preparation 74/74, activation 78/78, actual
process-interruption 145/145 and fresh recovery 89/89 all passed.
735/735 native handle capability, 111/111 Windows scope, both
hosts 1673/1673 activation model, 2842/2842 review and 22122/22122
archive model.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50129246899)
passed (without running these native content checks).

This binds the contents **now, across the offered decision**.
It cannot establish that the current resource bytes are those used
when the original save was created, or at a previous activation
before the offer was acquired. No persistent resource manifest,
complete ancestor anchoring, mapped writer/hostile rewrite guarantee,
power-loss behavior, legacy filesystem guarantee or full game
semantics established. Both pending bits stay set (3/3); no production
write gate or original-game compatibility claim.
