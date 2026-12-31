# D1 DOS I1 replay: selected-boundary repeatability versus reference alignment

Research follow-up to [I0/I1](D1_DOS_AI_BOUNDARY_WITNESS.md) and
[#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
The original four processes from #355 and four later replay processes are
qualified together here. These are DOS/4G target binaries in DOSBox,
not the retail executable, nor Win64 gameplay. The original signed
retail reference lane remains separate. Only private exports were read;
no game executable, original resources, pilot, images or raw traces are
published or executed by the checker.

## 1. What is actually aligned?

Each series contains two independent baseline processes (ref1/ref2) and
two witness processes (wit1/wit2). The same initial mine-1 save is
byte-identical across both series. For each corresponding role, the
seven external input identities (DOS extender, configuration, HOG,
PIG, pilot, start save and role-specific executable) and session
configuration match exactly in the supplied manifests. The start save
bytes are present; the other input digests are recorded claims.
The later runner removes manual transcription from the declared input
schedule. The original interactive transcript and later per-flight JSON
normalize to all **12** identical host action groups, including key
hold/release, wait, save readback and normal exit. The pinned runner's
route agrees. Seven input **files** are not seven host action groups.
The repeat capture validates drive readback lengths, normal exit markers,
save table rows from actual bytes, and reference trace absence. The
private contact sheet shows comparable mine/flight/hall views and
DOS exit in all four later processes; it is a visual sanity check only.

A host wall-time wait or key-hold duration is not a native simulation
frame index. Neither the uninstrumented binary's internal chosen caller
nor its exact native frame timing is recorded. Host pause/readback
does not establish native event alignment. This is a repeatability test
with matched declared inputs, **not** a controlled paired estimate
of observer interference.

## 2. Selected boundary, four complete actual exports

The current and pinned original decoders agree on each trace. Each
has 19 records, including the located branch (1), first selected caller
at frame 11, robot slot/signature 8/8, player 0/0, start segment 16,
radius Q/4 = 16384, flags 3, exactly one FVI pass. Native result kind
1 (HIT_WALL), reported segment 8 is unqualified; no second pass.
Caller 0 with mask 1: dot and FOV are absent, not zero. No wall
side, normal, point, internal visit or actual reference decision
is established by those records.

| Actual trace | Complete records | Exact equivalence class |
|---|---:|---|
| Initial wit1 | 19 | A |
| Initial wit2 | 19 | B |
| Replay wit1 | 19 | C |
| Replay wit2 | 19 | A |

Three distinct byte strings; initial wit1 and replay wit2 are
byte-identical, including header/footer. The only varying records
across the entire set are 2 (GameTime = 199664, 199666 or 199667;
FrameTime = 2854 or 2855) and 9 (target y = -30903, -30902 or
-30901). All other 17 records agree exactly. With Q = 65536,
the GameTime range 3/Q is about 45.8 microseconds of **simulation
time**, not elapsed observer overhead; target-y range 2/Q is a
fixed-point spatial quantity. The selected visibility outcome is
repeated, not merely the trace shape.

## 3. Later saves do not follow from the selected trace

All eight endpoints are mine 1, segment 12, 3 lives, score and both
kill counters 0, energy 6389760 raw; the reactor remains intact.
The shared initial save and all endpoints have the same 66 selected
object identities (slot, signature, type, id): 39 robots, 24 pickups,
2 hostages, 1 reactor. Across endpoints, all decoded non-fireball
slot/signature/type/id/segment/flag records agree. This checks an
identity/segment/flag projection, not full object state or liveness.
Seven endpoints carry one fireball record; replay wit2 carries two,
one with OF_SHOULD_BE_DEAD set. Initial ref2 also differs in fireball
segment. These snapshots alone neither establish an incorrect
lifetime nor isolate the reason for the difference.

| Series | Reference time (raw) | Witness time (raw) | Witness minus reference |
|---|---:|---:|---:|
| Initial 1 | 601326 | 600277 | -1049 |
| Initial 2 | 599584 | 594531 | -5053 |
| Replay 1 | 598327 | 601403 | +3076 |
| Replay 2 | 600664 | 595554 | -5110 |

The four reference times span 2999 raw (~45.76 ms); the four witness
times span 6872 raw (~104.86 ms). The sign changes across pairs.
Reference shield range [5744210, 5744362] spans 152 raw; witness
range [5743201, 5744221] spans 1020 raw. Later x/y also differ.
Even the two runs with identical selected trace have a later
replay-minus-initial time delta -4723 raw (~-72.07 ms) and shield
delta -843 raw (~-0.01286 HP); neither endpoint is identical.
The differences are neither proof of an instrumentation effect nor
proof that no such effect exists. There are too few unaligned
observations for a statistical equivalence or overhead claim.
The coarse retained-object milestones are useful for comparing
logical DIFF semantics, but not a full equality contract for a
save editor or port.

![Identical selected trace, divergent later saves](../research/figures/d1-i1-replay-alignment.svg)

## 4. Build provenance: final and intermediate claims differ

Original experiment [c0657e644498](https://github.com/ixylon88/Descent/tree/c0657e644498c5885f1079c2cbc84ac1bd9c4e89);
replay experiment [01ef2ff74fb4](https://github.com/ixylon88/Descent/tree/01ef2ff74fb410b65e70b702272f0219043c19e6).
The [commit comparison](https://github.com/ixylon88/Descent/compare/c0657e644498c5885f1079c2cbc84ac1bd9c4e89...01ef2ff74fb410b65e70b702272f0219043c19e6)
is one commit affecting research documentation, review tool and its
tests, not the compiled source. RESULT/SOURCE reports are equal
apart from their experiment/source commit; witness manifests agree
apart from the baseline link-input map. Normalize link names relative
to the baseline tree rather than comparing absolute/relative host
paths. All 83 relative names match; **82 recorded intermediate
digests differ, one agrees**. Nonetheless both role-specific final
executable SHA-256 values are reported unchanged. This is not a
contradiction in byte equality claims at different artifact boundaries,
but the differing intermediate provenance requires clarification.
Neither intermediate nor final binary bytes are in these exports.
No direct byte-for-byte rebuild was performed here, and the cause
of the intermediate differences is not established (e.g. do not
assume timestamps or path embedding). Keep the build question under
[DOS #50](https://github.com/ixylon88/Descent/issues/50), not a newly
asserted historical engine bug.

## 5. Reproduction and limits

Keep the two original archives privately; do not copy any payload
into the repository. The replay producer is pinned to
[Win64 38ea24edba, witness_flight.cjs](https://github.com/ixylon88/Descent-Win64/blob/38ea24edbaeae6877a8ee305f0470ee55dffa915/tools/diagnostics/dosbox/witness_flight.cjs)
(blob 6c24ad72de9aa3eb7e3f6e099d73b0eb57bc3b3f);
see the matching
[witness_report.py](https://github.com/ixylon88/Descent-Win64/blob/38ea24edbaeae6877a8ee305f0470ee55dffa915/tools/diagnostics/dosbox/witness_report.py)
and its repeat mode for the private producer workflow. The new
checker is separate and read-only; it does not rerun DOS. Checkout
the pinned original two decoder tools from DMR
[6c8e276c5858](https://github.com/ixylon88/DescentMaster-Revival/tree/6c8e276c5858486366aece2051455518288ad5e9/modern/tools)
in a separate directory; their blob hashes are validated by the
prior evidence verifier. Supply the actual pinned Win64 runner file,
not a reconstructed route.

```sh
python3 modern/tools/verify_d1_i1_replay.py \
  --original "$PRIVATE_I0_I1_ZIP" --replay "$PRIVATE_I1_REPLAY_ZIP" \
  --pinned-tools "$PINNED_DMR_TOOLS" --win64-runner "$PINNED_WIN64_RUNNER" \
  --negative-controls
```

Actual run with Python 3.12.16: 63 + 48 manifest payloads, original
I0 five synthetic target traces plus four actual selected boundary
exports (nine dual-decoder checks), eight endpoint projections and
shared start, matched route/config/input identities and six deliberate
negative controls (config, route, reference trace, seed, link digest,
truncation) PASS. Optional private contact sheet uses Pillow 13.0.0.
No private image/digest/identifier is needed in this document.

## 6. Next qualification gate

1. Keep unmodified baseline-only A/A controls, repeat from the exact
   same seed. Define a shared external observation boundary with
   explicit native-frame and raw time evidence where possible. If
   internal observation is added to both roles, keep that common
   diagnostic baseline separate from the untouched baseline. Record
   the actual input consumption and frame schedule, not just host
   intent; compare state projections at matched milestones/ticks.
2. Repeat matching common diagnostics with selected observer off/on,
   report reachability, identities, pre-/post-state, exact clock
   values and actual mismatches. Do not repair mismatches by silently
   resetting clocks or coercing positions. If a separate deterministic
   scheduler is needed, label that as a modified diagnostic condition,
   not historical retail behavior. Wall-clock cost needs its own
   controlled measurement.
3. I2 and higher case-specific traces can be examined as scoped,
   exploratory observations independently of this gate. Do not
   declare them non-interfering simply because I1 repeats. Record
   missing fields, unqualified results, incomplete scopes and
   reference coverage separately.

I1 replay repeatability **observed**; native reference alignment,
non-interference and overhead **open**. Follow
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[DOS #50](https://github.com/ixylon88/Descent/issues/50) and
[Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178).
No newly established original engine defect or Win64 defect.

## Controlled clock follow-up (#361)

[Controlled I1 timing and I2 restore](D1_CONTROLLED_CLOCKS_AND_RESTORE.md)
qualifies a fixed virtual host schedule and two sampled/one blind
capture per variant. Native reference/witness divergence begins at
applied frame 2, before the selected frame 11. The matched pickup/robot
selector pair agrees through frame 11 then diverges at frame 12.
The external sampling-off controls match all shared exported bytes
under the pinned test clock; full native reference alignment and
general non-interference/overhead remain unqualified. A separate
post-NUL DGSS title serialization defect is tracked by DOS #127
and Win64 #284.
