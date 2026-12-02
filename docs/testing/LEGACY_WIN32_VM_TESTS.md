# Legacy Win32 manual compatibility tests

## Current evidence

| Operating system | Profile | Observed result | Scope |
| --- | --- | --- | --- |
| Windows 10 | Modern MSVC/x86 | Starts (user report) | Program startup; not a release certification |
| Windows 2000 | Open Watcom `nt_win` | Starts (user report, 2026-12-02) | **Startup only**; save-field values not yet confirmed |
| Windows 95 | Open Watcom `win95` | Not yet tested | Target, not a support claim |
| Windows 98 / 98 SE | Open Watcom `win95` | Not yet tested | Target, not a support claim |
| Windows ME | Open Watcom `win95` | Not yet tested | Target, not a support claim |

Do not mark an OS supported based on build success or an old PE header alone.
The G DATA heuristic finding is separate and does not establish malware or
safety; check its outcome before executing any build that remains flagged.

## Minimal VM smoke test (one OS at a time)

Start with **Windows 98** if its VM is already available, then test Windows 95
and ME later. Prefer a VM snapshot and copies of game saves.

1. Download the `DescentSaveEditor-Win9x-x86-EXPERIMENTAL` artifact from the
   successful GitHub Actions run; extract **`DmsEditorWin9x32.exe`**.
2. Launch the EXE on Windows 98. Record whether its main window appears.
   If Windows rejects the EXE, record the *exact* error message and OS version.
3. If startup succeeds, open a **copy** of one Descent I or II save via
   **Open file...**. Compare game identification, description, mission, level,
   lives, energy and shields with values shown by the game or known test save.
4. Open a player file (`.PLR`) and confirm the editor identifies its header
   without trying to interpret it as a save.
5. Verify that the original save copy's SHA-256 hash is unchanged before and
   after the test (hash it on the host if the guest lacks a suitable tool).

Only the first two steps are needed for the next checkpoint. Field checking
can follow after a successful program launch. No write functions exist yet.

## Artifact and technical evidence

The unchanged Windows 2000 test profile is
`DmsEditorLegacy32.exe` (`nt_win`). The Windows 9x candidate is
`DmsEditorWin9x32.exe` (`win95`). Both compile from the same sources with
Open Watcom and have independent import lists included in their artifacts.
The CI also checks that both executables are PE32/x86 GUI programs with an
older subsystem version and runs the common C89 regression tests.

A PE import list must still be assessed for real API availability on the target
OS; it is not a substitute for the guest's loader/runtime result.
Record subsequent manual observations in
[issue #10](https://github.com/ixylon88/DescentMaster-Revival/issues/10).
