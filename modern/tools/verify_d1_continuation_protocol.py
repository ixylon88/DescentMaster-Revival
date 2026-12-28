#!/usr/bin/env python3
"""Data-free first-continuation-tick protocol checks; no game adapter/save format.

The typed comparator is an internal synthetic witness, not a new game-trace
interchange. FVI/visibility sub-observations retain their existing contract.
"""
from __future__ import annotations

import argparse
import copy
import csv
import hashlib
import itertools
import json
from dataclasses import dataclass, replace
from pathlib import Path
import re

import verify_d1_persistence_matrix as matrix

ROOT = Path(__file__).resolve().parents[2]
FORMAT = Path("docs/file-formats")
PROJECTIONS = FORMAT / "D1_CONTINUATION_PROJECTIONS.tsv"
CASES = FORMAT / "D1_CONTINUATION_CASES.tsv"
VIEW = FORMAT / "D1_CONTINUATION_PROJECTIONS.md"
MANIFEST = FORMAT / "D1_CONTINUATION_EVIDENCE.json"

# Common experimental controls, not a claim that the listed groups are a
# sufficient runtime state. OBS-06 pulls in both draw observations and map.
COMMON = frozenset(("CTX-01", "CTX-02", "CTX-03", "CTX-04", "CTX-05",
                    "CTX-06", "CTX-08", "TIME-01", "TIME-02", "TIME-04",
                    "TIME-05", "PLY-07", "FX-03", "OBS-03", "OBS-06", "RNG-01"))
MODES = {
    "BASELINE": {"CONTEXT"},
    "RETAIN": {"CONTEXT", "VALUE", "IDENTITY", "ORDERED", "CLOCK", "EVENT"},
    "DERIVE": {"DERIVED"},
    "EXTERNAL": {"CONTROL"},
    "GATE": {"GATE"},
    "CHOICE": {"CHOICE"},
}
PROJ_HEADER = ("id", "mode", "required_projection", "first_discriminating_evidence")
CASE_HEADER = ("family", "primary_cases", "controlled_input", "planned_anchor",
               "positive_or_negative_control", "additional_roots")


def insist(condition, reason):
    if not condition:
        raise ValueError(reason)


def table(path, columns):
    with path.open(encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f, delimiter="\t")
        insist(tuple(reader.fieldnames or ()) == columns, f"invalid header: {path.name}")
        rows = list(reader)
    for row in rows:
        insist(set(row) == set(columns) and all(v and v == v.strip() for v in row.values()),
               f"invalid row: {path.name}")
        insist(not any("|" in v or "\n" in v for v in row.values()), "invalid table output")
    return rows


def indexed(rows, key):
    result = {r[key]: r for r in rows}
    insist(len(result) == len(rows), f"duplicate {key}")
    return result


def closure(rows, roots):
    known = set()
    todo = list(roots)
    while todo:
        key = todo.pop()
        insist(key in rows, f"unknown dependency {key}")
        if key in known:
            continue
        known.add(key)
        todo.extend(matrix.tokens(rows[key]["dependencies"]))
    return known


def validate_catalog(rows, projections, cases):
    groups = indexed(rows, "id")
    proj = indexed(projections, "id")
    plan = indexed(cases, "family")
    insist(set(groups) == set(proj), "projection coverage differs from persistence groups")
    insist(set(plan) == set(matrix.WITNESSES) == {r["witness"] for r in rows},
           "witness family coverage differs")
    for key, row in groups.items():
        insist(proj[key]["mode"] in MODES[row["diff_policy"]], f"{key}: policy/projection mismatch")
    anchors = [row["planned_anchor"] for row in cases]
    insist(len(anchors) == len(set(anchors)), "duplicate planned anchor")
    result = {}
    for family in plan:
        roots = {r["id"] for r in rows if r["witness"] == family}
        additional = matrix.tokens(plan[family]["additional_roots"])
        insist(set(additional) <= set(groups) and len(additional) == len(set(additional)),
               f"{family}: invalid additional case roots")
        roots |= set(additional)
        deps = closure(groups, roots | COMMON)
        # Reconstruct the closure independently by a fixed-point expansion.
        fixed = roots | COMMON
        while True:
            expanded = fixed | {d for key in fixed for d in matrix.tokens(groups[key]["dependencies"])}
            if expanded == fixed:
                break
            fixed = expanded
        insist(deps == fixed and deps >= roots, f"{family}: wrong closure")
        result[family] = (roots, deps)
    return groups, proj, plan, result



def catalog_mutations(rows, projections, cases):
    bad = [
        (projections[:-1], cases),
        (projections + [projections[0].copy()], cases),
        ([dict(projections[0], mode="DERIVED"), *projections[1:]], cases),
        (projections, cases[:-1]),
        (projections, [dict(cases[0], planned_anchor=cases[1]["planned_anchor"]), *cases[1:]]),
        ([dict(projections[0], id="NO-99"), *projections[1:]], cases),
        (projections, [dict(cases[0], additional_roots="NO-99"), *cases[1:]]),
    ]
    for p, c in bad:
        try:
            validate_catalog(rows, p, c)
        except ValueError:
            continue
        raise AssertionError("invalid catalog mutation accepted")
    print(f"{len(bad)} invalid catalog controls passed")


def render(groups, proj, plan, closures):
    out = ["# D1 first-continuation-tick projection and case index", "",
           "Generated from the [projection TSV](D1_CONTINUATION_PROJECTIONS.tsv) and",
           "[case TSV](D1_CONTINUATION_CASES.tsv), joined by stable IDs to the",
           "[persistence matrix](D1_PERSISTENCE_MATRIX.md).",
           "Read the [protocol and limits](D1_CONTINUATION_PROTOCOL.md) first.", "",
           "The proposed projection is a semantic contract, not member-complete instrumentation.",
           "Each closure is the known prerequisite closure plus common controls and cross-family case roots, not proof",
           "that unspecified runtime interactions are irrelevant. Every family remains open.", "",
           "## Witness and known dependency closure", "",
           "| Family | Cases | Controlled input | Planned anchor / control | Roots / closure |",
           "| --- | --- | --- | --- | --- |"]
    for key, case in plan.items():
        roots, deps = closures[key]
        out.append(f"| {key} | {case['primary_cases']} | {case['controlled_input']} | "
                   f"{case['planned_anchor']}; {case['positive_or_negative_control']} | {len(roots)} / {len(deps)} |")
    out += ["", "Common controls: " + ", ".join(sorted(COMMON)) + ".", "",
            "### Exact known closure memberships", ""]
    for key, (roots, deps) in closures.items():
        out.append(f"- **{key}** (additional case roots: {plan[key]['additional_roots']}) — {', '.join(sorted(deps))}")
    out += ["", "## Semantic group projections", ""]
    for owner in dict.fromkeys(r["owner"] for r in groups.values()):
        out += [f"### {owner}", "", "| Group / policy | Mode | Required projection | First discriminating evidence |",
                "| --- | --- | --- | --- |"]
        for key, group in groups.items():
            if group["owner"] != owner:
                continue
            p = proj[key]
            out.append(f"| {key} / {group['diff_policy']} | {p['mode']} | "
                       f"{p['required_projection']} | {p['first_discriminating_evidence']} |")
        out.append("")
    return "\n".join(out)


def verify_exports(root, evidence_root):
    manifest = json.loads((root / MANIFEST).read_text(encoding="utf-8"))["sources"]
    keys = set()
    for entry in manifest:
        relative = Path(entry["path"])
        key = (entry["group"], relative)
        insist(key not in keys and entry["group"] in {"dmr", "dos", "win"} and
               not relative.is_absolute() and ".." not in relative.parts and
               re.fullmatch(r"[a-f0-9]{40}", entry["ref"]) and
               re.fullmatch(r"[a-f0-9]{40}", entry["blob"]), "invalid evidence manifest")
        keys.add(key)
        data = (evidence_root / entry["group"] / relative).read_bytes()
        digest = hashlib.sha1(b"blob " + str(len(data)).encode("ascii") + b"\0" + data).hexdigest()
        insist(digest == entry["blob"], f"blob mismatch: {key}")
    print(f"{len(keys)} pinned exact evidence blobs verified")


# This intentionally uses typed in-memory records only. Scope-specific adapters
# must establish real anchors, validity, context and coverage separately.
@dataclass(frozen=True)
class Context:
    case: str
    alignment: str
    build: str
    rule: str
    resources: str
    input_plan: str
    observation_plan: str
    clock_domain: str
    boundary: str
    tier: str


@dataclass(frozen=True)
class Anchor:
    id: str
    site: str
    fields: tuple[str, ...]
    must_reach: bool = True
    required_active: tuple[str, ...] = ()


@dataclass(frozen=True)
class Cell:
    status: str
    value: object = None
    origin: str = ""


@dataclass(frozen=True)
class Observation:
    anchor: str
    site: str
    reach: str
    cells: tuple[tuple[str, Cell], ...] = ()
    reason: str = ""


@dataclass(frozen=True)
class Trace:
    context: Context
    records: tuple[Observation, ...]
    complete: bool = True


def exact_value(v):
    # No float, bool-as-int or null confusion. Tuple is an ordered observation;
    # sets must be explicitly canonicalized by the appropriate domain adapter.
    return type(v) in (str, bool, int) or (type(v) is tuple and all(exact_value(x) for x in v))


def exact_equal(a, b):
    if type(a) is not type(b):
        return False
    if type(a) is tuple:
        return len(a) == len(b) and all(exact_equal(x, y) for x, y in zip(a, b))
    return a == b


def check_trace(plan, trace):
    anchors = {a.id: a for a in plan}
    insist(len(anchors) == len(plan) and bool(plan), "invalid anchor plan")
    insist(all(a.id and a.site and a.fields and len(a.fields) == len(set(a.fields)) and
               set(a.required_active) <= set(a.fields)
               for a in plan), "invalid field plan")
    insist(all(isinstance(x, str) and x for x in vars(trace.context).values()), "invalid context")
    insist(type(trace.complete) is bool, "invalid coverage")
    records = {o.anchor: o for o in trace.records}
    insist(len(records) == len(trace.records), "duplicate observation")
    for key, o in records.items():
        insist(key in anchors and bool(o.site), "unplanned observation")
        insist(o.reach in {"reached", "skipped", "not-applicable", "unknown"}, "unknown reach")
        if o.reach != "reached":
            insist(not o.cells and bool(o.reason), "unreached observation carries payload or lacks reason")
            continue
        insist(not o.reason, "reached observation has skip reason")
        cells = dict(o.cells)
        insist(len(cells) == len(o.cells) and set(cells) <= set(anchors[key].fields), "duplicate/unplanned cell")
        for c in cells.values():
            insist(c.status in {"known", "no-reference", "inactive", "unknown"}, "invalid cell state")
            if c.status == "known":
                insist(exact_value(c.value) and bool(c.origin) and c.origin != "unknown", "known cell lacks valid value/origin")
            else:
                insist(c.value is None and bool(c.origin), "non-value cell carries value or lacks reason/provenance")
    return records


def compare(plan, left, right):
    a = check_trace(plan, left)
    b = check_trace(plan, right)
    if left.context != right.context:
        return {"status": "incomparable", "different": [], "unknown": [],
                "first_observed": None, "first_certified_anchor": None, "not_reached": []}
    different, unknown, not_reached = [], [], []
    first, first_certified = None, None
    earlier_unknown = False
    # Compare in the EXTERNALLY planned anchor order, not by aligning actual
    # game calls by ordinal. At a single scope actual decision order must be a
    # captured ordered cell; a complete reordered anchor stream is itself a
    # diagnostic finding. Cannot certify an earlier mismatch from a prefix.
    seen_a = [o.anchor for o in left.records]
    seen_b = [o.anchor for o in right.records]
    planned = [anchor.id for anchor in plan]
    aligned_order = (seen_a == [k for k in planned if k in a] and
                     seen_b == [k for k in planned if k in b])
    if left.complete and right.complete and set(seen_a) == set(seen_b) and seen_a != seen_b:
        different.append("observation-order")
        first = "observation-order"
        # This is an ordering discrepancy, not a certified runtime event.
    if not aligned_order:
        unknown.append("anchor-order-not-aligned")
    for anchor in plan:
        k = anchor.id
        diffs, gaps = [], []
        x, y = a.get(k), b.get(k)
        if x is None or y is None:
            gaps.append(k + ".missing")
        elif x.site != y.site or x.site != anchor.site:
            if x.site != y.site:
                diffs.append(k + ".site")
            else:
                gaps.append(k + ".unaligned-site")
        elif x.reach == "unknown" or y.reach == "unknown":
            gaps.append(k + ".reach")
        elif x.reach != y.reach:
            diffs.append(k + ".reach")
        elif x.reach != "reached":
            if x.reason != y.reason:
                diffs.append(k + ".guard")
            if anchor.must_reach:
                not_reached.append(k)
        else:
            cx, cy = dict(x.cells), dict(y.cells)
            for field in anchor.fields:
                u, v = cx.get(field), cy.get(field)
                label = k + "." + field
                if u is None or v is None or u.status == "unknown" or v.status == "unknown":
                    gaps.append(label)
                elif u.status == v.status == "inactive" and field in anchor.required_active:
                    gaps.append(label + ".required-active")
                elif u.status != v.status or u.origin != v.origin:
                    diffs.append(label + ".validity-or-origin")
                elif u.status == "known" and not exact_equal(u.value, v.value):
                    diffs.append(label)
        if diffs and first is None:
            first = k
            # At best the earliest differing *planned anchor*. Requires
            # all earlier anchors known and complete captures (conservative).
            if not earlier_unknown and not not_reached and left.complete and right.complete and aligned_order:
                first_certified = k
        different.extend(diffs)
        unknown.extend(gaps)
        earlier_unknown = earlier_unknown or bool(gaps)
    if not left.complete or not right.complete:
        unknown.append("capture-prefix")
    status = ("different" if different else "incomplete" if unknown else
              "not-reached" if not_reached else "observed-equal")
    return {"status": status, "different": different, "unknown": unknown,
            "first_observed": first, "first_certified_anchor": first_certified,
            "not_reached": not_reached}


CONTEXT = Context("synthetic", "planned-v1", "abstract-build", "abstract-rule",
                  "invented-resource", "one-resolved-step", "same-stimulus",
                  "abstract-tick", "completed-step", "model")
PLAN = (Anchor("before", "checkpoint", ("state",), required_active=("state",)),
        Anchor("decision", "decision-site", ("owner", "ordered", "conditional"), required_active=("owner", "ordered")),
        Anchor("commit", "checkpoint", ("state",), required_active=("state",)))


def known(v, origin="logical"):
    return Cell("known", v, origin)


def observation(anchor, *values):
    return Observation(anchor.id, anchor.site, "reached",
                       tuple(zip(anchor.fields, (known(v) for v in values))))


def synthetic_trace():
    return Trace(CONTEXT, (observation(PLAN[0], 10),
                          observation(PLAN[1], ("owner", 1), (2, 1),
                                      0),
                          observation(PLAN[2], 11)))


def edit(trace, index, **changes):
    rows = list(trace.records)
    rows[index] = replace(rows[index], **changes)
    return replace(trace, records=tuple(rows))


def edit_cell(trace, index, field, cell):
    cells = tuple((k, cell if k == field else v) for k, v in trace.records[index].cells)
    return edit(trace, index, cells=cells)


def comparator_cases():
    t = synthetic_trace()
    r = edit_cell(t, 1, "ordered", known((1, 2)))
    missing_before = replace(t, records=t.records[1:])
    unknown_before = edit_cell(t, 0, "state", Cell("unknown", origin="not observed"))
    unknown_after = edit_cell(t, 2, "state", Cell("unknown", origin="not observed"))
    skipped = edit(t, 1, reach="skipped", cells=(), reason="guard-false")
    na = edit(t, 1, reach="not-applicable", cells=(), reason="scope-excluded")
    unknown = edit(t, 1, reach="unknown", cells=(), reason="no capture")
    inactive = edit_cell(t, 1, "conditional", Cell("inactive", origin="guard-false"))
    no_ref = edit_cell(t, 1, "conditional", Cell("no-reference", origin="sentinel"))
    prefix = replace(t, complete=False, records=t.records[:2])
    different_site = edit(t, 1, site="another-site")
    inactive_required = edit_cell(t, 0, "state", Cell("inactive", origin="guard-false"))
    reordered = replace(t, records=(t.records[1], t.records[0], t.records[2]))
    cases = [
        (t, t, "observed-equal", None, None),
        (t, r, "different", "decision", "decision"),
        (missing_before, r, "different", "decision", None),
        (unknown_before, r, "different", "decision", None),
        (t, edit_cell(r, 2, "state", Cell("unknown", origin="missing")), "different", "decision", "decision"),
        (unknown_after, unknown_after, "incomplete", None, None),
        (missing_before, missing_before, "incomplete", None, None),
        (t, missing_before, "incomplete", None, None),
        (skipped, skipped, "not-reached", None, None),
        (na, na, "not-reached", None, None),
        (t, skipped, "different", "decision", "decision"),
        (skipped, edit(skipped, 1, reason="different-guard"), "different", "decision", None),
        (unknown, unknown, "incomplete", None, None),
        (t, unknown, "incomplete", None, None),
        (inactive, inactive, "observed-equal", None, None),
        (inactive, t, "different", "decision", "decision"),
        (no_ref, no_ref, "observed-equal", None, None),
        (no_ref, t, "different", "decision", "decision"),
        (t, edit_cell(t, 1, "conditional", known(False)), "different", "decision", "decision"),
        (t, edit_cell(t, 1, "owner", known(("owner", 2))), "different", "decision", "decision"),
        (t, edit_cell(t, 1, "conditional", known(0, "different-provenance")), "different", "decision", "decision"),
        (prefix, prefix, "incomplete", None, None),
        (prefix, r, "different", "decision", None),
        (t, different_site, "different", "decision", "decision"),
        (different_site, different_site, "incomplete", None, None),
        (t, replace(t, context=replace(CONTEXT, resources="different")), "incomparable", None, None),
        (t, replace(t, context=replace(CONTEXT, input_plan="different")), "incomparable", None, None),
        (t, replace(t, context=replace(CONTEXT, observation_plan="different")), "incomparable", None, None),
        (t, replace(t, context=replace(CONTEXT, build="different")), "incomparable", None, None),
        (t, reordered, "different", "observation-order", None),
        (reordered, reordered, "incomplete", None, None),
        (inactive_required, inactive_required, "incomplete", None, None),
        (inactive_required, r, "different", "before", "before"),
    ]
    for left, right, status, first, certified in cases:
        out = compare(PLAN, left, right)
        insist((out["status"], out["first_observed"], out["first_certified_anchor"]) ==
               (status, first, certified), f"comparator case failed: {out}")
    # Reached optional gate can be explicitly skipped, but a mandatory
    # decision cannot claim it was executed.
    optional = (PLAN[0], replace(PLAN[1], must_reach=False), PLAN[2])
    insist(compare(optional, skipped, skipped)["status"] == "observed-equal", "optional guard")
    # Explicit rejection comparison is an admission result, not a tick.
    reject_plan = (Anchor("admission", "admission", ("result", "unchanged")),)
    reject = Trace(replace(CONTEXT, boundary="admission-only"),
                   (observation(reject_plan[0], "rejected", True),))
    insist(compare(reject_plan, reject, reject)["status"] == "observed-equal", "admission-only result")
    bad = [
        replace(t, records=t.records + (t.records[0],)),
        edit(t, 0, anchor="unplanned"),
        edit(t, 0, reach="skipped"),
        edit(t, 0, cells=(), reach="skipped", reason=""),
        edit(t, 0, reach="bogus"),
        edit_cell(t, 0, "state", Cell("known", None, "logical")),
        edit_cell(t, 0, "state", Cell("known", 1.0, "logical")),
        edit_cell(t, 0, "state", Cell("unknown", 1, "missing")),
        edit_cell(t, 0, "state", Cell("known", 1, "")),
        edit_cell(t, 0, "state", Cell("known", 1, "unknown")),
        edit(t, 0, cells=t.records[0].cells + t.records[0].cells),
        edit(t, 0, cells=(("unplanned", known(0)),)),
        replace(t, context=replace(CONTEXT, alignment="")),
    ]
    for trace in bad:
        try:
            compare(PLAN, trace, t)
        except ValueError:
            continue
        raise AssertionError("invalid abstract record accepted")
    print(f"{len(cases) + 2} comparison/negative-reach cases; {len(bad)} invalid-record controls passed")


# Pure, invented state machine. No Descent mechanics, RNG or engine formats.
# It shows why a candidate, even with identical visible count, can diverge.
@dataclass(frozen=True)
class Toy:
    members: tuple[str, ...]
    order: tuple[str, ...]
    stream: int
    owed: bool
    done: bool
    tick: int


TOY_PLAN = (Anchor("capture", "read-only-capture", ("state",)),
            Anchor("candidate", "before-step", ("state",)),
            Anchor("consumer", "toy-dispatch", ("winner", "sample", "event")),
            Anchor("commit", "completed-step", ("state",)))


def project(s):
    return s.members, s.order, s.stream, s.owed, s.done, s.tick


def advance(s):
    winner = s.order[0] if s.order else "none"
    sample = (s.stream * 5 + 1) % 97
    event = int(s.owed and not s.done)
    after = replace(s, stream=sample, tick=s.tick + 1,
                    owed=False, done=s.done or bool(event))
    return after, (winner, sample, event)


def delta(baseline, state):
    return (set(baseline) - set(state.members), set(state.members) - set(baseline),
            state.order, state.stream, state.owed, state.done, state.tick)


def restore(baseline, saved, outgoing):
    removed, born, order, stream, owed, done, tick = saved
    # Old outgoing state is deliberately not consulted. The explicit baseline
    # and delta define the toy candidate; this is not a native implementation.
    return Toy(tuple(sorted((set(baseline) - removed) | born)), order, stream, owed, done, tick)


def toy_trace(captured, candidate):
    after, effects = advance(candidate)
    return Trace(CONTEXT, (
        observation(TOY_PLAN[0], project(captured)),
        observation(TOY_PLAN[1], project(candidate)),
        observation(TOY_PLAN[2], *effects),
        observation(TOY_PLAN[3], project(after))))


def toy_cases():
    baseline = ("a:1", "b:1", "deleted:1")
    cold = Toy((), (), 0, False, False, 0)
    warm = Toy(("other:8",), ("other:8",), 88, False, True, 9000)
    ids = ("a:1", "b:1", "new:2", "slot:2")
    count = 0
    for order in itertools.permutations(ids):
        for stream in range(13):
            for owed, done in ((False, False), (True, False), (False, True)):
                state = Toy(tuple(sorted(ids)), order, stream, owed, done, 7)
                old = project(state)
                saved = delta(baseline, state)
                insist(project(state) == old, "capture changed source")
                control = toy_trace(state, state)
                for outgoing in (cold, warm):
                    candidate = restore(baseline, saved, outgoing)
                    insist(candidate is not state and compare(TOY_PLAN, control,
                           toy_trace(state, candidate))["status"] == "observed-equal",
                           "toy isolated restore diverged")
                    count += 1
    state = Toy(tuple(sorted(ids)), tuple(reversed(ids)), 31, True, False, 7)
    control = toy_trace(state, state)
    for wrong in (replace(state, order=tuple(sorted(ids))),
                  replace(state, stream=0), replace(state, owed=False),
                  replace(state, members=tuple(sorted(set(state.members) | {"deleted:1"}))),
                  replace(state, tick=0)):
        result = compare(TOY_PLAN, control, toy_trace(state, wrong))
        insist(result["status"] == "different" and result["first_certified_anchor"] == "candidate",
               "bad toy restore not detected before dispatch")
    # Capture itself can mutate, and that is separately identified before
    # comparing native restore correctness.
    mutated = replace(state, owed=False)
    insist(compare(TOY_PLAN, control, toy_trace(mutated, mutated))["first_certified_anchor"] ==
           "capture", "capture mutation lost")
    # A missing internal comparison can conceal the first actual divergence.
    # Still report later observed differences, but do not claim first cause.
    left = replace(control, records=(control.records[0], *control.records[2:]))
    wrong = toy_trace(state, replace(state, stream=0))
    insist(compare(TOY_PLAN, left, wrong)["first_certified_anchor"] is None,
           "missing pre-step projection incorrectly certified")
    print(f"{count} cold/warm isolated toy continuations; 5 candidate mutations, "
          "1 capture mutation, 1 incomplete-first-anchor control passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--evidence-root", type=Path)
    parser.add_argument("--render", action="store_true")
    args = parser.parse_args()
    rows = matrix.read_rows(args.root)
    projections = table(args.root / PROJECTIONS, PROJ_HEADER)
    cases = table(args.root / CASES, CASE_HEADER)
    groups, proj, plan, closures = validate_catalog(rows, projections, cases)
    data = render(groups, proj, plan, closures).encode("utf-8")
    if args.render:
        (args.root / VIEW).write_bytes(data)
    insist((args.root / VIEW).read_bytes() == data, "generated view differs; rerun --render")
    print(f"{len(proj)} group projections; {len(plan)} witness families; "
          f"closure sizes {min(len(v[1]) for v in closures.values())}..{max(len(v[1]) for v in closures.values())}")
    catalog_mutations(rows, projections, cases)
    comparator_cases()
    toy_cases()
    if args.evidence_root:
        verify_exports(args.root, args.evidence_root)


if __name__ == "__main__":
    main()
