# D1 logical-delta classification: verifier and reproduction

Companion to the [tool guide](README.md) for merged
[PR #368](https://github.com/ixylon88/DescentMaster-Revival/pull/368).
The authoritative inputs and output are the
[logical contract](../../docs/file-formats/D1_LOGICAL_DIFF_CONTRACT.md),
[reviewed TSV](../../docs/file-formats/D1_LOGICAL_DIFF_CLASSIFICATION.tsv),
[generated Markdown](../../docs/file-formats/D1_LOGICAL_DIFF_CLASSIFICATION.md)
and [evidence manifest](../../docs/file-formats/D1_LOGICAL_DIFF_EVIDENCE.json).

## Commands

From the repository root using Python 3 (tested with Python 3.12.16;
standard library only):

```sh
python3 modern/tools/verify_d1_logical_diff_classification.py --self-test
# Optional: verify the independent native source checkout, at the revision
# specified in the evidence manifest. Supply an authorized local path.
python3 modern/tools/verify_d1_logical_diff_classification.py --win64 /path/to/Win64-checkout --self-test
# After a reviewed TSV change, regenerate the Markdown view.
python3 modern/tools/verify_d1_logical_diff_classification.py --render
```

The optional checkout is a separate input, not a requirement for the
catalog-only check. A mismatch against the pinned input is a failure;
do not silently change the expected manifest. No reference game
archives are needed for these structural checks.

## Expected and observed results

On the merged PR #368 baseline, the full check with the optional native
checkout was rerun successfully:

- All 86 group IDs and their previous policies are covered.
- All nine primary classes and 15 witness families are covered.
- 13 research inputs and 28 native source/document pins match.
- Generated Markdown matches the reviewed TSV.
- All 324 (18 × 18) abstract typed scalar-overlay combinations roundtrip.
- Nine unit tests pass: seven catalog-negative controls and two typed
  scalar controls (including invalid/conflicting updates).

The scalar checks distinguish unchanged omission, zero, false and
explicit no-target; they do not establish native field completeness.
These are catalog checks and a deliberately limited abstract overlay
model, **not** tests of a native disk codec, a game run, a wire schema,
an editor write operation or a DOS patch.

The [research figure](../../docs/research/figures/d1-logical-diff-classes.svg)
was already rendered and inspected in PR #368. It can be rendered again
using Inkscape:

```sh
inkscape docs/research/figures/d1-logical-diff-classes.svg --export-filename=/tmp/d1-logical-diff-classes.png
```

See the [research addendum](../../docs/research/appendices/D1_LOGICAL_DIFF_CLASSIFICATION.md)
for the interpretation and next acceptance gate.
