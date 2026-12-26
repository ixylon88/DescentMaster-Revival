# DOS FVI witness: exact write sites, target ABI and first experiment

Refs #54, #293–#295; continues
[FVI field validity and nesting](D1_FVI_FIELD_VALIDITY_AND_NESTING.md).
This is a research-only capture contract and independent buffer prototype.
No instrumentation has been applied to Descent, no historical executable
has run, and there is no change to Win64 draft #185, observation v1,
the editor or the save format.

Sources: [historical f6fb1c30](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1),
[reference build dc623d63](https://github.com/ixylon88/Descent/tree/dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac).
The latter is an independent reproducible build recipe, not evidence that
the original retail executable was rebuilt or run by this PR.
Existing issues: [DOS #34](https://github.com/ixylon88/Descent/issues/34),
[#35](https://github.com/ixylon88/Descent/issues/35),
[#38](https://github.com/ixylon88/Descent/issues/38) (FVI-03),
[#36](https://github.com/ixylon88/Descent/issues/36) (FVI-04),
[#39](https://github.com/ixylon88/Descent/issues/39) (FVI-05),
[#37](https://github.com/ixylon88/Descent/issues/37) (FVI-06),
[#49](https://github.com/ixylon88/Descent/issues/49) (FVI-07),
[#7](https://github.com/ixylon88/Descent/issues/7) (suspected conditional
visited bound), and [Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178).
No newly independent bug is established in this step.

## 1. Target ABI, not a native memory dump

The historical [MAIN/MAKEFILE:8,42,45,117](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MAKEFILE#L41-L47)
uses `wcc386` and `wcl386 /l=dos4g`, unlike a 16-bit real-mode
program. The current [build recipe:14–15,142–152,169](https://github.com/ixylon88/Descent/blob/dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac/tools/build_dos.py#L14-L15)
uses `-bt=dos -mf -3r -zp1 -dNETWORK -dRELEASE -dNDEBUG` and
the DOS/4G linker system. In the reference
[ABI check:16–24](https://github.com/ixylon88/Descent/blob/dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac/tools/dos_abi_check.c#L16-L24)
byte packing, 2-byte short, 4-byte int/long/pointer and 12-byte
vector are compile-time requirements. The build's
[documentation:128–134](https://github.com/ixylon88/Descent/blob/dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac/docs/building.md#L128-L134)
explains why packing matters. Do not infer the original compiler's
exact output solely from a modern GCC layout.

The historical [FIX.H:72](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L72),
[VECMAT.H:156–158](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.H#L156-L158)
and [FVI.H:83–112](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.H#L83-L112)
supply the field declarations. Points and radii are signed 16.16 raw
fixed-point words (not converted floating point). The object number
in the query is a signed short, while the result object is an int.
Always preserve a signed sentinel such as -1.

| Native member | Packed byte offset | Width |
| --- | ---: | ---: |
| query p0 / p1 | 0 / 4 | 4 / 4 (pointer) |
| query startseg / rad | 8 / 12 | 4 / 4 |
| query thisobjnum | 16 | 2 |
| query ignore_obj_list | 18 | 4 (pointer) |
| query flags | 22 | 4 |
| **query total** | | **26** |
| info hit_type / hit_pnt | 0 / 4 | 4 / 12 |
| info hit_seg / hit_side / hit_side_seg / hit_object | 16 / 20 / 24 / 28 | 4 each |
| info hit_wallnorm / n_segs / seglist | 32 / 44 / 48 | 12 / 4 / 400 |
| **info total** | | **448** |

The test extracts only the declarations from the exact externally
supplied header blobs into a temporary C translation unit. GCC
`-m32 -ffreestanding -fpack-struct=1` checks all offsets/widths
above; the naturally aligned four-byte control has query offsets
20 and 24 at the last two fields and total 28. Both have info size
448; a matching result size is not proof of correct query layout.
These are independently compiled i386 **layout models**, not
Watcom-generated objects. The actual Watcom compile-only FVI
offset assertions and inspection of generated game code remain
explicit prerequisites to instrumenting the reference executable.

Do not use a pointer, raw native structure, padding, native endianness,
a host float or enumeration ordinal from Win64 as a portable record.
The eventual export must explicitly encode 32-bit words with a defined
byte order, a header/schema version, case/producer/branch identities
and a terminal status. This prototype does not implement the exporter.
DOS hit labels are 0 NONE, 1 WALL, 2 OBJECT, 3 BAD_P0; translation
into common semantic labels is later adapter work.

## 2. First selected query and its caller boundary

Begin with one reached AI visibility call only:
[AI.C:993–1035](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L993-L1035).
Do not generate a call just to obtain a sample. Take a chosen active
robot, in a known level and test case, and the actual produced query.
Preselect case and object identity (slot plus current object signature,
including the player identity); a slot alone is reusable. Record the
frame, observed in-game time and occurrence using the existing
producer context from #293; never add a timer query to FVI. An armed
observer must distinguish not reached, selected, incomplete and
complete; an unselected call is not a visibility result.

| Exact AI.C site | Observe / qualification |
| --- | --- |
| 998–1009 | Record only the already executed branch: initial same position, existing located segment, or fallback (1002–1005). Fallback changes pos **and** moves robot. Never call find_point_seg or move again. |
| 1010–1015 | After query fields are assigned, effective p0/p1 components (not addresses), startseg, signed thisobjnum, radius, flags, ignore-list absence. p1 is believed player position, not necessarily actual ship location. Record the already qualified robot/player identities from context. |
| 1016 | Enter wrapper, native return kind captured on actual return. |
| 1018–1019 | Publication of Hit_pos/Hit_seg: use only qualified point/segment from wrapper, not extra native bulk reads. |
| 1021 | Observe the chosen clear/blocked arm; object identity is used by this condition only on HIT_OBJECT, not on NONE. Player slot at this branch is the actual comparison target. |
| 1022,1024,1026/1029/1033 | Dot only on reached arm; record actual comparison outcome and returned literal 2/1/0. Do not recompute the shifted agitation expression for diagnostics. Blocked branch has no newly computed dot. |

Query radius = 16384 raw (=1/4 unit), flags = 3 (CHECK_OBJS and
TRANSWALL), null ignore list and no GET_SEGLIST. This minimal experiment
therefore deliberately cannot establish production player-physics
path-list correctness or alpha-texel sampling. It does exercise
object and wall branches if actually reached. Record query endpoints
at the call, not a predicted muzzle point from before fallback.

## 3. Native write and decision sites

All FVI.C references below are to the
[immutable historical source](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C).
Events are prospective, not observed DOS evidence. Scope entry/exit
are at actual execution boundaries; one wrapper contains first and
optional zero-radius passes as siblings; each pass contains its
root visit and recursive child visits. Parent acceptance is not a child
return. Keep pass ordinal and actual stack depth separate from
the monotonic native fvi_nest_count.

| FVI.C line(s) | Site / event | Minimum safe evidence |
| --- | --- | --- |
| 881, 890–893 | wrapper entry / RESET | Three written sentinel globals only. Neither normal nor side-segment reset. |
| 899–907 | BAD_START, wrapper exit | Actual guard arm, claimed start segment, p0, type 3, explicit inactive zeros and side-segment -1. No normal/count/list read, no pass. |
| 910–918 | first setup / PASS | Native visited count=1, cumulative count=0 and alternate room reset after real assignments; pass radius, startseg, root entry marker -2. |
| 1022,1037,1047–1053 | visit entry | Actual local cumulative ordinal and input startseg/entry_seg; after increment the counter differs from ordinal. No new stackavail call; slot0 only written under flag, count written independently. |
| 1056–1091 | OBJECT_WIN | No re-run of candidate predicates. Only after actual nonzero/nearer winner: candidate index, distance and qualified point. Sphere helper: zero-motion output at 678 can coexist with return zero; 707 and 711 are other output writes. Do not treat every return or prior candidate bytes as current contact. |
| 1094–1106 | MASKS | Effective wall rad after native alteration, startmask, endmask, centermask from actual assignments. Not an additional get_seg_masks call. |
| 1135–1149 | FACE | Actual branch (special or ordinary), side/face and returned kind if defined. A nonzero result alone is insufficient proof of point validity. See qualification below. |
| 1154–1164,1166/1228 | PORTAL | Actual assigned doorway flag and actual passable/blocked arm; do not call WALL_IS_DOORWAY or check_trans_wall again. No extra texture access. |
| 1175–1187 | VISIT | Actual child number and search outcome from existing loop; native visited count before/after real write, cap arm if it occurs. Do not index visited array; neither prevent nor repeat native write. Note #7. |
| 1187–1198 | child visit, then CHILD_DECISION | Native child return kind/qualified room, selected or rejected after actual distance test; point only with producer proof. |
| 1210–1211 / 1216–1217 | RESTORE | Distinguish reject (restore normal and object) from NONE (restore normal only). Record identities of write sites; raw global values only if their prior provenance is known within this query. No claimed restoration of side/side-segment. |
| 1234–1259 | WALL_WIN, GLOBAL_WRITE | Real winner: candidate distance, side, face and segment, normal only after corresponding existing compact/noncompact write; alternate segment vs local hit room follow the actual 1246 branch, independent side/object origin. |
| 1273,1276–1308 | SUB_RESULT, visit exit | Native cap/normal termination distinction, actual result kind/selected room and qualified output point. NONE 1279 takes input p1; non-NONE 1296 takes winner, which may be unknown if candidate producer is unqualified. Never infer geometric accuracy. |
| 920–928 | membership result | Actual selected branch and room after existing locate operation; no second locate. |
| 930–944 | optional RETRY_PASS, RETRY_COPY | Retry radius zero, *not* fresh native visited/cumulative state. Record own returned kind and room; point/room copied only at 941–942. No copying retry kind into first-pass result. |
| 947–955 | list finalization | Disabled for first AI case. No extra indexed access; defer player list witness and corrupt extent handling. |
| 990–1001 | PUBLIC_RESULT, wrapper exit | First kind, final room, point only with qualified producer; separate writes for side, side-segment, object and normal. Never substitute inactive, stale or unknown data with inferred value. |

### Point and global qualification

For the ordinary face helper, 502–513 only passes the computed point
to shape testing after the plane result; for the special edge helper,
611 discards the return from the line-line solver and 615 uses move_t.
FVI-03 (#38) already tracks this. A failed solver may not have written
one or both parameters (539–556). Do not read either parameter for
diagnostics after the unchecked call, and do not read a later point
merely because 648 wrote it or the helper returned nonzero.
A future, separate producer hook can capture the *actual* solver's
defined return and only the individual successfully written values;
this first witness conservatively omits points whose lineage depends
on an unqualified special path. No new call, no rewriting the ignored
result, no initialization of game locals. An already undefined game
execution is not made defined by a witness; if a branch itself depends
on such data, the trace is not proof of reproducible behavior.

Normal and side-segment have static storage, but storage initialization
does not prove a current wall. When the original code saves/restores or
publishes a global, an event may identify the assignment and preserve a
separate diagnostic provenance token. An unqualified operand must not
be loaded just to fill a token or record; mark unavailable instead.
Similarly, a point written by an unqualified producer remains
unavailable even after a later copying assignment. For restored globals
use an earlier qualified *recorded* token for the operand; do not
invent a fresh current-query producer. No implicit whole-record read
at either return, including BAD_P0.

## 4. Prototype design and boundaries

[probe_d1_dos_witness.c](../../modern/tools/probe_d1_dos_witness.c)
implements only a bounded in-memory ledger for a prospective single
selected call. It does not choose a game object, install hooks,
automatically maintain field lineage or validate game semantics.
One 36-byte record consists of sequence, scope, parent, kind,
validity mask (all unsigned 32-bit) and four signed 32-bit words.
Scope IDs start at 1 per case; 0 means no parent/root context.
Sequence starts at 1 and never wraps. The mask, not the physical
slot contents, governs presence; absent slots are zeroed in the
observer, and no absent source slot is read. In particular known
zero, known -1 and absent are distinct.

Proposed event payload convention for the first adapter (not an
implemented schema): QUERY uses startseg/radius/thisobjnum/flags;
POINT uses role (input p0, input p1, qualified candidate, public)
and raw x/y/z; IDENTITY uses role/slot/signature/type when known;
MASKS uses effective radius/start/end/center; FACE uses actual
solver arm/side/face/kind; PASS uses radius/visited count/native
ordinal/entry marker; VISIT uses child number/visited count/arm
and optionally native ordinal. Other kinds name site-specific
writes/choices, including return kinds. Exact site/role discriminants,
global operand references, input selection and exporter are **not yet
implemented**; repeated event kinds alone cannot identify a field writer.
Do not use these prototype records as observation-v1 input or a game
state/saved diff.

Static prospective budget (chosen for the first single-call experiment,
not an engine limit): 256 records = 9216 bytes, 16 open observer scopes
= 64 bytes plus metadata, stored outside the game stack. On the first
excess attempt, record or depth overflow latches separate FULL or
TOO_DEEP status; the prefix remains immutable, possibly with open
scopes. There is no overwrite, auto-close or guessed suffix. Exact
capacity with a genuine FINISH is complete; exact capacity without
space for the genuine FINISH is incomplete. An invalid API sequence
latches INVALID; COMPLETE requires the explicit finish after actual
caller completion with no open scopes. The prototype guards basic
scope balance but does not enforce the eventual per-site grammar.
Do not use observer status to influence the engine. No heap, callbacks,
game functions, clocks, file operations or logging in record routines.
No engine field initialization or reset. Only after the selected
call and a documented safe export point may a future exporter perform
I/O. If the engine terminates before export, lack of data is not
proof that the engine crashed because of a particular historical bug.

Compiler and hardware overhead still exist; the actual Watcom stack,
register usage, layout and timing must be qualified. The 16-scope
limit is intentionally independent of the historical traversal limit
of 100; overflowing the witness does not imply the native limit was
reached. Do not make a timing equivalence claim from the C89 tests.

## 5. First actual DOS witness acceptance plan (not executed)

1. Build an uninstrumented reproducible reference and a separate
   instrumented reference at the same pinned revision, patches,
   defines and toolchain. Verify target compiler offset checks and
   map/disassembly for the selected write and return sites. Keep
   historical, dev, patch15a and Win64 branches unchanged pending
   explicit review. Capture compiler/patch/executable checksums,
   emulator/CPU settings, level/data hashes, save slot baseline hash,
   difficulty, input replay, game tick/time/frame and producer
   identity/occurrence. No private save contents in this repository.
2. Start with a reached, no-fallback ordinary AI call: one clear and
   one obstructed witness on actual unchanged gameplay inputs if
   attainable, then one object-hit case; record the actual outcome,
   including any unexpected fallback or skipped query. Choose
   deterministic setup as far as the reference permits. First
   experiment avoids path list and extra texture sampling by flags.
3. At actual write sites compare wrapper type and qualified point/room,
   and caller result 0/1/2 separately. A wall/object semantic
   mismatch is not fixed by observer. Nested return versus parent
   decision, pass ordinal versus visit ordinal, global restoration
   and fallback must stay distinguishable. Use original outcomes
   as observations, not fixture expectations. If a branch is not
   reached, report not reached; do not manufacture a retry.
4. Compare uninstrumented vs instrumented common externally observable
   checkpoints (same selected frame/input and game state where
   qualified), repeat and vary emulator speed/frame conditions
   explicitly. Reject equivalence if timing or emitted gameplay
   outcomes differ; instrumented output is not an uninstrumented
   trace. Capture overhead/stack separately, outside hot path.
   A FULL or TOO_DEEP prefix is usable only through its recorded
   ordinal; an incomplete run is not evidence that later phases
   were absent. Verify export completeness and identity before
   comparing DOS with Win64.
5. Only after successful ordinary AI evidence, widen scope to rare
   native retry/global-mix cases and then the distinct player
   physics/list contract. Any unsafe original path (FVI-03, #7,
   FVI-06, FVI-07) remains existing audit/bug work; the research
   observer must not repair or knowingly consume unsafe data.
   Real runtime witnesses precede a proposed logical save-state
   diff and broader Win64 observer work.

## 6. Reproduction and executed results

Exact blobs and line anchors are embedded in
[verify_d1_dos_witness.py](../../modern/tools/verify_d1_dos_witness.py).
Supply raw historical and reference-build files (including CRLF and
DOS EOF in historical inputs) from the respective immutable revisions.
Use a git checkout/export with unchanged bytes; a converted source
tree is deliberately rejected. GCC must support -m32 and the native
UBSan runtime. No 32-bit host libc/linker runtime is needed; no
network/game data/DOSBox/Watcom needed for this specific check.

```sh
python3 modern/tools/verify_d1_dos_witness.py \
  --historical /path/to/exact/historical/export \
  --reference /path/to/exact/reference-build/export
```

Local tools Python 3.12.16 and GCC 14.2.0: nine exact Git blobs,
159 source anchors, two 25-assertion extracted layout probes,
packed and aligned i386; 201691 C89 buffer/structure/prefix checks
per native build (optimized and non-recovering UBSan); separate
packed freestanding ELF32 i386 compilation of the buffer prototype.
All pass. Prefix tests cover every length from zero additional
observations through a full buffer, unique scopes/parents, sibling
retry, masks 0–15, single valid scalar, depth limit, invalid sequence
and terminal immutability. They are synthetic records, not game
execution, not full provenance decoding and not Watcom validation.
