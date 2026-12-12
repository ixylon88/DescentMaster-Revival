# Native NTFS Save/Restore: production-writer VM acceptance (experimental)

**Status (10 December 2026):** Candidate in [PR #42](https://github.com/ixylon88/DescentMaster-Revival/pull/42), not merged or released. The new shared *production* writer has passed its isolated `--native-only` suite on actual Windows 2000 SP4 + Update Rollup 1 and XP SP3 NTFS VMs (**54/54 checks on each**, maintainer-reported), in addition to green CI. These tests are distinct from the earlier [NTFS research probe](NTFS_REPLACEMENT_VM_PROBE.md) and do not establish crash-durability or race/ACL safety.

## What changed

Both Direct Save and Restore use the same existing `activate_verified_stage`
function. The writer chooses between two methods based on the **actual**
environment, not just the executable's filename:

- **Windows 2000 or later on an ordinary fixed local NTFS volume:** for an
  absolute canonical path, no reparse-point components, and an available
  native `ReplaceFileA` export, use a separately flushed/byte-verified
  **no-clobber** UTC backup via `CopyFileA(slot,backup,TRUE)` and one
  `ReplaceFileA(slot,stage,NULL,0,NULL,NULL)` call. Keep a held READ
  handle without WRITE sharing while backing up and replacing.
- **Windows 9x/NT4, FAT/FAT32, network paths, reparse points or unsupported
  configurations:** retain the original tested two-`MoveFileA` rollback
  implementation. The 9x/NT4 profile never uses native ReplaceFileA.

The independent backup must never overwrite an older UTC backup. If a
native replacement is attempted and its state is uncertain, **there is
no automatic retry, rollback or fallback**. Retain backup and stage,
report the manual recovery path and do not claim success.

This is a narrow **practical integrity improvement**, not a transaction
that makes every concurrent rename or sudden power failure safe. A held
READ|DELETE-sharing handle does **not** rule out a canonical filename
substitution; the writer checks identity but does not provide a kernel
compare-and-swap of file identity. Close Descent before editing a save.

## Safe VM acceptance with synthetic savegames

Do **not** use personal savegames to validate this first implementation.
The release artifact includes a separate native test executable
`dms-save-copy-tests.exe`; both W2K and XP packages contain the same
NT/x86 test harness and their own matching production-editor EXE.

1. Test on a **snapshot** of Windows 2000 SP4 + Update Rollup 1 / NTFS and
   Windows XP SP3 / NTFS, with a writable ordinary folder on a fixed drive.
2. Download the W2K or XP experimental artifact from PR #42 CI, unpack
   it, and locate `dms-save-copy-tests.exe`.
3. Open `cmd.exe`, create an independent working directory and run the
   opt-in **safe mode**:

       md C:\DmsNativeSaveTest
       cd /d C:\DmsNativeSaveTest
       C:\PATH\TO\dms-save-copy-tests.exe --native-only

   Replace `C:\PATH\TO` with the folder containing the downloaded EXE.
   The command must print a `PASS` summary and return exit code zero.
4. The test creates **new uniquely named child directories**, synthetic
   Descent 1 and Descent 2 DGSS files, and then exercises *actual*
   production Direct Save and Restore against those files.
5. It checks that native commit failures injected **after independently
   verifying the backup but before calling ReplaceFileA** during BOTH
   Direct Save and Restore leave:
   - the current canonical DGSS file unchanged;
   - newly made and older/selected backups byte-exact;
   - the staged replacement byte-exact;
   - a recovery-required status with the preserved backup path.
   A later successful Restore must still recover the exact selected
   historical version. This simulates a **pre-commit** failure, not a
   kernel 1175/1176/1177 partial error.
   All successful files are removed only from the new, private test
   directories. Failed tests may retain their private evidence.
6. Send the command output and reported OS version. Never share personal
   game files or test this against the real Descent installation.

**Safety of command-line arguments:** Without arguments the test EXE
refuses to modify the filesystem. `--native-only` is the VM-safe mode.
The alternative `--run-all-ci` is **CI-only**, uses predictable legacy
fixture names, and may delete files with those names in the working
directory. **Never run `--run-all-ci` on a user's desktop or save folder.**

## What must still be reviewed before merge

- Inspect the linked W2K/XP/Win9x executable imports and PE subsystem
  versions. The native `ReplaceFileA` address is acquired by
  `GetProcAddress` at runtime; no unconditional modern import can be
  added to the Win9x/NT4 editor.
- Confirm legacy relative-path/fallback regression tests and the new
  absolute NTFS tests pass under both MSVC and Open Watcom on CI.
- **Completed 10 December 2026:** the standalone `--native-only` mode
  passed **54/54** checks on both actual W2K SP4 + Update Rollup 1 and
  XP SP3 NTFS VMs. The user-reported results are recorded in PR #42.
- Check on-screen success/recovery messages and that **Save AND Restore**
  preserve the previous current slot and the selected historical backup
  in the intended locations. User review on a VM must use expendable
  synthetic files only until the above test harness succeeds.
- Evaluate ACL/reparse/mount exceptions conservatively. A true
  non-owner `WRITE_DAC` denial experiment remains deferred as
  [Issue #41](https://github.com/ixylon88/DescentMaster-Revival/issues/41).
  Failure must **not** silently weaken security descriptors.
- Do not advertise protection against simultaneous pathname swapping,
  crash/power-loss durability or genuine partial Windows kernel 1175,
  1176, 1177 cases; our fault injection does not generate those errors.

See [research Issue #20](https://github.com/ixylon88/DescentMaster-Revival/issues/20)
and [documentation PR #39](https://github.com/ixylon88/DescentMaster-Revival/pull/39).
