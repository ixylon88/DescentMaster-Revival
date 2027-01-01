# D1 three-room independent codec interoperability

Follow-up to [#374](D1_THREE_ROOM_RESEARCH_DISK.md) and
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).
The counterpart is [Win64 PR #311](https://github.com/ixylon88/Descent-Win64/pull/311), a separate Win64 C++ research tool, not a shared
library or port of the Python codec. The common interface is the
documented revision-1 grammar plus synthetic, explicitly registered
basis and named typed authority/test data.

## Separation

- Python independently creates/reads the original ZIP32/STORED
  canonical JSON files. The Win64 C++ tool independently parses central
  and local ZIP records, validates manifest hashes, parses typed JSON,
  applies logical replacements, computes differences and emits ZIP
  bytes using its own code. It uses platform SHA-256, not Python.
- The neutral test interchange holds two basis/authority sets, 83
  original archives and named positive/negative case files with
  expected intent and hashes. The Win64 tool does not depend on a
  DescentMaster checkout or script. Its writer is supplied neutral
  full authority fields; it does not independently capture a live
  flight. Both readers reconstruct absolute authority independently.
- C++ validates the restricted structural grammar and targeted
  fixture semantics (rule/entry, phase, shapes, bolt identities,
  pool and P tombstone/cue). It is not the complete native checkpoint
  domain validator. Python retains its independent field oracle and
  the native inverse/continuation gate. The production integration
  must validate a complete candidate before activation; no editor
  write or arbitrary-mine admission follows from this experiment.
- The two directions are exercised on actual persisted files:
  Python writer → C++ reader → authority comparison; C++ writer →
  Python reader → authority comparison. Exact output bytes are also
  compared, but equality alone is not the acceptance test.

## Executed result

Rules and original native inputs are unchanged (Win64
`9e5f9c170830d58f0566a850b975109b0a899019`, 121 files).
Merged #374 research pin
`e4106bdc10ab2989e9393c85655ccbdeffbf58b3`, eight research inputs.
The independent standalone C++ codec was tested with Linux g++ 14.2.0,
OpenSSL 3.5.10 and Python 3.12.16. It does not link native gameplay.
The external archive route links the unchanged pinned native harness
with g++ 14.2.0.

| Result | A | P | Total |
|---|---:|---:|---:|
| Python archives independently decoded by C++ | 41 | 42 | 83 |
| C++ archives independently decoded by Python | 41 | 42 | 83 |
| Byte-identical archive pairs | 41 | 42 | 83 |
| Complete typed authority fields per direction | 37671 | 38896 | 76567 |
| Previous invalid files rejected by both | 43 | 46 | 89 |
| New independent C++-side invalid files rejected by both | 15 | 16 | 31 |
| Legal but unequal alternatives from both sides | 3 | 3 | 6 |
| Incorrect external basis controls in C++ | 2 | 2 | 4 |
| Native restores/suffixes from C++ encoded disk input | 41 | 42 | 83 |
| Native full-state comparisons | 861 | 903 | 1764 |
| Independent native immediate/endpoint readbacks | 82 | 84 | 166 |

Identical canonical bytes are not simply the result of reading and
copying files: C++ encodes from the neutral typed authority, with
independent difference construction. The native runner's external-input
lane copies the C++ files without using the Python disk writer. It lets
the independent Python reader reconstruct them from the registered
basis, then invokes the actual fresh native inverse. The executed
input archives were produced during the earlier successful C++ tool
run; after strengthening fixed rule gates and adding three additional
mutations per profile, the final C++ build produced all 83
byte-identical files, explicitly compared to the executed native
inputs. All six original projection, authority and restored streams
also match #374 byte for byte. The inherited 29 native rejection and
six independent comparison controls pass, separately from archive tests.

The common malformed input corpus was generated from the actual
#374 controls (not guessed documentation examples). A separate
Win64-side mutation producer supplies further archives with correct
CRC/SHA where relevant: bad central attributes, forbidden extra bytes,
unknown collection leaf, width overflow, foreign owner/target, missing
bolt leaf, invalid shot frontier and draw count, incompatible registered
difficulty/wall state and shields, wrong tombstone. Both readers
reject these. Energy and pool order changes from the first corpus
and quiet warning timer changes from the second remain legal but
produce the exact different expected authority hash. Integrity does
not prove state equality or authenticity.

## Scope and next gate

No format change or additional compression was needed. No Windows
build, native Win64 live state capture/ZIP load menu, transactional
production C++ slot activation, C89 editor integration, new DOS
comparison or new historic DOS bug. Win64's reader/writer is a
standalone research tool and its full native gameplay validation/
construction remains open. Next qualify a Win64-owned native
candidate creation and disk transaction from the independently
decoded authority, then introduce the narrow read-only editor path.
The independent field oracle and the native first-consumer tests
remain required; never equate codec acceptance with write permission.

See the [reproduction guide](../../modern/tools/D1_THREE_ROOM_CODEC_INTEROP.md).
