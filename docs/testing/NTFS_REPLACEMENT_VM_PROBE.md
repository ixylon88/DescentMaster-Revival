# Windows 2000 / XP NTFS replacement probe — research only

**Issue:** [#20](https://github.com/ixylon88/DescentMaster-Revival/issues/20)
**Status:** The isolated console probes run in CI on Windows Server 2022.
Actual Windows 2000 / XP VM behavior is still **unverified**.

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

## Cases and expected observations

1. **ReplaceFileA + backup:** replacement name contains the new bytes,
   backup preserves the original bytes and the stage filename is gone.
   If the call fails, inspect all three paths, not merely the return code.
2. **MoveFileExA + preverified backup:** independent backup exists before
   the namespace replacement. The original must remain recoverable even
   if the move fails.
3. **Locked file:** original opened without FILE_SHARE_DELETE while
   ReplaceFileA is called. Capture error code and original visibility.
4. **Read-only original:** observe error and preservation, without
   assuming identical behavior on W2K, XP or modern Windows.
5. **Existing baseline:** between the first and second MoveFileA
   operations, the canonical slot name is absent and the original is
   under its backup name.

The automated PASS result means only that the disposable bytes and
names satisfy the tested assertions. This version does **not** yet
test ACL/WRITE_DAC inheritance, alternate data streams, exact creation
times, remote shares, junctions or sudden power loss. Follow-up
investigations must cover these before selecting a production strategy.

### Documented ReplaceFile error states

Microsoft describes error codes **1175**, **1176** and **1177** with
different possible filesystem/name outcomes. In particular, 1177 may
mean the original moved to the backup and the replacement inherited
attributes but remains under its temporary name. There must never
be an automatic blind retry or deletion after a failure without
inspecting the exact current file state. Windows 2000 historically
also had a documented WRITE_DAC problem with ReplaceFile on
NTFS network shares (KB274487).

Please report the actual OS/SP and send RESULTS.txt from both VMs.
No real game saves or original binaries are necessary.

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
