# D1 caller-observation alignment

This independent, read-only adapter advances the
[caller-observer contract](D1_VISIBILITY_CALLER_OBSERVER.md) without
changing the [observation-v1 comparator](D1_VISIBILITY_OBSERVATIONS.md).
It does not read a game save, instrument either engine, or authorize
editing. All currently executed records are invented.

## Native identity is not logical identity

In the pinned DOS reference revision
[`f6fb1c30`](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1),
[`MAIN/OBJECT.C`](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C)
(blob `abecf7abceb472073d56a69375a301185520a731`) initializes
`Object_next_signature` (1236), assigns a signature at creation
(1421), has an object-copy path (1514), and invalidates a deleted
object's signature (1554).
[`MAIN/STATE.C`](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L948-L970)
(blob `49acde87f394f336ab9167b3970d701ad7494204`) reconstructs
the next signature from restored objects. Neither a slot nor a
signature alone is a cross-run or cross-load logical identifier.

Win64 draft [PR #185](https://github.com/ixylon88/Descent-Win64/pull/185),
head `dce6440e3acd5841f3133166b3e6ed836d382244`, retains the selected
slot and native unsigned update counter, but not a generation witness
at each observation.
[`d1_robot_sight_capture.h`](https://github.com/ixylon88/Descent-Win64/blob/dce6440e3acd5841f3133166b3e6ed836d382244/src/core/d1_robot_sight_capture.h)
(blob `77ad44341daf6571a3b022859e586109567af5da`) and
[`d1_laser.h`](https://github.com/ixylon88/Descent-Win64/blob/dce6440e3acd5841f3133166b3e6ed836d382244/src/core/d1_laser.h)
(blob `5fb02000ac06eb95766e35da9592738cd7690754`) delimit that native
contract. Only an ordinary robot slot is selected. Internal FVI
results are still not captured. The following format requires additional
producer evidence; existing native rows alone are insufficient.

## External plan and independent run evidence

The schema-1 plan comprises:

| Field | Contract |
| --- | --- |
| `schema`, `case` | 1; external case label. |
| `context.resources` | Named SHA-256 manifest, including mission, level and gameplay resources; other roles may be included. Both producers must document what bytes each role covers and independently measure the corresponding content under the same manifest definition. |
| `context.initial_state_sha256` | Digest of an independently defined canonical logical initial state (including relevant player, robot, level and timing state). Not the native save-file hash; its normalization and acquisition remain external work. |
| `context.profile` | Rules label, difficulty (0–4), timing (`native` or `fixed`), presentation label. Profiles must distinguish any different rules, FPS cap/pacing, rendering and compatibility conditions relevant to the trial. |
| `anchors[]` | Independently assigned `tick`, semantic `anchor`, expected logical `source`, `input_sha256`, and `expected_dt` (raw 16.16 fixed-point integer for fixed timing, null for native). Tick denotes a driver-defined simulation step, never a render/update counter or elapsed wall time. |

A tick can contain distinct anchors; their input digest and expected
step duration must agree. The plan is ordered by tick, has unique
(tick, anchor) pairs and at most 512 anchors. The input digest covers
the independently observed applied input for that tick under an
agreed canonical input representation, not a copied planned value.
An anchor must be stamped at the equivalent dispatch boundary by the
producer; recurrences need distinct planned anchors. The adapter does
not derive these from proximity, slot, time, event order or native
counter. In the first slice, coordinates and level-segment numbers
are compared in their common caller-level representation; if a future
producer uses a different representation it needs a separately defined
mapping, not a numeric coincidence.

`plan_sha256` is SHA-256 of the entire restricted JSON plan serialized
with sorted object keys, compact separators (comma/colon), ASCII
escaping, no nonfinite numbers and no trailing newline. The same
procedure hashes the profile and resource objects for v1. Array
order is preserved. These digests bind declared evidence; they do not
authenticate or independently verify that evidence.

A schema-1 run contains `run_id`, engine (`dos` or `win64`),
implementation label, executable/build digest `build_sha256`, plan
digest, its own measured context, `epoch`, `bindings[]` and
`window`. Executable digests need not agree across engines. An epoch
is a single independently witnessed lifetime of the loaded simulation
and capture (no reset, restore, level switch or recorder restart).
The producer must start a new epoch when continuity is lost. No
cross-epoch rebinding is inferred.

Each binding specifies native `slot`, independently witnessed
`generation`, optional native `signature` and `type`, plan
`logical_id` and `evidence` label. The tuple (epoch, slot,
generation) identifies one native lifetime; the generation token
must not be reused for a different object within that epoch.
A binding must be one-to-one within the epoch and reference an
independently established correspondence (for example a known
initial level placement with distinguishing facts). A label alone
is not the evidence itself: retain the underlying witness privately
for review. A reused slot is a different object unless independently
bound; do not copy the old logical ID. Neither slot, type nor signature
provides sufficient correspondence on its own.

The window records one selected slot, status (`stopped`, `overflow`
or `interrupted`), limit (1–64), and retained `rows`. Overflow
requires a full retained prefix. A run contains at most 64 bindings
and 32 resource roles. Each row:

- `seq`: contiguous retained sequence from zero, and actual `epoch`.
- Nullable `tick` and `anchor` together; nullable observed
  `input_sha256`. Missing assignment is not inferred.
- `clock`: native `counter`, `dt`, `game_time` or null. DOS
  counter and GameTime are signed 32-bit raw values; Win64 counter is
  unsigned 32-bit and an eventual raw game clock may be signed 64-bit.
  Raw dt is nonnegative signed-32-range 16.16 for the declared caller
  contract. Counter wrap does not alter external tick.
- Nullable `source`: slot, generation (nullable if unwitnessed),
  native signature/type (nullable), reference status. Only a
  witnessed live/pending lifetime matching the binding, including any
  declared type/signature constraints, can resolve a planned source.
- `route`: reached, dead, animation-preview, inactive-behavior,
  materializer-path, no-pilot-radius, skip-count, interval, no-pilot
  or invalid-distance. Actual reached call has `query`
  (origin, target, segment, nullable contact_count and melee);
  reached or short-circuit call has `decision` (clear, visibility,
  nullable estimate, direction, facing, field, cloaked,
  previous_visibility and goal). Other routes have neither payload.
  Coordinates are signed integer triples in common 16.16 units.

## Projection and interpretation

If the context or plan digest differs, or an observed assigned input
or fixed-step duration contradicts the plan, the run is incomparable:
no v1 trace is produced. Missing input/dt witnesses, unassigned
anchors and unresolved lifetimes are instead unresolved rows.
No unobserved event is created. The adapter reports planned events
without a resolved record even if absent on **both** sides. A
known field difference can still be reported when coverage is incomplete.

For appropriately witnessed observations, compare by (tick, anchor)
using the existing v1 schema. Native slot/type/signature fields are
null in v1; resolved logical ID is available on reached calls. Native
DOS FrameCount and GameTime can be retained in v1; the Win64 counter
and Win64 game clock are **not** copied to DOS fields, even if they fit.
No equivalent Win64 GameTime semantics have been qualified. Exact raw
dt is retained; native-timing dt differences are observations, not
in themselves bugs. No clock is rescaled, unwrapped or inferred from
FPS. The original run is also returned unchanged in `native_run`.

Reached query endpoints, start segment and actual AI visibility label
are projected. Raw candidate identity, FVI traversal/result, radius and
flags are unknown; clear is not a raw FVI hit type. No-pilot and
invalid-distance short circuits project as skipped for FVI; their
actual consumer decision stays in native sidecar. Guards project only
when explicitly observed. Other consumer/contact facts stay in the
sidecar; v1 does not compare the entire native payload. An incomplete
report is not an engine failure, and observed-equal is not global
behavioral equivalence.

![Independent mapping of native identity and clock to an external plan](../research/figures/d1-visibility-alignment.svg)

## Executed evidence and limits

The adapter in `modern/tools/verify_d1_visibility_alignment.py`
exposes `--self-test`, `--example`, `--project PLAN RUN` and
`--compare PLAN LEFT RIGHT`. JSON input is bounded to 1 MiB per file,
strictly shaped, with duplicate keys and nonfinite numbers rejected.
Exit 0 includes valid incomplete/different/incomparable reports;
invalid input exits 2. See the reproduction commands below.

The invented example binds DOS slot 7/signature 37/update count 900
and Win64 slot 21/independently witnessed generation/update count 12
to robot-A and the same externally assigned step. One interval guard
and one reached call are retained; the third planned anchor is missing
on both sides. Local Python 3.12.16: 65 alignment controls passed;
49 unchanged v1 controls passed; file-backed example/project/compare
and duplicate-key/nonfinite negative CLI checks passed. The two DOS
and two Win64 source blobs above were verified on detached files.

This is not a verified exporter or a runtime experiment. No engine
code changed, real initial-state/input hashes, per-row epoch/generation
or actual DOS observations were produced. No new historical bug was
established. Next: qualify producer stamps and diagnostic export,
then acquire matching observations; qualify the inner FVI entry/result
and native game clock separately.

## Reproduction

From the repository root, no game data is necessary:

```sh
python3 modern/tools/verify_d1_visibility_alignment.py --self-test
python3 modern/tools/verify_d1_visibility_observations.py --self-test
work=$(mktemp -d)
python3 modern/tools/verify_d1_visibility_alignment.py --example > "$work/example.json"
python3 - "$work" <<'PY2'
import json, sys
from pathlib import Path
p = Path(sys.argv[1])
for k, v in json.loads((p / "example.json").read_text()).items():
    (p / (k + ".json")).write_text(json.dumps(v))
PY2
python3 modern/tools/verify_d1_visibility_alignment.py --project "$work/plan.json" "$work/dos.json"
python3 modern/tools/verify_d1_visibility_alignment.py --compare "$work/plan.json" "$work/dos.json" "$work/win64.json"
inkscape docs/research/figures/d1-visibility-alignment.svg --export-filename=/tmp/d1-visibility-alignment.png
```

[German research continuation](../research/D1_SICHTBEOBACHTUNG_ZUORDNUNG.md).
