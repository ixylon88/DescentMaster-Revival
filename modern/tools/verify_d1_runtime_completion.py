#!/usr/bin/env python3
"""Check the completion index against the pinned source snapshot, not gameplay."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys
import unittest

MATRIX = Path("docs/file-formats/D1_RUNTIME_COMPLETION_MATRIX.md")
PINS = Path("modern/tools/d1_runtime_completion_pins.json")
EXPERIMENTS = {
    "Q0": "Q", "R1-F": "R", "R1-N": "R", "R2a": "R", "R2b": "R",
    "H": "R", "T": "R", "R3": "R", "R4": "R", "I0": "Q+I",
    "I1-A": "I", "I1-B": "I", "I1-C": "I", "I2-W": "I", "I2-C": "I",
    "I3-Sight": "I", "I3-Motion": "I", "I4-Door": "I", "I4-Factory": "I",
    "I4-Explosion": "I", "I4-Boss": "I", "I4-Reactor": "I",
    "I5-Sight": "I+N", "I5-Motion": "I+N",
    **{f"I6-{name}": "R+I" for name in (
        "Clock", "Door", "Reactor", "Boss", "Detonation", "Slots", "Mixed",
        "Resources")},
    "I6-Sound": "R", "I6-Random": "R",
}
DEFECTS = {f"#{n}" for n in (29, 44, 65, 70, 35, 36, 49, 127, 128)}
FAMILIES = {f"W{n:02}" for n in range(1, 16)}
GROUPS = {
    "Build", "Alignment", "AI timing", "Visibility/render/identity",
    "FVI provenance", "FVI-08/09", "Movement/response", "Doors/lifetimes",
    "Resources", "Save/restore",
}
RESEARCH_SOURCE_NAMES = {
    "D1_CONTINUATION_PROJECTIONS.md", "D1_CONTINUATION_PROTOCOL.md",
    "D1_CONTROLLED_CLOCKS_AND_RESTORE.md", "D1_DOS_AI_BOUNDARY_WITNESS.md",
    "D1_HISTORICAL_RUNTIME_PRIORITIES.md", "D1_I1_REPLAY_ALIGNMENT.md",
    "D1_I3_EXTERNAL_OBSERVATIONS.md", "D1_I4_EXTERNAL_LIFECYCLES.md",
    "D1_I5_NESTED_OBSERVATIONS.md", "D1_I6_BOUNDARY_COMPARISONS.md",
    "D1_ORIGINAL_GAME_LOAD_TESTS.md", "D1_PERSISTENCE_CONSOLIDATION.md",
    "D1_PERSISTENCE_MATRIX.md", "D1_RETAIL_BONUS_PAIR.md",
    "D1_RETAIL_ENVIRONMENT.md", "D1_RETAIL_HOSTAGE_SETTLEMENT.md",
    "D1_RETAIL_NORMAL_HANDOFF.md", "D1_RETAIL_POST_RESPAWN_HANDOFF.md",
    "D1_RETAIL_PROFILE_TRANSACTIONS.md", "D1_RETAIL_RESPAWN.md",
}
WIN64_SOURCE_NAMES = {
    "original-game-fixes.md", "dos-comparisons.md", "savegames.md",
    "continuation.md",
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def table(document, section, columns, key_pattern=None):
    marker = f"## {section}\n"
    require(document.count(marker) == 1, f"Missing/duplicate section: {section}")
    part = re.split(r"^## ", document.split(marker, 1)[1], maxsplit=1,
                    flags=re.MULTILINE)[0]
    lines = [line for line in part.splitlines() if line.startswith("|")]
    require(len(lines) >= 3, f"Missing table: {section}")
    rows = {}
    for line in lines[2:]:
        cells = [cell.strip() for cell in line.strip("|").split("|")]
        require(len(cells) == columns and all(cells),
                f"Incomplete row: {line[:100]}")
        key = cells[0]
        if key_pattern:
            match = re.fullmatch(key_pattern, key)
            require(match is not None, f"Invalid issue link: {key}")
            key = match.group(1)
        require(key not in rows, f"Duplicate ID: {key}")
        rows[key] = cells[1:]
    return rows


def check_keys(rows, expected, label):
    missing = set(expected) - rows.keys()
    unexpected = rows.keys() - set(expected)
    require(not missing and not unexpected,
            f"{label}: missing {sorted(missing)}, unexpected {sorted(unexpected)}")


def check_structure(document):
    rows = table(document, "Experiment matrix", 5)
    check_keys(rows, EXPERIMENTS, "Experiment")
    for key, (tier, evidence, _result, _limit) in rows.items():
        require(tier == EXPERIMENTS[key], f"{key}: wrong evidence tier")
        require(".md)" in evidence, f"{key}: missing detail report")
        if key != "Q0":
            require("/pull/" in evidence, f"{key}: missing PR link")
    issues = table(document, "Historical defect disposition", 4,
                   r"\[(#(\d+))\]\(https://github\.com/ixylon88/Descent/issues/\2\)")
    check_keys(issues, DEFECTS, "Defect")
    for key, (evidence, audit, _acceptance) in issues.items():
        require("Descent-Win64/issues/" in audit, f"{key}: missing Win64 audit")
        require(any(exp in evidence for exp in EXPERIMENTS),
                f"{key}: no experiment reference")
    families = table(document, "Witness-family traceability", 3)
    check_keys(families, FAMILIES, "Witness family")
    groups = table(document, "Research backlog crosswalk", 3)
    check_keys(groups, GROUPS, "Backlog group")
    return len(rows), len(issues), len(families), len(groups)


def check_local_links(document, root):
    links = set(re.findall(r"\]\(([^)]+)\)", document))
    paths = {link.split("#", 1)[0] for link in links
             if not link.startswith(("https://", "http://", "#"))}
    for path in sorted(paths):
        require((root / MATRIX.parent / path).is_file(),
                f"Broken relative link: {path}")
    return len(paths)


def blob_id(data):
    return hashlib.sha1(f"blob {len(data)}\0".encode("ascii") + data).hexdigest()


def check_pins(pinset, root, names, prefix):
    expected_paths = {f"{prefix}/{name}" for name in names}
    require(re.fullmatch(r"[a-f0-9]{40}", pinset["commit"]) is not None,
            "Invalid source commit")
    check_keys(pinset["files"], expected_paths, "Source pins")
    for path, digest in sorted(pinset["files"].items()):
        require(re.fullmatch(r"[a-f0-9]{40}", digest) is not None,
                f"Invalid blob pin: {path}")
        check_blob(root / path, digest)
    return len(expected_paths)


def check_blob(path, digest):
    require(path.is_file(), f"Missing pinned file: {path.name}")
    require(blob_id(path.read_bytes()) == digest, f"Blob mismatch: {path.name}")


def self_test(document, root, pins):
    class NegativeControls(unittest.TestCase):
        def test_removed_experiment(self):
            changed = re.sub(r"^\| I6-Random .*\n", "", document, flags=re.M)
            self.assertNotEqual(changed, document)
            with self.assertRaisesRegex(ValueError, "missing"):
                check_structure(changed)

        def test_duplicate_experiment(self):
            line = re.search(r"^\| I6-Random .*\n", document, re.M).group()
            with self.assertRaisesRegex(ValueError, "Duplicate"):
                check_structure(document.replace(line, line + line))

        def test_wrong_tier(self):
            with self.assertRaisesRegex(ValueError, "wrong evidence tier"):
                check_structure(document.replace("| I6-Random | R |",
                                                 "| I6-Random | R+I |"))

        def test_missing_family(self):
            with self.assertRaisesRegex(ValueError, "Witness family"):
                check_structure(re.sub(r"^\| W15 .*\n", "", document, flags=re.M))

        def test_missing_audit(self):
            with self.assertRaisesRegex(ValueError, "missing Win64 audit"):
                check_structure(document.replace(
                    "https://github.com/ixylon88/Descent-Win64/issues/175",
                    "https://example.invalid/175"))

        def test_missing_relative_link(self):
            with self.assertRaisesRegex(ValueError, "Broken relative link"):
                check_local_links(document + "\n[missing](not_a_report.md)", root)

        def test_blob_mismatch(self):
            path, digest = next(iter(pins["research"]["files"].items()))
            with self.assertRaisesRegex(ValueError, "Blob mismatch"):
                check_blob(root / path, ("0" if digest[0] != "0" else "1") + digest[1:])

    result = unittest.TextTestRunner(verbosity=2).run(
        unittest.defaultTestLoader.loadTestsFromTestCase(NegativeControls))
    require(result.wasSuccessful(), "Negative controls failed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path,
                        default=Path(__file__).resolve().parents[2])
    parser.add_argument("--win64", type=Path,
                        help="Checkout at the pinned Win64 snapshot (optional)")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    root = args.root.resolve()
    try:
        document = (root / MATRIX).read_text(encoding="utf-8")
        pins = json.loads((root / PINS).read_text(encoding="utf-8"))
        counts = check_structure(document)
        links = check_local_links(document, root)
        reports = check_pins(pins["research"], root, RESEARCH_SOURCE_NAMES,
                             "docs/file-formats")
        win64 = (f"{check_pins(pins['win64'], args.win64, WIN64_SOURCE_NAMES, 'docs')} Win64 blobs"
                 if args.win64 else "Win64 blobs not checked (supply --win64)")
        print(f"MATRIX PASS {counts[0]} evidence rows, {counts[1]} defects, "
              f"{counts[2]} witness families, {counts[3]} backlog groups, "
              f"{links} relative links, {reports} research blobs; {win64}")
        if args.self_test:
            self_test(document, root, pins)
    except (OSError, ValueError, KeyError) as error:
        print(f"MATRIX FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
