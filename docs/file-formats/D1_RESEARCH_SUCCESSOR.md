# D1RX successor handover: separate generations, read-only joint review

Follows [completed receipt retirement](D1_RESEARCH_ARCHIVE.md).
This is a research-only review of an already separately prepared
candidate for a subsequent Save or Restore. It is not a new receipt
recording, a persistent chain, a move authority or a new transaction
admission. No file is written, moved, created, deleted or released.

## Namespace ownership

Let the first generation have original object B0, staged object B1,
and a completed archived receipt R1. Its terminal layout has B1 at
the slot, B0 at backup1, no temp1, no active1, and R1 at archive1.
A successor is prepared with B2 at temp2. The successor original
must be the exact B1 object (same directory, exact file identity,
extent and SHA-256), not a fresh copy and not B0. Both generations
share exactly the slot leaf and explicitly registered basis leaf;
their spelling must match, even on a case-insensitive filesystem.

All remaining successor names (temp2, backup2, active2 and optional
separate Restore source) must be valid and distinct from every prior
name under the conservative ASCII fold rule. This includes the
absent prior temporary and active names, the existing prior backup,
archive and optional historical Restore source. The successor's
backup and active name must be independently observed absent;
the prior active name must remain absent. The old archive must
be present and semantically reconstruct its terminal layout. A
second generation is not obtained by just freeing or overwriting
backup1. A separate successor Restore source may contain the same
bytes as an old backup, but must be an independently selected,
distinct object at a distinct name. Direct sharing of old Restore
source or backup as the new Restore source, a new basis/mission,
and selecting the successor archive destination are deferred to
separate contracts.

| Role | Prior terminal / successor prepared |
|---|---|
| Shared slot | B1 (prior Stage = successor Original) |
| Shared basis | Same independently registered object |
| Prior backup | B0 unchanged |
| Prior archived receipt | R1 unchanged |
| Prior active receipt and temporary | Absent |
| Prior Restore source (if used) | Unchanged |
| Successor temporary | independently prepared B2 |
| Successor active receipt and backup | Absent |
| Successor Restore source (if used) | Separate unchanged object |

## Joint read-only gate

Win32 holds the complete union in one bounded strict read-only
scope (9 Save→Save leaves, up to 11 Restore→Restore), with no DELETE.
Only real file absence qualifies; errors, unsafe paths, aliasing,
reparse leaves or multiple links are not absence. The optional
portable all-held-stream adapter requires independent holder presence
and metadata and cannot attest Windows filesystem identities.

1. Validate both requests and disjoint names. Exclude new stage/
   Restore aliases by stream and file ID, including old archive,
   old backup, basis, previous history and each other.
2. Fully reconstruct the archived predecessor using the independent
   first request; require STAGE_IN_SLOT. No fallback to active1.
3. Independently validate the new staged candidate against the actual
   shared slot stream and basis plus the second pre-preparation
   request. For Restore also validate the separate exact source.
4. Calculate the prospective D1RX receipt in memory with the
   successor names and native metadata. Its original and basis
   objects must exactly equal the predecessor's current slot and
   basis objects. No wire-format change.
5. Reconstruct the predecessor again and compare every observation;
   rehash the new participants again, verify the held namespace and
   directory ancestry and close. Only REVIEWED_ONLY exposes the
   prospective bytes and successor matched-row count. Any refusal
   suppresses them, even if an earlier phase succeeded.

No closed observation can authorize a later write. In particular,
the prospective D1RX bytes are not a persisted generation link:
D1RX v1 contains no predecessor archive reference. A later rotation
of B1 from the shared slot to backup2 and installation of B2 would
make R1's old namespace observation stale even if B0 and B1 survive.
Further research must establish durable-enough explicit generation
association and a fresh held recording/action contract; never
silently reinterpret a stale archive as a live transaction. No
power-loss guarantee, no automatic cleanup or retention policy,
and no production write permission.

## Verification

Run `verify_d1_research_successor.py` using the common C89 build.
Public synthetic data tests 54 name rules and 20 refused layouts;
Linux explicitly refuses four native variants. With the optional
authorized A/P reference the model covers all four Save/Restore
transition combinations for each of two profiles. Eight independent
prospective receipts match a separate Python oracle byte-for-byte
and 108 adversarial cases refuse, including old active/next backup/
next active occupancy, missing/corrupt participants, same bytes
at a replaced slot ID, stale next request, pre-terminal predecessor,
and cross-generation/within-generation file aliases. An independent
filesystem snapshot compares identities and exact bytes before/after
each examination. Private Windows uses the genuine native receipt
writer for predecessor setup and the actual joint held read-only
scope. Public Windows uses the real scope with synthetic ordinary
files; no positive semantic authority is inferred from them.

The successor diagnostics are extended by the [D1GL edge contract](D1_RESEARCH_GENERATION.md)
with the actually observed predecessor archive identity, digest, wire and
selected receipt leaves. A separate canonical link can be prepared from
this information; fresh held native recording remains unimplemented.
