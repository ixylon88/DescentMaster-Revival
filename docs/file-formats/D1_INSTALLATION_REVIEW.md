# D1 Registered: installation-bound staged edit review

Refs #54. This read-only research route joins the existing independent
edit-integrity verifier with the installation-bound integrated candidate
from the preceding research steps. It does not generate or write a
save, replace a source, or change the editor write gate.

## Sequence and API

The APIs in dms_d1_installation.h are
dms_d1_review_installation_plan and dms_d1_review_installation_staged.
They use the same internal review sequence as the existing explicit-path
review APIs; the candidate callback is the only route-dependent part.
Plan-only review stops after phase 2.

1. Independently resolve the original save's mission and level inside
   the selected installation directory, then run the integrated
   structure, resource, spatial and effect-timing checks.
2. Independently derive the intended byte changes from raw player-field
   intent; compare the supplied ordered plan, including old values,
   with that derivation. No edits outside the supported field groups.
3. For staged review, compare the entire actual staged file against
   the original plus the independently expected changes, requiring
   identical length.
4. Resolve the actual staged candidate again. Require the same saved
   mission/level target, alternate HOG, level source/asset, vertex and
   segment counts, selected level path and selected PIG path. Then run
   the integrated candidate on the actual staged file.

Any failed phase stops the sequence. The nested DmsD1ReviewReport
keeps the per-phase statuses; the installation report additionally
exposes source/staged resolution reports, candidate-checked flags and
the context comparison (0 unchecked, 1 matching, 2 mismatched).
A visited candidate always retains pending=3. INCOMPLETE is not
authorization to write nor a claim of playability.

Matching path strings and metadata do not prove that file contents
did not change between opens, or that differently spelled source and
staged paths identify distinct physical files. Identical path strings
are rejected; aliases, hard links, concurrent substitution and file
stability remain caller obligations. A current installation match
also cannot establish historical installation identity. The original
editor and explicit-path diagnostic behavior remain unchanged.

## Independent counterexample

The byte at 0x13E7 is the saved raw laser level (player offset 42).
An explicitly requested raw value 255 can be reproduced exactly in
a staged copy; the independent byte comparison accepts it, while
the integrated weapon check holds the candidate at
"player weapon physical row". Therefore exact fulfillment of the
raw edit intent is not sufficient for gameplay-level validation.
This test deliberately uses a disposable copy.

See the accompanying research figure in
../research/figures/d1-installation-review.svg.

## Reproduction

Build the structure and isolated orchestration tests as in
D1_INSTALLATION_ASSOCIATION.md and D1_INTEGRATED_RESOURCES.md.
The new review command accepts the source, staged copy and game
directory (omit staged for --review-installation-plan), followed by
16 raw fields in this order: group mask, lives, energy, shields,
primary, secondary, inventory, vulcan ammunition, five secondary
ammunition values, cloak, invulnerability, laser. Then zero or more
triples: absolute file offset, original byte, proposed byte.
The tool reports the results without writing any files.
Use the reproducible Python driver for preparation of disposable
copies, independent intent/patch derivation, and assertions.

    python3 modern/tools/verify_d1_installation_review.py /tmp/dms-d1-structure-tests
    # Optional: append --archive PRIVATE_ARCHIVE (private local data only).

The synthetic driver verifies eight plan reviews and eight reviewed
copies (one no-op, seven edits), four invalid plans, six invalid actual
outputs, one byte-perfect resource-invalid hold, identical path
rejection and missing-context hold. The orchestration tests separately
exercise five context drifts and staged resolution failure.

Strict C89/GCC with UBSan: 109 orchestration, 332 structure and 152
mission checks (zero failures). Previous 20 installation scenarios,
31 integrated groups, and differential 696 metadata, 25 snapshot
and 3 geometry/candidate checks passed again.

Optional anonymized private run: 13 directories, 15 distinct source
saves, 195 combinations; 139 source holds, 56 accepted source
combinations spanning 13 distinct saves. All 448 plan reviews and
448 actual reviewed copies came back incomplete (56 no-op, 392
edited). Additionally 224 invalid plans, 336 invalid actual outputs,
56 exact-but-resource-invalid copies, 56 identical-path cases and
56 missing-context cases were held. Source/asset bytes and the private
archive remained unchanged. These are combinations and test trials,
not 448 distinct saves or original-game tests. No private filenames,
archive checksums or contents are published. Windows CI is separate.

The remaining gates are stable and distinct file identity throughout
an actual operation, explicit residual semantic limits, and original
game tests of independent disposable copies. No editor integration yet.
