# D1 minimal runtime caller observer: first Win64 implementation

Follow-up to [PR #289](https://github.com/ixylon88/DescentMaster-Revival/pull/289)
and the [capture-point plan](D1_VISIBILITY_CAPTURE_POINTS.md).
Implementation: [Descent-Win64 PR #185](https://github.com/ixylon88/Descent-Win64/pull/185),
base `4aeaec9d1e4cc07ff8a14881414dd2e1468e0a88`, tested head
`dce6440e3acd5841f3133166b3e6ed836d382244`.
This step executed the portable Win64 gameplay core on completely
synthetic inputs. It did **not** execute an original game executable
or a real mission, add native save fields, or change historical rules.

## Implemented scope

The initial observation window observes a single ordinary level robot's
actual local AI update boundary and routine RobotSight decision. A
native slot number is a selection, not a cross-run identity.
The observer is idle by default, explicitly enabled by developer code,
and has a fixed capacity of at most 64 records. No viewer/export
parameter has been added. The capture state is separate from gameplay
state and is not something to restore from a save.

A record is appended after a tracked early guard executes, or after
the routine sight decision is consumed. The caller's actual query
arguments (origin, endpoint, start segment, contact count, melee
argument) are available only for a completed reached caller invocation.
The consumer record has the estimate, direction, facing, actual
threshold, Boolean clear, cloak, previous label, resulting visibility
label and immediate goal. It can exist even if no sight query occurred
because the caller short-circuited. A pose-preview guard does not
assert that there were no other visibility queries. Boss, reactor,
homing, muzzle, pose-preview queries and inner recursive FVI remain
out of scope. An absent object update or incomplete invocation is
unknown, not a synthetic record.

| Window state | Evidence |
| --- | --- |
| Idle | Nothing started. |
| Recording | Bounded prefix so far; a full buffer is not yet a loss. |
| Stopped | Explicit end of window; retained prefix. |
| Overflow | An additional record could not fit; retain the prefix and stop recording, not the simulation. |
| Interrupted | Reset/rebinding terminated an active window; never silently start again. |

No timer read, allocation, I/O, extra FVI, doorway/texture call,
target scan or RNG call was added to the observed path. This is a
source/implementation property of the added capture operations, not
a universal timing or simulation-equivalence proof. The native
weapon update count is not DOS render FrameCount, an externally
aligned step or identity. No claim is made about a complete robot
trace outside the explicitly bounded window.

## Cross-engine comparison contract

The [v1 comparator](D1_VISIBILITY_OBSERVATIONS.md) is deliberately kept
unchanged. The caller-side native record cannot be emitted directly as
one v1 record without the external plan and context.

| Native observation | v1 projection when appropriately aligned |
| --- | --- |
| Executed guard that prevents routine call | skipped, with explicit guard label; no raw query/result. |
| Completed RobotSight caller invocation | reached; actual origin/end/start segment may be copied, internal fields not observed remain unknown. |
| NoPilot / InvalidDistance on routine short circuit | skipped for the FVI call; associated consumer decision belongs in separate metadata, because skipped v1 has no consumer payload. |
| Observed clear or blocked Boolean | Caller fact only. For AI sight, clear includes both no-hit and a player-object hit; false can represent other outcomes. Do not invent a raw hit type, point, normal, side, object or pass lineage. |
| Resulting label | Actual AI classification, project only for a truly reached call. |
| No observation, overflow tail, absent slot update or interrupted remainder | Unknown/missing; never skipped by inference. |
| Native counter, dt | Native diagnostic context; do not copy the counter into DOS FrameCount. Raw dt is known; external clock mapping has to be qualified. |

The current port's routine radius is a source-known property but not
a separately captured internal argument; contact count is not contact
identity or ordering. Flags/masks, visit list, FVI result provenance,
native GameTime, resource/inputs/profile manifest, stable logical IDs
and preassigned external anchors remain missing. This slice is not
a complete observation-v1 exporter. The intended mapping must first
pass case/profile/resource validation and preserve unavailable values.

## Local executed evidence

GCC 14.2.0, C++17, portable core, strict warnings:
`-Wall -Wextra -Wpedantic -Werror`. Exact detached source files verified
from the pinned Win64 base; local changed files verified against the
PR head above. The dedicated source fixture and CMake CTest
`robot-sight-capture` are linked in the implementation PR.

- Actual 32 ordinary robot/projectile updates, each repeated in four
  configurations: default idle, explicitly stopped, recording and
  overflow-limited. The first 30 selected updates reported interval
  guard; native frame 30 reached a blocked sight query. At each step
  publicly inspectable robot/ship motion, awareness/path, joints,
  shields, contact/weapon results and wall callback counts agreed.
- Separate invented open/opaque corridor encounters: actual caller
  parameters matched the fixture; open sight produced visibility 2,
  blocked sight visibility 0. Early animation/disabled-AI/no-radius
  guards had no query or consumer payload; no-pilot short circuit
  had no query but did have consumer label 0.
- Slot selection, invalid/reentrant begin, exact-capacity stop versus
  first omitted record, out-of-prefix access, reset/rebinding and
  no accidental continuation after reset checked.
- Source-header checker: 84 staged entries in the detached subset,
  3 methods passed. Existing DMR observation-v1 comparator: 49
  synthetic controls passed. CI is evaluated independently in each PR. Win64 [run 51845043973](https://github.com/ixylon88/Descent-Win64/actions/runs/51845043973) completed with failure: both jobs had empty step lists and empty available logs. No build/test execution or cause was established there. Implementation PR remains draft pending CI clarification.

Reproduction: [Win64 developer diagnostic notes](https://github.com/ixylon88/Descent-Win64/blob/dce6440e3acd5841f3133166b3e6ed836d382244/docs/robot-sight-capture.md).
No private inputs are needed for this fixture. Standard CTest
registration exists; local shell used GCC directly because CMake
was absent. No compiled-out binary comparison, direct RNG state/
call-count measurement, DOS timing, Windows package or real-mine
overhead measurement was executed. No new historical bug established
in this implementation step. Preserve the existing audits.

## Next increment

Integrate the explicitly aligned external context (case, resources,
profile, step and stable identities) and an independent projection
to observation-v1 without inventing fields. Qualify render-list
publication, native clocks and actual inner FVI entry/result capture.
After DOS equivalents exist, run the minimal natural reference case
and distinguish observer overhead from divergence. No source rule
correction or save-write authorization is implied.
