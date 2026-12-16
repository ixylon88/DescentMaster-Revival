# D1 activation: handle-bound, no-clobber rotation experiment (PR #198)

This is an experiment for issue #54, not a write gate. It applies to
the future D1 guarded path, not an assertion about current D2/legacy
persistence. The current editor and its existing save-copy code are
unchanged. No real saves are modified by the new tests.

## A running game

There are at least three distinct cases:

- An open game that is not accessing the save file need not hold a file
  handle. Access can be permitted at the filesystem level.
- A concurrent read/write/delete/rename can conflict with the editor.
  Never override a sharing violation, force a competing writer out,
  or continue after observed source or dependency identity changes.
- The game can retain an earlier snapshot in its own RAM after closing
  the file. A later in-game save can overwrite a successful edit.
  File guards cannot synchronize that private state or prevent future
  saves after the editor releases its handles. Recommend closing the
  game first; process detection alone is not proof of safe access.

## Why ReplaceFileA alone does not close the gap

The existing `modern/win32/dms_save_copy.c` has an NTFS path that
creates a verified independent backup and calls ReplaceFileA with
pathname arguments, and a legacy MoveFileA/rollback path. Previously
documented name substitution limits still apply. A shared-delete
guard enables pathname rotation but also allows competing renames.
Dropping the exclusive scope from PR #197 before reopening the stage
as a renamable object would likewise create a new identity gap.
Neither path is a conditional replace-if-file-ID-matches operation.

On Vista+ the experiment investigates
[SetFileInformationByHandle](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-setfileinformationbyhandle)
with [FILE_RENAME_INFO](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_rename_info),
FileRenameInfo and ReplaceIfExists=FALSE. Request DELETE access at
acquisition, not after completing validation; the initial capability probe tested a held directory
handle as RootDirectory and a relative single-component destination.
See also the documented
[rename rules](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/ntifs/ns-ntifs-_file_rename_information).
**Observed CI result:** on windows-2022/MSVC x86, the initial
RootDirectory-relative call failed with ERROR_INVALID_PARAMETER (87).
The probe did not rotate the original. The revised test isolates that
capability in its own fixture, then separately tests handle-based source
rename with an absolute destination and RootDirectory=NULL in fresh
fixtures. The directory handle is retained and identity checked at the
path; this is not equivalent to a kernel-relative target binding or
proof of race-free ancestor resolution. No fallback within a failed
operation is permitted. See the [initial CI run](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49935814331).
The native test exercises observed capabilities, not assurances about
all Windows filesystems or versions.

## Sequence and invariants

The portable C89 sequence consumes callbacks for identity observation
and rename-by-held-object, without replacing an existing name. No
callback closes, deletes or reopens an object by name to perform a move.
It assumes the caller has independently established distinct held
objects and validated bytes, a pinned same-volume directory, and
write/delete exclusion; these are **preconditions**, not implemented
by the sequence itself. It cannot authorize any edit. Source/resource
retention and full semantic/identity integration are future work.

| Step | Slot | Fresh backup | Temporary stage |
|---|---|---|---|
| Before | O | absent | S |
| Rename O by handle (no replace) | absent | O | S |
| Rename S by handle (no replace) | S | O | absent |
| Alternative: rollback O by handle if stage move failed, both identities known and target free | O | absent | S |
| Alternative: new unrelated slot X | X | O | S |

No successful move destroys an occupied destination. If `N(o)`
counts bindings of original or stage in the synthetic three-name
model, then `N(O)=N(S)=1` holds for all tested transitions; an
inserted foreign object is preserved too. The native probe also
compares the held file IDs and actual bytes. This is not an atomic
two-file replacement: there is a real interval in which the canonical
slot name is absent. Readers may see absence and a competing process
may create a new slot; no-replace activation and no-replace rollback
must both refuse to overwrite it. The original remains under the fresh
backup name. This backup is a **rename of the original object**, not
an independent duplicate on another medium. The interval is a
trade-off, not an assertion of better availability than ReplaceFileA.

On an ambiguous failure, identity observations decide whether even
a rollback may be attempted. If the stage move returned false but
the old and stage names no longer match their original bindings, do
not roll back. Otherwise a rollback may attempt only a no-replace
move of the held old object to the slot. If the slot is occupied,
or a post-move check fails, report recovery required; leave everything
for inspection. Do not auto-delete a name or blindly retry using
ReplaceFileA. The return values distinguish precheck hold, backup
hold, completed rotation, successful rollback and recovery needed.

Restore uses exactly the same rotation, with the selected historical
backup held separately, read and verified; the stage is a new copy
of that selection. Neither the old selection nor an existing fresh
backup name may be overwritten. The previous current slot becomes
a new backup. Production must stage and semantically validate both
the selected historical backup and the current slot, and compare the
actual stage with the selection. The synthetic probe uses one-byte
fixtures, not DGSS files, and exercises these namespace transitions.
Export to a new slot will need a corresponding no-replace publish
contract without rotating an existing target.

![No-clobber rotation and running game](../research/figures/d1-activation-no-clobber.svg)

## Reproduction and limitations

Local GCC 14.2.0, strict C89, UBSan:
715 checks (11 explicit assertions plus 704 combinations of four
injected fault/observation dimensions), zero failures. The combinations
include failures reported after a simulated successful move, failed
identity observations, competing creation during activation or rollback,
and ordinary refusal. The prior 86 read-scope and 332 structure checks
and synthetic guarded stage/review regressions were also rerun.

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all modern/platform/dms_activation_sequence.c \
  modern/tests/test_activation_sequence.c -o /tmp/dms-activation-tests
/tmp/dms-activation-tests
```

From an x86 Visual Studio Developer Command Prompt on modern Windows
(the probe needs Vista+ APIs and is not part of the retro application):

```bat
cl /nologo /W4 /WX /TC /MT /D_CRT_SECURE_NO_WARNINGS modern/platform/dms_activation_sequence.c modern/tests/test_activation_win32.c /Fe:dms-activation-win32-tests.exe
dms-activation-win32-tests.exe
```

The native probe creates unique, disposable directories with fixed
synthetic filenames; it accepts no file arguments. It separately measures relative target support and tests absolute-target
handle moves, read-back of both held objects, rejection of
a competing writer and delete, save and restore, occupied backup,
new slot during activation or rollback, and injected reported failure
after an actual rename. The new Vista+ API import is confined to the test executable; it is
not linked into any application. CI runs the portable model and
separate modern native probe. Local execution was Linux; the native
result is a separate CI result.

**Observed follow-up CI (windows-2022, MSVC x86):** the portable
model passed 715/715 checks and the native probe passed 36/36 checks.
RootDirectory-relative refusal was reproduced (87); the independent
absolute-target rotation, restore and rollback cases passed.
Four occupied-target moves reported ERROR_ALREADY_EXISTS (183).
Both the original and stage bytes remained accessible through the
held handles; all test data were synthetic. See
[follow-up CI run](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49936236085).
This establishes the absolute-target capability on that runner, not
a relative-target or production namespace guarantee.

No guarantees yet for parent paths/reparse races in a real installation,
mapped writes, alternate filesystems, legacy Win9x/NT4/2000/XP, unexpected
termination between moves, metadata/ACL semantics, power-loss/directory
durability or persistent recovery records. Observed identity checks
are not a historical installation proof. The gate remains closed;
the next increment must bind this capability to the same original
and stage acquisition handles from preparation, define recovery
records and check production support before enabling any real write.
