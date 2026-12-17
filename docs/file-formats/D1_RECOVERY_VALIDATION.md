# D1 Recovery: separate read-only validation of both DGSS candidates

Part of #54, following [PR #202's receipt archival](D1_RECOVERY_ARCHIVE.md).
The previous process-abort/recovery probes proved namespace choreography
on synthetic one-byte objects. A valid 320-byte receipt and matching
identity/length/SHA-256 tuples establish observed object association,
not the validity of a DGSS file.

## Scope of this increment

The diagnostic accepts two **distinct** existing files, designated
original O and staged S, one explicitly selected game directory and
the intended operation (Save or Restore). These roles are inputs to
the diagnostic, not roles established through a receipt. No file is
written, created, renamed or removed by the C diagnostic.

1. Acquire both read streams before interpreting either. Identical
   path strings, aliases, missing saves and native I/O errors hold.
2. Resolve the mission, level and resource paths independently from
   O and S, always within the same selected installation. Reuse the
   existing [installation-bound integrated validator](D1_REGISTERED_VALIDATION.md)
   (DGSS structure, active resource references, spatial checks and
   timing), including its underlying individual reports. Do not
   infer validity from the other candidate or from the receipt hash.
3. Compare the resolved contexts when both could be resolved. Save
   calls the existing context equality predicate: mission, level,
   between-level state, selected paths/entries, resolution route and
   level metadata counts must match. Restore stages a copy of a
   historical backup; that can legitimately refer to another level
   or mission in the same selected game directory. Both candidates
   must still pass their own respective checks.
4. Recheck all observed bindings (including cached absences) before
   closing the scope. A native scope hold invalidates even an otherwise
   incomplete pair result; raw candidate reports remain diagnostic.

![Separate candidate validation within one native scope](../research/figures/d1-recovery-pair.svg)

Let \(C(O)\), \(C(S)\) mean that each integrated validator returns
INCOMPLETE, \(R\) that the resolved contexts match, and \(B\) that
the final read-scope observation is stable. The only incompletely
reviewed outcome is

\[
B \land C(O) \land C(S) \land (\operatorname{Restore}\lor R).
\]

Neither \(C\) nor \(B\) is a proof of full validation; both candidate
reports retain pending bits 1 (historical identity) and 2 (remaining
semantics), i.e. pending=3 each.

## Distinct contexts and bounded acquisition

The existing DmsReadAccess callback interface, mission/HOG priority,
and integrated candidate check are reused. No second parser and no
whole-archive read in the C validator. Exact path reuse borrows the
same open FILE stream at offset zero. Different spellings of one native
object hold rather than being interpreted as two distinct files.
On Win32 ordinary competing writers and deleters are denied by read
sharing; POSIX only observes stability. The guard is not a
directory-anchoring or arbitrary-filesystem guarantee.

A Restore pair can have two distinct MSN descriptors, two loose-level
leaves (which may be absent) and two mission HOGs, besides the two
save objects and the shared base HOG and PIG. The native cache is now
bounded by \(2+2+2+2+1+1=10\) entries rather than eight.
There is no eviction or new fallback on access failure. The two
synthetic distinct-mission candidates exercise exactly eight held
streams plus two cached absences; the eleventh binding is refused.

## Diagnostic statuses

`--guarded-recovery-pair save|restore ORIGINAL STAGED GAME_DIR`

| Pair status | Meaning |
|---:|---|
| 0 | UNCHECKED: acquisition/scope held; reason in separate scope status |
| 1 | INCOMPLETE: current candidate checks and stable-observed scope, not a gate |
| 2 | ARGUMENT (core pair API) |
| 3 | CANDIDATE_HELD: one or both current candidates failed or held |
| 4 | CONTEXT_HELD: both current checks passed, but Save contexts differ |

Exit 3 indicates INCOMPLETE, exit 1 a hold, exit 2 an unknown operation
argument. The diagnostic prints separate original/staged candidate
status, pending bits, resolution, checked, structure, spatial and
section diagnostics. The current scope status codes are documented
in [D1_READ_SCOPE.md](D1_READ_SCOPE.md).

## Important separation from receipt-confirmation and moves

The existing [recovery review](D1_RECOVERY_REVIEW.md) and
[archive confirmation](D1_RECOVERY_ARCHIVE.md) remain unchanged.
In particular this diagnostic **never** produces
DMS_ARCHIVE_VALIDATED, and no file receives DELETE access from it.
The following integration is still necessary:

- Derive operation and roles from a valid freshly observed receipt,
  and bind the actual validation streams to its recorded identity,
  size and SHA-256 (not a separate reopened path).
- Hold receipt, game data, both actual save objects, namespace and
  required absence evidence continuously across the fresh validation
  and possible native no-replace action. A finished scope owns no
  remaining lease. Revalidate after explicit confirmation.
- Resolve pending historical identity and remaining semantic
  prerequisites, and independently establish prior edit or Restore
  intent/integrity. The current receipt records content fingerprints,
  not a verifiable edit plan or the original historical backup's
  independent relationship to the stage. Even identical current
  candidate results cannot retroactively establish these facts.
- Separate process-abort recovery from filesystem/storage durability
  under power loss; no production UI, authorization or legacy
  runtime compatibility is claimed.

A pair of distinct valid-looking files from an arbitrary directory
does not establish a transaction. The prototype only exercises the
semantic and resource component with a real file pair.

## Reproduction

From the checkout root, use GCC 14.2.0 (strict ANSI C89 and UBSan).
The same source list is compiled by the Linux CI workflow and by
the MSVC x86 diagnostic build:

```sh
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    modern/core/dms_d1_structure.c modern/core/dms_d1_ai.c modern/core/dms_d1_object.c modern/core/dms_d1_pig.c \
    modern/core/dms_d1_resources.c modern/core/dms_level.c modern/core/dms_d1_geometry.c \
    modern/core/dms_d1_vertices.c modern/core/dms_d1_normal.c modern/core/dms_d1_side.c modern/core/dms_d1_point.c \
    modern/core/dms_d1_position_policy.c modern/core/dms_d1_edit_integrity.c \
    modern/core/dms_d1_validation.c modern/core/dms_d1_effect_timing.c modern/core/dms_mission.c \
    modern/core/dms_d1_installation.c modern/platform/dms_read_scope.c modern/tests/test_read_scope.c \
    -DDMS_NATIVE_READ_SCOPE modern/tests/test_d1_structure.c -o /tmp/dms-d1-structure-tests
/tmp/dms-d1-structure-tests
/tmp/dms-d1-structure-tests --scope-self-test
python3 modern/tools/verify_d1_guarded_review.py /tmp/dms-d1-structure-tests
python3 modern/tools/verify_d1_stage_preparation.py /tmp/dms-d1-structure-tests
python3 modern/tools/verify_d1_recovery_pair.py /tmp/dms-d1-structure-tests
```

Python 3.12.16; no private files required for synthetic tests.
The optional private archive check uses the existing libarchive 3.7.4
7z reader, exact-layout save deduplication and separate installation
grouping from `verify_d1_installation.py`; no union of resources across
directories. Input archive path is supplied separately, and working
copies are built in isolated temporary directories and compared
against the input. The archive itself is verified unchanged by a
private pre/post SHA-256 comparison. Public results are aggregate-only.

```sh
python3 modern/tools/verify_d1_recovery_pair.py /tmp/dms-d1-structure-tests \
    --archive /path/to/private-reference.7z
```

The test employs the existing synthetic fixture builders and private
fixed-length edit generator. It compares the pair reports against
separate single-candidate diagnostics (same parser, not an independent
semantic oracle), including their resolution, pending, checked,
structure/section and spatial outcomes. Private stage truncations and
lives edits apply only to disposable copies; no game is started.

Executed locally: 332/332 structure and 106/106 scope checks
(15 new capacity checks), 33/33 previous guarded differential
decisions and all previous synthetic stage-preparation checks passed.
The new synthetic matrix contains 27 pair observations: six
INCOMPLETE, 21 held, 46 single-candidate component comparisons,
plus one invalid operation rejection. Includes same-byte distinct
files, edited copies, different-level and two distinct named
missions, both directions of malformed candidates, truncated and
extended saves, between-level data, invalid player weapon row,
absent/corrupt resources and forbidden alias/missing-path cases.

Private aggregate (13 candidate installation directories, 15 unique
exact-layout DGSS saves; 195 original/no-op pair combinations):
139 holds and 56 INCOMPLETE pairs encompassing 13 unique saves.
All 56 disposable lives-edit pairs remained INCOMPLETE; all 56
truncated stages held. Five independently accepted pairs of
actual different-context snapshots held as Save and remained
INCOMPLETE as Restore. No historical installation provenance is
inferred. No original-game runtime test, full receipt-to-DGSS
binding, or active recovery move was performed.

Executed CI for code commit `c4338c9885d5606889fb3dfcc3cfc35fd1e20ea6`:
[GCC/Linux and MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50015213507)
both passed 332/332 structure checks, the 27 synthetic pair
observations and 46 component comparisons, and all prior guarded
reviews and stage-preparation cases. Native scope checks:
Linux 106/106, Windows 89/89 (platform-specific cases differ,
both added the 15 capacity checks). Win32 activation capability
remained 401/401, archive model 16034/16034.
The [Open Watcom legacy build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50015213511)
also passed; it does not run the modern pair probe. No private
data was used in CI.

Sources: [installation pair implementation](../../modern/core/dms_d1_installation.c),
[native scope](../../modern/platform/dms_read_scope.c),
[scope regression tests](../../modern/tests/test_read_scope.c),
[reproduction driver](../../modern/tools/verify_d1_recovery_pair.py),
[Linux/MSVC CI](../../.github/workflows/modern-win32.yml).
