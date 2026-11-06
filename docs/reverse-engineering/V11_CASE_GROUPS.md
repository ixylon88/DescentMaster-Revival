# Case-list reconstruction in the VB3 form code (v11)

## The issue

The historical Windows program uses event-driven Visual Basic 3. Its recovered
`GameSettings` module contains `Select Case` statements that dispatch on
numerical field indices: checkbox flags, numeric text fields, laser levels,
and GUI labels.

The current `vb3dec` output sometimes emits a sequence of adjacent
`Case` labels with no statement under the earlier labels:

```vb
Select Case FieldIndex
    Case 2 To 7
    Case 21
    Case 32 To 41
        ' A shared operation on the selected field
End Select
```

This is **not** C-style fall-through. In Visual Basic, a `Case` branch does
not automatically execute the next branch's statements. Therefore this textual
decompilation is not a faithful representation of the intended field dispatch.

The reviewed reconstruction groups the identical conditions:

```vb
Select Case FieldIndex
    Case 2 To 7, 21, 32 To 41
        ' The shared operation
End Select
```

## Scope and verification

Ten adjacent `Case` groups were repaired in private research archive v11,
affecting the form's value reading, field caption, visibility, and display
update procedures. No numeric indices, save-format offsets, bit masks, string
constants, or executable actions were intentionally changed.

The private research archive includes the untouched v10 source, a unified
v10-to-v11 patch, a separately regenerated human-readable version, and
regression tests over case membership for every integer from 0 through 255.
Its 99 Python tests passed, but **VB3 compilation and Windows 3.x execution
have not been performed**.

These notes document the reconstruction method only; this repository does
not embed historical or decompiled BASIC sources. A corrected decompilation
should not be confused with a patch for a verified bug in Scott Early's EXE.
