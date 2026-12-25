# Native Win64 caller-window producer and independent bridge

Refs #291, #290, [Descent-Win64 PR #185](https://github.com/ixylon88/Descent-Win64/pull/185).
This increment qualifies the first producer on the experimental Win64
branch and does not change the production engine, DOS, or native saves.
The independent [alignment contract](D1_VISIBILITY_ALIGNMENT.md)
remains unchanged.

## Qualified native scope

At Win64 draft commit [`de9bcd47`](https://github.com/ixylon88/Descent-Win64/tree/de9bcd47f7972bf0e4f88f4d3de4bf648a481fe9),
see:

- [d1_robot_hits.cpp](https://github.com/ixylon88/Descent-Win64/blob/de9bcd47f7972bf0e4f88f4d3de4bf648a481fe9/src/core/d1_robot_hits.cpp):
  BindRobots establishes the level prefix, ResetRobots invalidates old
  lifetimes before reactivating the level prefix, and AdvanceRobots
  clears the active body on death without recycling the level slot.
- [d1_robot_offspring.cpp](https://github.com/ixylon88/Descent-Win64/blob/de9bcd47f7972bf0e4f88f4d3de4bf648a481fe9/src/core/d1_robot_offspring.cpp):
  AppendRobot appends dynamic objects after the level slots.
- [d1_homing.cpp](https://github.com/ixylon88/Descent-Win64/blob/de9bcd47f7972bf0e4f88f4d3de4bf648a481fe9/src/core/d1_homing.cpp):
  SetHomingTargets clears actual robot states; homing-only targets are
  refused by BeginRobotSightCapture.
- [d1_robot_contact.cpp](https://github.com/ixylon88/Descent-Win64/blob/de9bcd47f7972bf0e4f88f4d3de4bf648a481fe9/src/core/d1_robot_contact.cpp):
  consume a stamp at actual MoveRobots entry, not by inspecting frame_
  after the fact. Each selected active body's actual UpdateRobot copies
  the stamp if present. No eligible source means no row.
- [d1_robot_sight_capture.h](https://github.com/ixylon88/Descent-Win64/blob/de9bcd47f7972bf0e4f88f4d3de4bf648a481fe9/src/core/d1_robot_sight_capture.h):
  local non-wrapping uint64 capture epoch and level lifetime generation,
  bounded one-shot external tick/anchor/input witness. No prefilled
  plan values or gameplay decision mutation.
- [d1_robot_sight_export.h](https://github.com/ixylon88/Descent-Win64/blob/de9bcd47f7972bf0e4f88f4d3de4bf648a481fe9/src/core/d1_robot_sight_export.h):
  read-only JSON fragment, only after stopped/overflow/interrupted.
  No file writes, logical bindings or invisible FVI observations.
- [flight_simulation.cpp](https://github.com/ixylon88/Descent-Win64/blob/de9bcd47f7972bf0e4f88f4d3de4bf648a481fe9/src/core/flight_simulation.cpp):
  simulation ticks/actual 1092–1093 recurrence and dispatch order are
  distinct from D1Laser::frame_ advanced by projectiles. No producer
  driver for FlightSimulation is implemented in this increment.

A fresh capture without reset has a new capture epoch but retains
the native generation. Reset/rebind invalidates a prior capture and
clears a pending stamp. A failed validation before mutation need not
invalidate the capture; a failed rebind after mutation starts cannot
authorize an old lifetime. Scope is one selected active ordinary
level robot, not a boss, homing-only target or arbitrary generated
object. Generation is local to the D1Laser instance and qualified by
the independently observed run and epoch. The producer's `type`
field denotes native Win64 robot archetype ID, not DOS object type;
the signature is null. A pending row denotes the active body's
negative-shield death path, not a vacancy.

## Bridge

The exported native fragment has three keys: epoch, generation, window
(the alignment run's window payload). External metadata must supply all
run fields except window, and additionally the independently witnessed
generation. The bridge checks both lifetime labels and each actual row;
the native counter is not an external tick, Win64 GameTime remains
null. Neither logical binding nor external context can be inferred;
incorrect binding, missing input, missing anchor or changed conditions
follow the existing alignment policy. The bridge retains the native
window unchanged and does not infer a signature, fill an unstamped row,
or copy a plan value to a run. Keep the original fragment including its
generation even if zero rows were retained. No full diagnostic
authenticity or complete state/input codec is claimed.

```sh
python3 modern/tools/verify_d1_visibility_producer.py --self-test
python3 modern/tools/verify_d1_visibility_alignment.py --self-test
python3 modern/tools/verify_d1_visibility_observations.py --self-test

# Build the actual Win64 portable fixture at the exact pinned draft commit
# using the separate Win64 checkout; compiler GCC 14.2.0, C++17.
cd WIN64_ROOT
g++ -std=c++17 -O1 -Wall -Wextra -Wpedantic -Werror -I src -I tests \
    src/core/*.cpp tests/robot_sight_capture_tests.cpp -o /tmp/sight-capture
/tmp/sight-capture
/tmp/sight-capture --export > /tmp/robot-sight-window.json

# Return to this research checkout. The fixture mode computes the actual
# binary hash, declares the independently specified invented fixture and
# checks the real C++ export (does not derive bindings from its rows).
cd RESEARCH_ROOT
python3 modern/tools/verify_d1_visibility_producer.py --fixture /tmp/robot-sight-window.json /tmp/sight-capture
# Independently prepared metadata/plan (generic file-backed entry points):
python3 modern/tools/verify_d1_visibility_producer.py --join META FRAGMENT
python3 modern/tools/verify_d1_visibility_producer.py --project PLAN META FRAGMENT
inkscape docs/research/figures/d1-visibility-producer.svg --export-filename=/tmp/d1-visibility-producer.png
```

Local actual portable C++ fixture at the draft commit: 32 simulation
updates, four diagnostic modes (enabled now stamped); observed public
movement, AI, contact, weapon and wall callback values agree. Actual
clear and blocked sight and explicit guards, bounded prefix, one-use
stamp, reset, rebind, capture restart and homing-only rejection pass.
Source header checks: 3 methods, 85 staged subset entries. Local
detached exact sources; 73 unchanged compiled source/header inputs
(including the collision fixture) match pinned Git blobs; 9 changed/
new files independently matched to the draft commit before handoff.
Python 3.12.16: 20 bridge, 65 alignment, 49 unchanged v1 controls PASS.
Actual file-backed C++ export, independent bridge and generic
join/project results agree. SVG rendered by Inkscape 1.4 and visually
checked. CI separately reported; no CMake/Windows binary, live mission,
DOS run or production input/initial-state codec.

Test fixture: its constant actual call arguments are independently
encoded as compact sorted JSON `{"dt":1092,"mass":262144,"radius":131072}`
and SHA-256 checked. The logical fixture binding is predefined from
construction (first capture epoch 1, generation 2 after constructor
Reset and BindRobots Reset, slot 1, archetype 0); the synthetic fixture
resource and state descriptions are not actual game resource hashes.
The external plan anticipates steps 17, 18 and 19. Actual C++ results:

| Retained sequence | Native counter | Externally stamped step | Actual route | Result |
| --- | --- | --- | --- | --- |
| 0 | 0 | 17 | reached | mapped |
| 1 | 1 | null | reached | unresolved, not omitted evidence |
| 2 | 2 | 18 | reached | mapped |
| – | – | 19 planned only | unknown | missing |

No new historical bug established, existing audits remain applicable.
The generic join preserves unknowns with an independently supplied
metadata file; it must never be treated as automatic proof of its
external witnesses. Next qualify production driver input acquisition,
the native game clock and the actual inner FVI sites; the DOS observer
remains outstanding.
