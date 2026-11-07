# vb3dec: author credit and upstream feedback

**Jamie McPeek — [vb3dec](https://github.com/jrmcpeek/vb3dec)** is the
VB3 P-code and form decompiler that enabled much of the original software
recovery. We credit its author prominently at the top of the project README.

The following findings are **potential** decompiler enhancements rather
than historical application bugs. They come from a compiled third-party
VB3 binary and need a shareable minimal reproducer before being treated
as proven general defects:

- Adjacent `Case` arms emitted as separate empty branches. VB3 has no
  C-style fallthrough; shared actions need grouped `Case` conditions.
- Property resolution in some control arrays returned `Visible` instead
  of `Enabled` for the actual control type. For example,
  `0xC009 = Enabled` for CheckBox/Label and `0xC008 = Enabled` for
  TextBox/ComboBox.
- Binary file `Open`, `Get`, `Put` and `Close` statements sometimes
  appeared without their operands.
- Array bounds and object-parameter types required manual source review
  before the original VB3 compiler accepted the project.

We attempted to open a GitHub issue through the linked integration, but
GitHub returned **403 Resource not accessible by integration** for
`jrmcpeek/vb3dec`. No issue has been posted by this project.

A detailed, respectful issue draft without proprietary executables or
derived source is retained in the private v26 research package. For a
maintainer discussion, use:
https://github.com/jrmcpeek/vb3dec/issues/new

The confirmed Descent I laser-level conversion and Level/Lives offset
anomalies **are present in the historical original P-code**. They must
**not** be reported as decoding defects of vb3dec.
