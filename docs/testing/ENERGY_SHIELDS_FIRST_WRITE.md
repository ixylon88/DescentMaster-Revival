# Test plan: energy and shields in a verified NEW save copy (PR #17)

> **Historical test plan (PR #16–18):** The earlier **Save edited copy...** button
> is no longer shown in the current UI. These steps document the original
> milestone. For current builds, use **Save** with expendable copies and
> verify the automatically generated UTC backup; the exclusive new-copy
> writer remains covered by automated regression tests.


The first successful lives-only new-copy writer (PR #16) has been extended
without introducing an in-place Save. **The original file is always opened
read-only and never overwritten; an existing output file is refused.**

## Storage and numeric semantics

D1 DGSS v7 and D2 DGSS v22 both store the following fields inside the
player structure (identical relative offsets):

| Field | D1 offset | D2 offset | Representation |
| --- | --- | --- | --- |
| Energy | `0x13DD` | `0x16DD` | signed 32-bit, 16.16 fixed point |
| Shields | `0x13E1` | `0x16E1` | signed 32-bit, 16.16 fixed point |
| Lives | `0x13E5` | `0x16E5` | unsigned byte, 0 to 255 |

The editor **does not restrict** energy or shields to ordinary gameplay
limits such as 100 or 200. The limit is the *storage format* itself:
**-32768 to approximately +32767.99998**, inclusive.

Editable energy and shield values use a period as decimal separator and
**at most five fractional digits**, e.g. `150.50000`. A portable C89
integer-based converter rounds decimal input to the nearest 16.16 unit.
When a file is opened, input values are initialized directly from **raw
signed 32-bit values**, with five decimal digits sufficient to round-trip
every original fixed-point bit pattern without change. No locale-dependent
`strtod`, hidden percent scaling, or automatic clamping is involved.

A source-verified patch planner includes **only the bytes that actually
differ**, at most 4 + 4 + 1 = 9 bytes. The unchanged fields are not patched.
A single Win32 copy engine streams from an exclusively newly created target
(`CREATE_NEW`), flushes it, compares **every byte** with the original and
reopens the result for field verification. On failure it removes only its
own freshly created output. D2 remains restricted to the recognized
registered-style v22 layout; other D2 variants stay read-only.

## VM checklist for tomorrow

1. In a disposable VM, open a **copy** of a normal D1 save. Write down
   original Lives, Energy and Shields, and keep another safety copy.
2. Change energy to `150.50000`, shields to `175.25000`, and lives to
   `4`. Click **Save edited copy...**, choose a fresh `.SGx` filename,
   then reopen the new file. The original remains unchanged.
3. Reopen the source, leave all three editable values exactly as displayed,
   save **another uniquely named** copy. Its bytes must match the source
   entirely; the automated regression tests verify this.
4. Try an existing destination again: it must refuse to overwrite it.
   The original source path is also forbidden as a destination.
5. Test the newly generated file in Descent I using the appropriate player
   callsign/slot naming convention. Separately repeat the experiment with
   a **registered** Descent II v22 save whose charge footer was recognized.
6. Optional numeric edge checks on a disposable copy: `0`, `-0.5`,
   `300.12500`. Reject `40000`, `1,5`, or more than five decimals
   without creating a destination.

Only Lives, Energy, and Shields are writable in this PR. Weapons,
ammunition, cheats, inventory, score, special laser values, and all other
save bytes remain unchanged. No user game saves or historical binaries are
included in source control.

## CI acceptance

- Strict GCC C89 numeric parser tests, including **every 16-bit fractional
  pattern** and the signed 32-bit extreme values.
- C89 format, player-field, and exact patch plan tests for D1/D2.
- MSVC x86 and Open Watcom x86 native integration tests:
  byte-level comparison of both games, no-op copies, missing/invalid
  numeric inputs, destination collision, and unmodified original source.
- User confirmation of behavior in the actual game before merge.

Original format source:
[D1 PLAYER.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/PLAYER.H)
and [D2 PLAYER.H](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/PLAYER.H).
