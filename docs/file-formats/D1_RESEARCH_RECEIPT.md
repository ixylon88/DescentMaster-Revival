# D1 research ZIP: experimental activation receipt

## Scope and separation

The previous native preparation returns a closed staged candidate, not an
activation lease. A different ZIP size is normal for a logical delta. The
existing DGSS receipt schemas remain unchanged on disk; their fixed-size
Save intent cannot be reused for a research ZIP. The new **D1RX version 1**
receipt binds an independent narrow edit or Restore copy to original, stage,
basis and directory identities. No file is opened, read, moved, removed or
activated by the codec. CRC is corruption detection, not a signature or proof
of a save's validity. The first identity model is the existing Win32
volume/file-index form; POSIX staging does not prove that identity model.
The mnemonic used here is *Descent 1 – Research eXperimental* (D1RX);
it denotes the four-byte magic, not a legacy game format.

Save uses exactly the two currently plan-enabled fixed-point resource fields,
with original signed i32 bit patterns and requested new values in 0..6553600.
Only requested fields are present and each must change. Save stage and original
content must differ; sizes may differ. Restore has no Save mask and uses a
distinct historical source with identical size and SHA-256 to the stage.
All leaves are in the same held directory in this first scope, canonical
ASCII NUL-padded, distinct case-insensitively, with no aliases or devices;
backup ends in ".bak", temporary in ".tmp". All participating identities
must be nonzero file indexes, same volume, distinct from each other and
the directory, and nonempty file snapshots. Actual bounds, ordinary single
links, resource authority and semantic validity still require fresh native
observation and independent complete stream checking.

## Wire layout

All numeric words are little-endian unsigned 32-bit on disk; no host layout
or native floating point serialization. Exact size 584 bytes. The reused
320-byte pair is the existing V1 DMSR wire with its own CRC and operation
(Save=1, Restore=2); it is an identity record, not a legacy activation token.

| Offset | Bytes | Contents |
| ---: | ---: | --- |
| 0 | 4 | ASCII D1RX |
| 4 | 4 | version=1, three zero bytes |
| 8 | 320 | V1 DMSR pair: slot, backup, temporary, directory, original, stage |
| 328 | 64 | registered basis leaf |
| 392 | 52 | basis identity, 64-bit size (high then low), SHA-256 |
| 444 | 64 | Restore source leaf; all zero for Save |
| 508 | 52 | Restore source object; all zero for Save |
| 560 | 4 | Save mask: bit 0 energy, bit 1 shields; zero for Restore |
| 564 | 4 | old energy word |
| 568 | 4 | new energy word |
| 572 | 4 | old shields word |
| 576 | 4 | new shields word |
| 580 | 4 | CRC32 over bytes 0 through 579 |

Unused numeric fields are canonical zero. An old resource word may encode a
negative or over-limit value from an already validated source; the edit plan
still restricts the requested new value. The outer decoder rejects legacy
receipts and legacy decoders reject the outer receipt. Refusal leaves output
unchanged. Encoding/decoding uses the same fixed-width pair primitives as
DGSS, not C struct serialization.

## Recovery interpretation (read-only)

A future caller must obtain fresh observations of every name, directory and
basis (and separate Restore source when applicable) on held handles and
independently authenticate the complete original/candidate relation and
requested intent. Directory or basis mismatch, missing external proof or
Restore source mismatch is unverified, even if the receipt CRC is valid.
Only then may the existing namespace state classifier interpret three
observations (original, stage, absent, other, unknown).

| Slot | Backup | Temporary | Meaning |
| --- | --- | --- | --- |
| Original | Absent | Stage | Original still active |
| Absent | Original | Stage | Gap after backup |
| Stage | Original | Absent | Observed rotation complete |
| Other | Original | Stage | Foreign slot; hold |
| Any unknown | Any | Any | Unresolved; hold |
| Other combinations | | | Inconsistent; hold |

No classification is permission to move. The next step is a fresh held-handle
stream/intent revalidation, including full ZIP fingerprints, independently
persisted receipt creation and readback, followed only on supported native
filesystems by a no-replace forward move sequence. A stage-review result from
a previous invocation cannot authorize this. Durability, crash behavior,
real Windows execution and a complete user-facing Restore remain unproven.

## Reproduction

```sh
python3 modern/tools/verify_d1_research_receipt.py --cc gcc
python3 modern/tools/verify_d1_research_receipt.py --cc gcc --sanitize
python3 modern/tools/verify_d1_receipt_regression.py --cc gcc
```

Public artificial cases use Python struct/CRC/SHA-256 as independent oracle.
Each accepted receipt is compared byte-for-byte, all length truncations and
all individual byte flips are refused, correctly resealed semantic
contradictions are refused, and all 125 combinations of name observations are
checked for each valid receipt with six proof conditions. Existing DGSS
receipt V1–V3 and activation sequence tests must still pass.
See [complete reproduction](../../modern/tools/D1_RESEARCH_REPRODUCTION.md).

The recording and closed-observation stages are now documented separately
in [native recording](D1_RESEARCH_RECORD.md) and
[closed receipt recovery examination](D1_RESEARCH_REOPEN.md).
The latter reconstructs roles in any observed layout before independent
semantic review; the wire layout and the historical classifier are unchanged.
