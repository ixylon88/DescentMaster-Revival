# D1GL v1: prospective persistent generation association

Follows the [read-only joint handover](D1_RESEARCH_SUCCESSOR.md).
D1RX v1 is unchanged. D1GL (generation link) is a separate fixed-width
research sidecar. As a *directed prospective edge*, it binds a completed,
archived predecessor R1 to the exact expected next D1RX R2, not to an
already created R2 object or completed second transaction. It intentionally
has no ordinal counter, wall-clock timestamp or implicit latest-generation
search. No trusted persistent chain, fork prevention, retention or write
authorization is implemented by this codec.

## Canonical wire

All integers are unsigned little-endian 32-bit words. Names are 64-byte
canonical NUL-padded ASCII leaves using the existing conservative research
namespace (including device-name exclusions). Suffixes are exact,
case-sensitive `.d1gl`, `.d1rx` and `.archived.d1rx` as applicable.
No paths, platform structs, padding, clocks or JSON serialization enter
the wire. All offsets are zero-based; total extent is exactly 1488 bytes.

| Offset | Bytes | Meaning |
|---:|---:|---|
| 0 | 4 | ASCII D1GL |
| 4 | 4 | Version 1, three zero reserved bytes |
| 8 | 64 | Predecessor former active receipt leaf |
| 72 | 64 | Predecessor archived receipt leaf |
| 136 | 64 | Successor active receipt leaf |
| 200 | 64 | Selected D1GL leaf |
| 264 | 52 | Predecessor archive object: volume, file-index high/low, size high/low, raw SHA-256 |
| 316 | 584 | Exact canonical predecessor D1RX wire R1 |
| 900 | 584 | Exact canonical prospective successor D1RX wire R2 |
| 1484 | 4 | CRC-32 of bytes 0 through 1483 |

All fields are mandatory. Both D1RX wires must independently decode and
re-encode byte-identically. The predecessor archive extent is exactly
584 and its SHA-256 must equal the digest of embedded R1. The archived
receipt ID must be distinct from the directory and all participants;
the same volume is required. A nonzero file index is required as in D1RX.

The relation is checked, not inferred from CRCs:
- Exact same directory object, exact same slot and registered basis
  spelling, same full basis object (ID, extent, hash).
- R1.Stage = R2.Original in all object fields; equal content alone
  cannot establish the edge.
- All other predecessor/successor role names obey the handover contract.
  The D1GL leaf must not alias any of the 9–11 participating/reserved
  leaves under conservative ASCII folding. The new stage and optional
  new Restore source cannot alias any previous object, including archive.
- New Restore history remains separate. No special treatment for
  identical payload bytes. No implicit alternative archive name.

The full wires cost 1168 bytes and keep all exact intent, prior and next
object identities, and receipt CRCs. The additional 320 bytes carry only
the version, selected leaves, prior archive binding and link CRC.
CRC and SHA are consistency checks, not signatures. A coherently rewritten
edge can be an admissible shape: matching it against an independently
retained or freshly reconstructed expected edge is a **separate check**.

## Separation of stages

1. Successful complete read-only handover from #404 now also exports
   the actual archived receipt identity/digest, exact old wire and
   selected prior/next receipt names, alongside the prospective wire.
   On any refusal, including native close refusal, these are suppressed.
2. The C89 preparation function computes the canonical D1GL bytes from
   these diagnostics and the explicitly selected new link leaf. It does
   not test actual leaf absence and cannot extend the held scope.
3. The independent stream decoder checks exact length, canonical fields,
   names, and relations. Comparison to a complete independent expected
   link is byte-exact. The archived predecessor can separately be matched
   to its actual observed identity, extent and exact read bytes. The
   prospective next receipt can separately be matched to the actual exact
   bytes at its explicitly supplied active name. A missing next receipt
   is not matched; even a matching one does not prove commitment,
   semantic validation, its creation identity, or a terminal layout.
4. Only the test fixture persists D1GL and R2 today. The original slot,
   basis, backups and archives are not edited by any C89 codec operation.
   The reader requires caller-held streams and independently observed
   metadata; it is not a native filesystem-scope acquisition API.

If B1 later moves from the slot to backup2 and B2 is installed in the
slot, R1's former namespace will no longer independently reconstruct
STAGE_IN_SLOT. The two receipt wires still express their directed
association; the link, actual retained archive and independently expected
next receipt bytes can match even then. This neither repairs the old
namespace nor infers the location or current correctness of any save.

## Subsequent gate (not implemented)

Before either D1GL or R2 is written by a real native operation, establish
a fresh joint held scope and reserve the additional link leaf, verify
absence, retain the previous archive with exact metadata, repeat
independent semantic validation, and define the ordered CREATE_NEW,
flush, readback and separate restart reconstruction of both records.
A later proof must distinguish link only, receipt only, both, neither,
damaged or foreign occupants, and establish the actual successor receipt
identity before any rotation can be offered. Never select a candidate by
filename or ordinal alone. An explicit longer-chain/branch and retention
policy, including later receipt archival and lifecycle, remains future work.
No power-loss/durable filesystem guarantee or editor integration.

## Reproduction

Run `python3 modern/tools/verify_d1_research_generation.py --cc gcc`
(strict C89) or add `--sanitize` (ASan/UBSan); MSVC developer prompt:
`python modern/tools/verify_d1_research_generation.py --cc cl`.
The common runner and public workflows include the independent Python
wire oracle. Public synthetic tests cover all four operation combinations,
each of 1488 single-byte changes (one bit changed per byte), resealed
inner/outer CRC mutations and an independently rejected coherent
substitution. Tests deliberately provide differing actual receipt bytes,
same-byte replaced archive identities, and wrong exact names/extent.
They cannot obtain a positive semantic handover from synthetic game data.
With the separately authorized A/P reference, eight positive handovers
produce identical C and Python bytes, reopen from independently persisted
test fixture files and remain matchable after the fixture's second
rotation, while the old receipt's former live reconstruction and a fresh
handover are refused. No native production link recording, even in the
optional Windows lane. Private positive native handover requires separate
Windows execution with the authorized reference.
