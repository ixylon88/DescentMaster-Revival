# First live DOS AI visibility witness: isolated source overlay

Continues [PR #296: exact DOS FVI witness sites and ABI](D1_DOS_FVI_WITNESS_SITES.md)
and #54. This is a staged, **not yet target-compiled or executed**
research adapter. It does not duplicate game code in this repository,
change game behavior intentionally, fix a DOS bug, modify a DOS or
Win64 branch, or define the logical save-state diff.

Pinned sources: historical
[f6fb1c30](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1),
reference build
[dc623d63](https://github.com/ixylon88/Descent/tree/dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac).
The Descent source repository is separate/private; the public research
repository contains only independent instrumentation helpers, source
anchors, and test fixtures, not a copied full game translation unit,
executable, game assets, saves, or private traces.

## 1. Isolation and ABI

[prepare_d1_dos_ai_witness.py](../../modern/tools/prepare_d1_dos_ai_witness.py)
requires exact raw Git blobs from both immutable source trees. It checks
11 historical files (AI.C, FVI.C, GAME.C and headers defining object,
caller context and FVI layout) and three build-profile/patch blobs.
It applies the two pinned reference patches only to those supplied
files in a temporary directory, then uses the reference recipe's
CRLF, Ctrl-Z and include-case normalization. This matters because the
reference-comments patch inserts comments before FVI and GAME functions;
historical line numbers are not the normalized line numbers. Source
anchors must be unique and matched inside the specified functions.
The overlay modifies only generated AI.C, FVI.C and GAME.C, and
includes independent diagnostic files. Originals are never written.
A missing anchor, mismatched Git blob, colliding output or input/output
tree overlap is rejected. Do not copy the generated private source
overlay into the public research repository.

With a separately completed reference build, the optional relink path
checks the 11 normalized input files against the reference build tree,
compiles [d1_dos_fvi_abi.c](../../modern/tools/d1_dos_fvi_abi.c)
with the actual same Watcom flags and actual game headers, and recompiles
only the three modified main modules and the diagnostic module.
The ABI translation unit asserts 24 widths, sizes and offsets,
including packed query size 26 and result size 448. It is not linked
into either executable. The reference response-file order and libraries
are retained; the three main objects are replaced by the corresponding
new objects, and a single new adapter object is added. The original
library/object inputs are read only. The new response file, map and
DESCWIT.EXE are in the separate overlay output. SHA-256 of baseline
executable and retained/replaced link inputs is checked before/after
the link. The manifest records file hashes, selected configuration and
build status. This checks isolation and identity of selected inputs;
it does not prove that every supplied baseline object was built from
the claimed source, toolchain binary provenance or gameplay equivalence.
Use the pinned reference build recipe, not an arbitrary set of objects.

The optional Watcom relink is **not executed in this environment**.
A successful future link is not a game test. The next acceptance
step is the real target ABI compile and inspection of compiler/link
output and disassembly/map; then the no-data startup check and
controlled gameplay experiments. Do not run a staged-only overlay.

## 2. Narrow caller experiment

The selector is compiled into the diagnostic, not game code
configuration: positive normal level (default 1), minimum raw FrameCount
(default 0), robot slot (-1 = any, default). The first matching actual
ordinary single-player, non-demo, FMODE_GAME robot caller is consumed,
including an unexpected fallback. There is no artificial invocation,
no timer call, no new RNG operation, no retry forced. It is a selection
condition, not an assertion that the same robot or frame is reached
in two runs. Capture records actual frame, game time and frame time
as signed raw fixed-point/integers, difficulty, robot slot/signature/type,
and checked player slot/signature/type if available. Player identity is
sampled at entry, not guaranteed to be the later comparison operand.
The current selector does not match a signature or per-frame occurrence
in advance; repeatability needs the recorded identity and external
case inputs. No output target point is read.

| Source anchor (historical lines) | Event |
| --- | --- |
| [AI.C:993–1009](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L993-L1009) | Locally selected caller, context, robot/player identity; original same-position/located/fallback branch tagged 0/1/2, after existing operations. |
| AI.C:1010–1016 | Effective p0/p1 x/y/z (raw incoming fields), radius 16384, startseg, signed slot and flags 3. This is after possible muzzle correction. The actual wrapper call remains the original call. |
| [FVI.C:881–918](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L881-L918) | Armed wrapper start; BAD_P0 literal kind plus claimed startseg, no pass. Otherwise first-pass entry with native visited count and cumulative counter, then actual returned kind and reported room. |
| [FVI.C:930–944](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L930-L944) | Optional zero-radius pass sibling, with actual native counters (not reset by the observer), own return kind and reported room. No claim that retry kind becomes public kind. |
| [FVI.C:990–1001](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L990-L1001) | Public native kind and reported room after original assignments. Geometry, normal, side and object origin not established. |
| AI.C:1021–1033 | Actual native return branch 0/1/2; dot and input FOV only on reached clear branch. Blocked branch has absent dot/FOV. Never re-evaluate agitation threshold. |
| [GAME.C:2836–2857](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2836-L2857) | Existing close_game cleanup is followed by a single delayed export. No file I/O in gameplay capture. |

The initial adapter is **boundary-only**: it does not claim per-visit
scope, wall/object candidate, segment-list, restoration, or geometric
output-point provenance. It does not read any hit-point at result
boundaries, side, wall normal, object result or path list.
The raw kind/room reflect executed native scalars, not certified
geometry, and originally undefined execution remains undefined.
This limit specifically respects existing
[FVI-03 #38](https://github.com/ixylon88/Descent/issues/38),
[FVI-04 #36](https://github.com/ixylon88/Descent/issues/36),
[FVI-05 #39](https://github.com/ixylon88/Descent/issues/39),
[FVI-06 #37](https://github.com/ixylon88/Descent/issues/37),
[FVI-07 #49](https://github.com/ixylon88/Descent/issues/49) and
[visited bound #7](https://github.com/ixylon88/Descent/issues/7).
No new independent DOS error discovered. Win64 observer work remains
in existing [audit #178](https://github.com/ixylon88/Descent-Win64/issues/178).

## 3. Explicit local format and readback

The adapter deliberately reuses PR #296's bounded C89 ledger; two new
internal event kinds 23 CONTEXT and 24 FALLBACK are appended without
renumbering older kinds. Nothing changes observation v1. A local
D1WIT1 TSV has a seven-column header (magic, terminal state, record
count, open depth, selector level/minimum frame/slot), 9-column rows
(sequence, scope, parent, kind, mask, four signed words), and END
plus count. Values are decimal scalar words, never native binary
structures. Identity role 1 = robot, 2 = player; point role 1 =
effective p0, 2 = effective p1. Context mask 15 is level/frame/game
time/frame time; mask 3 is role 1/difficulty. Fallback is 0 same
position, 1 located, 2 fallback. Query = startseg/radius/robot slot/
flags. PASS = retry flag/radius/visited count/cumulative entry count.
SUB_RESULT and PUBLIC_RESULT = native hit kind/reported room; no
coordinate output. CALLER_RESULT = return/dot/FOV (mask 7), or only
return 0 (mask 1). The adapter stores a one-way diagnostic prefix in
static memory, not a gameplay branch input.

At cleanup export once to D1WIT.TSV in a **fresh disposable run
directory**; never put the instrumented executable in the original
install or use a directory already containing that filename. The
writer checks for a readable existing file and declines to overwrite
it; this is not a general atomic no-clobber facility. Export errors
do not modify game control flow. A missing output can mean the
cleanup wasn't reached, file I/O failed, or the game did not reach
init_game; it is not evidence that an AI phase was skipped or a
particular crash happened. IDLE with valid footer means the selector
was not reached before this export, not that no AI was ever executed.
A structurally valid but incomplete prefix is not a complete result.

[verify_d1_dos_ai_witness.py](../../modern/tools/verify_d1_dos_ai_witness.py)
validates byte-independent rows, sequence/scope parent, masks,
count/footer, first/retry sibling grammar, selected identity/shape,
public kind versus first-pass kind, and dot availability at actual
caller outcome. It accepts a labeled incomplete prefix without
inventing suffixes. It is a local research decoder, not a cryptographic
attestation, timing-equivalence check, geometric validator, or complete
observation-v1 adapter. A structurally valid export is not proof of
game correctness. Keep the executable and selector manifest with
each private capture; never use a trace without case/run provenance.

## 4. Reproduction

Use an exact Git archive or unchanged-byte export of the historical
tree and separate exact reference-build tree at the above pins.
No private data is needed for staging/host tests.

```sh
python3 modern/tools/verify_d1_dos_ai_witness.py \
  --historical /path/to/historical --reference /path/to/reference
python3 modern/tools/prepare_d1_dos_ai_witness.py \
  --historical /path/to/historical --reference /path/to/reference \
  --out /private/fresh/overlay --level 1 --frame 0 --slot -1
```

Staging emits private generated source and WITNESS.json with
status staged_only. Actual build (once compiler is available):
first perform the pinned DOS reference build exactly as
[documented](https://github.com/ixylon88/Descent/blob/dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac/docs/building.md).
Use a **new** overlay output (not the staged one) and additionally
supply `--baseline-build /path/to/out/dos --watcom /path/to/toolchain/watcom`.
Paths must have no whitespace and be outside input trees and the
public research checkout. The reference must have been built at its
canonical absolute path because the response file contains absolute
paths. Only the successful real compile/link will write status
compiled_not_run. Review commands.json and witness.map before using
the executable. No artifacts from this path should be uploaded to
the public research repository; the private reference repo may
eventually host a separately reviewed CI run.

After a successful build, a fresh private DOS run directory with
authorized game data and loader may be populated with DESCWIT.EXE.
Use a duplicate pilot/save, explicit single-player conditions,
same data hashes and selected replay/input, emulator version and
CPU/cycles, sound/network parameters and test level as baseline.
Record reference and instrumented executable SHA-256, source/patch
and toolchain pins, selector, actual frame, GameTime, FrameTime,
object signatures and complete external conditions. Test baseline
first; then repeat instrumented variant, exit normally to export,
and repeat enough times to compare reached selection and externally
observable outcomes. Use the existing no-data startup harness
separately before actual gameplay; no commercial resources are
required for that test. Do not interpret instrumentation timing as
original timing or a single match as equivalence.

```sh
python3 modern/tools/verify_d1_dos_ai_witness.py --trace /private/run/D1WIT.TSV
```

Only after target compile, target startup and completed ordinary
gameplay witness should additional FVI visit/candidate/write-level
provenance be added. If player/object identity or replay differ,
report non-comparability rather than force synchronization.

## 5. Executed locally, and missing evidence

Python 3.12.16 / GCC 14.2.0: 14 exact Git blobs validated; three
game module overlays prepared from the two actual reference patches;
original input blobs reverified; intentionally altered anchor
rejected. Independent native adapter and decoder scenarios
(optimized and non-recovering UBSan): one-pass NONE, two-pass
mixed WALL/NONE, BAD_P0 with no pass, IDLE, and incomplete open
wrapper. Ten cases, ten truncation rejections and ten no-overwrite
checks. The preceding #296 verifier also passes 9 exact blobs,
159 anchors, both 25-assertion layout models, 201691 buffer checks
per native build and packed freestanding i386 object compile.
All adapter tests are synthetic diagnostic API calls, not
original FVI/AI execution. No Watcom or DOSBox is installed in this
environment; actual native-header ABI compile, link of DESCWIT.EXE,
game startup, gameplay, target overhead and baseline equivalence
are outstanding. The optional target-build path has not run.

## 6. First actual isolated DOS/4G build and gameplay exports (PR #355)

The private 31 December 2026 evidence archive contains 63 manifest-covered
members, not executable binaries or resource bytes. Independent read-only
validation checks the log/manifest relationships, five artificial target
traces, two actual gameplay traces and four endpoint saves. It does not
rerun the compiler/emulator or authenticate absent files. Source/variant
identity is reported and internally linked:

- [Private experiment c0657e644498](https://github.com/ixylon88/Descent/tree/c0657e644498c5885f1079c2cbc84ac1bd9c4e89),
  [runner](https://github.com/ixylon88/Descent/blob/c0657e644498c5885f1079c2cbc84ac1bd9c4e89/tools/run_ai_witness_research.py);
  historical source f6fb1c30a06725b403dfa7db4b251ecea1c3efc1,
  reference dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac, public tools
  6c8e276c5858486366aece2051455518288ad5e9.
- Actual target build on Debian 13 x86-64, Python 3.12.16, Open Watcom
  2026-12-05-Build, JWasm 12e86e1a2beed3a5cecbcac3b30c13744a2371db,
  DOS/4G LE, packed -zp1, 386 register calling convention; DOSBox 0.74-3
  headless for data-free tests. This was native Linux, not WSL2. No
  private Actions. No new game assets in Git.

### I0: target qualification, including failed first build

I0a: packed ABI object compiled; overlay ai.c failed with Watcom E1139
(command line contains more than one file) on negative selector
`-dD1W_SLOT=-1`. I0b: six overlay compile/link commands exit zero with
identical ai.c argv, process-local `WCC386=-d+` as reported. The option
is in the environment, not argv. A minimal independent reported
reproducer is a four-line preprocessor guard:

```c
#ifndef D1W_SLOT
#define D1W_SLOT (-1)
#endif
typedef char guard[D1W_SLOT == -1 ? 1 : -1];
```

With that file in a disposable directory and wcc386 on PATH:

```sh
(unset WCC386; wcc386 -zq -bt=dos -mf -3r -zp1 -dD1W_SLOT=-1 -fo=test.obj minimal.c)
WCC386=-d+ wcc386 -zq -bt=dos -mf -3r -zp1 -dD1W_SLOT=-1 -fo=test.obj minimal.c
# same separately pinned checkouts and new output directory:
WCC386=-d+ python3 descent-dos-research/tools/run_ai_witness_research.py \
    --research "$PWD/descent-research" --out "$PWD/i0plus"
```

The first invocation was reported to fail with E1139 and the latter
to succeed without changing the negative selector or the source. The
private package reports equal reference and GFXCHECK digests across
the two builds, not a deterministic witness build (no successful
I0a witness). No new engine bug: this is a toolchain option-parsing
blocker for the research build, to track in [DOS #50](https://github.com/ixylon88/Descent/issues/50).
Do not normalize -1 to a different selector or silently change the runner.

Both reference/witness missing-data startup logs have the expected
missing DESCENT.TEX/TXB error and expected-exit status. Actual packed
ABI success and separate DOS/4G link reported. Graphics log: 1,990
checks PASS. The five target adapter exports independently decode:

| Mode | Result class | Records |
|---|---|---:|
| 0 | Complete, one pass, NONE | 19 |
| 1 | Complete, two passes, WALL | 23 |
| 2 | Complete, no pass, BAD_P0 | 15 |
| 3 | Not reached (valid IDLE) | 0 |
| 4 | Incomplete, two open scopes | 10 |

I0 RESULT gameplay_witness=not_run and WITNESS status compiled_not_run
describe the build boundary, not the later I1 observation. All five
decoded summaries match both JSON manifests. The missing-data witness
does not export a gameplay trace. The real target qualification gate
has reported positive evidence; reproducibility of repeated builds and
independent reexecution in this session were not established.

### I1: repeated actual boundary, not measured reference equivalence

Separate clean reference/witness launches ref1, wit1, ref2, wit2 with
a common actual save, stock mine 1, difficulty 2, matching asset/pilot/
loader/config hash reports and separately reported correct variant
executable identities. The actual common-save digest matches all four
input manifests, and normalized configs agree. Segment count 285 from
the independently reported retail resource count and reported equal
HOG/PIG identity; not inferred from the saves. Gameplay: Linux x64,
emulators DOSBox 8.5.3, Node 24.24.0, pngjs 7.0.0, SVGA S3, normal
core, 32 MiB, fixed 32000 cycles, 320×200. Same manual keys and host
pause intervals, not a fixed raw simulation schedule. Flight and
completion images inspected, all four exit status OK. Reference
manifests and post directory listings have no trace; witness listings
and archives match actual trace lengths. Both actual traces decode
with the exact pinned tool at 6c8e276 and the current dev tool, seven
dual decodes total with I0. Only aggregate observations are published.

![Retail respawn and target qualification evidence remain different lanes](../research/figures/d1-runtime-evidence.svg)

Both selected the actual caller in frame 11, robot slot/signature 8/8
(type 2), player slot/signature 0/0 (type 4), branch 1 **located**
(not invalid-origin fallback), effective start segment 16, radius
16384 = Q/4, flags 3. Exactly one native pass, no radius-zero retry;
native/public kind 1 = HIT_WALL, reported segment 8 **unqualified**.
Caller return 0, mask 1: dot and FOV absent, not measured zero.
The two complete 19-record traces differ first at context record 2
(GameTime 199666 vs 199664, FrameTime 2855 vs 2854; differences −2
and −1 raw), then effective target y at record 9 (difference +2 raw).
Other records agree. There is no reference internal measurement of
this caller or exact wall/side/normal/point/visit/list provenance.

Independently decoded endpoint table (raw times/energy/shields, Q=65536):

| Run | Segment | GameTime / local time (each) | Shield | Energy |
|---|---:|---:|---:|---:|
| Common | 0 | 157231 | 6553600 | 6389760 |
| ref1 | 12 | 601326 | 5744254 | 6389760 |
| wit1 | 12 | 600277 | 5744221 | 6389760 |
| ref2 | 12 | 599584 | 5744218 | 6389760 |
| wit2 | 12 | 594531 | 5743201 | 6389760 |

All five have lives 3, score/kills zero. Raw coordinates in the
private endpoint TSV independently checked against each saved player
object; the end positions differ. Even ref1/ref2 differ in raw time
by 1742 (0.026581 s), shield by 36 raw, and x/y coordinates. Pairwise
end differences are not an overhead measurement: live input alignment,
emulator timing, save effects or instrumentation influence remain
unseparated. Repeatability of **one selected decision** is established,
not equivalence of the complete simulations or non-interference.
I1 first actual selected boundary: reached and complete twice;
reference comparability/non-interference qualification **still open**.

The [follow-up tool](../../modern/tools/verify_d1_runtime_evidence.py)
validates 63 archive member digests, all five artificial target traces
and both actual exports with both exact decoders, four endpoint and
common projections, input/config/manifest links; deliberately altered
common input digest, unexpected reference trace and truncated trace
rejected. No archive member executed. No new DOS engine or Win64 defect.
Track [DOS #50](https://github.com/ixylon88/Descent/issues/50),
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178).
Next: I1 alignment/non-interference controls using separately
qualified scheduling, then I2 and higher case-specific observers;
do not widen the interpretation of this trace.

## 7. I1 replay and alignment qualification

[Detailed replay evidence and reproducible checker](D1_I1_REPLAY_ALIGNMENT.md):
four additional independent processes with matching declared host input
groups and exact shared start/configuration. Four actual selected traces
in total, three byte classes, one identical cross-series pair.
Later snapshots still differ even for that identical pair; all eight
retain the same 66 selected object identities. The build reports agree
on both final executable digests but 82 of 83 normalized baseline-link
input digests differ. Neither actual rebuild parity nor observer
non-interference is established. I1 native alignment remains open;
I2 may proceed as a separately qualified exploratory observer.
