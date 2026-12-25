#!/usr/bin/env python3
"""Compare bounded, supplied FVI observations; never call or emulate the engine."""
import argparse
from copy import deepcopy
import json
from pathlib import Path
import re
import sys

VERSION = 1
MAX_BYTES = 1024 * 1024
MAX_EVENTS = 512
MAX_VISITS = 256
MAX_INT = 2**31 - 1
MIN_INT = -2**31
SITES = {"ai-sight", "homing-acquire", "homing-retain", "other-visibility"}
ORIGINS = {"first", "retry", "live", "unknown"}
RESULT_VALUES = ("hit_type", "hit_object", "hit_segment", "hit_side",
                 "side_segment", "point", "normal")
IDENTITY_KEYS = ("slot", "signature", "logical_id", "type", "status")


class InvalidTrace(ValueError):
    pass


def require(condition, message):
    if not condition:
        raise InvalidTrace(message)


def record(value, keys, path):
    require(type(value) is dict and set(value) == set(keys), path)
    return value


def sint(value):
    return type(value) is int and MIN_INT <= value <= MAX_INT


def nonnegative(value):
    return sint(value) and value >= 0


def label(value):
    return type(value) is str and value != "unknown" and 0 < len(value) <= 96 and all(
        c.isascii() and (c.isalnum() or c in "._:-") for c in value)


def one_of(value, choices):
    return type(value) is str and value in choices


def vector(value):
    return type(value) is list and len(value) == 3 and all(map(sint, value))


def nullable(value, check, path):
    require(value is None or check(value), path)


def check_identity(value, path):
    if value is None:
        return
    record(value, IDENTITY_KEYS, path)
    for field in ("slot", "signature", "type"):
        nullable(value[field], sint, path + "." + field)
    nullable(value["logical_id"], label, path + ".logical_id")
    require(one_of(value["status"], {"live", "pending", "vacant", "invalid", "no-reference", "unknown"}),
            path + ".status")
    require(value["logical_id"] is None or value["status"] in ("live", "pending"),
            path + ".logical_id without live identity")
    # The observer supplies the status, not this checker. Invalid/vacant
    # are valid observations and are not proof that the save is malformed.


def check_visit(value, path):
    record(value, ("pass", "segment", "side", "mask", "gate"), path)
    require(one_of(value["pass"], {"first", "retry", "unknown"}), path + ".pass")
    nullable(value["segment"], sint, path + ".segment")
    nullable(value["side"], lambda v: sint(v) and 0 <= v < 6, path + ".side")
    nullable(value["mask"], sint, path + ".mask")
    require(one_of(value["gate"], {"pass", "block", "not-evaluated", "unknown"}),
            path + ".gate")


def check_event(event):
    record(event, ("anchor", "tick", "site", "reach", "guard", "clock",
                   "source", "candidate", "query", "visits", "result", "ai_label"), "event")
    require(label(event["anchor"]) and nonnegative(event["tick"]), "anchor/tick")
    require(one_of(event["site"], SITES), "site")
    require(one_of(event["reach"], {"reached", "skipped", "unknown"}), "reach")
    nullable(event["guard"], label, "guard")
    # A recorded skipped guard is evidence of absence; missing events are not.
    require((event["guard"] is not None) == (event["reach"] == "skipped"), "guard/reach")
    if event["clock"] is not None:
        c = record(event["clock"], ("game_time", "frame_time", "frame_count"), "clock")
        for field in c:
            nullable(c[field], sint, "clock." + field)
    if event["reach"] != "reached":
        require(all(event[k] is None for k in ("source", "candidate", "query",
                                                "visits", "result", "ai_label")),
                "unreached event has call evidence")
        return
    check_identity(event["source"], "source")
    check_identity(event["candidate"], "candidate")
    if event["query"] is not None:
        q = record(event["query"], ("p0", "p1", "start_segment", "radius", "flags"), "query")
        for field in ("p0", "p1"):
            nullable(q[field], vector, "query." + field)
        for field in ("start_segment", "radius", "flags"):
            nullable(q[field], sint, "query." + field)
    if event["visits"] is not None:
        v = record(event["visits"], ("coverage", "entries"), "visits")
        require(one_of(v["coverage"], {"complete", "prefix"}), "visits.coverage")
        require(type(v["entries"]) is list and len(v["entries"]) <= MAX_VISITS,
                "visits.entries")
        for item in v["entries"]:
            check_visit(item, "visit")
    if event["result"] is not None:
        r = record(event["result"], RESULT_VALUES, "result")
        for field, cell in r.items():
            record(cell, ("value", "origin"), "result." + field)
            require(one_of(cell["origin"], ORIGINS), "result origin")
            require(cell["value"] is not None or cell["origin"] == "unknown",
                    "origin without observation")
            check = vector if field in ("point", "normal") else sint
            if field == "hit_type":
                check = lambda v: one_of(v, {"none", "wall", "object", "bad-p0"})
            nullable(cell["value"], check, "result." + field + ".value")
    nullable(event["ai_label"], lambda v: sint(v) and 0 <= v <= 2, "ai_label")
    require(event["ai_label"] is None or event["site"] == "ai-sight", "ai_label/site")


def validate(trace):
    record(trace, ("schema", "case", "alignment", "profile", "resources_sha256",
                   "implementation", "events"), "trace")
    require(type(trace["schema"]) is int and trace["schema"] == VERSION, "schema")
    for field in ("case", "alignment", "profile", "implementation"):
        require(label(trace[field]), field)
    require(type(trace["resources_sha256"]) is str and
            re.fullmatch(r"[a-f0-9]{64}", trace["resources_sha256"]) is not None,
            "resources_sha256")
    events = trace["events"]
    require(type(events) is list and len(events) <= MAX_EVENTS, "events")
    keys = set()
    for event in events:
        check_event(event)
        key = event["tick"], event["anchor"]
        require(key not in keys, "duplicate anchor in tick")
        keys.add(key)
    require([e["tick"] for e in events] == sorted(e["tick"] for e in events),
            "tick order")
    return trace


def compare(left, right):
    validate(left)
    validate(right)
    different = []
    unknown = []
    same = []
    reference_findings = []
    inputs = ("case", "alignment", "profile", "resources_sha256")
    mismatch = [field for field in inputs if left[field] != right[field]]
    if mismatch:
        return {"status": "incomparable", "context_mismatch": mismatch,
                "different": [], "unknown": [], "same": [], "reference_findings": []}

    def item(path, a, b):
        if a is None or b is None or a == "unknown" or b == "unknown":
            unknown.append(path)
        elif a != b:
            different.append(path)
        else:
            same.append(path)

    def fields(path, a, b, names):
        for name in names:
            item(path + "." + name, None if a is None else a[name],
                 None if b is None else b[name])

    def identity(path, a, b):
        # Raw slot/signature observations are compared separately; an explicit
        # externally aligned logical_id is needed for an identity comparison.
        fields(path, a, b, IDENTITY_KEYS)

    def visits(path, a, b):
        if a is None or b is None:
            unknown.append(path)
            return
        ea, eb = a["entries"], b["entries"]
        for i, (va, vb) in enumerate(zip(ea, eb)):
            fields(f"{path}[{i}]", va, vb, ("pass", "segment", "side", "mask", "gate"))
        if len(ea) != len(eb):
            shorter = a if len(ea) < len(eb) else b
            (different if shorter["coverage"] == "complete" else unknown).append(path + ".length")
        if a["coverage"] != "complete" or b["coverage"] != "complete":
            unknown.append(path + ".tail")

    def results(path, a, b):
        for field in RESULT_VALUES:
            ca = None if a is None else a[field]
            cb = None if b is None else b[field]
            fields(path + "." + field, ca, cb, ("value", "origin"))

    aa = {(e["tick"], e["anchor"]): e for e in left["events"]}
    bb = {(e["tick"], e["anchor"]): e for e in right["events"]}
    for side, entries in (("left", aa), ("right", bb)):
        for (tick, anchor), e in entries.items():
            for field in ("source", "candidate"):
                value = e[field]
                if value is not None and value["status"] in ("vacant", "invalid", "pending"):
                    reference_findings.append(f"{tick}.{anchor}.{field}.{side}:{value['status']}")
    # Compare observed order only within equal, fully aligned sets of anchors.
    # An omitted event is unknown, not proof of a different schedule.
    for tick in sorted({k[0] for k in aa} | {k[0] for k in bb}):
        ka = [k for k in aa if k[0] == tick]
        kb = [k for k in bb if k[0] == tick]
        if set(ka) == set(kb):
            if ka != kb:
                different.append(f"{tick}.anchor-order")
        else:
            unknown.append(f"{tick}.anchor-order")
    for key in sorted(aa.keys() | bb.keys()):
        tick, anchor = key
        p = f"{tick}.{anchor}"
        a, b = aa.get(key), bb.get(key)
        if a is None or b is None:
            unknown.append(p + ".missing")
            continue
        item(p + ".site", a["site"], b["site"])
        if a["site"] != b["site"]:
            unknown.append(p + ".call-alignment")
            continue
        item(p + ".reach", a["reach"], b["reach"])
        fields(p + ".clock", a["clock"], b["clock"], ("game_time", "frame_time", "frame_count"))
        if a["reach"] != "reached" or b["reach"] != "reached":
            if a["reach"] == b["reach"] == "skipped":
                item(p + ".guard", a["guard"], b["guard"])
            continue
        identity(p + ".source", a["source"], b["source"])
        identity(p + ".candidate", a["candidate"], b["candidate"])
        fields(p + ".query", a["query"], b["query"],
               ("p0", "p1", "start_segment", "radius", "flags"))
        visits(p + ".visits", a["visits"], b["visits"])
        results(p + ".result", a["result"], b["result"])
        if a["site"] == "ai-sight":
            item(p + ".ai_label", a["ai_label"], b["ai_label"])
    if not aa and not bb:
        unknown.append("events.empty")
    status = "different" if different else "incomplete" if unknown else "observed-equal"
    return {"status": status, "context_mismatch": [], "different": different,
            "unknown": unknown, "same": same, "reference_findings": reference_findings}


def strict_object(pairs):
    out = {}
    for key, value in pairs:
        require(key not in out, "duplicate JSON key")
        out[key] = value
    return out


def read_trace(path):
    with path.open("rb") as f:
        raw = f.read(MAX_BYTES + 1)
    require(len(raw) <= MAX_BYTES, "trace exceeds byte bound")
    return validate(json.loads(raw.decode("utf-8"), object_pairs_hook=strict_object))


def fixture():
    # Entirely invented labels and values. No source or proprietary game data.
    ident = {"slot": 2, "signature": 10, "logical_id": "robot-A", "type": 2, "status": "live"}
    player = {"slot": 0, "signature": 11, "logical_id": "player-A", "type": 4, "status": "live"}
    event = {
        "anchor": "plan-robot-A-sight", "tick": 7, "site": "ai-sight",
        "reach": "reached", "guard": None,
        "clock": {"game_time": 1000, "frame_time": 20, "frame_count": 8},
        "source": ident, "candidate": player,
        "query": {"p0": [0, 0, 0], "p1": [0, 0, 65536], "start_segment": 1,
                  "radius": 16384, "flags": 3},
        "visits": {"coverage": "complete", "entries": [
            {"pass": "first", "segment": 1, "side": 3, "mask": 6, "gate": "pass"},
            {"pass": "first", "segment": 2, "side": 0, "mask": 7, "gate": "pass"}]},
        "result": {k: {"value": v, "origin": "first"} for k, v in zip(
            RESULT_VALUES, ("object", 0, 2, -1, -1, [0, 0, 65536], [0, 0, 0]))},
        "ai_label": 2,
    }
    return {"schema": VERSION, "case": "synthetic-case", "alignment": "plan-v1",
            "profile": "example-rules", "resources_sha256": "0"*64,
            "implementation": "example-A", "events": [event]}


def self_test():
    base = fixture()
    count = 0

    def case(edit, status, diff=None, missing=None, reference=None):
        nonlocal count
        other = deepcopy(base)
        edit(other)
        r = compare(base, other)
        assert r["status"] == status, r
        if diff:
            assert any(x.endswith(diff) for x in r["different"]), r
        if missing:
            assert any(x.endswith(missing) for x in r["unknown"]), r
        if reference:
            assert any(x.endswith(reference) for x in r["reference_findings"]), r
        count += 1

    def event(t):
        return t["events"][0]

    case(lambda t: t.update(implementation="example-B"), "observed-equal")
    case(lambda t: t.update(resources_sha256="1"*64), "incomparable")
    case(lambda t: t.update(profile="other-rules"), "incomparable")
    case(lambda t: t.update(alignment="other-plan"), "incomparable")
    case(lambda t: t["events"].clear(), "incomplete", missing=".missing")
    case(lambda t: event(t)["source"].update(signature=12), "different", diff=".signature")
    case(lambda t: event(t)["source"].update(logical_id=None), "incomplete", missing=".logical_id")
    case(lambda t: event(t)["candidate"].update(status="vacant", logical_id=None), "different", reference="right:vacant")
    case(lambda t: event(t)["candidate"].update(status="invalid", logical_id=None), "different", reference="right:invalid")
    case(lambda t: event(t)["candidate"].update(status="pending"), "different", reference="right:pending")
    case(lambda t: event(t)["clock"].update(frame_count=9), "different", diff=".frame_count")
    case(lambda t: event(t)["query"].update(p0=[1, 0, 0]), "different", diff=".p0")
    case(lambda t: event(t).update(query=None), "incomplete", missing=".query.p0")
    case(lambda t: event(t)["visits"]["entries"].reverse(), "different", diff=".segment")
    case(lambda t: event(t)["visits"]["entries"][0].update({"pass": "retry"}),
         "different", diff=".pass")
    case(lambda t: event(t)["visits"]["entries"][0].update({"pass": "unknown"}),
         "incomplete", missing=".pass")
    case(lambda t: event(t)["visits"]["entries"][0].update(mask=2, gate="block"), "different", diff=".mask")
    case(lambda t: event(t)["visits"]["entries"].pop(), "different", diff=".length")
    case(lambda t: event(t)["visits"].update(coverage="prefix"), "incomplete", missing=".tail")

    def short_prefix(t):
        event(t)["visits"]["entries"].pop()
        event(t)["visits"]["coverage"] = "prefix"

    case(short_prefix, "incomplete", missing=".length")
    case(lambda t: event(t)["result"]["hit_side"].update(origin="retry"),
         "different", diff=".origin")
    case(lambda t: event(t)["result"]["hit_side"].update(origin="unknown"),
         "incomplete", missing=".origin")
    case(lambda t: event(t)["result"]["hit_side"].update(value=None, origin="unknown"),
         "incomplete", missing=".value")
    case(lambda t: event(t).update(ai_label=0), "different", diff=".ai_label")

    def stop(t, state):
        event(t).update(reach=state, guard="guard-X" if state == "skipped" else None,
                        source=None, candidate=None, query=None, visits=None,
                        result=None, ai_label=None)

    case(lambda t: stop(t, "skipped"), "different", diff=".reach")
    case(lambda t: stop(t, "unknown"), "incomplete", missing=".reach")
    # The same explicitly skipped guard is comparable, unlike a missing entry.
    a, b = deepcopy(base), deepcopy(base)
    stop(a, "skipped")
    stop(b, "skipped")
    assert compare(a, b)["status"] == "observed-equal"
    count += 1
    event(b)["guard"] = "guard-Y"
    assert compare(a, b)["status"] == "different"
    count += 1
    # Raw difference remains diagnostic even when other observations are absent.
    a, b = deepcopy(base), deepcopy(base)
    event(b)["source"]["signature"] = None
    event(b)["ai_label"] = 1
    r = compare(a, b)
    assert r["status"] == "different" and r["unknown"] and r["different"]
    count += 1
    # Explicit invalid reference status survives lack of a matching other event.
    a, b = deepcopy(base), deepcopy(base)
    event(a)["candidate"].update(status="invalid", logical_id=None)
    b["events"].clear()
    r = compare(a, b)
    assert r["status"] == "incomplete" and r["reference_findings"] == [
        "7.plan-robot-A-sight.candidate.left:invalid"]
    count += 1
    case(lambda t: event(t).update(site="other-visibility", ai_label=None),
         "different", missing=".call-alignment")
    a, b = deepcopy(base), deepcopy(base)
    for t in (a, b):
        t["events"].append(deepcopy(event(t)))
        t["events"][1]["anchor"] = "another-call"
    b["events"].reverse()
    assert "7.anchor-order" in compare(a, b)["different"]
    count += 1
    empty = deepcopy(base)
    empty["events"] = []
    assert compare(empty, empty)["status"] == "incomplete"
    count += 1
    for bad in (
        lambda t: t.update(schema=True),
        lambda t: t.update(resources_sha256="z"*64),
        lambda t: t["events"].append(deepcopy(event(t))),
        lambda t: event(t).update(reach="skipped"),
        lambda t: event(t)["query"].update(radius=True),
        lambda t: event(t)["visits"]["entries"][0].update(side=6),
        lambda t: event(t)["visits"]["entries"][0].update({"pass": "live"}),
        lambda t: event(t)["result"]["point"].update(value=None),
        lambda t: event(t)["result"]["hit_type"].update(value="no-hit"),
        lambda t: event(t)["source"].update(status="unverified-status"),
        lambda t: event(t)["source"].update(status="vacant"),
        lambda t: event(t).update(tick=-1),
        lambda t: event(t).update(extra=1),
        lambda t: event(t)["query"].update(p0=[MIN_INT-1, 0, 0]),
        lambda t: event(t)["visits"].update(entries=[event(t)["visits"]["entries"][0]]*(MAX_VISITS+1)),
    ):
        t = deepcopy(base)
        bad(t)
        try:
            validate(t)
        except InvalidTrace:
            count += 1
        else:
            raise AssertionError("invalid trace accepted")
    try:
        json.loads('{"schema":1,"schema":1}', object_pairs_hook=strict_object)
    except InvalidTrace:
        count += 1
    else:
        raise AssertionError("duplicate key accepted")
    print(f"PASS: {count} synthetic observation comparisons and schema controls")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--self-test", action="store_true")
    mode.add_argument("--example", action="store_true")
    mode.add_argument("--compare", nargs=2, type=Path, metavar=("LEFT", "RIGHT"))
    args = parser.parse_args()
    try:
        if args.self_test:
            self_test()
        elif args.example:
            print(json.dumps(fixture(), indent=2))
        else:
            print(json.dumps(compare(*map(read_trace, args.compare)), indent=2))
    except (InvalidTrace, ValueError, OSError, RecursionError) as error:
        print(f"INVALID TRACE: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
