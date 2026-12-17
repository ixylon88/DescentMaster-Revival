# Experimental activation receipt, schema 3: persistent resource evidence

Refs #54; PR #223. Extends [schema 2](D1_ACTIVATION_RECEIPT_V2.md)
and [volatile resource evidence](D1_RECOVERY_RESOURCE_EVIDENCE.md).
This increment defines and tests the **portable codec only**. The
native preparer, activation, discovery, recovery and archive paths
still use their existing explicit schemas. No new write permission.

## Motivation and snapshot boundary

Schema 2 binds the independent Save/Restore intent, original and Stage,
but does not record the installation dependencies used when preparing
them. The volatile evidence in PR #222 compares two *current* scopes,
not the preparation scope to a new process. To persist that earlier
snapshot, schema 3 adds the identity of the game directory and the
complete bounded set of resource leaves actually consulted, including
failed higher-priority existence probes. A new loose RDL or alternate
HOG can change resolution even if the old selected archive is unchanged.

![Persistent resource manifest in schema 3](../research/figures/d1-activation-receipt-v3.svg)

The later native caller must derive the set from successful held
validation, not from guessed filenames or directory enumeration.
Capture before the first rename, independently verify the actual written
receipt, and compare the exact freshly consulted set on restart,
including absence, directory ID, object IDs, lengths and full SHA-256.
A missing or changed entry, extra consulted path, unrepresentable
key or untrusted receipt must hold; no silent promotion from V1/V2.
This is a future integration contract, not a result of this codec.

## Wire layout (948 bytes)

All offsets are zero-based; 32-bit words little-endian. Shared schema-2
body and intent helpers are used with the explicit version byte 3;
the V2 CRC is **not** embedded inside V3. V1 (320 bytes) and V2
(384 bytes) retain their exact layouts, size and version checks.

| Offset | Bytes | Meaning |
|---:|---:|---|
| 0 | 380 | Schema-2 body and independent intent, version byte at 4 = 3 |
| 380 | 12 | Game directory ID: volume, high, low |
| 392 | 4 | Count N, 2–8 |
| 396 | 4 | Reserved zero |
| 400 | 544 | Eight 68-byte resource slots, first N used |
| 944 | 4 | CRC-32/ISO-HDLC of bytes 0–943 |

Each slot:

| Relative offset | Bytes | Meaning |
|---:|---:|---|
| 0 | 13 | Uppercase ASCII 8.3 leaf, NUL-terminated, zero-padded |
| 13 | 1 | Exactly 0 (absent) or 1 (present) |
| 14 | 2 | Reserved zero |
| 16 | 52 | Object: ID (12), size high/low (8), SHA-256 (32) |

Absent entries retain their key and have 52 zero object bytes. A
present zero-length file still has a physical ID and is not absence;
codec shape acceptance alone does not imply a valid resource file.
Unused wire slots must be completely zero. Unused in-memory entries
are ignored; active absent objects must be explicitly zero.

## Canonical key and bounds

Resource names use the same restricted 8.3 stem alphabet as the D1
mission resolver, here with **uppercase ASCII only**: 1–8 characters
A–Z, 0–9, underscore or hyphen, then a dot and exactly one permitted
extension. DOS device stems CON, PRN, AUX, NUL, COM0–COM9 and
LPT0–LPT9 are rejected. No separators, absolute names, explicit
short-name aliases, traversal, locale-dependent case or padding
ambiguities. The extension distinguishes the resource class without
a redundant role flag. Strict ascending lexical order of canonical
keys is required, not silently sorted by the codec; duplicates
are rejected, including alternative spellings.

The existing held scope supports at most two independent mission
contexts: two MSN, two loose RDL probes, two alternate HOG probes,
one shared DESCENT.HOG, one shared DESCENT.PIG (8 total).
A fixed-context Save has at most one each of the first three (5
total); Restore potentially needs all eight. Only these resource
classes are permitted. DESCENT.PIG must be present exactly once;
there must be a loose-RDL probe and at least one present RDL/HOG.
MSN and consulted DESCENT.HOG must be present on a successful
resolve; optional loose RDL and non-base alternate HOG probes
may be absent. Each entry is a file in the game directory,
not a HOG member; full archive bytes are bound.

IDs and sizes retain the V1/V2 32-bit word constraints. Game and
save directory can coincide, or reside on separate volumes.
Every present resource must have a valid ID on the game's volume,
distinct from the other resource objects, game/save directories,
original, Stage, and (for Restore) source and source parent.
The game directory cannot alias original, Stage or Restore source.
If save and game directory are the same object, no resource
key may case-insensitively equal any of the three save leaves.
An identical digest on different objects is allowed. The active
receipt's identity and Restore source locator remain native checks.

The count/class/identity checks constrain shape; they do not establish
which mission owns a particular descriptor or archive, which probe
was needed, which HOG member was selected, or whether some path was
not observed. Only the later full held resolution/capture/comparison
can establish completeness. If exact native cache keys cannot be
represented injectively as canonical leaves, hold in that integration;
do not silently discard a consulted key.

CRC detects accidental corruption, not malicious replacement.
File-ID reuse, historical source provenance, mapped writers, complete
ancestor anchoring, power-loss persistence and legacy filesystems
remain separate limitations. The receipt is not a mutation log or
cryptographic signature.

## Reproduction

GCC 14.2.0 Linux, strict C89, UBSan:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  modern/platform/dms_activation_receipt.c modern/tests/test_activation_receipt_v3.c \
  -o /tmp/dms-receipt-v3-tests
/tmp/dms-receipt-v3-tests
```

Local **17757/17757** new codec checks (17754 on a 32-bit-long host; three LP64-specific oversized word cases). Independent
nibble-table CRC check vector, exact wire layout oracle for Save and
maximum Restore, both full round trips, 1896 length truncations,
15168 single-bit changes, correct-CRC wrong versions, reserved bytes,
all missing-object and unused-wire-slot bytes, invalid keys, counts,
order, IDs, volume/alias constraints, minimal/maximum manifests,
presence, cross-version and unchanged-output rejection. A present
zero-length object is tested as shape only. Local strict C89/UBSan
regressions: V1 2922/2922, V2 7059/7059, review 2842/2842,
archive 22122/22122. The modern CI workflow now also runs the V3
codec on GCC/Linux and MSVC/x86; existing native experiments
and legacy build remain unchanged. No private input or in-game test.

[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50132170767)
for code commit `580a54622f24f033b3a68f9f6648fbf583cc36a0`
passed both jobs: GCC/Linux 17757/17757 V3, 2922/2922 V1,
7059/7059 V2; MSVC/x86 17754/17754 V3, 2921/2921 V1,
7056/7056 V2. Both passed 2842/2842 review and 22122/22122
archive model checks. Existing native experiments also passed.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50132170800)
passed (not a native schema-3 test).


**Continuation:** [Native continuous schema-3 preparation](D1_ACTIVATION_PREPARE_V3.md)
captures the consulted resource set and exclusively persists the new receipt.
Native schema-3 recovery and activation remain separate work.
