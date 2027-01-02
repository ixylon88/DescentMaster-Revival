# D1 research ZIP: closed receipt recovery examination

[Receipt wire](D1_RESEARCH_RECEIPT.md) · [Recording](D1_RESEARCH_RECORD.md) ·
[Independent full stream review](D1_RESEARCH_FRESH_REVIEW.md).

This adds **read-only, closed diagnostic recovery observation**, not recovery
execution. D1RX v1 remains 584 bytes. No live slot, backup, temporary,
basis, history or receipt is created, changed, renamed, removed or activated.

## Independent request and native closure boundary

The caller selects the trusted private directory, the original slot, basis,
temporary, backup, receipt and (Restore only) history names, **and the
original independent pre-preparation review request**. The caller must not
derive the latter from the reopened receipt, the current slot, or the Stage.
Without the independent original/basis fingerprints (history fingerprint
for Restore) and Save edit request, this interface cannot establish a
verified recovery state. Persisting and authenticating the request as part
of the product workflow is a separate open gate.

On Win32, pin the same ordinary directory ancestry used in preparation.
Acquire **all** five or six exact well-formed leaves in the existing strict
read-only recovery scope (only FILE_NOT_FOUND is absence). Present objects
are held as ordinary single-link non-reparse readers with no data-write
or delete sharing; acquisition of an alias, inaccessible path, or unsafe
object cannot be converted into absence. Do not follow a path supplied by
the receipt: the independently selected leaf names are used for every open.
Check every observed binding before reading. Reuse those held streams to
obtain native volume/file-index and extent. The receipt is itself a
distinct held object with its own native ID; it cannot bear the expected
ID of either payload, basis or history even if that file is missing.
No DELETE access or recovery move handoff is taken.

## Reconstruct instead of remembering paths

1. Read the receipt from its own held stream: exactly 584 bytes plus EOF,
   decode and canonical re-encode. Compare operation, all recorded names,
   and recorded directory to the independently selected transaction.
   Check all present stream IDs are distinct and in the held directory's
   volume; reject directory aliases and same-stream aliases.
2. Fully fingerprint the files observed under **slot, backup, temporary**
   using the bounded C89 SHA-256 core, checking actual length against native
   metadata. A missing leaf is ABSENT; an ordinary file with the recorded
   ID and exact digest is ORIGINAL or STAGE. A different ordinary file
   ID with a bounded complete fingerprint is OTHER, even if its contents
   are byte-identical to the original. A matching ID with altered size or
   content, or a failed/over-limit fingerprint, is UNKNOWN. An empty
   ordinary foreign file can be OTHER; an empty participating payload
   cannot form a valid D1RX receipt.
3. Independently check basis and optional historical source identities,
   sizes and digests against the receipt. Select exactly one ORIGINAL and
   one STAGE from the three observations; neither may be UNKNOWN or
   multiply identified. Do not equate role with a fixed pathname.
   Re-run the complete pre-preparation request against **those two**
   streams and the held basis/history. Save rebuilds the exact allowlisted
   edit plan; Restore independently validates the separate history and
   demands the exact copy. No syntactic receipt, digest match, guessed
   layout or raw name classification can substitute for this semantic gate.
4. Rebuild D1RX from the independent request, fresh reviewed fingerprints,
   and the same observed native identities. Require byte-for-byte equality
   with the reopened receipt, including the independent edit mask and
   old/new words. Re-fingerprint every present payload, basis, history and
   bounded foreign file; re-read the receipt bytes. Final native binding
   and directory checks verify the complete scope, including observed
   absences, before closing. A failure invalidates the recovered state.

The shared classifier runs only after every required comparison succeeds.

| Slot | Backup | Temporary | Verified state |
| --- | --- | --- | --- |
| Original | Absent | Stage | ORIGINAL_IN_SLOT |
| Absent | Original | Stage | ORIGINAL_IN_BACKUP |
| Stage | Original | Absent | STAGE_IN_SLOT |
| Other | Original | Stage | FOREIGN_SLOT (hold) |
| Stage | Absent | Original | INCONSISTENT (hold) |

Other layouts with exactly one known original and one known stage can
be classified as inconsistent after proof. If those unique roles cannot
be obtained, **UNVERIFIED** is returned with raw diagnostic observations;
we do not claim independent semantics merely to produce an unresolved
layout label. Unknown/unsafe bindings are never interpreted as an available
destination. Observed absence is not a lease; all handles are closed
before return. OBSERVED_ONLY includes verified foreign/inconsistent
states, not just normal layouts, and is never permission to rotate.

## API and reproduction

`dms_research_reopen_receipt` is the Win32 wrapper;
`dms_research_reopen_streams` is the portable held-stream examination.
The latter requires explicit same-stream metadata supplied by the holder,
and does NOT authenticate native identity or absence by itself. Tests may
supply synthetic IDs; POSIX never reports native Win32 proof. The public
native call returns UNSUPPORTED outside Win32. The diagnostic report
contains raw observations, selected indexes, independent review status,
matched row count (only on completed examination), the fresh receipt ID,
scope status and verified state. The fresh receipt ID is **not** an
independently retained prior receipt ID. Even a byte-identical replacement
of the receipt at the independently selected path could pass the contents
test; this establishes a consistent **present** state, not the historical
provenance/authenticity of the receipt, original transaction, or receipt
directory entry. The directory is trusted, not an adversarial security
boundary. Future action requires a separate independent confirmation and
fresh held scope; no authorization survives close.

Public test (standard library Python and GCC C89, or MSVC Developer Prompt):
```sh
python3 modern/tools/verify_d1_research_reopen.py --cc gcc
python3 modern/tools/verify_d1_research_reopen.py --cc gcc --sanitize
```
The MSVC native lane uses an independent ctypes Win32 metadata oracle for
synthetic receipt construction; synthetic non-save files must be refused
after routing. It tests actual missing files, replacement identities and
hardlinks. The 125-case exhaustive routing oracle, exact CRC/length/name
refusals, missing/changed payloads, stale request and same-content/different-ID
cases run without protected inputs.

Optional private reference (authorized holders only):
```sh
python3 modern/tools/verify_d1_research_reopen.py --cc gcc --evidence /path/to/authorized-reference.zip
```
On Windows, use `--cc cl --evidence C:\path\to\authorized-reference.zip`;
the registered native path first records a real receipt with the production
recording interface and independently compares its bytes. The separate
Python oracle constructs valid Save stages and exact Restore copies for
first/last anchors of the two retained profiles. Fixtures arrange the
five layouts above by rename **only in the test setup**; native observation
does not move any files. On Linux the same registered content exercises
the portable reconstruction with explicit synthetic IDs. This is not a
simulation of native Win32 safety. Re-sealed false Save intent and
independently stale Restore expectations are rejected. Private data,
derived receipt bytes and logs remain outside Git. No process-kill,
power-failure, fault injection or actual recovery execution is established.
