#!/usr/bin/env python3
"""Verify the frozen D1 acceptance catalog, not candidate game behavior."""
import argparse
from collections import Counter
import csv
import json
from pathlib import Path
import re
import sys
import unittest

from verify_d1_runtime_completion import (
    check_keys, check_pins, require, table,
)

FORMAT = Path("docs/file-formats")
PATCH = FORMAT / "D1_PATCH15A_ACCEPTANCE.md"
NATIVE = FORMAT / "D1_NATIVE_DIFF_ACCEPTANCE.md"
INVENTORY = FORMAT / "D1_PATCH15A_ISSUE_INVENTORY.tsv"
PINS = Path("modern/tools/d1_acceptance_pins.json")
# Snapshot contains only GitHub issues with the bug label, not PRs or #50/#129.
IDS = {4, 5, 7, *range(9, 50), *range(51, 126), 127, 128}
PATCH_ISSUES = dict(zip(
    (f"P{i:02}" for i in range(1, 11)),
    (127, 44, 65, 70, 35, 36, 49, 128, 29, 5),
))
FAMILIES = {f"W{i:02}" for i in range(1, 16)}
GATES = {f"D{i:02}" for i in range(11)}
FILES = {f"F{i:02}" for i in range(1, 6)}
GROUPS = {
    "investigation": {4, 7},
    "known-grate": {5},
    "other-target": {21, 30, 67},
    "runtime-anchored": set(PATCH_ISSUES.values()) - {5},
    "network": set(range(71, 81)),
    "file-safety": set(range(119, 126)),
    "campaign-score": set(range(111, 119)),
    "weapon-feedback": set(range(96, 111)),
    "restore-world": set(range(81, 96)),
}
GROUPS["ai-clock"] = set(range(9, 34)) - set().union(*GROUPS.values())
GROUPS["query-world"] = (set(range(34, 50)) | {51, 52}) - set().union(*GROUPS.values())
GROUPS["object-lifetime"] = set(range(53, 71)) - set().union(*GROUPS.values())
SOURCE_NAMES = {
    "D1_RUNTIME_COMPLETION_MATRIX.md", "D1_PERSISTENCE_MATRIX.md",
    "D1_PERSISTENCE_CONSOLIDATION.md", "D1_CONTINUATION_PROTOCOL.md",
    "D1_CONTINUATION_PROJECTIONS.md", "D1_CONTROLLED_CLOCKS_AND_RESTORE.md",
    "D1_I3_EXTERNAL_OBSERVATIONS.md", "D1_I4_EXTERNAL_LIFECYCLES.md",
    "D1_I5_NESTED_OBSERVATIONS.md", "D1_I6_BOUNDARY_COMPARISONS.md",
}
WIN_NAMES = {"savegames.md", "continuation.md", "original-game-fixes.md", "dos-comparisons.md"}


def check_inventory(content):
    reader = csv.DictReader(content.splitlines(), delimiter="\t")
    require(reader.fieldnames == ["issue", "state_at_cutoff", "triage_group", "title"],
            "Unexpected issue inventory header")
    rows = {}
    actual = Counter()
    for row in reader:
        require(None not in row and all(row.values()), "Incomplete issue row")
        num = int(row["issue"])
        require(num not in rows, f"Duplicate issue #{num}")
        require(row["state_at_cutoff"] == ("closed" if num == 5 else "open"),
                f"Wrong cutoff state for #{num}")
        group = row["triage_group"]
        require(group in GROUPS and num in GROUPS[group],
                f"Wrong triage group for #{num}")
        rows[num] = row
        actual[group] += 1
    check_keys(rows, IDS, "DOS issue inventory")
    require(actual == Counter({k: len(v) for k, v in GROUPS.items()}),
            "Wrong issue group counts")
    return actual


def check_catalogs(patch, native, inventory):
    actual = check_inventory(inventory)
    rows = table(patch, "2. Individual patch acceptance", 4)
    check_keys(rows, PATCH_ISSUES, "Patch cases")
    for key, n in PATCH_ISSUES.items():
        require(f"Descent/issues/{n})" in rows[key][0],
                f"{key}: wrong DOS issue")
    groups = table(patch, "3. Complete issue triage snapshot", 3)
    check_keys(groups, GROUPS, "Triage groups")
    for key, count in actual.items():
        require(groups[key][0] == str(count), f"{key}: wrong displayed count")
    files = table(patch, "Failure contracts outside the nine runtime witnesses", 3)
    check_keys(files, FILES, "File failure cases")
    gates = table(native, "2. Staged disk admission gates", 3)
    check_keys(gates, GATES, "Disk gates")
    family = table(native, "4. Next-consumer disk evidence", 3)
    check_keys(family, FAMILIES, "Witness families")
    lanes = table(native, "3. First disk roundtrip: deliberately narrow", 3)
    check_keys(lanes, set("ABCDE"), "Disk lanes")
    return len(actual), len(rows), len(files), len(gates), len(family), len(lanes)


def links(document, root):
    paths = {v.split("#", 1)[0] for v in re.findall(r"\]\(([^)]+)\)", document)
             if not v.startswith(("https://", "http://", "#"))}
    for path in paths:
        require((root / FORMAT / path).is_file(), f"Broken relative link: {path}")
    return len(paths)


def self_test(patch, native, inventory):
    class NegativeControls(unittest.TestCase):
        def test_missing_issue(self):
            with self.assertRaisesRegex(ValueError, "missing"):
                check_catalogs(patch, native, re.sub(r"^128\t.*\n", "", inventory, flags=re.M))

        def test_duplicate_issue(self):
            row = re.search(r"^128\t.*\n", inventory, re.M).group()
            with self.assertRaisesRegex(ValueError, "Duplicate"):
                check_catalogs(patch, native, inventory + row)

        def test_wrong_group(self):
            with self.assertRaisesRegex(ValueError, "Wrong triage"):
                check_catalogs(patch, native,
                               inventory.replace("128\topen\truntime-anchored", "128\topen\tnetwork"))

        def test_wrong_issue_link(self):
            with self.assertRaisesRegex(ValueError, "wrong DOS issue"):
                check_catalogs(patch.replace("Descent/issues/127)", "Descent/issues/128)"),
                               native, inventory)

        def test_wrong_count(self):
            with self.assertRaisesRegex(ValueError, "wrong displayed count"):
                check_catalogs(patch.replace("| runtime-anchored | 9 |",
                                             "| runtime-anchored | 8 |"), native, inventory)

        def test_missing_gate(self):
            with self.assertRaisesRegex(ValueError, "Disk gates"):
                check_catalogs(patch, re.sub(r"^\| D05 .*\n", "", native, flags=re.M), inventory)

        def test_missing_family(self):
            with self.assertRaisesRegex(ValueError, "Witness families"):
                check_catalogs(patch, re.sub(r"^\| W15 .*\n", "", native, flags=re.M), inventory)

        def test_missing_lane(self):
            with self.assertRaisesRegex(ValueError, "Disk lanes"):
                check_catalogs(patch, re.sub(r"^\| E .*\n", "", native, flags=re.M), inventory)

    outcome = unittest.TextTestRunner(verbosity=2).run(
        unittest.defaultTestLoader.loadTestsFromTestCase(NegativeControls))
    require(outcome.wasSuccessful(), "Negative controls failed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--win64", type=Path)
    parser.add_argument("--dos", type=Path)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    root = args.root.resolve()
    try:
        patch = (root / PATCH).read_text(encoding="utf-8")
        native = (root / NATIVE).read_text(encoding="utf-8")
        inventory = (root / INVENTORY).read_text(encoding="utf-8")
        pins = json.loads((root / PINS).read_text(encoding="utf-8"))
        counts = check_catalogs(patch, native, inventory)
        link_count = links(patch, root) + links(native, root)
        sources = check_pins(pins["research"], root, SOURCE_NAMES, "docs/file-formats")
        win = (str(check_pins(pins["win64"], args.win64, WIN_NAMES, "docs"))
               if args.win64 else "not checked")
        dos = (str(check_pins(pins["dos"], args.dos, {"development.md"}, "docs"))
               if args.dos else "not checked")
        print(f"ACCEPTANCE CATALOG PASS {len(IDS)} issues / {counts[0]} groups, "
              f"{counts[1]} patch cases, {counts[2]} file cases, {counts[3]} disk gates, "
              f"{counts[4]} witness families, {counts[5]} disk lanes, "
              f"{link_count} relative links, {sources} research blobs; "
              f"Win64 blobs: {win}; DOS blobs: {dos}")
        if args.self_test:
            self_test(patch, native, inventory)
    except (OSError, ValueError, KeyError) as error:
        print(f"ACCEPTANCE CATALOG FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
