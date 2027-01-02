# D1 research ZIP: fresh held-stream and intent review

[Native preparation](D1_RESEARCH_FILE_PREPARATION.md) ·
[Research receipt](D1_RESEARCH_RECEIPT.md) ·
[Independent reproduction](../../modern/tools/D1_RESEARCH_REPRODUCTION.md).

## Scope

The previous preparation's REVIEWED diagnostic is not a transferable lease.
The next read-only gate opens the actual original, basis, completed temporary
file and, for Restore, a distinct historical source, in a newly selected
trusted directory. All participating handles are acquired before semantic
interpretation. The native adapter reuses the established strict ordinary-file
scope: canonical distinct ASCII leaves, a .tmp stage, no aliases or devices,
no-follow ordinary single-link leaf acquisition and the retained directory.
Win32 uses ordinary read-only handles denying competing ordinary data writes
and deletes, and the retained directory chain. POSIX uses directory-relative
reads and checks identity, size, timestamps and link count; a concurrent
same-user writer is not categorically excluded.

The review scope has exactly three (Save) or at most four (Restore) bindings.
Unlike the stage preparation scope, it has no designated creation target.
Even its internal stage-begin operation refuses. No file is created, modified,
renamed, deleted or opened for writing by the review. Final release and
namespace/scope checks are independently required. A failed review never
returns a successful snapshot. The reported snapshot is diagnostic; no
retained handle or activation lease escapes the closed wrapper.

## Independent request and full fingerprint

A caller must retain the original and registered-basis expectations before
preparation; Restore additionally retains the independently selected
historical source expectation. Each is the exact byte count and canonical
SHA-256 of the entire file. Do not compute those expectations from the files
that are being reviewed: a self-confirming observation is not an independent
request. Integrating such a pre-preparation capture into a product flow is
still outstanding. This API accepts explicit independent expectations and
never infers them from a candidate, receipt or stage.

The portable C89 routine fingerprints the *whole* ZIP, including both
headers, central directory, CRCs, manifest, delta and end record, not just
the delta member. The original shared SHA-256 implementation keeps its
256 KiB member bound; a separate bounded archive entry permits up to
512 KiB without relaxing the member limit. Read in 512-byte chunks;
size/EOF and I/O must agree. Basis remains bounded at 256 KiB.
The digest primitive accepts zero bytes for diagnostics; the format parser
separately rejects an empty or unregistered data file. Full fingerprints
before and after semantics must agree for **every** stream.

## Save and Restore

1. Compare actual original and basis fingerprints to the independently
   supplied expectations (plus the historical source if Restore).
2. Independently parse and validate the original complete logical candidate.
3. Save: independently rebuild the immutable plan from the requested fields,
   exact old values and requested new values. The previous narrow energy
   and shield policy is unchanged. No plan is inferred from stage bytes.
   Restore: independently parse the historical source and confirm its basis
   identity/profile; it may be a different anchor from the current save.
4. Independently validate the completed stage. Save requires the same
   profile, basis and anchor and equality of **every** ordered canonical
   logical row against the planned result. A valid but unrequested change
   or a different valid anchor is not acceptable. Restore requires matching
   full size and SHA-256 *and* a byte-for-byte comparison with the historical
   source, not a reconstruction that merely has equivalent gameplay fields.
5. Fingerprint all held streams again. On mismatch or I/O refusal, hold.
   Close/release and recheck all native name and held metadata observations.
   Only then report STREAMS_ONLY (a closed read-only observation).

The new snapshot supplies actual whole-file fingerprints for a future D1RX
object record. It does not expose a Win32 receipt identity or serialize a
receipt. The following increment must repeat the stream gate with native
receipt identities on the continuously held objects, persist an exclusive
receipt, independently read it back, and maintain the necessary no-replace
namespace bindings; only then can controlled activation be investigated.
No Windows/DOS gameplay continuation, crash-durability or activation is
claimed.

## Reproduction

The independently implemented Python verifier (structural oracle, hashlib
and byte comparisons) tests full hash boundaries, independent expectation
refusals, ordinary-file binding and absence of mutation. Without supplied
registered evidence, it intentionally does not produce a valid positive
registered candidate. The separate optional private lane exercises
positive Save and Restore as well as valid but unrequested changes, stale
fingerprints and old values, invalid source/restore/stage, and different
anchors. No private inputs or generated positive archives are exported.

```sh
python3 modern/tools/verify_d1_research_review.py --cc gcc
python3 modern/tools/verify_d1_research_review.py --cc gcc --sanitize
# Optional authorized local input:
python3 modern/tools/verify_d1_research_review.py --cc gcc \
  --evidence /path/to/authorized-reference.zip
```

The existing shared runner includes the new test in strict and sanitized
lanes; Windows CI invokes the native public verifier with `--cc cl`.
The result of the LeakSanitizer runtime control must be observed separately.
