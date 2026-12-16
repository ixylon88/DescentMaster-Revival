# D1 Registered v1.5: original-game load tests (round 1)

Refs #54. **Preparation completed; original-game observations pending.**
This diagnostic is not a new editor write path or an authorization to
activate a staged file. Use only a disposable DOS installation / VM
snapshot running the original Registered v1.5. No proprietary executable,
resources, pilot, private save, filename or private digest is committed.

## Independent control and targeted copies

Choose a same-directory DGSS v7 in-level save for a built-in level with
inactive cloak and invulnerability, a positive life count and ordinary
laser level. The executable must have the Registered v1.5 Jan 5, 1996
banner and the corresponding PIG, HOG and, if present, loose level must
pass the existing resource-aware review. This identifies a test context,
not the historical origin of the save. The unmodified control is the
supplied input as-is; it is not assumed to have been created without an
editor. The script tries distinct eligible archive candidates in a
deterministic order and holds any candidate that fails the review.

All five cases derive independently from the **same** input. Each changed
byte must be in the independent edit intent and pass a plan review plus
a separate guarded staged-file review. Both source and staged review
remain INCOMPLETE with three pending items; stable observed read scope
is required. The helper does not alter the game or pilot directory.

| Load slot | Test | Observe immediately after load |
|---|---|---|
| 1 (.SG0) | Unchanged control | Loads, no crash, HUD and interaction plausible |
| 2 (.SG1) | Lives only | Intended life count; HUD excludes the current life |
| 3 (.SG2) | Energy and shields | Expected HUD numbers, before damage or firing |
| 4 (.SG3) | Laser level, ownership and ammunition | Select laser/Vulcan and Concussion/Homing; compare the display and optionally fire once |
| 5 (.SG4) | Renew cloak and invulnerability together | Both effects active; observe expiry in game time |

The saved player record encodes energy/shields as signed 16.16 fixed
point. For ordinary nonnegative values, the source-derived expectations
are HUD lives = raw lives - 1, HUD laser level = raw level + 1,
HUD energy/shields = (raw + 32768) >> 16, and
HUD Vulcan ammunition = (raw ammunition * (0x198300 / 2)) >> 16.
Timed effects set the corresponding flags and set both start times to
the saved GameTime; the published source assigns a 30-game-second
maximum duration to both. Observe elapsed *game* time, not wall time.
These are predictions from published source, not observed v1.5 behavior.

Source references (public source blobs, not proof of exact EXE provenance):
[STATE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C)
`49acde87f394f336ab9167b3970d701ad7494204` (save-slot names and current callsign restoration);
[GAUGES.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAUGES.C)
`5774cc26686d6fd18f9719e20b3ff9336fcbb138`;
[FIX.H](https://github.com/videogamepreservation/descent/blob/master/FIX/FIX.H)
`3cca4c8960b76939d38432c3f37b9b36dadb03eb`;
[WEAPON.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.H)
`17cb66bd1eab01b16361c766a3af4a3a4a505db7`;
[PLAYER.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/PLAYER.H)
`a5c8dd4d9a9d9036637b49c754f66189bec873dd`.
For format policy see [D1_READ_SCOPE.md](D1_READ_SCOPE.md) and
[D1_INSTALLATION_REVIEW.md](D1_INSTALLATION_REVIEW.md).

## Reproduction

Use the native read-scope diagnostic built by the existing workflow
(`DMS_NATIVE_READ_SCOPE`), GCC with C89/UBSan on Linux or MSVC Win32.
Python 3.12.16 and GCC 14.2.0 were used locally. Extracted input needs
only Python; direct 7z input also needs libarchive available to ctypes.

From the repository root (substitute the executable path on Windows):

```sh
python3 modern/tools/prepare_d1_load_tests.py /tmp/dms-d1-structure-tests --self-test
python3 modern/tools/prepare_d1_load_tests.py /tmp/dms-d1-structure-tests \
    --game-dir /private/copied-installation --save /private/copied-installation/example.sg0 \
    --out /private/new-load-test.zip
# Or let the tool screen candidates in a private archive:
python3 modern/tools/prepare_d1_load_tests.py /tmp/dms-d1-structure-tests \
    --archive /private/input.7z --out /private/new-load-test.zip
```

The ZIP exclusively creates a new path outside the game directory in
directory mode. The package contains five save copies, a private
manifest (including exact context fingerprints and expected values),
a README and a blank result TSV. Never commit the package or manifest.
The synthetic self-test checks an invalid candidate is held, the
unchanged/edited split, display conversions, timed flags, exact packaged
bytes, ZIP CRC and refusal to overwrite a package. Negative cases are
held offline; do **not** intentionally load malformed saves.

## Manual execution

1. Make a VM snapshot and use a separate copy of the installation.
   Check EXE/PIG/HOG and loose-level identity against the private manifest
   (including absence if specified). Do not substitute another version.
2. Create a fresh test pilot DMTEST in that copy, then exit the game.
   Copy only the five DMTEST.SG0 through DMTEST.SG4 files into the copied
   installation. Do not overwrite existing pilot slots. They intentionally
   retain the original thumbnail and description; choose by row number.
3. Load the first row. Stop all tests if the control fails. Otherwise
   load the other rows independently and record each result. Restart
   after any failure. Observe immediate HUD and controls; damage, firing
   and elapsed time may change values.
4. Optionally save each successful case in slot 10 (SG9), reload it,
   exit and preserve the new file as a separate private return copy
   before the next case. No input slot is overwritten. This exercises
   the original serializer, not byte equality: elapsed game time,
   physics and other state can change after load.
5. Fill the result TSV or report slot number, load success/failure, HUD,
   interaction, optional resave/reload and notes. Transfer any returned
   saves privately only.

## Executed preparation (2026-12-16)

Native read-scope: 47 checks passed. Structure: 332 checks passed.
Synthetic packaging self-test passed. An anonymized private archive
run screened two eligible candidates (one held), produced one unchanged
control and four independently edited copies, all with guarded plan
and staged-file reviews accepted at INCOMPLETE. ZIP membership and CRC
and packaged bytes were verified. Input archive remained unchanged.
No game execution has yet taken place; all five original-game results
are pending. These preparations cannot close #54 or enable editor
writing.
