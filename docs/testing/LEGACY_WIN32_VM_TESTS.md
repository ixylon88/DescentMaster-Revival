# Legacy Win32 manual compatibility tests

## Current evidence

| Operating system | Profile | Observed result | Scope |
| --- | --- | --- | --- |
| Windows 10 | Modern MSVC/x86 | Starts (user report) | Program startup; not a release certification |
| Windows 10 | Open Watcom `win95`, `nt_win` (W2K) and XP-targeted `nt_win` | All three EXEs run (user report, 2026-12-06) | Cross-version startup confirmed; filesystem and Save/Restore behavior still require separate tests |
| Windows 2000 | Open Watcom `nt_win` | Starts (user report, 2026-12-02) | **Startup only**; save-field values not yet confirmed |
| Windows 95 RTM | Open Watcom `win95` **and** `nt_win` | Runs (user report, 2026-12-06) | Both legacy executables reported running; save read/write verification not yet documented |
| Windows 95 OSR1 | Open Watcom `win95` **and** `nt_win` | Runs (user report, 2026-12-06) | Both legacy executables reported running; save read/write verification not yet documented |
| Windows 95 OSR2.x | Open Watcom `win95` | Runs (user report, 2026-12-06) | Runtime execution reported; full save read/write validation not yet documented |
| Windows NT 4.0 | Open Watcom `win95` | Runs (user report, 2026-12-06) | Runtime execution reported; full save read/write validation not yet documented |
| Windows 98 Gold (RTM) / SE | Open Watcom `win95` | Runs (user report, confirmed editions 2026-12-06) | Runtime execution reported for both editions; full save read/write validation not yet documented |
| Windows ME | Open Watcom `win95` | Runs (user report, 2026-12-06) | Runtime execution reported for the 9x build; W2K build on ME not separately established |
| Windows XP | Open Watcom `nt_win`, XP subsystem 5.01 | Starts (user report, 2026-12-06) | XP runtime start reported; save and restore operations still require end-to-end VM verification |

The `DmsEditor_w9xnt4.exe` candidate is reported running on **Windows 95
RTM, OSR1, OSR2.x; Windows 98 Gold (RTM) and SE; Windows ME; and NT 4.0**
(tester observations clarified on 2026-12-06). The separate
`DmsEditor_w2k.exe` (`nt_win`) is **also reported running on Windows 95
RTM and OSR1**, in addition to Windows 2000. This is plausible because
legacy linker profiles do not set hard OS-family restrictions; the linked
PE subsystem version and imported APIs determine loader compatibility.
Do not infer equivalence of all runtime or filesystem behaviors. The exact
NT4 service pack and comprehensive save-operation tests are not recorded.

Do not mark an OS supported based on build success or an old PE header alone.
G DATA has reportedly whitelisted the specific submitted binary
(2026-12-03). New build hashes may still require separate verification.

## Minimal VM smoke test (one OS at a time)

Startup/runtime execution has been reported for every listed Windows 9x
edition and NT4 on the `win95` profile. The `nt_win` profile also runs
on Windows 95 RTM/OSR1. The next test milestone is **functional verification**
with expendable saves on the intended operating systems, not another
startup-only test. Prefer VM snapshots and copies of game saves.

1. Download the `DescentSaveEditor-w9xnt4-x86-EXPERIMENTAL` artifact from the
   successful GitHub Actions run; extract **`DmsEditor_w9xnt4.exe`**.
2. Launch the EXE on Windows 98. Record whether its main window appears.
   If Windows rejects the EXE, record the *exact* error message and OS version.
3. If startup succeeds, open a **copy** of one Descent I or II save via
   **Open file...**. Compare game identification, description, mission, level,
   lives, energy and shields with values shown by the game or known test save.
4. Open a player file (`.PLR`) and confirm the editor identifies its header
   without trying to interpret it as a save.
5. Verify that the original save copy's SHA-256 hash is unchanged before and
   after the test (hash it on the host if the guest lacks a suitable tool).

Startup checks alone are insufficient for complete compatibility. The editor
already contains a verified **Save edited copy** path; when testing writes,
use expendable saves and confirm that existing files remain unchanged.
The proposed direct-replacement workflow must be validated separately.

## Next checkpoint: real save-field comparison

After successful startup, use **copies** of one known Descent I SG (header
`DGSS` v7) and one known Descent II SG (`DGSS` v22). For each file, compare
the six values displayed by the independent reader against the game or
historical editor: description, mission, level, lives, energy and shields.
Report mismatches by **field and game version**, not by uploading the save.

| Save | Expected/source values | Program output | Result |
| --- | --- | --- | --- |
| Descent I DGSS v7 | Record locally | Record locally | Not yet checked |
| Descent II DGSS v22 | Record locally | Record locally | Not yet checked |

For stronger preservation evidence, compare SHA-256 digests of the original
save copy before and after opening it in the reader (on the host if needed).
Do not place real saves, personal save paths, or third-party game content
in GitHub issues or the repository. A displayed value is **not yet proof of
full save validity**.

## Artifact and technical evidence

The Windows 2000-targeted test profile is `DmsEditor_w2k.exe` (`nt_win`),
which has additionally run on Windows 95 RTM/OSR1. The 9x/NT4 profile is
`DmsEditor_w9xnt4.exe` (`win95`), which has run across all listed 9x
editions and NT4. Both compile from the same sources with Open Watcom
and have independent import lists included in their artifacts.
The CI also checks that both executables are PE32/x86 GUI programs with an
older subsystem version and runs the common C89 regression tests.

A PE import list must still be assessed for real API availability on the target
OS; it is not a substitute for the guest's loader/runtime result.
Record subsequent manual observations in
[issue #10](https://github.com/ixylon88/DescentMaster-Revival/issues/10).

## Windows XP candidate

The `DescentSaveEditor-xp-x86-EXPERIMENTAL` artifact contains
`DmsEditor_xp.exe`, `PE-imports-XP.txt` and `BUILD-INFO.txt`.
Its PE32/x86 GUI subsystem version must equal **5.01**. Verify API
imports and test actual startup under Windows XP (preferably SP3);
then open expendable D1/D2 save copies, compare displayed fields,
exercise safe-copy writing and verify that the source files are unchanged.
Record the exact XP edition/service pack and any observed failures.
A CI pass alone is not an XP support claim.
