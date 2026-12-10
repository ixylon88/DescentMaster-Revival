# Windows 2000 / XP NTFS replacement probe — research only

**Issue:** [#20](https://github.com/ixylon88/DescentMaster-Revival/issues/20)
**Status:** Eight rounds of synthetic NTFS research have now been
executed successfully on **real Windows 2000 SP4 + Update Rollup 1**
and **Windows XP SP3** (in addition to modern Windows CI). Latest
eighth-round results: **W2K 45/45 PASS; XP 44/44 PASS**. The one-check
difference is the existing read-only-original case: W2K succeeds,
XP returns error 5 and leaves original intact. These results apply
only to the tested local NTFS environments and synthetic file fixtures,
not crash durability, ACL inheritance or race-free production writes.

### Measured Windows 2000 / XP metadata behavior (third round)

The test assigns **distinct** metadata before calling ReplaceFileA:
original = creation 1999-01-01, modification 2000-01-01, attributes
HIDDEN|ARCHIVE (0x22); stage = creation 2002-01-01, modification
2001-01-01, attributes ARCHIVE (0x20). On **both** historical VMs:

| Property | Final canonical file | Probe backup (`*-backup.tmp`) |
| --- | --- | --- |
| Bytes | Exact staged replacement | Exact original |
| Creation time | **1999**, from original | **1999**, from original |
| Modification time | **2001**, from stage | **2000**, from original |
| Attributes | **0x22**, HIDDEN|ARCHIVE from original | **0x22**, from original |
| Staging filename | Removed on success | Not applicable |

Both systems reject a file locked without FILE_SHARE_DELETE (error 32).
For a READONLY source, **W2K succeeds**, producing canonical+backup
attributes **0x21** (READONLY|ARCHIVE); **XP rejects** with error 5,
retaining the original canonical name and attributes **0x01** and
leaving the new stage **0x20** untouched. This difference is observed,
not causally attributed to any particular service pack.

The editor's *existing* direct Save and Restore methods already reject
read-only canonical saves before staging or replacing them. Continue
that consistent policy under any future NTFS activation strategy.

**Unverified for production:** ACL/WRITE_DAC inheritance, alternate
data streams, concurrent readers, backup-name races, partial error
states 1175–1177, abrupt process termination and power-loss durability.
No replacement API is used by the production Save/Restore code yet.

## Purpose and safety boundary

The editor currently stages, flushes and byte-verifies a new file, then
renames the original to its unique UTC backup and renames the stage to the
canonical save name. The canonical name is briefly absent. The existing
writer remains unchanged in this experiment.

The standalone DmsReplaceProbe program tests two alternatives **only on
synthetic text files in its own unique scratch directory**:

- **ReplaceFileA** with a distinct backup filename (flags=0).
- **MoveFileExA with MOVEFILE_REPLACE_EXISTING**, after copying and
  verifying an independent backup.
- For comparison, the existing two-MoveFileA sequence.
- A locked original and a read-only original exercise failure behavior.

Both optional APIs are resolved by GetProcAddress from Kernel32.
The probe is **not linked into the production Save/Restore writer**.
The Windows 9x / NT4 editor binary is not modified.

## Safe behavior

**--probe** is read-only: displays OS version as reported by Windows,
drive type, filesystem and export availability.

**--run DIRECTORY** requires explicit invocation and a fixed local NTFS
drive-letter volume. It refuses UNC/network paths, FAT/FAT32 and other
unverified volume types. It creates a new
DmsNtfsProbe-PID-tick-number child directory. Test files use CREATE_NEW
and can never overwrite an existing filename. Results are saved in
RESULTS.txt inside the generated folder. Nothing is automatically deleted,
so failed replacement states remain available for inspection.

**Do not use real .SGx/.PLR or other user files.** Run in an ordinary
local directory, never on a junction/mounted-volume path or network share.
The probe cannot open a game save by name; filenames are hardcoded in
the new scratch directory.

## Windows 2000 / XP VM instructions

Use Windows 2000 SP4 and Windows XP SP3 (32-bit) on an NTFS disk.
In cmd.exe, create an independent scratch folder and use the matching
probe executable shipped beside the editor in the CI artifact.

Windows 2000:

    md C:\DmsReplaceSandbox
    DmsReplaceProbe_w2k.exe --probe C:\DmsReplaceSandbox
    DmsReplaceProbe_w2k.exe --run C:\DmsReplaceSandbox

Windows XP:

    md C:\DmsReplaceSandbox
    DmsReplaceProbe_xp.exe --probe C:\DmsReplaceSandbox
    DmsReplaceProbe_xp.exe --run C:\DmsReplaceSandbox

The probe also has a modern MSVC reference build
(DmsReplaceProbe_modern.exe); results from Windows Server 2022 CI
**are not evidence of Windows 2000 or XP compatibility**.

Save the console output if useful:

    DmsReplaceProbe_xp.exe --run C:\DmsReplaceSandbox > C:\DmsProbe-XP.txt 2>&1

Open RESULTS.txt under the unique DmsNtfsProbe-* folder after each test.
For each scenario it records immediate GetLastError, every file name's
existence and whether its contents match the exact old or new text.

## Fourth research round: backup collisions and recoverability

The fourth research round has now **also been tested on actual Windows
2000 SP4 (28/28 PASS) and Windows XP SP3 (27/27 PASS)**, as well as the
modern CI host. The one-check difference is the previously established
read-only replacement behavior. The findings below apply to the
historical systems as well as the modern CI host.

**Confirmed observations across both tested historical NTFS VMs:**

- Native `ReplaceFileA` with an **already occupied backup pathname**
  returned success and **overwrote the old synthetic backup sentinel on
  W2K and XP**, not merely on modern Windows.
  The immediately replaced original was saved, but the *older* backup
  content was lost. The test kept another separate original guard.
- Creating a backup first with `CopyFileA(source,backup,TRUE)`
  succeeded when the backup pathname was free and preserved exact old
  bytes through subsequent `ReplaceFileA(source,stage,NULL,0,...)`.
- When the backup name was occupied, `CopyFileA(...,TRUE)` returned
  Win32 error **80** and left the existing sentinel, source and stage
  unchanged. This is a candidate for a no-overwrite backup reservation,
  but must later be combined with flush/verification and concurrent-edit
  protection.
- A stage locked without DELETE sharing caused `ReplaceFileA` to
  fail with error **32**, preserving original and stage.
- The **synthetic** partial-state model verified that exact old bytes in
  an independent backup could be restored to an absent canonical name.
  It did **not** induce a real kernel 1177 result.

Both modern-host Open Watcom profiles and MSVC passed **27/27**
probe assertions; actual W2K reported **28/28** and XP **27/27**.
No production code or actual game save file is involved.

## Fifth research round: concurrent source protection

**Historical validation completed:** On Windows 2000 SP4 + Update Rollup 1,
the fifth-generation probe passed **34/34** checks; on Windows XP SP3
it passed **33/33**. The one-count difference is again the
read-only-original result, not a failing assertion.

On both tested historical NTFS systems the held READ guard
(`FILE_SHARE_READ | FILE_SHARE_DELETE`) denied a second
`GENERIC_WRITE` open with error **32**, while
`ReplaceFileA(slot, stage, NULL, ...)` still succeeded with
the same guard handle open and an independently verified
original backup. Deliberately changing one source byte after
backing it up was detected and the replacement was not attempted.

A read guard with `FILE_SHARE_DELETE` does **not** necessarily
prevent a different process renaming the entire file, however.
The sixth probe round below specifically examines that limitation.

The fifth round includes **two synthetic-only cases**:

- Open an original fixture for `GENERIC_READ` with
  `FILE_SHARE_READ | FILE_SHARE_DELETE`, and confirm that a second
  `GENERIC_WRITE` open is rejected. While the read guard is still open,
  create and verify an independent backup and attempt
  `ReplaceFileA(slot, stage, NULL, 0, ...)`. Some Windows implementations
  may refuse to replace a file while such a handle is open. **Both
  outcomes are accepted as observations**, provided the original
  backup remains exact and recoverable; inspect the API error.
- Deliberately change the original synthetic file **after** creating
  the independent backup and confirm the mismatch is detected. This
  demonstration must **refuse to attempt replacement**; it is not a
  concurrent process stress test and cannot prove elimination of
  time-of-check/time-of-use races.

The editor's productive Save/Restore logic remains unchanged. Do not
infer that `FILE_SHARE_DELETE` alone guarantees a lock-free,
crash-safe atomic replacement; only the actual historic OS tests and
subsequent production-specific verification can establish a safe policy.

## Sixth research round: guarded filename substitution — W2K and XP verified

**Historical validation completed (10 Dec 2026):** Windows 2000
SP4 + Update Rollup 1 passed **35/35** checks; Windows XP SP3 passed
**34/34**. Both systems allowed renaming the original while it was
held open with FILE_SHARE_READ | FILE_SHARE_DELETE. On XP, the guarded
original had file index `00010000:00004D3D` and the replacement
canonical name `00010000:00004D40`. On W2K, these indices were
`00010000:00007EDF` and `00010000:00007EE2`. The probe detected
the different identity, left the independent original backup intact,
and explicitly **aborted without calling ReplaceFileA**.

The isolated test opens a synthetic original by handle with
`FILE_SHARE_READ | FILE_SHARE_DELETE`, retaining its
`BY_HANDLE_FILE_INFORMATION` identity. Then it deliberately tries
to rename the original into an adjacent synthetic filename and
create a **different** file at the original path. Where that rename
is allowed, it checks that the new canonical path's NTFS volume/file
index differs from the still-held old handle, and explicitly
**does not call ReplaceFileA**.

This is a sequential simulation rather than an actual hostile racing
process, and a rejection of the rename is a legitimate observation
on a Windows version. The exact original stays in an independently
verified backup and in the renamed fixture when the rename succeeds.
The test uses no real game files or user-selected file names.

**This demonstrates the limit of the read guard on both historical
systems:** it blocks direct writes, but sharing delete permits a second
operation to change which file the canonical name identifies. Comparing
volume serial number and file index detects a **completed** swap, not a
swap that happens immediately after the check (TOCTOU). There is **no
claim** that this observed identity check constitutes an atomic
compare-and-replace transaction; actual cross-process tests and a
fail-safe production design are still required.

## Remaining implementation milestones

The seventh research round confirmed six safe recovery decisions on
historical W2K/XP NTFS. The remaining work is grouped into **three
engineering gates, not an open-ended sequence of test rounds**:

1. **Permission/failure policy:** get trustworthy ACL/WRITE_DAC
   evidence; define a non-clobber recovery outcome for every
   recognized filename/backup condition; explicitly report
   ambiguous native outcomes without unsafe retry.
2. **Shared production implementation:** introduce the tested NTFS
   activation *once* in the existing common Save/Restore writer
   with suitable-volume detection, byte-exact independent backup,
   source validation, and a conservative fallback for non-NTFS
   or unsupported configurations.
3. **Acceptance:** run all synthetic failure-injection/regression
   tests, inspect imports and target-specific builds, validate on
   real W2K SP4 / XP SP3 VMs and check backup restoration. Do not
   claim power-loss durability without separate destructive VM
   fault tests.

These are milestones, not a guarantee of exactly three commits or
three more VM runs.

## Production adoption gates (not implemented)

The real editor already uses a shared, byte-verified stage and backup
rotation path for Save **and** Restore. Any native NTFS upgrade must
reuse that entry point and preserve its existing **READONLY rejection**.
The current production writer is not modified by this research PR.

1. **Do not clobber older backups.** Reserve a unique, independent
   timestamped backup using a non-overwriting operation, flush and
   re-open to verify the full original byte stream, and keep it
   recoverable even if the native commit or validation fails.
   `ReplaceFileA` with an **occupied** backup argument overwrote an
   existing synthetic backup on both historical Windows VMs.
   Using `ReplaceFileA(slot, stage, NULL)` avoids handing the native
   call the independently reserved backup name.
2. **Guard and validate the source.** The READ|DELETE-share guard
   blocks tested in-place writers on W2K and XP, and ordinary
   ReplaceFileA succeeded while it was open. But it **does not**
   block a pathname swap. Compare the held file's identity with
   the path and verify exact source/backup bytes before committing;
   document the residual race between the last check and ReplaceFileA.
   Do not promise a full compare-and-swap guarantee.
3. **Fail closed on unexpected states.** Once `ReplaceFileA` fails
   or returns a special error, inspect actual source/stage/backup
   paths and byte-validate any recovery source; **never blindly
   delete, retry, or overwrite** an existing backup. Account for
   documented partial error states 1175, 1176 and 1177, including
   a potentially absent canonical pathname.
4. **Test ACLs and metadata.** The default synthetic test user has
   WRITE_DAC in both systems, but denied WRITE_DAC and ACL transfer
   are not yet tested. Avoid the unsupported XP flag
   `REPLACEFILE_IGNORE_ACL_ERRORS`; an ACL policy must not silently
   discard access restrictions. Check NTFS alternate data streams
   where relevant, and preserve the intended creation/modified-time
   behavior.
5. **Restrict applicability.** Use only on confirmed suitable local
   NTFS targets with the required native export and normal file
   permissions. Never advertise the same guarantee for FAT/FAT32,
   Windows 9x/NT4, UNC/mapped shares or reparse-point paths.
   Retain the existing tested conservative fallback.
6. **Regression-test the actual Save and Restore integration.**
   Inject errors at each stage, compare complete synthetic DGSS
   bytes, verify backup generations/restore and confirm that
   a missing canonical file is never silently interpreted as
   a successfully saved game. Keep manual W2K/XP VM verification
   separate from modern CI.

An atomic-looking namespace replacement is **not** a guarantee
against process termination or power loss. Those outcomes would
require their own explicit fault-injection and storage tests.

## Seventh research round: conservative recovery state matrix — both VMs verified

The maintainer has now reproduced all six recovery states on real
**Windows 2000 SP4 (42/42 PASS)** and **Windows XP SP3 (41/41 PASS)**.
Both systems selected the same conservative decisions, with no failed
checks. In the one permitted automatic recovery case, a byte-verified
independent backup was copied to a missing canonical name with
`CopyFileA(..., TRUE)`, preserving backup and stage; unknown canonical,
invalid backup and absent-stage states were left unchanged.

The standalone probe builds **six deliberate combinations of exact
synthetic file bytes and pathnames**, representing possible states around
a replacement. It does **not** induce Windows kernel error 1175, 1176
or 1177, and none of these fixtures is a real Descent save.

| Constructed state | Probe decision | Mutation allowed? |
| --- | --- | --- |
| Canonical contains exact original, stage contains new, independent backup contains exact original | KEEP_OLD_CANONICAL | **None** |
| Canonical contains exact new, stage absent, independent backup contains exact original | KEEP_NEW_CANONICAL | **None** |
| Canonical missing, stage contains new, independent backup contains exact original | COPY_BACKUP_TO_MISSING_CANONICAL | **One non-overwriting CopyFileA** from backup; reverify both files |
| Canonical contains an unexpected third-party file | MANUAL_REVIEW_NO_MUTATION | **None; never overwrite the unknown file** |
| Canonical missing and independent backup bytes invalid | MANUAL_REVIEW_NO_MUTATION | **None; cannot trust backup** |
| Canonical missing, independent backup exact, but stage absent | MANUAL_REVIEW_NO_MUTATION | **None; unexpected state not automatically resolved** |

The only automatic rescue is explicitly constrained: classify exact
synthetic bytes first, copy the independent original backup into a
**missing** canonical name with `CopyFileA(..., TRUE)`, and validate
the copied bytes. A second process creating the canonical name before
the copy will cause `CopyFileA` to fail rather than overwrite it.
The old backup and the stage are never removed or renamed by the
new recovery function. Unexpected combinations are retained for manual
investigation; no speculative retry follows an error number.

**Important:** This is an isolated *decision-model test*, not production
code. The current implementation recognizes fixed, synthetic text
strings. Production must use independent validated DGSS bytes,
consistent file identity, explicit status reporting, and tests of the
actual Save/Restore integration before any corresponding action is
allowed with real files. No actual failed kernel ReplaceFile state,
security-ACL denial, or power-loss crash is simulated by this round.

## Eighth research checkpoint: memory-only ACL model — W2K and XP verified

**Historical VM results (10 Dec 2026): Windows 2000 SP4 + Update Rollup 1
45/45 PASS, Windows XP SP3 44/44 PASS.** Both kernels successfully
evaluated the same non-owner in-memory security descriptor:

- `IsValidSecurityDescriptor` returned true.
- `AccessCheck(FILE_READ_DATA)` returned success with the requested
  right granted (`0x00000001`).
- `AccessCheck(WRITE_DAC)` completed successfully but returned
  access **denied**, granted mask `0x00000000`.

The count differs only because W2K allows the separate READONLY-file
replacement test and XP rejects it (both accepted test outcomes).
These checks do **not** involve a real NTFS permission denial or
`ReplaceFileA` failing because of WRITE_DAC.

A **native Advapi32 AccessCheck** case tests a hypothetical
non-owner file security descriptor **entirely in process memory**.
The descriptor grants the caller `FILE_READ_DATA` but not
`WRITE_DAC`, and specifies a different owner SID. The probe
uses a duplicated impersonation token for the access check.

Expected results: reading is permitted, while changing the DACL
is denied for the hypothetical **non-owner**. This avoids the
misleading experiment of denying WRITE_DAC to the file owner, who
normally has that right implicitly.

**This is not a real filesystem ACL denial or a ReplaceFile test.**
It never alters ACLs or owners of any NTFS files, creates no user
account, and does not require .NET or extra downloaded runtimes.
Only this separate console probe links the native Windows system
library `Advapi32.dll`; the production editor binaries do not.

The model is a stepping stone toward an optional **two-principal**
real NTFS test, which would need to verify effective access and
recovery without modifying any non-test files. We will not require
users to create test accounts merely to run the editor; unusual
rights can be treated conservatively in production with a clear
error and an intact verified original backup. This does **not**
make the remaining failure-path and regression tests optional.

The existing source data and ACLs remain untouched by this case.

## Cases and expected observations

1. **Memory-only non-owner ACL check:** show that READ_DATA is
   granted while WRITE_DAC is withheld by a synthetic in-memory
   descriptor, with no file or account permission changes.
2. **ReplaceFileA + backup:** replacement name contains the new bytes,
   backup preserves the original bytes and the stage filename is gone.
   If the call fails, inspect all three paths, not merely the return code.
3. **MoveFileExA + preverified backup:** independent backup exists before
   the namespace replacement. The original must remain recoverable even
   if the move fails.
4. **Locked file:** original opened without FILE_SHARE_DELETE while
   ReplaceFileA is called. Capture error code and original visibility.
5. **Read-only original:** record attributes and timestamps
   **before and after** the call. The first real W2K run succeeded and
   retained READONLY on both canonical file and backup; XP rejected it
   with error 5. Capture whether ARCHIVE changes and whether the old
   file stays accessible, without assuming identical behavior on W2K,
   XP or modern Windows.
6. **Metadata comparison:** give the original HIDDEN/ARCHIVE,
   creation 1999-01-01 and last-write 2000-01-01; give the staging file
   ARCHIVE, creation 2002-01-01 and last-write 2001-01-01. Log both before
   the call, then slot/stage/backup afterwards. Unlike the first metadata
   test, these **distinct creation timestamps** allow us to determine
   which file's creation date follows the canonical name.
   A platform may reject this case; preserve the old bytes either way.
7. **Already occupied backup name:** creates a synthetic
   `collision-backup.tmp` containing an obvious sentinel and a separate
   untouched guard copy of the original, then invokes `ReplaceFileA`.
   **Only this disposable sentinel may be overwritten by the experiment.**
   Log whether the native API rejects the call, preserves the sentinel,
   or replaces it with original bytes. This tests why the production
   writer must use a genuinely unique, reserved backup name—not merely
   assume `ReplaceFileA` protects an occupied backup path.
8. **Separately reserved, byte-verified backup:** create a new
   independent original backup using `CopyFileA(slot, backup, TRUE)`,
   check the exact old bytes, then call `ReplaceFileA(slot, stage,
   NULL, 0, ...)`. Because the API receives **no backup pathname**,
   it cannot overwrite that independently created backup. A failure
   can still leave the canonical slot absent; the verified backup is
   preserved as the recovery source. This is a research alternative,
   not a production guarantee or a crash-proof transaction.
9. **Explicit collision rejection:** create a synthetic occupied backup
   with a sentinel, then attempt `CopyFileA(slot, backup, TRUE)`.
   The copy must be rejected **without modifying the sentinel**, and
   no native replacement is invoked. This checks a safer backup-name
   reservation policy before activation.
10. **Locked replacement stage:** open the new file without
   `FILE_SHARE_DELETE`, then invoke `ReplaceFileA` with the usual
   original and unused backup paths. Inspect all paths and the exact
   original bytes after the call.
11. **WRITE_DAC access observation:** the collision scenario attempts
   an access check with `CreateFileA(..., WRITE_DAC, ...)` on the
   synthetic slot and stage. This **does not change their ACLs** and
   does not prove that ACL merging preserves all security descriptors.
12. **Synthetic interrupted/1177-like state:** use a deliberate
   `MoveFileA` to put the original under a backup name while leaving
   the staged replacement untouched, leaving the canonical name
   absent. Verify the old and staged bytes; restore the original
   using `MoveFileA` only when its verified backup exists and the
   canonical name is still absent. This is a **model of a possible
   recovery state**, NOT an induced genuine 1177 kernel error.
13. **Held READ guard with DELETE sharing:** confirms that a second
    writer cannot open the source while the guard is held; tests
    whether ReplaceFileA may atomically replace the canonical name
    **while the read guard remains open**. Logs error and exact backup.
    The result may be success or rejection depending on the OS.
14. **Source changed after backup:** deliberately mutates one byte of
    the synthetic original after copying it to the independent backup,
    detects that backup and current source no longer match, and does
    **not** call ReplaceFileA.
15. **Synthetic filename substitution under READ|DELETE guard:**
    retain the original file identity, attempt to rename the guarded
    file, create a different canonical file if the rename succeeds,
    and detect the changed NTFS identity rather than overwriting the
    interloper. No ReplaceFile call is made in this case.
16. **Conservative six-state recovery matrix:** construct the
    exact old/new/absent/unknown/corrupt combinations described above.
    The only recovery copies exact original backup bytes into an
    **absent** canonical filename with a non-overwriting API.
17. **Existing baseline:** between the first and second `MoveFileA`
    operations, the canonical slot name is absent and the original is
    under its backup name.

The automated PASS result means only that the disposable bytes and
names satisfy the tested assertions. **Creation, modification and
HIDDEN/READONLY attribute behavior has now been observed on real W2K
and XP local-NTFS VMs**, as summarized above; it is not universal
metadata preservation. The collision, collision-safe backup copy, locked-stage, WRITE_DAC
access and synthetic-recovery cases have now been **confirmed on both
W2K and XP**. The read-guard, source-mutation, and synthetic
filename-substitution cases have now passed on both W2K and XP.
These sequential tests still do **not** prove absence of a concurrent
swap immediately after a successful identity check. Importantly, the direct `ReplaceFileA`
collision experiment **overwrites its disposable pre-existing backup
sentinel on both W2K and XP**. Do not
use this behavior with production backups; even a non-overwriting
`CopyFileA(..., TRUE)` backup must be flushed, independently verified,
and protected from concurrent edits before production use.
This version still does **not** test an actual denial of WRITE_DAC via
modified ACLs, genuine 1175/1176/1177 kernel failures, alternate data
streams, backup-name races between separate processes, remote shares,
junctions, concurrent readers or sudden power loss. Those must be
addressed before choosing a production replacement policy.

### Documented ReplaceFile error states (not induced by this probe)

Microsoft documents these outcomes for `ReplaceFileA`. The research
scheme uses **NULL as the native backup argument** and protects an
independent original copy in a separately reserved name.

| Win32 error | Relevant documented outcome |
| --- | --- |
| **1175** (`ERROR_UNABLE_TO_REMOVE_REPLACED`) | The old canonical and staged replacement usually retain their names. |
| **1176** (`ERROR_UNABLE_TO_MOVE_REPLACEMENT`) | With **NULL** backup argument, the old canonical name may be **absent** while the staged replacement retains its staging name. |
| **1177** (`ERROR_UNABLE_TO_MOVE_REPLACEMENT_2`) | The new file remains under the staging name but may inherit the original's metadata/streams; the old file has another name, which may not be known if no native backup name was provided. |
| Other errors | Do not assume the canonical or stage are usable without inspecting and verifying their actual bytes and identities. |

The standalone recovery matrix **constructs filesystem states**, not
these genuine Win32 failure codes. It deliberately defaults to
`MANUAL_REVIEW_NO_MUTATION` whenever an independent backup is
unverifiable, an unexpected file appears, or names/bytes are ambiguous.
Where it explicitly permits a rescue, copying with
`CopyFileA(backup, canonical, TRUE)` must **never overwrite** a file
that appeared at the canonical path in the meantime.

The collision test is intentionally destructive **only to its unique
synthetic backup sentinel**. In real software, older backup
generations must never be overwritten. Neither
`REPLACEFILE_IGNORE_MERGE_ERRORS` nor unsupported
`REPLACEFILE_WRITE_THROUGH` can serve as a universal integrity
shortcut: ignoring merge failures can lose original metadata/ACLs.

Historically, Windows 2000 also had a documented `WRITE_DAC` issue
with `ReplaceFile` on NTFS network shares (KB274487), which is one
reason this research restricts itself to fixed local NTFS disks.

All **eight** historical VM probe rounds have been completed
successfully by the maintainer on W2K and XP. No real game saves or
original binaries were used. The synthetic recovery matrix and
in-memory ACL decisions are tested, but a real restricted file owner,
a native WRITE_DAC denial during ReplaceFile, and kernel error
1175/1176/1177 states remain uninduced.

**Atomic namespace replacement is not crash-proof durability.**
The actual OS/filesystem and the backup/recovery behavior must
be verified before the README advertises a stronger W2K/XP path.

## Sources

- [Microsoft ReplaceFileA](https://learn.microsoft.com/en-us/windows/desktop/api/winbase/nf-winbase-replacefilea)
- [Microsoft MoveFileExA](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-movefileexa)
- [Microsoft GetVolumeInformationA](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getvolumeinformationa)
- [Microsoft GetDriveTypeA](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getdrivetypea)
- [Historical KB274487](https://www.betaarchive.com/wiki/index.php/Microsoft_KB_Archive/274487)
- [Existing direct-save tests](DIRECT_SAVE_BACKUP.md)
