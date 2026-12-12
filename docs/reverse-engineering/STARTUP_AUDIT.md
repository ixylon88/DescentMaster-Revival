# Startup audit: open questions

The decompiled initialization routine `Module1.sub00B9` establishes an
application directory, loads configuration text from `DMLASERS.TXT`, sets a
window title, and loads the main selection form.

A suspicious expression in the current decompiler output is
`l0076.hWnd`, used as if it contained a directory string, although the
local object is not initialized by any recovered statement. The original
VB3 implicit `App.Path` property is a **plausible hypothesis**, not a
verified source-level recovery.

The private, technically reviewed reconstruction leaves that expression
untouched pending more P-code analysis or a VB3 compiler/runtime check.
This prevents an attractive guess from silently becoming an invented
historical fact.

Additional work: resolve the application-object property metadata, inspect
the startup descriptor and its cross-module data flow, validate form/project
resource compatibility, and compile/test in a controlled Windows 3.x setup.
Original save files must be copied before any experimental writes.

## Update from research archive v12

The original 172-byte P-code for `Module1.sub00B9` is now inspected at fixed
instruction offsets. Property accesses at `0x0002`, `0x0022` and `0x0034`
all use object variable offset `0x0076` and property identifier `0xC002`.
An `If`/`Else` normalizes a trailing backslash; at `0x0062` the routine
calls the three-argument list loader with descriptor `0x0218`. The title
literal and form `Load` are also confirmed.

This explains why the value is a path but does not recover the original
object identity or member name. In particular, `hWnd` is a type-dependent
rendering from the decompiler's property lookup, **not evidence that an
integer window handle was intended**. `App.Path` remains a candidate.

See [byte-level evidence and reproduction limits](STARTUP_PCODE_V12.md).
