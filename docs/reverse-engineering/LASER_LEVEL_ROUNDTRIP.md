# Descent I laser level: historical round-trip anomaly

**Scope:** Historical Descent Master 2.0 versus the experimental VB3 reconstruction.
**Status:** The project tester reports that the original and reconstructed
applications show the **same** incrementing behavior when the Descent I laser
level is saved and read back. This is a runtime observation from the tester,
not an independent binary diff of the saved files.

## Relevant recovered control flow

The laser-level field has **field index 12**. Its GUI is a VB3 combo box.
The game's internal level uses zero-based values, while the text in
`DMLASERS.TXT` begins with decimal labels such as `1 - Laser 1`.

- **Read/display:** find a combo-box entry whose leading decimal number is
  the stored value **plus one**.
- **Write, Descent I** (variant indices `0`, `1`): save the **selected list
  index plus one**.
- **Write, Descent II** (variant indices `2`, `3`): save the **selected list
  index without an offset**.

For contiguous one-based labels, the above creates an asymmetry:

| Stored value before opening | Shown list entry | Descent I saved value | Descent II saved value |
|---|---|---|---|
| 0 | Laser 1 (index 0) | **1** | 0 |
| 1 | Laser 2 (index 1) | **2** | 1 |
| 2 | Laser 3 (index 2) | **3** | 2 |

Thus opening and saving a Descent I game without changing its laser level can
increase that field by one. For Descent II, the conversion is symmetric under
these tested assumptions. End-of-list behavior and special laser variants
need separate runtime tests and should not be extrapolated from this table.

## Evidence levels

1. **Recovered-code evidence:** The read/display path compares the leading
   list-label number with `stored + 1`; the save path uses `ListIndex + 1`
   for variant indices below 2 but `ListIndex` for indices 2 and 3.
2. **Tester observation:** The tester confirms matching behavior in the
   historical original and the experimental reconstruction. The tester also
   reports Descent II save files are readable and writable; no independent
   file-diff evidence was supplied for those saves.
3. **Independent regression model:** `tools/test_laser_level_roundtrip.py`
   uses synthetic labels/values and checks the consequence of the conversions
   without reading or writing any game files.

## Reconstruction policy

**Do not change the original-faithful VB3 reconstruction to hide this
behavior.** A historical bug reproduced faithfully is not a newly introduced
decompilation error. When a legacy patch or modern port is implemented,
introduce an explicit fix (for example a symmetric zero-based conversion),
with separate tests and versioning. Before enabling any corrected save writer,
verify the precise binary field and compare pre/post file hashes and changed
byte ranges using expendable save copies.
