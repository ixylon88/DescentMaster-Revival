#!/usr/bin/env python3
"""Join a completed native Win64 sight window to independently supplied run evidence."""
import argparse
from copy import deepcopy
import hashlib
import json
from pathlib import Path
import sys

import verify_d1_visibility_alignment as alignment
import verify_d1_visibility_observations as v1

META = "schema run_id engine implementation build_sha256 plan_sha256 context epoch generation bindings"


def join(meta, fragment):
    """No slot, clock, signature, digest or anchor is assigned retrospectively."""
    alignment.keys(meta, META, "producer metadata")
    alignment.keys(fragment, "epoch generation window", "producer fragment")
    alignment.check(meta["engine"] == "win64", "Win64 caller fragment only")
    for key in ("epoch", "generation"):
        alignment.check(v1.label(meta[key]) and meta[key] == fragment[key],
                        "independent " + key + " mismatch")
    run = {k: v for k, v in meta.items() if k != "generation"}
    run["window"] = fragment["window"]
    alignment.run(run)
    for row in run["window"]["rows"]:
        source = row["source"]
        alignment.check(source is not None and source["generation"] == fragment["generation"],
                        "row crosses producer lifetime")
        alignment.check(source["signature"] is None, "Win64 caller signature not captured")
        alignment.check(source["type"] is not None and source["status"] in ("live", "pending"),
                        "unexpected native caller source")
        alignment.check(row["clock"]["game_time"] is None, "game clock not observed at this site")
    return run


def file_digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def fixture_plan(build_sha256):
    # Independent *invented* fixture description; not a real resource manifest.
    # These are the arguments actually passed in Fixture::Step (no control
    # input in this fixture). They are not a full production input/state codec.
    applied = {"dt": 1092, "mass": 4 * 65536, "radius": 2 * 65536}
    ctx = {
        "resources": {
            "mission": alignment.digest({"case": "invented-corridor"}),
            "level": alignment.digest({"segments": 4, "opaque": False, "robot_z": 40}),
            "gameplay": alignment.digest({"fixture": "robot-sight-capture", "difficulty": 1}),
        },
        "initial_state_sha256": alignment.digest({"fixture": "constructed", "robot_slot": 1,
                                                  "robot_z": 40, "pilot": "default"}),
        "profile": {"rules": "fixture-only", "difficulty": 1,
                    "timing": "fixed", "presentation": "none"},
    }
    p = {"schema": 1, "case": "native-stamped-fixture", "context": ctx, "anchors": [
        {"tick": n, "anchor": "robot-A-sight", "source": "robot-A",
         "input_sha256": alignment.digest(applied), "expected_dt": applied["dt"]}
        for n in (17, 18, 19)]}
    # From the fixture constructor and capture-begin sequence, NOT from the
    # exported rows: constructor Reset, BindRobots Reset, first successful Begin.
    m = {"schema": 1, "run_id": "win64-stamped-fixture", "engine": "win64",
         "implementation": "win64-draft-fixture", "build_sha256": build_sha256,
         "plan_sha256": alignment.digest(p), "context": deepcopy(ctx), "epoch": "epoch-1",
         "generation": "generation-2", "bindings": [
             {"slot": 1, "generation": "generation-2", "signature": None, "type": 0,
              "logical_id": "robot-A", "evidence": "known-fixture-construction"}]}
    return p, m


def fixture(fragment, build_sha256):
    p, m = fixture_plan(build_sha256)
    r = join(m, fragment)
    out = alignment.project(p, r)
    alignment.check(out["status"] == "projected", "fixture run not projected")
    rows = r["window"]["rows"]
    alignment.check(r["window"]["status"] == "stopped" and r["window"]["limit"] == 4 and
                    len(rows) == 3, "fixture capture bounds")
    alignment.check([x["clock"]["counter"] for x in rows] == [0, 1, 2],
                    "actual counter sequence")
    alignment.check([x["tick"] for x in rows] == [17, None, 18], "one-shot assignment")
    alignment.check(rows[0]["route"] == "reached" and rows[0]["decision"]["visibility"] == 2,
                    "actual open sight fixture")
    alignment.check(rows[0]["query"]["origin"] == [0, 0, 40 * 65536] and
                    rows[0]["query"]["target"] == [0, 0, 0] and rows[0]["query"]["segment"] == 1,
                    "actual fixture query")
    alignment.check(out["unresolved"] == [{"seq": 1, "reason": "unassigned-or-unplanned"}] and
                    out["missing"] == [{"tick": 19, "anchor": "robot-A-sight"}],
                    "missing/unassigned coverage")
    alignment.check([e["tick"] for e in out["trace"]["events"]] == [17, 18] and
                    all(e["clock"]["frame_count"] is None for e in out["trace"]["events"]),
                    "counter not external tick")
    return {"plan": p, "metadata": m, "native_fragment": fragment, "projection": out}


def self_test():
    p, m = fixture_plan("6" * 64)
    _, _, b = alignment.example()
    rows = deepcopy(b["window"]["rows"])
    for i, row in enumerate(rows):
        row.update(epoch="epoch-1", tick=17+i, input_sha256=p["anchors"][i]["input_sha256"])
        row["source"].update(slot=1, generation="generation-2", type=0)
        row["clock"]["game_time"] = None
    f = {"epoch": "epoch-1", "generation": "generation-2",
         "window": {"slot": 1, "status": "stopped", "limit": 4, "rows": rows}}
    count = 0

    def expect(ok, name):
        nonlocal count
        alignment.check(ok, name)
        count += 1

    r = join(m, f)
    expect(r["window"] == f["window"], "native payload unchanged")
    expect(alignment.project(p, r)["status"] == "projected", "project compatible")
    expect(len(alignment.project(p, r)["missing"]) == 1, "missing remains")
    # Independent logical binding is not assigned by the exporter/bridge.
    other = deepcopy(m)
    other["bindings"] = []
    expect(len(alignment.project(p, join(other, f))["unresolved"]) == 2, "no inferred binding")
    other = deepcopy(m)
    other["bindings"][0]["generation"] = "different"
    expect(len(alignment.project(p, join(other, f))["unresolved"]) == 2, "old binding not refreshed")
    other = deepcopy(m)
    other["context"]["profile"]["difficulty"] = 2
    expect(alignment.project(p, join(other, f))["status"] == "incomparable", "context not corrected")
    other = deepcopy(f)
    other["window"]["rows"][0].update(tick=None, anchor=None, input_sha256=None)
    expect(alignment.project(p, join(m, other))["unresolved"][0]["seq"] == 0, "no inferred anchor")
    for field in ("epoch", "generation"):
        other = deepcopy(f)
        other[field] = "different"
        try:
            join(m, other)
        except (ValueError, TypeError):
            expect(True, "independent lifetime rejected")
        else:
            expect(False, field)
    edits = [
        lambda x: x["window"]["rows"][0].update(epoch="other"),
        lambda x: x["window"]["rows"][0]["source"].update(generation="other"),
        lambda x: x["window"]["rows"][0]["source"].update(signature=123),
        lambda x: x["window"]["rows"][0]["clock"].update(game_time=1000),
        lambda x: x["window"]["rows"][0]["source"].update(type=None),
        lambda x: x["window"]["rows"][0]["source"].update(status="vacant"),
        lambda x: x["window"]["rows"][0].update(source=None),
        lambda x: x["window"].update(status="recording"),
        lambda x: x["window"].update(slot=2),
        lambda x: x["window"]["rows"][0].update(seq=9),
        lambda x: x.update(plan_sha256="7"*64),
    ]
    for edit in edits:
        other = deepcopy(f)
        edit(other)
        try:
            join(m, other)
        except (ValueError, TypeError):
            expect(True, "rejected contradictory fragment")
        else:
            expect(False, "invalid accepted")
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--self-test", action="store_true")
    modes.add_argument("--join", nargs=2, type=Path, metavar=("META", "FRAGMENT"))
    modes.add_argument("--project", nargs=3, type=Path, metavar=("PLAN", "META", "FRAGMENT"))
    modes.add_argument("--fixture", nargs=2, type=Path, metavar=("FRAGMENT", "TEST_EXECUTABLE"))
    args = parser.parse_args()
    try:
        if args.self_test:
            print(f"PASS: {self_test()} producer bridge controls")
            return 0
        if args.join:
            result = join(*(alignment.read(p) for p in args.join))
        elif args.project:
            p, m, f = (alignment.read(path) for path in args.project)
            result = {"native_fragment": f, "projection": alignment.project(p, join(m, f))}
        else:
            result = fixture(alignment.read(args.fixture[0]), file_digest(args.fixture[1]))
        print(json.dumps(result, indent=2, ensure_ascii=True))
        return 0
    except (ValueError, TypeError, OSError, RecursionError) as exc:
        print(f"invalid input: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
