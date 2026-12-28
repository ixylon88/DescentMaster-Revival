#!/usr/bin/env python3
"""Check the research inventory, optionally verify pinned evidence exports.

No game process, game assets, save-file parser or production serializer.
The writer-site ledger covers the pinned writer's direct fwrite call sites,
not every member or consumer of the packed records. Model cases illustrate
necessary continuation distinctions, not equivalence of either engine.
"""
from __future__ import annotations

import argparse
import copy
import csv
import hashlib
import itertools
import json
from pathlib import Path
import re
from collections import Counter

ROOT = Path(__file__).resolve().parents[2]
FORMAT = Path("docs/file-formats")
MATRIX = FORMAT / "D1_PERSISTENCE_MATRIX.tsv"
MANIFEST = FORMAT / "D1_PERSISTENCE_EVIDENCE.json"
RENDERED = FORMAT / "D1_PERSISTENCE_MATRIX.md"
HEADER = ("id", "owner", "fields", "valid_when", "dos_encoding",
          "dos_restore", "diff_policy", "stage", "dependencies", "witness",
          "evidence", "writer_sites")
OWNERS = {"Context", "Flight", "Player", "Objects", "Weapons", "AI",
          "World", "Factory", "Reactor", "Effects", "Observation", "Global", "Feedback"}
ENCODING = {"HEADER", "RAW", "MIXED", "BASE", "ABSENT"}
RESTORE = {"READ", "OVERLAY", "NORMALIZE", "CONSTRUCT", "REBUILD",
           "AMBIENT", "MIXED", "IGNORE", "NA"}
POLICY_STAGES = {"BASELINE": {0}, "RETAIN": {0, 1, 2, 3}, "DERIVE": {4},
                 "EXTERNAL": {0, 5}, "GATE": {0}, "CHOICE": {5}}
# The two normal/zero-fill preview sites count separately. Each site
# appears exactly once as a primary coverage assignment, even if its raw
# record is subdivided into further semantic rows.
STATE_SITES = (613, 617, 620, 649, 654, 658, 661, 664, 665, 668, 671,
               674, 675, 678, 681, 682, 709, 710, 714, 715, 719, 720,
               723, 724, 729, 730, 731, 736, 737, 738, 739, 740, 741,
               742, 745, 746, 747, 748, 749, 755, 757, 758, 759, 760,
               761, 762)
AI_SITES = tuple(range(3773, 3791))
SITES = {f"S{i}" for i in STATE_SITES} | {f"A{i}" for i in AI_SITES}
WITNESSES = {
    "W01": ("Context / rule identity", "Verify signed level, resource/rule identity and all old/saved difficulty and cheat-policy pairs; reject unsupported phase before candidate construction. No external pilot mutation on failure."),
    "W02": ("Non-interfering capture", "Compare same menu interaction with and without capture, including active morph, prior render observations, automap and RNG. Preview cannot publish a gameplay observation."),
    "W03": ("Clock and input boundary", "Compare completed ticks, partial accumulator policy, logical pending inputs and timed work, with pause/focus changes and no loading elapsed time; record raw DOS clocks separately."),
    "W04": ("Player / progression", "Compare pickup and rescue before/after, protection equality/expiry, respawn survivor set, actual score and already credited events."),
    "W05": ("Weapons / feedback", "Compare first primary/secondary/flare, Fusion held and canceled, alternating phases, energy accounting, warning and real score vs popup across cold/warm restores."),
    "W06": ("Identity, order and geometry", "Exercise free holes, slot reuse, pending death, equal-distance ties, first movement and reconstructed chains; compare geometry/caller results only at reached phases."),
    "W07": ("Delayed effects and copies", "Before/at/after release and deletion, compare live attachments, occupied debris including pending removal, admitted children, rewards and next impulse. Do not replay a committed blast."),
    "W08": ("Live projectiles", "Compare owner after death, reused target, Homing launch versus retention, Proximity age equality, persistent contact, Smart draw/order and active impact slots."),
    "W09": ("Walls, triggers and effects", "Compare active linked door order/reversal, obstruction, one-shot flag, stuck flare, monitor destination, blast timer at 3/4 s, side textures and first passage query."),
    "W10": ("Reactor / death / exit", "Compare physical reactor and boss handoff, countdown, already emitted cues, pending transition and new ship; reject unsupported death/escape phases explicitly."),
    "W11": ("Robot AI", "Compare local clocks, awareness delivery, eight shared cloak memories, path span/cursor/frontier, replan and next attempt, animation and first reached sight."),
    "W12": ("Published observations", "Compare ordered bounded candidate list and full drawn set, stale generation, before-first-render launch, danger warning and explored rooms; vary rendering cadence separately."),
    "W13": ("Boss", "Compare gate success/failure, teleport destination and order, cloak hit and firing clock, death cue and reactor handoff before/after boundary."),
    "W14": ("Factories", "Compare in-progress morph, pending birth, creation and allocation failure, capacity, disable/lives, producer count and creator reference; capture must not finish morph."),
    "W15": ("Random streams", "Compare each stream's state and next consumer, including short-frame palette draw and no-effect cases, without substituting a common seed."),
}


def tokens(s):
    return () if s == "-" else tuple(s.split(","))


def insist(condition, message):
    if not condition:
        raise ValueError(message)


def read_rows(root):
    with (root / MATRIX).open(encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f, delimiter="\t")
        insist(tuple(reader.fieldnames or ()) == HEADER, "unexpected matrix columns")
        rows = list(reader)
    return rows


def read_manifest(root):
    return json.loads((root / MANIFEST).read_text(encoding="utf-8"))["sources"]


def validate(rows, sources, root):
    known = {}
    evidence = {Path(s["path"]).stem for s in sources if s["group"] == "dmr"}
    source_keys = [(s["group"], s["path"]) for s in sources]
    insist(len(source_keys) == len(set(source_keys)), "duplicate source export key")
    for s in sources:
        insist(re.fullmatch(r"[a-f0-9]{40}", s["ref"]) and
               re.fullmatch(r"[a-f0-9]{40}", s["blob"]), "unpinned source")
        insist(s["repo"].startswith("ixylon88/") and
               not Path(s["path"]).is_absolute() and ".." not in Path(s["path"]).parts,
               "invalid evidence path")
    seen_sites = Counter()
    for r in rows:
        insist(set(r) == set(HEADER) and all(v and v == v.strip() for v in r.values()),
               f"missing/extra/untrimmed field: {r.get('id')}")
        key = r["id"]
        insist(re.fullmatch(r"[A-Z]+-\d\d", key) and key not in known, f"duplicate/invalid id {key}")
        known[key] = r
        insist(r["owner"] in OWNERS, f"{key}: owner")
        insist(r["dos_encoding"] in ENCODING and r["dos_restore"] in RESTORE, f"{key}: DOS class")
        insist(r["diff_policy"] in POLICY_STAGES and
               int(r["stage"]) in POLICY_STAGES[r["diff_policy"]], f"{key}: policy/stage mismatch")
        insist(r["witness"] in WITNESSES, f"{key}: unknown witness")
        refs = tokens(r["evidence"])
        insist(refs and all(ref in evidence and (root / FORMAT / (ref + ".md")).is_file()
                            for ref in refs), f"{key}: unknown/missing research reference")
        sites = tokens(r["writer_sites"])
        insist(not sites or r["dos_encoding"] in {"RAW", "HEADER", "MIXED"}, f"{key}: impossible writer assignment")
        seen_sites.update(sites)
    insist(set(r["owner"] for r in rows) == OWNERS, "missing owner")
    insist(set(r["witness"] for r in rows) == set(WITNESSES), "missing witness")
    insist(set(seen_sites) == SITES and set(seen_sites.values()) == {1}, "writer coverage != exact site ledger")
    # Dependencies are prerequisites for reconstruction, not arbitrary
    # references between game objects. Equal-stage dependencies are ordered.
    visited, visiting = set(), set()
    def visit(key):
        insist(key not in visiting, f"dependency cycle {key}")
        if key in visited:
            return
        visiting.add(key)
        for dep in tokens(known[key]["dependencies"]):
            insist(dep in known and dep != key, f"{key}: missing/self dependency {dep}")
            insist(int(known[dep]["stage"]) <= int(known[key]["stage"]), f"{key}: later-stage dependency {dep}")
            visit(dep)
        visiting.remove(key)
        visited.add(key)
    for key in known:
        visit(key)


def verify_exports(sources, evidence_root):
    for s in sources:
        p = evidence_root / s["group"] / s["path"]
        data = p.read_bytes()
        actual = hashlib.sha1(b"blob " + str(len(data)).encode("ascii") + b"\0" + data).hexdigest()
        insist(actual == s["blob"], f"blob mismatch: {p}")
    for filename, first, last, expected in (("STATE.C", 613, 762, STATE_SITES),
                                              ("AI.C", 3771, 3792, AI_SITES)):
        raw = (evidence_root / "dos" / "MAIN" / filename).read_bytes()
        lines = raw.decode("latin-1").splitlines()
        sites = tuple(i for i, line in enumerate(lines, 1)
                      if first <= i <= last and re.search(r"\bfwrite\s*\(", line))
        insist(sites == expected, f"writer sites changed: {filename}")
    print(f"{len(sources)} pinned evidence blobs and {len(SITES)} direct writer sites verified")


def render(rows):
    out = ["# D1 persistence matrix — historical v7 / proposed Win64 logical continuation",
           "", "Generated from [D1_PERSISTENCE_MATRIX.tsv](D1_PERSISTENCE_MATRIX.tsv) by",
           "[verify_d1_persistence_matrix.py](../../modern/tools/verify_d1_persistence_matrix.py).",
           "See [interpretation and limits](D1_PERSISTENCE_CONSOLIDATION.md) first.",
           "", f"**{len(rows)} semantic state groups, {len(OWNERS)} owners, {len(WITNESSES)} witness families.**",
           "These are research groups, not a byte/member-complete state schema.",
           "S/A sites are direct historical writer calls in STATE.C / AI.C; a packed record",
           "is assigned once to a primary group and may have additional semantic rows.", ""]
    for owner in dict.fromkeys(r["owner"] for r in rows):
        out.extend([f"## {owner}", "",
                    "| ID / fields | Validity predicate / context | DOS encoding → restore | Proposed policy / stage | Prerequisites / witness | Research / writer sites |",
                    "| --- | --- | --- | --- | --- | --- |"])
        for r in rows:
            if r["owner"] != owner:
                continue
            links = ", ".join(f"[{x.replace('D1_', '').replace('_', ' ').title()}]({x}.md)" for x in tokens(r["evidence"]))
            dep = ", ".join(tokens(r["dependencies"])) or "—"
            sites = ", ".join(tokens(r["writer_sites"])) or "—"
            out.append(f"| **{r['id']}**: {r['fields']} | {r['valid_when']} | {r['dos_encoding']} → {r['dos_restore']} | {r['diff_policy']} / {r['stage']} | {dep}; {r['witness']} | {links}; {sites} |")
        out.append("")
    out.extend(["## Deferred witness families", "", "| ID | Controlled experiment | Acceptance focus |", "| --- | --- | --- |"])
    for key, (title, case) in WITNESSES.items():
        out.append(f"| {key} | {title} | {case} |")
    out.extend(["", "Every family remains open for complete engine continuation evidence, even where individual older source/model or runtime fixtures exist.", ""])
    return "\n".join(out)


def negative_catalog_cases(rows, sources, root):
    def bad(change):
        altered = copy.deepcopy(rows)
        change(altered)
        try:
            validate(altered, sources, root)
        except ValueError:
            return
        raise AssertionError("invalid catalog was accepted")
    bad(lambda a: a.append(a[0].copy()))
    bad(lambda a: a[0].update(writer_sites="-"))
    bad(lambda a: a[1].update(writer_sites=a[0]["writer_sites"]))
    bad(lambda a: a[0].update(witness="W99"))
    bad(lambda a: a[0].update(evidence="D1_UNKNOWN"))
    bad(lambda a: a[0].update(dependencies="NO-99"))
    bad(lambda a: a[0].update(dependencies=a[0]["id"]))
    bad(lambda a: a[0].update(dependencies="HUD-05"))
    bad(lambda a: a[0].update(diff_policy="DERIVE"))
    bad(lambda a: a[0].update(dos_encoding="ABSENT"))
    bad(lambda a: a[2].update(dependencies="CTX-04"))  # CTX-04 already depends on CTX-03
    print("11 catalog mutation rejection cases passed")


def abstract_witnesses():
    # A delta is against one verified baseline. Absence of an operation is
    # not a deletion, and a new object with a reused slot is a new identity.
    cases = 0
    baseline = {(0, 1): 10, (1, 1): 20}
    ids = ((0, 1), (1, 1), (0, 2))
    for values in itertools.product((None, 0, 10, 20), repeat=len(ids)):
        if values[0] is not None and values[2] is not None:
            continue  # simultaneous generations in one slot not admitted
        target = {key: value for key, value in zip(ids, values) if value is not None}
        removed = set(baseline) - set(target)
        changed = {key: value for key, value in target.items() if key not in baseline or baseline[key] != value}
        rebuilt = {key: value for key, value in baseline.items() if key not in removed}
        rebuilt.update(changed)
        assert rebuilt == target
        if (0, 1) not in target and (0, 2) in target:
            assert (0, 1) not in rebuilt
        cases += 1
    # Sorting records for deterministic transport is not sorting consumer order.
    order_cases = 0
    for order in itertools.permutations(range(5)):
        distances = {i: 1 for i in order}
        first = min(order, key=distances.get)
        encoded = sorted(distances.items())
        restored = dict(encoded)
        assert min(order, key=restored.get) == first
        if first != min(restored, key=restored.get):
            order_cases += 1
    assert order_cases == 96
    # Distinct states with the same visible carrier or effect flag.
    for pending, emitted in itertools.product((False, True), repeat=2):
        if pending and emitted:
            continue
        def dispatch(state):
            owed, done = state
            if owed and not done:
                return (False, True), 1
            return state, 0
        saved = (pending, emitted)
        uninterrupted, event = dispatch(saved)
        restored, restored_event = dispatch(tuple(saved))
        assert (restored, restored_event) == (uninterrupted, event)
        assert dispatch(restored)[1] == 0
        assert restored_event + int(emitted) <= 1
    # Clock time is exactly derived from the completed tick, not wall time.
    for tick in range(6000):
        exact = tick * 65536 // 60
        assert exact == (tick // 60) * 65536 + (tick % 60) * 65536 // 60
    # Same seed, different number of draws, different next value. The
    # pedagogical recurrence is deliberately NOT either game's RNG.
    def step(v):
        return (5 * v + 1) % 97
    mismatches = 0
    for seed in range(97):
        a = step(seed)
        b = step(a)
        restored_state = a
        assert step(restored_state) == b
        mismatches += step(seed) != b
    assert mismatches == 96
    print(f"{cases} baseline/tombstone cases; 120 order permutations ({order_cases} changed ties); "
          "3 admitted pending/consumed cases; 6000 tick identities; 97 abstract RNG cases passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--evidence-root", type=Path, help="directory with group/path pinned exports")
    parser.add_argument("--render", action="store_true", help="regenerate Markdown from reviewed TSV")
    args = parser.parse_args()
    rows = read_rows(args.root)
    sources = read_manifest(args.root)
    validate(rows, sources, args.root)
    rendered = render(rows)
    out = args.root / RENDERED
    if args.render:
        out.write_bytes(rendered.encode("utf-8"))
    insist(out.read_bytes() == rendered.encode("utf-8"), "generated matrix differs; rerun --render")
    print(f"{len(rows)} rows; {len(OWNERS)} owners; {len(WITNESSES)} witness families; "
          f"{len(STATE_SITES)} STATE + {len(AI_SITES)} AI writer sites assigned")
    print("policy counts:", dict(sorted(Counter(r["diff_policy"] for r in rows).items())))
    negative_catalog_cases(rows, sources, args.root)
    abstract_witnesses()
    if args.evidence_root:
        verify_exports(sources, args.evidence_root)


if __name__ == "__main__":
    main()
