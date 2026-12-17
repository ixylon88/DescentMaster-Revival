# Experimental activation receipt, schema 2: persistent independent intent

Part of issue #54. Extends [schema 1](D1_ACTIVATION_RECEIPT.md), the
[Save intent](D1_RECOVERY_SAVE_INTENT.md) and [Restore source](D1_RECOVERY_RESTORE_SOURCE.md)
reviews. This increment implements a portable codec and tests only,
not native persistence, discovery, rotation, confirmation or a write gate.

## Why a new schema?

The existing receipt binds the observed original (O), Stage (S) and
namespace. It cannot establish how the desired Stage was chosen.
A later external Save request or a currently matching Restore source
does not prove the original selection. The preparation code must capture
the independent intent before planning/copying and bind it to the final,
independently verified, held candidate evidence before the first rename.
This is a future integration requirement, not behavior implemented here.

Schema 2 uses the same DMSR magic, a new version byte and a fixed
384-byte layout. V1 and V2 have distinct codec entry points. Each
rejects the other's size/version; do not upgrade a legacy receipt by
inferring missing intent from the Stage. Existing V1 discovery and
native process experiments remain unchanged and cannot interpret V2.
There is no modification of DGSS files or of the production editor.

![Receipt schema 2: common evidence and independent operation-specific intent](../research/figures/d1-activation-receipt-v2.svg)

## Wire contract

All words are little-endian; offsets are zero-based. No native C
structure or pointer, absolute source path, timestamp or padding from
the host is written. The first 316 bytes match schema 1 except version 2.

| Offset | Length | Field |
|---:|---:|---|
| 0 | 4 | DMSR |
| 4 | 1 | 2 |
| 5 | 1 | 1 Save, 2 Restore |
| 6 | 2 | reserved, zero |
| 8 | 192 | three canonical 64-byte leaves (slot, rotation backup, Stage) |
| 200 | 12 | save directory ID |
| 212 | 52 | O object |
| 264 | 52 | S object |
| 316 | 64 | operation-specific independent intent |
| 380 | 4 | CRC-32/ISO-HDLC covering bytes 0–379 |

The existing name, identity, size, hash and reserved-byte rules of V1
apply unchanged. CRC uses the same algorithm as V1; it detects accidental
corruption, not forgery or a coordinated rewrite of receipt and objects.
Loss/reuse of file IDs across storage histories is not eliminated.

### Save: sixteen 32-bit words

| Offset | Word | Required group |
|---:|---|---|
| 316 | groups, bit mask | always |
| 320 | lives | always |
| 324 | energy, signed | STATS |
| 328 | shields, signed | STATS |
| 332 | primary ownership raw byte | PRIMARY |
| 336 | secondary ownership raw byte | AMMO |
| 340 | inventory raw flags | AMMO |
| 344 | Vulcan ammo | AMMO |
| 348–364 | five secondary ammo words in order | AMMO |
| 368 | cloak mode | EFFECTS |
| 372 | invulnerability mode | EFFECTS |
| 376 | laser level raw byte | LASER |

Values are raw units from DmsD1EditIntent, not a byte-patch plan.
Signed values use two's-complement 32-bit wire encoding, decoded
without narrowing or implementation-defined signed conversion.

The valid group masks are 0, 1, 3, 7, 15, 23, 31.
Shared source-independent range checks require lives, ownership bytes
and laser <=255; energy/shields signed 32-bit; inventory unsigned
32-bit; ammo <=65535; effect modes 0 (keep), 1 (off), 2 (renew).
Unrequested fields are ignored in memory and encoded as zero.
On decode any nonzero unrequested word is rejected; unknown groups and
out-of-range words are rejected before narrowing. O and S lengths
must match because this Save contract is fixed-length.

These shape checks do not prove that ownership flags, selected weapons,
preserved inventory bits or effect time are valid in the actual O.
The independent stream checker continues to enforce those rules and
the full byte relationship; the resource/DGSS checks remain separate.

### Restore: parent and source fingerprint

| Offset | Length | Field |
|---:|---:|---|
| 316 | 12 | selected source parent directory ID |
| 328 | 12 | B file ID |
| 340 | 8 | B size high/low |
| 348 | 32 | B SHA-256 |

The declared source B and its parent must have valid IDs on their own
same volume. They may be on another volume than O/S; the same save
directory may also be the source parent. B must differ from O, S and
both directory IDs; the source parent cannot alias O or S. Size and
SHA-256 must equal S. The physical B identity is stored even if another
file contains exactly the same bytes. A later caller would supply a
locator and verify the recorded parent ID and source fingerprint on
held handles; the codec neither locates files nor checks actual handles.
Hash equality is necessary metadata consistency, not a replacement for
the exact stream comparison introduced in #206. No historical path is
stored; the selected object and parent are the binding, not a pathname.
The Receipt's own identity, hardlinks, reparse points, namespace and
actual source leaf will require native checks, as before.

## Reproduction and scope

GCC 14.2.0, Linux, strict portable C89 and UBSan:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  modern/platform/dms_activation_receipt.c modern/core/dms_d1_edit_integrity.c \
  modern/tests/test_activation_receipt_v2.c -o /tmp/dms-receipt-v2-tests
/tmp/dms-receipt-v2-tests
```

Local result: **7059/7059** v2 cases, 2922/2922 V1 codec,
53/53 edit/copy, 1558/1558 discovery/confirmation, 16034/16034
archive model tests. V2 tests use an independent nibble-table CRC with
known check vector, exact expected wire layouts, all 32 group masks,
all 768 truncations and 6144 single-bit changes across both operations,
correct-CRC invalid fields, aliases, cross-volume and same-directory
sources, signed edges, noncanonical absent words, and decoded intent
passed to the independent stream checker (including source-dependent
ownership rejection). Three LP64-specific wide-word cases are omitted
on ILP32. No new private original-save data or in-game execution.
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50070043098)
for code commit `868b1ead32ae80d6f264349c1afb556f99899885` passed on
GCC/Linux (7059/7059 V2, 2922/2922 V1) and MSVC/x86 (7056/7056 V2,
2921/2921 V1; the wider-host-word cases deliberately do not apply).
Both passed 53/53 edit/copy, 332/332 structure, 1558/1558 review and
16034/16034 archive checks. Read scope: Linux 106/106, Windows 89/89.
Windows also passed 403/403 activation capability checks and the
unchanged schema-1 native integration matrix (40/40 receipt-bound pair,
43/43 Save, 34/34 Restore cases). The [experimental Open Watcom/x86 build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50070043064)
passed; it is not a schema-2 native persistence test.

This only defines a serializable representation. A future native
preparer must capture the actual independent request; write the complete
record without replacement, flush and read it back before any rename.
Recovery discovery/confirmation/archiving must handle the explicit new
version without silent fallback and re-validate actual held candidates.
No authorization, native persisted schema-2 file, crash experiment,
historical authentication, historical resource binding or new compatibility
claim follows from successful codec tests.

**Continuation:** [Native schema-2 preparation](D1_ACTIVATION_PREPARE_V2.md)
adds an exclusive write/flush/readback diagnostic using an already
prepared Stage and the independent request. Recovery and production
activation remain separate.
