#!/usr/bin/env python3
"""Bind a bounded caller observation to an explicit external plan, without guessing."""
import argparse
from copy import deepcopy
import hashlib
import json
from pathlib import Path
import re
import sys

import verify_d1_visibility_observations as v1

VERSION = 1
MAX_ROWS = 64
MAX_BINDINGS = 64
MAX_RESOURCES = 32
ROUTES = {"reached", "dead", "animation-preview", "inactive-behavior",
          "materializer-path", "no-pilot-radius", "skip-count", "interval",
          "no-pilot", "invalid-distance"}
SHORT = {"no-pilot", "invalid-distance"}
REQUIRED_RESOURCES = {"mission", "level", "gameplay"}


def check(condition, message):
    v1.require(condition, message)


def digest(value):
    """Canonical identity of this restricted JSON object, not of its evidence."""
    encoded = json.dumps(value, sort_keys=True, separators=(",", ":"),
                         ensure_ascii=True, allow_nan=False).encode("ascii")
    return hashlib.sha256(encoded).hexdigest()


def sha(value):
    return type(value) is str and re.fullmatch(r"[a-f0-9]{64}", value) is not None


def integer(value, low, high):
    return type(value) is int and low <= value <= high


def boolean(value):
    return type(value) is bool


def keys(value, fields, path):
    return v1.record(value, fields.split(), path)


def nullable(value, predicate, path):
    v1.nullable(value, predicate, path)


def context(value):
    keys(value, "resources initial_state_sha256 profile", "context")
    r = value["resources"]
    check(type(r) is dict and REQUIRED_RESOURCES <= set(r) and len(r) <= MAX_RESOURCES,
          "resource roles")
    check(all(v1.label(k) and sha(v) for k, v in r.items()), "resource evidence")
    check(sha(value["initial_state_sha256"]), "initial_state_sha256")
    p = keys(value["profile"], "rules difficulty timing presentation", "profile")
    check(v1.label(p["rules"]) and v1.label(p["presentation"]) and
          integer(p["difficulty"], 0, 4) and p["timing"] in ("native", "fixed"),
          "profile values")


def plan(value):
    keys(value, "schema case context anchors", "plan")
    check(type(value["schema"]) is int and value["schema"] == VERSION and
          v1.label(value["case"]), "plan header")
    context(value["context"])
    rows = value["anchors"]
    check(type(rows) is list and 0 < len(rows) <= v1.MAX_EVENTS, "plan anchors")
    seen, inputs = set(), {}
    last = -1
    for a in rows:
        keys(a, "tick anchor source input_sha256 expected_dt", "planned anchor")
        check(v1.nonnegative(a["tick"]) and v1.label(a["anchor"]) and
              v1.label(a["source"]) and sha(a["input_sha256"]), "planned values")
        key = a["tick"], a["anchor"]
        check(key not in seen and a["tick"] >= last, "duplicate/unordered plan anchor")
        seen.add(key)
        last = a["tick"]
        dt = a["expected_dt"]
        if value["context"]["profile"]["timing"] == "fixed":
            check(integer(dt, 1, v1.MAX_INT), "fixed profile requires positive expected_dt")
        else:
            check(dt is None, "native profile cannot claim a fixed step")
        evidence = a["input_sha256"], dt
        check(inputs.setdefault(a["tick"], evidence) == evidence, "conflicting step plan")
    return value


def identity(value, binding):
    k = "slot generation signature type"
    if binding:
        keys(value, k + " logical_id evidence", "binding")
        check(v1.label(value["logical_id"]) and v1.label(value["evidence"]), "binding labels")
        check(v1.label(value["generation"]), "binding requires witnessed generation")
    else:
        keys(value, k + " status", "source witness")
        nullable(value["generation"], v1.label, "source.generation")
        check(value["status"] in ("live", "pending", "vacant", "invalid", "unknown", "no-reference"),
              "source.status")
    check(v1.nonnegative(value["slot"]), "native slot")
    for f in ("signature", "type"):
        nullable(value[f], v1.sint, "native " + f)


def clock(value, engine):
    keys(value, "counter dt game_time", "native clock")
    if engine == "dos":
        nullable(value["counter"], v1.sint, "DOS FrameCount")
        nullable(value["game_time"], v1.sint, "DOS GameTime")
    else:
        nullable(value["counter"], lambda x: integer(x, 0, 2**32-1), "Win64 weapon counter")
        nullable(value["game_time"], lambda x: integer(x, -2**63, 2**63-1), "Win64 clock")
    nullable(value["dt"], v1.nonnegative, "raw dt")


def caller(row, engine):
    keys(row, "seq epoch tick anchor input_sha256 clock source route query decision", "row")
    check(v1.label(row["epoch"]), "row epoch")
    check(v1.nonnegative(row["seq"]), "row sequence")
    check((row["tick"] is None) == (row["anchor"] is None), "partial anchor assignment")
    nullable(row["tick"], v1.nonnegative, "row tick")
    nullable(row["anchor"], v1.label, "row anchor")
    nullable(row["input_sha256"], sha, "observed step input")
    clock(row["clock"], engine)
    if row["source"] is not None:
        identity(row["source"], False)
    route = row["route"]
    check(v1.one_of(route, ROUTES), "caller route")
    q, d = row["query"], row["decision"]
    check((q is not None) == (route == "reached"), "query/reach")
    check((d is not None) == (route == "reached" or route in SHORT), "decision/route")
    if q is not None:
        keys(q, "origin target segment contact_count melee", "caller query")
        check(v1.vector(q["origin"]) and v1.vector(q["target"]) and
              v1.sint(q["segment"]), "actual caller arguments")
        nullable(q["contact_count"], v1.nonnegative, "contact_count")
        nullable(q["melee"], boolean, "melee")
    if d is not None:
        keys(d, "clear visibility estimate direction facing field cloaked previous_visibility goal",
             "consumer")
        check(boolean(d["clear"]) and integer(d["visibility"], 0, 2), "consumer result")
        if route in SHORT:
            check(d["clear"] is False, "short circuit cannot be clear")
        for f in ("estimate", "direction"):
            nullable(d[f], v1.vector, f)
        for f in ("facing", "field", "goal"):
            nullable(d[f], v1.sint, f)
        nullable(d["previous_visibility"], lambda x: integer(x, 0, 2), "previous visibility")
        nullable(d["cloaked"], boolean, "cloaked")


def run(value):
    keys(value, "schema run_id engine implementation build_sha256 plan_sha256 context epoch bindings window",
         "run")
    check(type(value["schema"]) is int and value["schema"] == VERSION and
          all(v1.label(value[k]) for k in ("run_id", "implementation", "epoch")) and
          value["engine"] in ("dos", "win64") and sha(value["build_sha256"]) and
          sha(value["plan_sha256"]), "run header")
    context(value["context"])
    bindings = value["bindings"]
    check(type(bindings) is list and len(bindings) <= MAX_BINDINGS, "bindings")
    native, logical = set(), set()
    for b in bindings:
        identity(b, True)
        key = b["slot"], b["generation"]
        check(key not in native and b["logical_id"] not in logical, "ambiguous binding in epoch")
        native.add(key)
        logical.add(b["logical_id"])
    window = keys(value["window"], "slot status limit rows", "window")
    check(v1.nonnegative(window["slot"]) and window["status"] in ("stopped", "overflow", "interrupted") and
          integer(window["limit"], 1, MAX_ROWS), "window bounds/status")
    rows = window["rows"]
    check(type(rows) is list and len(rows) <= window["limit"], "bounded prefix")
    check(window["status"] != "overflow" or len(rows) == window["limit"], "overflow without full prefix")
    last, seen = -1, set()
    for i, row in enumerate(rows):
        caller(row, value["engine"])
        check(row["seq"] == i, "noncontiguous retained sequence")
        check(row["epoch"] == value["epoch"], "row crosses capture epoch")
        if row["source"] is not None:
            check(row["source"]["slot"] == window["slot"], "record outside selected slot")
        if row["tick"] is not None:
            key = row["tick"], row["anchor"]
            check(key not in seen and row["tick"] >= last, "duplicate/unordered aligned row")
            seen.add(key)
            last = row["tick"]
    return value


def resolved(row, bindings):
    s = row["source"]
    if s is None or s["status"] not in ("live", "pending") or s["generation"] is None:
        return None
    b = bindings.get((s["slot"], s["generation"]))
    if b is None:
        return None
    # A recorded signature/type constraint has to be witnessed, not inferred.
    if any(b[f] is not None and b[f] != s[f] for f in ("signature", "type")):
        return None
    return b["logical_id"]


def project(p, r):
    plan(p)
    run(r)
    mismatch = []
    if r["plan_sha256"] != digest(p):
        mismatch.append("plan_sha256")
    for f in ("resources", "initial_state_sha256", "profile"):
        if r["context"][f] != p["context"][f]:
            mismatch.append("context." + f)
    planned = {(a["tick"], a["anchor"]): a for a in p["anchors"]}
    out = {"status": "incomparable" if mismatch else "projected",
           "context_mismatch": mismatch, "trace": None,
           "unresolved": [], "missing": [], "window_status": r["window"]["status"],
           "native_run": r}
    if mismatch:
        return out
    bindings = {(b["slot"], b["generation"]): b for b in r["bindings"]}
    events, known = [], set()
    for row in r["window"]["rows"]:
        key = row["tick"], row["anchor"]
        a = planned.get(key)
        if a is None:
            out["unresolved"].append({"seq": row["seq"], "reason": "unassigned-or-unplanned"})
            continue
        if row["input_sha256"] is not None and row["input_sha256"] != a["input_sha256"]:
            mismatch.append(f"{key[0]}.{key[1]}.input_sha256")
            continue
        dt = row["clock"]["dt"]
        if a["expected_dt"] is not None and dt is not None and dt != a["expected_dt"]:
            mismatch.append(f"{key[0]}.{key[1]}.expected_dt")
            continue
        why = None
        if row["input_sha256"] is None:
            why = "missing-input-witness"
        elif a["expected_dt"] is not None and dt is None:
            why = "missing-dt-witness"
        elif resolved(row, bindings) != a["source"]:
            why = "unresolved-or-different-object"
        if why:
            out["unresolved"].append({"seq": row["seq"], "reason": why})
            continue
        c = row["clock"]
        event = {"tick": key[0], "anchor": key[1], "site": "ai-sight",
                 "reach": "reached" if row["route"] == "reached" else "skipped",
                 "guard": None if row["route"] == "reached" else row["route"],
                 "clock": {"game_time": c["game_time"] if r["engine"] == "dos" else None,
                           "frame_time": dt,
                           "frame_count": c["counter"] if r["engine"] == "dos" else None},
                 "source": None, "candidate": None, "query": None,
                 "visits": None, "result": None, "ai_label": None}
        if row["route"] == "reached":
            # Native slot/type/signature have different domains across engines.
            # Preserve them in native_run, never substitute canonical integers.
            event["source"] = {"slot": None, "signature": None, "type": None,
                               "logical_id": a["source"], "status": row["source"]["status"]}
            q = row["query"]
            event["query"] = {"p0": q["origin"], "p1": q["target"], "start_segment": q["segment"],
                              "radius": None, "flags": None}
            event["ai_label"] = row["decision"]["visibility"]
        events.append(event)
        known.add(key)
    if mismatch:
        out["status"] = "incomparable"
        return out
    out["missing"] = [{"tick": k[0], "anchor": k[1]} for k in planned if k not in known]
    out["trace"] = v1.validate({"schema": 1, "case": p["case"], "alignment": "plan:" + digest(p),
                                "profile": "profile:" + digest(p["context"]["profile"]),
                                "resources_sha256": digest(p["context"]["resources"]),
                                "implementation": r["implementation"], "events": events})
    return out


def compare(p, a, b):
    left, right = project(p, a), project(p, b)
    if left["trace"] is None or right["trace"] is None:
        report = {"status": "incomparable", "left_context": left["context_mismatch"],
                  "right_context": right["context_mismatch"]}
    else:
        report = v1.compare(left["trace"], right["trace"])
        # v1 compares only supplied keys. Even absent on BOTH sides remains
        # unknown relative to the explicit plan. Never append made-up events.
        coverage = bool(left["missing"] or right["missing"] or left["unresolved"] or right["unresolved"])
        if coverage:
            report["unknown"].append("external-plan.coverage")
            if report["status"] == "observed-equal":
                report["status"] = "incomplete"
    return {"comparison": report, "left": left, "right": right}


def example():
    ctx = {"resources": {"mission": "1"*64, "level": "2"*64, "gameplay": "3"*64},
           "initial_state_sha256": "4"*64,
           "profile": {"rules": "original", "difficulty": 2, "timing": "fixed",
                       "presentation": "planned"}}
    p = {"schema": 1, "case": "invented-corridor", "context": ctx, "anchors": [
        {"tick": i, "anchor": "robot-A-sight", "source": "robot-A",
         "input_sha256": "5"*64, "expected_dt": 1092} for i in range(3)]}

    def make(engine, slot, generation, signature, counter):
        s = {"slot": slot, "generation": generation, "signature": signature,
             "type": 2, "status": "live"}
        b = {k: v for k, v in s.items() if k != "status"}
        b.update(logical_id="robot-A", evidence="witnessed-level-placement")
        d = {"clear": True, "visibility": 2, "estimate": None, "direction": None,
             "facing": None, "field": None, "cloaked": False, "previous_visibility": 0, "goal": None}
        rows = [{"seq": 0, "epoch": engine+"-epoch", "tick": 0, "anchor": "robot-A-sight", "input_sha256": "5"*64,
                 "clock": {"counter": counter, "dt": 1092, "game_time": None},
                 "source": deepcopy(s), "route": "interval", "query": None, "decision": None},
                {"seq": 1, "epoch": engine+"-epoch", "tick": 1, "anchor": "robot-A-sight", "input_sha256": "5"*64,
                 "clock": {"counter": counter+1, "dt": 1092, "game_time": None},
                 "source": deepcopy(s), "route": "reached", "decision": d,
                 "query": {"origin": [0,0,65536], "target": [0,0,0], "segment": 1,
                           "contact_count": None, "melee": False}}]
        return {"schema": 1, "run_id": engine+"-run", "engine": engine,
                "implementation": engine+"-invented", "build_sha256": "6"*64,
                "plan_sha256": digest(p), "context": deepcopy(ctx), "epoch": engine+"-epoch",
                "bindings": [b], "window": {"slot": slot, "status": "stopped", "limit": 2, "rows": rows}}

    return p, make("dos", 7, "dos-generation", 37, 900), make("win64", 21, "win-generation", None, 12)


def self_test():
    p, a, b = example()
    count = 0

    def expect(correct, message):
        nonlocal count
        check(correct, message)
        count += 1

    def changed(edit, status, reason=None):
        other = deepcopy(b)
        edit(other)
        x = project(p, other)
        expect(x["status"] == status, "unexpected status " + str(x["context_mismatch"]))
        if reason:
            expect(any(r["reason"] == reason for r in x["unresolved"]), reason)
        return x

    def invalid(edit, target=b, validator=run):
        other = deepcopy(target)
        edit(other)
        try:
            validator(other)
        except (ValueError, TypeError):
            expect(True, "invalid rejected")
        else:
            raise AssertionError("invalid accepted")

    r = compare(p, a, b)
    l, rr = r["left"], r["right"]
    le, re = l["trace"]["events"][1], rr["trace"]["events"][1]
    expect(le["source"]["logical_id"] == re["source"]["logical_id"] == "robot-A", "logical match")
    expect(le["source"]["slot"] is None and re["source"]["signature"] is None, "native domains")
    expect(l["native_run"]["window"]["slot"] == 7 and rr["native_run"]["window"]["slot"] == 21, "native retained")
    expect(le["clock"]["frame_count"] == 901 and re["clock"]["frame_count"] is None, "native clocks")
    expect(r["comparison"]["status"] == "incomplete", "missing range")
    expect(len(l["missing"]) == len(rr["missing"]) == 1, "planned missing both")
    expect(le["result"] is None and le["candidate"] is None and le["visits"] is None, "no inferred FVI")
    expect(le["query"]["radius"] is None and re["query"]["flags"] is None, "no inferred radius/flags")
    expect(l["trace"]["events"][0]["reach"] == "skipped" and l["trace"]["events"][0]["guard"] == "interval", "actual guard")
    expect(digest(dict(reversed(list(p.items())))) == digest(p), "canonical order")
    changed(lambda x: x.update(plan_sha256="7"*64), "incomparable")
    changed(lambda x: x["context"]["resources"].update(level="7"*64), "incomparable")
    changed(lambda x: x["context"].update(initial_state_sha256="7"*64), "incomparable")
    changed(lambda x: x["context"]["profile"].update(difficulty=3), "incomparable")
    changed(lambda x: x["context"]["profile"].update(presentation="other"), "incomparable")
    changed(lambda x: x["window"]["rows"][1].update(input_sha256="7"*64), "incomparable")
    changed(lambda x: x["window"]["rows"][1]["clock"].update(dt=1093), "incomparable")
    changed(lambda x: x["window"]["rows"][1].update(input_sha256=None), "projected", "missing-input-witness")
    changed(lambda x: x["window"]["rows"][1]["clock"].update(dt=None), "projected", "missing-dt-witness")
    changed(lambda x: x["window"]["rows"][1]["source"].update(generation=None), "projected",
            "unresolved-or-different-object")
    changed(lambda x: x["window"]["rows"][1]["source"].update(generation="replacement"), "projected",
            "unresolved-or-different-object")
    changed(lambda x: x["window"]["rows"][1]["source"].update(type=3), "projected",
            "unresolved-or-different-object")
    changed(lambda x: x["window"]["rows"][1].update(source=None), "projected", "unresolved-or-different-object")
    changed(lambda x: x["bindings"][0].update(logical_id="robot-B"), "projected", "unresolved-or-different-object")
    changed(lambda x: x["window"]["rows"][1].update(tick=None, anchor=None), "projected",
            "unassigned-or-unplanned")
    changed(lambda x: x["window"]["rows"][1].update(anchor="unplanned"), "projected", "unassigned-or-unplanned")
    high = changed(lambda x: x["window"]["rows"][1]["clock"].update(counter=2**32-1, game_time=2**40),
                   "projected")
    expect(high["trace"]["events"][1]["clock"]["game_time"] is None and
           high["native_run"]["window"]["rows"][1]["clock"]["game_time"] == 2**40, "wide clock retained")
    # No Win64 GameTime semantics have been qualified, even if it fits i32.
    narrow = changed(lambda x: x["window"]["rows"][1]["clock"].update(game_time=1000), "projected")
    expect(narrow["trace"]["events"][1]["clock"]["game_time"] is None and
           narrow["native_run"]["window"]["rows"][1]["clock"]["game_time"] == 1000, "unqualified clock")
    altered = deepcopy(b)
    altered["window"]["rows"][1]["decision"].update(clear=False, visibility=0)
    expect(compare(p, a, altered)["comparison"]["status"] == "different", "known label difference")
    short = deepcopy(b)
    row = short["window"]["rows"][1]
    row.update(route="no-pilot", query=None)
    row["decision"].update(clear=False, visibility=0)
    x = project(p, short)
    expect(x["trace"]["events"][1]["ai_label"] is None and
           x["native_run"]["window"]["rows"][1]["decision"]["visibility"] == 0, "short consumer retained")
    full = changed(lambda x: x["window"].update(status="overflow"), "projected")
    expect(full["missing"] == rr["missing"], "overflow tail not skipped")
    changed(lambda x: x["window"].update(status="interrupted"), "projected")
    invalid(lambda x: x["bindings"].append(deepcopy(x["bindings"][0])))
    invalid(lambda x: x["bindings"].append(dict(x["bindings"][0], generation="new")))
    wrong = deepcopy(a)
    wrong["window"]["rows"][1]["source"]["signature"] = 38
    expect(project(p, wrong)["unresolved"][0]["reason"] == "unresolved-or-different-object",
           "DOS signature mismatch")
    invalid(lambda x: x["window"]["rows"][1].update(epoch="after-reset"))
    invalid(lambda x: x["window"]["rows"][1].update(seq=4))
    invalid(lambda x: x["window"]["rows"][1].update(tick=0))
    invalid(lambda x: x["window"]["rows"][1]["source"].update(slot=99))
    invalid(lambda x: x["window"]["rows"][1].update(anchor=None))
    invalid(lambda x: x["window"]["rows"][1].update(query=None))
    invalid(lambda x: x["window"]["rows"][0].update(decision=deepcopy(x["window"]["rows"][1]["decision"])))
    invalid(lambda x: x["window"].update(status="overflow", limit=3))
    invalid(lambda x: x["window"].update(limit=65))
    invalid(lambda x: x["window"].update(status="recording"))
    invalid(lambda x: x["window"]["rows"][1]["clock"].update(counter=2**32))
    invalid(lambda x: x["window"]["rows"][1]["clock"].update(dt=True))
    invalid(lambda x: x["context"]["resources"].pop("level"))
    invalid(lambda x: x["anchors"].append(deepcopy(x["anchors"][0])), p, plan)
    invalid(lambda x: x["anchors"][0].update(expected_dt=None), p, plan)
    invalid(lambda x: x["anchors"].insert(1, dict(x["anchors"][0], anchor="other", input_sha256="7"*64)), p, plan)
    # Native counters need not be monotonic: only the external anchor order is checked.
    wrap = deepcopy(b)
    wrap["window"]["rows"][0]["clock"]["counter"] = 2**32-1
    wrap["window"]["rows"][1]["clock"]["counter"] = 0
    expect(project(p, wrap)["trace"]["events"][1]["tick"] == 1, "native counter wrap not alignment")
    # Native timing deliberately does not enforce equal dt; both observations
    # retain actual values. The difference is timing evidence, not relabeling.
    q = deepcopy(p)
    q["context"]["profile"]["timing"] = "native"
    for row in q["anchors"]:
        row["expected_dt"] = None
    aa, bb = deepcopy(a), deepcopy(b)
    for t in (aa, bb):
        t["context"] = deepcopy(q["context"])
        t["plan_sha256"] = digest(q)
    bb["window"]["rows"][1]["clock"]["dt"] = 1093
    expect(compare(q, aa, bb)["comparison"]["status"] == "different", "native timing difference")
    return count


def read(path):
    with path.open("rb") as f:
        data = f.read(v1.MAX_BYTES+1)
    check(len(data) <= v1.MAX_BYTES, "input exceeds byte bound")
    return json.loads(data.decode("utf-8"), object_pairs_hook=v1.strict_object,
                      parse_constant=lambda value: (_ for _ in ()).throw(ValueError("nonfinite JSON")))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--self-test", action="store_true")
    mode.add_argument("--example", action="store_true")
    mode.add_argument("--project", nargs=2, type=Path, metavar=("PLAN", "RUN"))
    mode.add_argument("--compare", nargs=3, type=Path, metavar=("PLAN", "LEFT", "RIGHT"))
    args = parser.parse_args()
    try:
        if args.self_test:
            print(f"PASS: {self_test()} alignment/projection controls")
            return 0
        if args.example:
            p, a, b = example()
            result = {"plan": p, "dos": a, "win64": b}
        elif args.project:
            result = project(*(read(f) for f in args.project))
        else:
            result = compare(*(read(f) for f in args.compare))
        print(json.dumps(result, indent=2, ensure_ascii=True))
        return 0
    except (ValueError, TypeError, OSError, RecursionError) as exc:
        print(f"invalid input: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
