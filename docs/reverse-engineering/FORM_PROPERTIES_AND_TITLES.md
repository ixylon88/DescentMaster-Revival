# Form properties: original evidence versus revival behavior

The original application and reconstructed VB3 program should be described
separately from convenience changes to the experimental build.

## Icon assignments

The historical P-code uses the **form-property identifier `0xC023`** in the
form-transition logic. The VB3 form-property mapping identifies this as
`Icon`, **not** `Caption` (whose form-property identifier is `0xC000`).

The decompiler produced incomplete assignments to the target form's `Icon`
property. The experimental VB3 reconstruction initially encountered an
`Invalid property value` error. Commenting out two icon assignments did not
by itself resolve that runtime error; later diagnostics exposed other
problems in initialization and array handling. The precise cause of that
original `Invalid property value` remains unproven.

The tester additionally observed that the corresponding destination forms
**did not show their own icons in the historical executable either**. This
must be recorded without assuming whether the original author intended icon
inheritance, or whether any particular visual behavior was a historical bug.
The tester successfully supplied form icons directly via form declarations
in a local experimental VB3 build. This is an implementation choice, not a
claimed restoration of the original form resources.

## Window titles

The program sets a global string to the historical application title during
startup. In the recovered form code, some form-event routines copy this value
to local variables, but no matching assignment to the form's `Caption`
property was identified there.

Experimental runtime version v23 adds a `Me.Caption = gv0016$` assignment to
three forms, making window titles visible. This is a **deliberate usability
improvement**, not evidence that the historical icon-property operations
were really title assignments. The two problems are independent.

## Disabled fields versus hidden fields

For the unavailable game-variant controls, the original P-code uses property
identifiers resolved as **`Enabled`** for the relevant types:

- `0xC009`: `Enabled` for `Label` and `CheckBox`.
- `0xC008`: `Enabled` for `TextBox` and `ComboBox`.

Earlier `vb3dec` output incorrectly mapped four assignments to `Visible`.
The experimental v24 update changes these to `Enabled`; disabled controls
should remain visible and greyed out. This correction is supported by the
original property identifiers, though this particular v24 display change
has not yet been explicitly confirmed by a fresh user runtime screenshot.

## Classification

| Item | Classification |
|---|---|
| Original icon property ID `0xC023` | Original P-code fact |
| Absence of displayed icons in destination forms in original | Tester observation |
| Incomplete icon-assignment operands | Decompiler/reconstruction limitation |
| `Me.Caption = gv0016$` | Revival convenience change |
| `Visible` -> `Enabled` for variant-specific controls | P-code-supported decompiler correction |

No historical binary, recovered third-party form, game data or personal save
file is reproduced by this note.
