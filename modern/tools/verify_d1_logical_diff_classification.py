#!/usr/bin/env python3
"""Check the 86-group logical-delta classification; no native disk codec."""
import argparse
from collections import Counter
import itertools
import json
from pathlib import Path
import re
import sys
import unittest

import verify_d1_continuation_protocol as protocol
import verify_d1_persistence_matrix as matrix
from verify_d1_runtime_completion import check_blob, check_keys, require

FORMATS = Path("docs/file-formats")
CLASSIFICATION = FORMATS / "D1_LOGICAL_DIFF_CLASSIFICATION.tsv"
RENDERED = FORMATS / "D1_LOGICAL_DIFF_CLASSIFICATION.md"
EVIDENCE = FORMATS / "D1_LOGICAL_DIFF_EVIDENCE.json"
HEADER = ("id", "class", "base_or_anchor", "authoritative_logical_delta",
          "rebuild_or_exclude", "validation_and_first_consumer", "native_source")
COUNTS = {
    "CONTEXT": 5, "ANCHOR": 6, "PATCH": 31, "LIFE": 7, "ORDER": 18,
    "DERIVE": 6, "EXTERNAL": 7, "GATE": 3, "FEEDBACK": 3,
}
POLICIES = {
    "RETAIN": {"CONTEXT", "ANCHOR", "PATCH", "LIFE", "ORDER"},
    "BASELINE": {"CONTEXT"}, "EXTERNAL": {"CONTEXT", "EXTERNAL"},
    "DERIVE": {"DERIVE"}, "GATE": {"GATE"}, "CHOICE": {"FEEDBACK"},
}
CONTEXT = {"CTX-01", "CTX-03", "CTX-04", "CTX-05", "CTX-06"}
ANCHORS = {"TIME-01", "TIME-02", "TIME-04", "PLY-01", "AI-08", "RNG-01"}
WIN_DOCS = {"docs/savegames.md", "docs/continuation.md",
            "docs/original-game-fixes.md", "docs/dos-comparisons.md"}
RESEARCH = {str(FORMATS / name) for name in (
    "D1_PERSISTENCE_MATRIX.tsv", "D1_PERSISTENCE_MATRIX.md",
    "D1_CONTINUATION_PROJECTIONS.tsv", "D1_CONTINUATION_PROJECTIONS.md",
    "D1_CONTINUATION_CASES.tsv", "D1_CONTINUATION_PROTOCOL.md",
    "D1_PERSISTENCE_CONSOLIDATION.md", "D1_RUNTIME_COMPLETION_MATRIX.md",
    "D1_NATIVE_DIFF_ACCEPTANCE.md", "D1_I3_EXTERNAL_OBSERVATIONS.md",
    "D1_I4_EXTERNAL_LIFECYCLES.md", "D1_I5_NESTED_OBSERVATIONS.md",
    "D1_I6_BOUNDARY_COMPARISONS.md",
)}


def validate(rows, old, projections, cases, evidence):
    # Reuse the previous exact ID and W-family closure validator.
    groups, proj, families, _closures = protocol.validate_catalog(old, projections, cases)
    classified = protocol.indexed(rows, "id")
    check_keys(classified, groups, "Classification coverage")
    require([r["id"] for r in rows] == [r["id"] for r in old],
            "Classification order differs from reviewed source ledger")
    paths = set(WIN_DOCS)
    for row in rows:
        key, kind = row["id"], row["class"]
        require(kind in COUNTS, f"{key}: unknown class")
        require(kind in POLICIES[groups[key]["diff_policy"]],
                f"{key}: incompatible previous policy")
        if kind == "CONTEXT" or key in CONTEXT:
            require(kind == "CONTEXT" and key in CONTEXT, f"{key}: wrong context")
        if kind == "ANCHOR" or key in ANCHORS:
            require(kind == "ANCHOR" and key in ANCHORS, f"{key}: wrong anchor")
        sources = row["native_source"].split(";")
        require(len(set(sources)) == len(sources) and all(
            path.startswith("src/") and ".." not in Path(path).parts and
            path in evidence["win64"]["files"] for path in sources
        ), f"{key}: missing/unpinned owner source")
        paths.update(sources)
    require(Counter(r["class"] for r in rows) == Counter(COUNTS),
            "Classification count changed")
    check_keys(evidence["research"]["files"], RESEARCH, "Research pins")
    check_keys(evidence["win64"]["files"], paths, "Native pins")
    return groups, proj, families


def verify_pins(pinset, root):
    require(re.fullmatch(r"[a-f0-9]{40}", pinset["commit"]) is not None,
            "Bad source commit")
    for path, digest in sorted(pinset["files"].items()):
        require(re.fullmatch(r"[a-f0-9]{40}", digest) is not None,
                f"Bad source SHA: {path}")
        check_blob(root / path, digest)
    return len(pinset["files"])


def render(rows, groups, evidence):
    commit = evidence["win64"]["commit"]
    lines = [
        "# D1 logical differential storage classification",
        "",
        "Generated from the [reviewed classification TSV](D1_LOGICAL_DIFF_CLASSIFICATION.tsv),",
        "joined to the unchanged [persistence ledger](D1_PERSISTENCE_MATRIX.tsv).",
        "Read [logical-delta contract and limits](D1_LOGICAL_DIFF_CONTRACT.md) first.",
        "",
        "**86 semantic groups — proposed storage obligations, not a byte/member-complete schema.**",
        "Source links identify current native owners or related validation sites, not proof",
        "of a disk field or support for every historical member. W/stage refer to the",
        "existing [continuation protocol](D1_CONTINUATION_PROTOCOL.md).",
        "",
        "| Primary class | Groups |",
        "| --- | ---: |",
    ]
    lines.extend(f"| {kind} | {count} |" for kind, count in COUNTS.items())
    last = None
    for row in rows:
        key = row["id"]
        group = groups[key]
        owner = group["owner"]
        if owner != last:
            lines.extend(["", f"## {owner}", "",
                          "| Group / policy → class | Basis / anchor | Logical data | Rebuild / exclude | Validation and first consumer | Native sources / W / stage |",
                          "| --- | --- | --- | --- | --- | --- |"])
            last = owner
        sources = ", ".join(
            f"[{Path(path).name}](https://github.com/ixylon88/Descent-Win64/blob/{commit}/{path})"
            for path in row["native_source"].split(";"))
        lines.append(f"| **{key}** {group['diff_policy']} → **{row['class']}** "
                     f"| {row['base_or_anchor']} | {row['authoritative_logical_delta']} "
                     f"| {row['rebuild_or_exclude']} | {row['validation_and_first_consumer']} "
                     f"| {sources}; {group['witness']}; stage {group['stage']} |")
    lines.extend(["", "No group is evidence of an implemented native archive field.", ""])
    return "\n".join(lines)


# Small typed scalar-overlay witness. Names and tuple tags are illustrative,
# not JSON member names, native encodings or a second continuation engine.
DOMAINS = {
    "amount": (0, 1, 100),
    "enabled": (False, True),
    "target": (("none",), ("live", 0), ("live", 1)),
}


def valid(key, value):
    return key in DOMAINS and any(protocol.exact_equal(value, sample)
                                  for sample in DOMAINS[key])


def check_scalar_state(state):
    check_keys(state, DOMAINS, "Toy scalar state")
    require(all(valid(key, value) for key, value in state.items()),
            "Toy scalar type/range invalid")


def sparse_overlay(base, current):
    check_scalar_state(base)
    check_scalar_state(current)
    return [(key, current[key]) for key in DOMAINS
            if not protocol.exact_equal(base[key], current[key])]


def restore_scalars(base, changes):
    check_scalar_state(base)
    restored = dict(base)
    seen = set()
    for key, value in changes:
        require(valid(key, value), "Toy scalar update invalid")
        require(key not in seen, "Toy duplicate update")
        seen.add(key)
        restored[key] = value
    return restored


def equal_state(left, right):
    return set(left) == set(right) and all(
        protocol.exact_equal(left[key], right[key]) for key in left)


def scalar_cases():
    states = [dict(zip(DOMAINS, values))
              for values in itertools.product(*DOMAINS.values())]
    count = 0
    for base, current in itertools.product(states, repeat=2):
        changes = sparse_overlay(base, current)
        require(len(changes) == sum(not protocol.exact_equal(base[key], current[key])
                                    for key in base), "Non-sparse toy update")
        require(equal_state(restore_scalars(base, changes), current), "Toy roundtrip differs")
        count += 1
    return count


def self_test(rows, old, projections, cases, evidence):
    class NegativeControls(unittest.TestCase):
        def test_removed_group(self):
            with self.assertRaisesRegex(ValueError, "missing"):
                validate(rows[:-1], old, projections, cases, evidence)

        def test_duplicate_group(self):
            with self.assertRaisesRegex(ValueError, "duplicate id"):
                validate(rows + [rows[0]], old, projections, cases, evidence)

        def test_unknown_class(self):
            with self.assertRaisesRegex(ValueError, "unknown class"):
                validate([dict(rows[0], **{"class": "DISCARD"}), *rows[1:]],
                         old, projections, cases, evidence)

        def test_rng_discard(self):
            changed = [dict(r, **{"class": "EXTERNAL"}) if r["id"] == "RNG-01" else r
                       for r in rows]
            with self.assertRaisesRegex(ValueError, "incompatible previous policy"):
                validate(changed, old, projections, cases, evidence)

        def test_anchor_lost(self):
            changed = [dict(r, **{"class": "PATCH"}) if r["id"] == "PLY-01" else r
                       for r in rows]
            with self.assertRaisesRegex(ValueError, "wrong anchor"):
                validate(changed, old, projections, cases, evidence)

        def test_unpinned_owner(self):
            with self.assertRaisesRegex(ValueError, "missing/unpinned owner"):
                validate([dict(rows[0], native_source="src/unreviewed.h"), *rows[1:]],
                         old, projections, cases, evidence)

        def test_reordered_catalog(self):
            with self.assertRaisesRegex(ValueError, "order differs"):
                validate([rows[1], rows[0], *rows[2:]], old, projections, cases, evidence)

        def test_scalar_false_zero_none(self):
            base = {"amount": 100, "enabled": True, "target": ("live", 0)}
            live = {"amount": 0, "enabled": False, "target": ("none",)}
            updates = sparse_overlay(base, live)
            self.assertEqual(len(updates), 3)
            self.assertTrue(equal_state(restore_scalars(base, updates), live))
            self.assertFalse(equal_state(restore_scalars(base, updates[:-1]), live))
            self.assertTrue(equal_state(restore_scalars(base, []), base))

        def test_scalar_wrong_type_and_conflict(self):
            base = {"amount": 100, "enabled": True, "target": ("live", 0)}
            for update in ([("amount", False)], [("enabled", 0)], [("target", None)],
                           [("missing", 0)], [("amount", 0), ("amount", 1)]):
                with self.subTest(update=update), self.assertRaises(ValueError):
                    restore_scalars(base, update)
            self.assertEqual(base, {"amount": 100, "enabled": True, "target": ("live", 0)})

    result = unittest.TextTestRunner(verbosity=2).run(
        unittest.defaultTestLoader.loadTestsFromTestCase(NegativeControls))
    require(result.wasSuccessful(), "Classification or scalar controls failed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--win64", type=Path, help="Pinned independent source checkout")
    parser.add_argument("--render", action="store_true", help="Regenerate reviewed Markdown view")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    root = args.root.resolve()
    try:
        old = matrix.read_rows(root)
        projections = protocol.table(root / FORMATS / "D1_CONTINUATION_PROJECTIONS.tsv",
                                     protocol.PROJ_HEADER)
        cases = protocol.table(root / FORMATS / "D1_CONTINUATION_CASES.tsv", protocol.CASE_HEADER)
        rows = protocol.table(root / CLASSIFICATION, HEADER)
        evidence = json.loads((root / EVIDENCE).read_text(encoding="utf-8"))
        groups, _proj, families = validate(rows, old, projections, cases, evidence)
        dmr = verify_pins(evidence["research"], root)
        win = (str(verify_pins(evidence["win64"], args.win64))
               if args.win64 else "not checked")
        view = render(rows, groups, evidence).encode("utf-8")
        if args.render:
            (root / RENDERED).write_bytes(view)
        require((root / RENDERED).read_bytes() == view, "Generated table differs; use --render")
        print(f"DIFF CLASSIFICATION PASS {len(rows)} groups, {len(COUNTS)} classes, "
              f"{len(families)} witness families; {dmr} research blobs; Win64 blobs: {win}")
        print("Class counts:", COUNTS)
        print(f"{scalar_cases()} exact typed scalar-overlay roundtrips PASS (abstract model)")
        if args.self_test:
            self_test(rows, old, projections, cases, evidence)
    except (OSError, ValueError, KeyError) as error:
        print(f"DIFF CLASSIFICATION FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
