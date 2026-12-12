# Startup P-code evidence (private research v12)

**Original program:** Scott Early / StarPoint Software. These notes document
observations from a binary originally compiled for Visual Basic 3; they are
not the lost original BASIC source.

## Byte-exact findings

The original procedure descriptor `0x01E0` resolves to
`Module1.sub00B9`; its extracted P-code is **172 bytes**. The analysis
identified the following instruction sequences:

| Procedure-relative byte offset | Decoded token / operands | Observation |
|---|---|---|
| `0x0002` | `4AA7 0076; 4C09 C002` | Read unknown object property |
| `0x0010` | `75EF` | `Right$` |
| `0x001E` | `3503` | `If` |
| `0x0022` | `4AA7 0076; 4C09 C002` | Read same object property |
| `0x0030` | `35FE` | `Else` |
| `0x0034` | `4AA7 0076; 4C09 C002` | Read same object property |
| `0x0062` | `62DD 0003 0218` | Call a three-argument procedure (loader `sub00C1`) |
| `0x006A` | `389A` | Original application title literal |
| `0x00A2` | `4A2A` | `Load` initial form |

The two inline path-separator literals are one backslash each. The original
title is *Descent Master Saved-Game Editor V2.0*. This is consistent with
initializing a directory, loading the supported-game list and opening the
main selection form.

## Evidence and inference remain separate

The decompiled statement `l0076.hWnd` is not reliable: its object type is
unresolved, and this value is used in string path processing. In
[Jamie McPeek's vb3dec](https://github.com/jrmcpeek/vb3dec), the
`0xC002` property can resolve to `hWnd` for a form, but **the numeric
property ID is interpreted in the context of the object type**.

The candidate expression `App.Path` is consistent with the program's
path handling; **it has not been proven** by `0xC002` alone. We therefore
do **not** replace `l0076.hWnd` silently in the reviewed BASIC.

## Verification

The private research archive `DescentMaster_ReverseEngineering_v12.zip`
includes a read-only, byte-checked startup extractor and ten additional
regression tests. Across the archive **109 tests passed**; all 44 P-code
procedures were independently checked against the original EXE.

These are local research tests, not GitHub Actions checks. The archive
includes historical third-party material and must not be blindly committed
or publicly distributed. No original EXE, runtime, decompiled BASIC, or
private save file is included in this repository.

To resolve the symbolic name, inspect VB3 object/member metadata or try a
controlled VB3 compiler/runtime experiment.
