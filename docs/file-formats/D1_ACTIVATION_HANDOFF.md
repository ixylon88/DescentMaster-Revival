# Retained-scope handoff and read-only recovery interpretation (PR #199)

This experiment follows [D1_ACTIVATION_SEQUENCE.md](D1_ACTIVATION_SEQUENCE.md)
and [D1_GUARDED_STAGE_PREPARATION.md](D1_GUARDED_STAGE_PREPARATION.md).
No changes to the actual game's save files, the normal guarded diagnostic,
existing editor write paths or the authorization gate are made.

## Explicit rotation-capable acquisition

The existing ordinary scope is unchanged in intent: read-only resource
streams, and an exclusive newly created temporary stage. The experimental
internal Win32 constructor selects exactly one original path. Its first
data handle is opened with GENERIC_READ | DELETE and sharing zero,
not opened later with additional rights. The single new stage uses
GENERIC_READ | GENERIC_WRITE | DELETE and sharing zero from creation.
Ordinary resources still use GENERIC_READ and FILE_SHARE_READ.
The original is opened with FILE_FLAG_OPEN_REPARSE_POINT; a reparse file
or a file with more than one link is held. Rotation-path observations
also reject reparse files and link counts other than one. This does not
yet pin every ancestor directory or rule out all namespace attacks.
POSIX returns unsupported instead of approximating the Windows
exclusive/DELETE contract. No new Windows API dependency is linked into
a legacy editor.

The experimental handoff requires an idle, stable scope, an explicitly
designated original stream and the one sealed stage. It returns the
**same two FILE pointers** borrowed during verification; only the scope
owns them. There is no second data open or gap to gain DELETE rights.
The cache is frozen: any subsequent parser borrow is a sticky hold.
The native caller may obtain the underlying HANDLE of each stream
with _get_osfhandle(_fileno(stream)) but must not close it separately.
Ordinary scope creation cannot use this handoff. Unsealed, busy and
changed scopes cannot hand off.

At terminal finish the caller states the observed final names of the
two moved objects (including backup/temporary names after a collision).
These two names are checked against the **original stored identities**
and content metadata; the other entries and cached absences retain
their original bindings. This is a terminal check, not a parser cache
rebind. Uncertain final names cause a sticky hold; no automatic
cleanup or rollback is performed by the scope. The handle-bound
rotation result remains separate: a stable observed terminal scope
with original at backup and stage at temporary is compatible with
RECOVERY_REQUIRED and never means a published save. A caller using the
ordinary finish after moves still receives a changed-binding hold.

The second native CI run reached the actual scoped rotation; 120/121
native checks passed, with a terminal metadata check held. A known
Windows behavior is file-name tunneling after name reuse: see
[Microsoft FltGetTunneledName](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/fltkernel/nf-fltkernel-fltgettunneledname)
and the [MS-FSA rename semantics](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-fsa/87f86c9b-6c2a-4803-84b7-131a74a434fa).
The next probe deliberately gives the original a distinct creation
timestamp and measures both objects through their held handles before
and after rotation. Only at terminal observation of a *moved* object
may the creation timestamp differ from its initial value: the live
and named creation timestamps must agree, and original file ID,
volume, size, link count and original last-write checks still apply
(the prior sealed-stage last-write exception remains unchanged).
A bitmask reports observed creation-time changes, rather than
silently rebasing the cache. Unmoved objects, ordinary resources
and all pre-handoff checks keep the strict earlier predicate.
This does not authorize a move or prove complete filesystem
metadata preservation. The result remains part of the separate
native CI observation.

The modern Win32 capability probe now includes separate isolated
one-byte fixtures using this actual scope, retained resources and
cached absence. It obtains the native move operands from the exact
streams independently read by the test. It exercises ordinary
activation, an occupied slot, rollback, post-handoff parser refusal,
unsealed stage refusal, and changed absent dependency. Production
must still arrange all validations, directory pinning, rechecks
before each namespace move and the recovery receipt. The current
test uses the absolute-target form demonstrated in PR #198, not a
kernel-relative target or a proof of real installation ancestry.
Neither the prototype sequence nor scope handoff constitutes semantic
or historical identity authorization.

## Restart: interpretation, not repair

A process may terminate at any point; open handles are then gone.
A future persistent intent record (created exclusively and flushed
before the first move) must identify the three exact names, the
original and stage object identities, independent content verification,
the installation/directory context and operation type. On restart,
fresh held observations must establish the identity AND expected
content of each candidate; a missing or unreadable record, recycled
file-ID ambiguity, mismatching content or inaccessible candidate
cannot be resolved from filenames, timestamps or a receipt phase
alone. A receipt is local to the operation; no private data published.
The record format, durable creation/retention, content fingerprinting
and restart-time native acquisition/application are **not implemented**.
Flush of a file alone is not a guarantee of directory durability.

The new pure C89 classifier needs a verified receipt flag and three
observations (absent, original, stage, other, unknown). It computes
only an interpretation; no filesystem access or proposed automatic
move takes place.

| Slot | Fresh backup | Temporary | Interpretation |
|---|---|---|---|
| O | absent | S | Original at slot (before rotation or after rollback) |
| absent | O | S | Original at backup, slot absent |
| S | O | absent | Stage at slot, original at backup |
| X | O | S | Foreign slot preserved; recovery required |

No verified receipt: unverified. Any unknown observation: unresolved.
Every other shape: inconsistent. All are read-only results, even
the normal shapes: no automatic completion, rollback, deletion or
overwrite. On restart, explicit recovery selection and fresh
validation must precede any supported action. A crash after activation
but before a completion record can still produce the third shape;
the phase marker is not used as proof. A crash during preparation may
leave a partial stage; it cannot be labelled S unless independently
verified. A missing or occupied slot, a missing object, duplicate IDs
and other combinations require conservative inspection.

![Handoff and post-crash classification](../research/figures/d1-activation-handoff.svg)

## Reproduction

Local GCC 14.2.0 strict C89 with UBSan: 966 checks passed (715 previous
rotation model checks, 250 combinations of two receipt states and
five observations per name, one out-of-range observation). The native
POSIX scope and structure tests passed 91/91 and 332/332 respectively.
33 guarded differential cases, eight synthetic stages plus one
quarantined semantic hold and five synthetic load-test preparation
cases passed. No private run or original-game execution was performed.

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all modern/platform/dms_activation_sequence.c \
  modern/tests/test_activation_sequence.c -o /tmp/dms-activation-tests
/tmp/dms-activation-tests
```

The scope and guarded diagnostics use the existing build and test
commands in D1_READ_SCOPE.md and D1_GUARDED_STAGE_PREPARATION.md.
The Win32 capability probe is built and run by
[modern-win32.yml](../../.github/workflows/modern-win32.yml) with the
same native scope and core dependencies as the structure diagnostic.
It imports the Vista+ native API only in the separate test binary.
Native Windows execution is a separate CI result. The first full-core
probe build on MSVC x86 stopped on an existing signed/unsigned warning
(C4018) in dms_d1_vertices_init, now promoted by /WX. With count already
bounded by 3600 and end >= start, both factors in the size check are
explicitly signed long; the product is at most 43200, so no semantic
change or overflow is introduced. The dedicated vertex reader passed 26/26
local checks and the scope and structure checks passed again. The subsequent CI run tests the
actual probe.

**Observed third CI run:** MSVC x86 passed 74/74 native scope checks,
966/966 sequence/recovery model checks and 133/133 native activation
capability checks. The measured terminal masks for success, foreign-slot
collision and rollback were respectively 2, 0 and 0; all three final
binding observations were stable, with three data acquisitions, one
cached absence and one stage reuse each. The successful rename
therefore recorded a changed stage creation time while the original
object identity, size and links and the held one-byte contents were
preserved. This is consistent with the documented tunneling behavior;
the timestamp change is directly observed, not a claim about every
filesystem. The collision result still required recovery despite its
stable scope observation.
[CI execution](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49939548273).

The next increment must establish persistent receipt creation and
fresh-handle read-back, including process termination between moves.
Production path/ancestor binding, legacy capability restrictions,
in-game behavior and the final full semantic/identity gate remain
open. No write permission is granted.
