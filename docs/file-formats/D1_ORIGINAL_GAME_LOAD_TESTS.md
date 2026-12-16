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

## Round-one returned-save observations (2026-12-16; PR #193)

The maintainer supplied five original-game resaves corresponding in
order to the five prepared variants. Local analysis verified the
private kit manifest, reference archive executable and resource
fingerprints, control bytes, and each kit member's CRC/hash/decoded
values. These checks bind the analysis reference context, not the
identity of the actual VM executable at the time of observation.
The five returned files and private archive/kit hashes remained
unchanged throughout the analysis.

| Observation | Result |
|---|---:|
| Returned saves with all compared player/weapon/effect fields matching | 5/5 |
| Unchanged scores | 5/5 |
| Advancing game time | 5/5 |
| Original-game reload and verification (maintainer report) | 5/5 |
| Complete resource-aware structure check to EOF | 5/5 |
| Incomplete installation candidates (both pending bits remain) | 4/5 |
| Spatial policy holds | 1/5 |
| Active AI points outside declared segment but in another segment | 2 |
| Unmatched object or AI points | 0 |

The compared fields are saved level, lives, energy, shields, weapon
ownership, inventory, Vulcan and secondary ammunition, laser level,
cloak/invulnerability timestamps and selected weapons; GameTime is
compared separately. This is not a claim of full player-record
byte equality. All five resaves retain the expected raw values and
score while GameTime advances by 0.86–2.02 game seconds (rounded).
Both timed effects are still active in the corresponding returned
snapshot, not proof of their full duration. Original-game save
serialization is evidenced by the supplied resaves. The maintainer
subsequently confirmed (2026-12-16) that all five returned saves
were loaded and verified in the original game (5/5). This is a
manual tester report, not an automated game execution by the tool.

Every returned file is 16 bytes shorter than its corresponding input.
The counted records show exactly one fewer active door (16-byte
record), with unchanged object, wall and trigger **counts**. This
explains the size difference without requiring a byte-equal replay.
It does not imply unchanged world state or locate the individual door.

**Important:** one resave is held specifically by
DMS_D1_POSITION_HOLD_ALTERNATIVE with two active AI points outside
their declared segments, each locatable in another segment. The
integrated and separate location diagnostics agree; no active
object center or AI point is unmatched. The corresponding prepared
input was accepted by the prior position prerequisite. This is new
evidence from a serializer-generated snapshot, not a confirmed
original-engine defect or proof that changing lives caused the
position mismatch. Do not silently relabel the points, bypass the
hold, or open the write gate. The held snapshot is among the five successfully reloaded and
verified saves. Determine the original AI path creation/traversal
and persistence contract before changing the policy. The conservative
policy may need refinement, not blanket suppression.

### Reproducible private comparison

Use the same native diagnostic from D1_READ_SCOPE.md, Python 3.12.16,
and libarchive. With separately supplied private kit, original
reference archive and five ordered return files (replace paths):

```sh
python3 modern/tools/verify_d1_original_roundtrip.py --self-test
python3 modern/tools/verify_d1_original_roundtrip.py \
    --diagnostic /tmp/dms-d1-structure-tests \
    --kit PRIVATE_KIT.zip --archive PRIVATE_REFERENCE.7z \
    --returns PRIVATE_1 PRIVATE_2 PRIVATE_3 PRIVATE_4 PRIVATE_5
```

The synthetic comparator checks five elapsed-time changes, five
changed lives and five changed scores. CI runs that asset-free test.
The private driver also checks the full installation candidate and
compares two spatial diagnostics for each eligible resave. Only
aggregate results are emitted, and files are read-only. The analysis
ran locally using the merged PR #192 C89 diagnostic with GCC/UBSan;
no game execution or reload is inferred by the tool.

### Follow-up (PR #195)

The two alternative AI points have now been reconstructed exactly
from the published original path constructor, including their entire
referencing expanded paths. Both geometrically belong to their path
predecessor; both violate only the destination's triangulated entry
side, and the averaged portal center itself also lies outside the
destination. The original user reload report remains unchanged.
See [source pins, mathematical witness and negative mutation](D1_AI_PATH_GEOMETRY.md).
The C89 positional HOLD is still unchanged pending the separate
narrow-policy implementation and regression tests.
