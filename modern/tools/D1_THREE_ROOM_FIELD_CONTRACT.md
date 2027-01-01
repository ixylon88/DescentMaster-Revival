# Three-room logical field contract: reproduction guide

Companion to the [tool guide](README.md) and
[research addendum](../../docs/research/appendices/D1_THREE_ROOM_FIELD_CONTRACT.md).

Inputs: the [field clauses](../../docs/file-formats/D1_THREE_ROOM_FIELDS.tsv),
[contract](../../docs/file-formats/D1_THREE_ROOM_FIELD_CONTRACT.md),
[source evidence](../../docs/file-formats/D1_THREE_ROOM_EVIDENCE.json)
and merged 86-group classification. From repository root, using
Python 3 (tested 3.12.16, standard library only):

```sh
python3 modern/tools/verify_d1_three_room_fields.py --self-test
python3 modern/tools/verify_d1_three_room_fields.py --win64 /path/to/pinned-Win64 --self-test
```

The optional separate source checkout must match the reviewed manifest.
The verifier checks Git-blob IDs of research and code/test files. It
does not fetch data, require private reference archives, or repin a
mismatched source silently. The field table is the reviewed source of
truth; the separate expected member inventory is a review cross-check,
not a C++ parser. The table covers both permitted and excluded
responsibilities across all 86 groups.

Observed local output with the matching native source checkout:

```text
THREE ROOM FIELD CONTRACT PASS: 150 clauses, 257 named members, 31 records, 86 group dispositions, 4 research pins; native pins: 43
Structural catalog and abstract subset only; no native disk run or engine test.
```

14 unit tests passed (six catalog-negative controls and eight small
independent abstract logical controls). Pool order, clock residue,
typed replacement, target identity, draw projection and pickup
tombstone probes use abstract values, not captured native records.
Several tests inject multiple invalid states. No new native
continuation executable, disk codec, editor write path or planned
pickup profile P was executed. Win64 issue #307 is a static native
omission audit, not a runtime test result.

Render the explanatory figure:

```sh
inkscape docs/research/figures/d1-three-room-field-contract.svg --export-filename=/tmp/d1-three-room-field-contract.png
```
