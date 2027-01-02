# D1RX completed receipt retirement

This step builds on [forward rotation](D1_RESEARCH_FORWARD.md) and
[external termination and restart](D1_RESEARCH_RESTART.md). It is a
separate experimental native action, never an implicit part of Save,
Restore, recovery or startup. The 584-byte receipt wire format does not
change. The only namespace change is to move the active receipt to an
explicit distinct leaf in the same held directory, with no replacement.

## Explicit namespaces and authorization

The caller supplies the original independent request, the original
transaction names, and a separately selected archive leaf ending in
`.archived.d1rx`. Both names must pass the conservative research leaf
rules and be distinct under ASCII case folding from all other roles
(including the optional Restore source). An active name may not have
the reserved archive suffix, even with a case variation. The existing
recording APIs and active recovery offer/confirm/forward APIs reject
that suffix; generic read-only receipt reconstruction still accepts a
structurally valid archived name. No archive directory is scanned,
no archive name is synthesized/reused and no damaged active receipt
is ignored in favor of a convenient alternate.

| Active name | Explicit archive name | Interpretation |
|---|---|---|
| Present | Absent | Examine active receipt; if the full terminal layout is independently proved, ACTIVE_COMPLETE |
| Absent | Present | Examine archived receipt; if the full terminal layout is independently proved, ARCHIVED_COMPLETE |
| Present | Present | BINDING_HELD, even if bytes are identical or one is corrupt |
| Absent | Absent | BINDING_HELD, not a completed transaction |
| I/O error, unsafe leaf, alias or unstable binding | Any | Refusal, not an observed absence |

Both names are acquired in one strict scope (six Save / seven Restore
entries, within existing bounded capacity). The selected receipt must
reconstruct identically from the independent request and held streams.
The completed layout must be STAGE_IN_SLOT: stage identity in the slot,
original identity in backup, temporary leaf absent. Earlier, foreign,
inconsistent, corrupt or unproven layouts do not qualify. The
read-only inspection does not grant move permission.

## Explicit action and proof

A separate opaque process-local archive offer is issued only from
ACTIVE_COMPLETE. The move consumes the offer on every attempted use.
It repeats the complete observation, including the archive's cached
absence, native identities, content fingerprints, and ancestry. DELETE
is requested solely for the active receipt. After exact comparison
with the offer, the one existing low-level handle-based no-replace
rename moves the receipt to the cached missing destination. There is
no deletion, compensation, replacement or second rename.

Let E be the complete observed terminal content witness. The expected
post-state changes only the receipt leaf from active to archive; all
object IDs, SHA-256 digests, extents, receipt bytes, matched fields,
role indices and terminal state are identical. The scope verifies the
actual moved identity at the destination, the vacated active leaf's
absence and every other binding. The same held receipt stream is
re-examined using the independently selected archive name and compared
to E with that one changed leaf. Only after checked scope and chain
closure is MOVED_ONLY reported. Any uncertain attempted move returns
RECOVERY_REQUIRED; start again with independent inspection of both
names, not a retry of the old offer. ARCHIVED_COMPLETE never mints a
new archive offer.

An archived receipt is not a self-contained snapshot or eternal
proof: later replacement of the associated slot, backup, basis or
Restore source can invalidate its present semantic reconstruction.
Archival does NOT free the original backup, release dependencies,
permit a later transaction, imply a committed game state, or decide
retention/deletion policy. No power-loss or mid-syscall durability
claim, and no production editor write admission.

## Verification

The standalone `verify_d1_research_archive.py` reproduces the pure
name/choice/witness matrix, public synthetic refusal cases and,
on Windows, native namespace-only receipt moves with actual external
process termination at the four action checkpoints plus failed
no-replace and late active-source reoccupation. The optional authorized
A/P reference supplies four positive Save/Restore scenarios, incomplete
and independent negative layouts, twenty external process kills
(five boundaries each) and a fresh independent observation and
continuation when needed. The POSIX fixture worker moves the receipt
only in isolated test directories, with device/inode and exact bytes
checked separately; the C89 model compares recomputed semantic
witnesses but cannot grant a native action. Optional private Windows
execution exercises the actual native offer/action plus seven stale
offer cases per reference. Public synthetic data cannot mint a
semantic offer. All paths and generated fixtures remain outside Git.
