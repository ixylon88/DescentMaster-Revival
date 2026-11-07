# Private v26: readable VB3 candidate with isolated historic fixes

**Historic author:** Scott Early / StarPoint Software.
**Decompiler:** Jamie McPeek — [vb3dec](https://github.com/jrmcpeek/vb3dec).

The private research package (NOT uploaded to GitHub) now retains **two
separate copies**:

- **v25 historical-behavior baseline:** byte-for-byte unchanged from the
  last private compilation candidate, with all historical behavior retained.
- **v26 readable/corrected fork:** explanatory names mapped from recovered
  symbols plus three isolated proposed historic behavior fixes.

The readable names are project-created **aliases**, not recovered original
names. The exact mapping and a minimal technical diff are included only
with the private research package pending rights review.

## Specific proposed corrections

| Game variant | Field | Historic behavior / offset | Proposed v26 |
|---|---|---|---|
| D1 shareware and registered | Laser level | GUI save uses `ListIndex + 1`, making an unchanged level advance | Write `ListIndex` |
| D1 registered | Level byte | Relative offset `0xE5` (Lives) | `0xE6`, absolute `0x13E6` |
| D1 registered | Lives byte | Relative offset `0xEE5` | `0xE5`, absolute `0x13E5` |

The D1 registered save-file player structure begins at `0x13BD`.
The original P-code uses the suspicious offsets; these are **historical
application behavior**, not errors in `vb3dec`.

The tester confirmed that an unmodified D1 laser level increments in both
the original program and the earlier VB3 reconstruction. Corrected v26
behavior remains a **proposed patch** requiring a fresh user-side VB3
compiler and runtime test.

## Validation boundaries

- **12 local synthetic and structure tests** passed for private v26,
  including byte-exact regeneration of the two-file technical patch and
  identifier-only transformations.
- Neither private v26 nor any historic derived source is distributed here.
- The observed Descent II read/write behavior is deliberately unchanged.
- Other suspicious offsets were not corrected without stronger evidence.
- For user-side testing, only disposable save copies should be edited.
- Original resources, derived program source and personal saves are not
  appropriate for public uploads without rights review.

## Next steps

1. Compile the private v26 project in VB3 (startup selection must be
   explicitly set to `Sub Main`).
2. Verify D1 Level, Lives and laser values both before and after a save.
3. Check that D2 remains unchanged after saving without edits.
4. Keep the historical reconstruction and modernized/editor patch versions
   separately versioned.
