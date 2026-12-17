# D1 Registered: operation-local file identity (read-only)

Refs #54, following the installation review in PR #187.

## Contract

The four-phase integrated review can now receive an explicit
DmsReadAccess (core/dms_read_access.h). With NULL access the existing
fopen/fclose behavior, C89 parser interfaces and editor paths are
unchanged. An access callback lends a stream at offset zero, clears
EOF/error and releases it when a parser is done. The mission reader,
loose/HOG level metadata and geometry, integrated PIG resource reader,
save structure, timing and independent edit-plan/output checks all
use that same access during a guarded review. No global access state
and no format-specific native file API in the portable core.

The native adapter in platform/dms_read_scope.c is separate:
Linux POSIX.1-2008 and modern MSVC/Win32 builds enable it for the
diagnostic only. Source and (for staged review) output are acquired
before any validation. All exact paths attempted by the operation
are cached. Originally the bound was eight entries (two saves, MSN,
loose RDL, mission HOG, base HOG, PIG, one reserve). The
[recovery pair diagnostic](D1_RECOVERY_VALIDATION.md) extends this
to ten entries for two independent mission contexts within one
installation (two saves, two MSN, two loose RDL, two mission HOG,
shared base HOG and shared PIG). A miss is cached only for ENOENT.
Other errors fail closed and must not be reinterpreted as a missing
higher-priority file. No eviction or implicit search.

For an acquired stream the adapter records a native identity and a
metadata snapshot. Distinct paths resolving to the same native file
are rejected conservatively (including hardlinks and dot aliases;
on Linux also symlinks). Exact source/staged path equality is rejected
before acquisition. If a parser requests a currently borrowed
stream, the scope holds; following a release, the same FILE pointer
is rewound. This binds the actual parsing operations to the opened
file objects instead of repeatedly opening their names. It does not
read entire HOGs/PIGs or introduce whole-file hashing.

At finish, before closing any handle, verify every held file
against its native handle and the currently named file. Also check
that initially missing paths are still absent. Mismatch, failed
metadata lookup, outstanding borrow or close error prevents a stable
result. The first recorded failure is preserved. A failed native
guard suppresses an otherwise incomplete review result in the CLI;
the C report exposes the underlying semantic review separately.

Platform-specific identity/metadata:

- Linux: device, inode; size, modification and change timestamps
  (seconds + nanoseconds), link count. Open read-only with O_NONBLOCK
  so an unexpected FIFO does not block; require regular file.
  stat at finish checks the path, fstat checks the retained object.
  In-place writes are **not excluded**. Metadata comparison is an
  observed stability check, not cryptographic content equality,
  atomic multi-file snapshot or comprehensive detection of transient
  changes (especially coarse timestamps or unusual filesystems).
- Win32: volume serial and file index, file size, creation and last
  write time, link count. Require a disk file, not a directory, and
  nonzero file index. CreateFileA with GENERIC_READ, FILE_SHARE_READ
  denies normal conflicting writer/delete opens for the held file.
  Wrap the handle as a C binary read stream. Reopen paths for native
  identity/metadata verification only, not for parser reads. Scope
  limits reflect documented share semantics, not a security boundary:
  filesystem-specific file IDs, remote filesystems, mapped I/O and
  transient namespace changes are not comprehensively certified.
  ANSI paths follow the existing diagnostic conventions.
- DOS/Win16 and historical Watcom builds retain the default portable
  access; the native adapter is not built there. They do not receive
  an implicit identity guarantee from this change.

There is no lease extending past finish. In particular, no guarantee
covers the time between review and a future activation, missing path
creation between observations, or historical identity of installation
bytes. Every accepted semantic review still returns INCOMPLETE and
pending=3. No editor write gate is changed, and no original-game load
or save round-trip has yet taken place.

## Reproduction

GCC 14.2.0, Linux, C89/UBSan, Python 3; from modern directory:

    B=/tmp/dms-d1-scope
    mkdir -p "$B"
    gcc -std=c89 -pedantic -Wall -Wextra -Werror \
      -fsanitize=undefined -fno-sanitize-recover=undefined \
      -DDMS_NATIVE_READ_SCOPE core/dms_d1_structure.c core/dms_d1_ai.c \
      core/dms_d1_object.c core/dms_d1_pig.c core/dms_d1_resources.c \
      core/dms_level.c core/dms_d1_geometry.c core/dms_d1_vertices.c \
      core/dms_d1_normal.c core/dms_d1_side.c core/dms_d1_point.c \
      core/dms_d1_position_policy.c core/dms_d1_edit_integrity.c \
      core/dms_d1_validation.c core/dms_d1_effect_timing.c \
      core/dms_mission.c core/dms_d1_installation.c \
      platform/dms_read_scope.c tests/test_read_scope.c tests/test_d1_structure.c \
      -o "$B/structure"
    (cd "$B" && ./structure --scope-self-test && ./structure)
    python3 tools/verify_d1_guarded_review.py "$B/structure"
    # Optional: append --archive PRIVATE_ARCHIVE (libarchive, local data only).

The MSVC build script enables DMS_NATIVE_READ_SCOPE for the
structure test executable, and runs --scope-self-test; Windows CI
runs the same Python synthetic comparison. Old Watcom paths still
compile the portable API without the native adapter.

New CLI flags --guarded-review-installation and
--guarded-review-installation-plan take the same arguments as their
previous review counterparts (see D1_INSTALLATION_REVIEW.md).
An extra first line reports scope status and counts of data stream
opens, cached absent paths and successful reuse. Scope enum:
0 unchecked, 1 stable-observed, 2 argument, 3 IO, 4 alias,
5 changed, 6 capacity, 7 busy. Only scope=1 with semantic
review=1 returns exit code 3 (incomplete); all other diagnostic
outcomes are held. Scope counters exclude Win32 final metadata
verification handles.

## Results

Local Linux: 47 native scope checks, 332 structure checks,
109 orchestration and 152 mission checks, zero failures. Dot/hardlink/symlink
alias rejection, overlapping borrow, creation of a previously absent
path, pathname substitution while continuing to read the original
object, in-place size change and same-length overwrite were covered.
Windows-specific denial of ordinary rename/write/delete and
pre-existing writer acquisition is covered by its CI self-test.
Prior 20 installation scenarios, 31 integrated groups and
696 PIG-summary/25 snapshot/3 geometry-policy differential
comparisons passed.

Synthetic review: 33 identical decisions/reports (including
identical-path hold), 32 stable-observed reviews, 121 data stream
opens, 32 absent paths recorded, 249 reuses; extra two physical
source/output aliases rejected before candidate validation. The
three custom mission paths (base fallback, alternate HOG, loose
RDL) assert exact counts of pinned dependencies.

Optional anonymized private reference: 195 installation/source
combinations from 13 directories and 15 unique saves; 56 accepted
source combinations (13 unique saves), 139 source holds.
All 448 plan reviews and 448 actual copy reviews match the previous
result (56 no-op, 392 edited, still INCOMPLETE).
The same 224 plan holds, 336 actual output holds, 56 byte-perfect
semantic holds, 56 identical path holds and 56 missing-context
holds were reproduced. In total 1,680 matched reports/decisions,
of which 1,624 scopes were stable-observed; 6,048 data stream
opens, 1,674 recorded missing paths, 11,758 successful reuses.
Counts are across independent review calls, not unique files or
measurements of speed or total operating-system handles. Neither
inputs nor archive were changed. Only aggregate results published.

See the research figure in ../research/figures/d1-read-scope.svg.
Windows CI is separate from local GCC results.
