"""Check D2 numbering and published WEAPONS.md without private game assets.

The raw laser-level dropdown is not equivalent to the HAM projectile index.
Keep the 0..3 / 30+ D2 records separated from the inherited 4..29 IDs.
"""
from __future__ import annotations

import copy
import importlib.util
import re
from pathlib import Path
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
module_file = root / "tools" / "generate_weapons.py"
spec = importlib.util.spec_from_file_location("generate_weapons", module_file)
assert spec is not None and spec.loader is not None
weapons = importlib.util.module_from_spec(spec)
spec.loader.exec_module(weapons)

reference = (root / "WEAPONS.md").read_text(encoding="ascii")

# The provenance table must say which *file* each checksum describes.
# D1 demo PIGs are listed as inputs, but their weapon data comes from the
# version-matched HOG/BITMAPS.BIN. D1 Registered uses DESCENT.PIG itself.
provenance = reference.split("## Input files and reproducibility", 1)[1].split(
    "Original demo executable strings", 1)[0]
source_rows = {}
for line in provenance.splitlines():
    cells = [cell.strip() for cell in line.strip().split("|")[1:-1]]
    if len(cells) == 5 and cells[0].startswith(("D1 ", "D2 ")):
        source_rows[cells[0]] = cells
assert len(source_rows) == 5  # baseline rows; historical section is separate
historical = reference.split('<!-- BEGIN D1 HISTORICAL WEAPON COMPARISON -->', 1)[1].split(
    '<!-- END D1 HISTORICAL WEAPON COMPARISON -->', 1)[0]
for edition in ('Shareware 1.1', 'Shareware 1.2', 'Shareware 1.3',
                'Registered 1.0', 'Registered 1.4', 'Registered 1.4a',
                'Anniversary Edition', 'Destination Saturn'):
    assert f'| {edition} |' in historical, edition
assert '| 19 | damage | 60 (all) | 22/24/26/28/30 |' in historical
assert historical.count('| 14 | damage | 30 (all) | 60 (all) |') == 2
assert historical.count('| 28 | damage | 120/120/120/159/199 | 80/80/80/120/150 |') == 2
assert historical.count('| 29 | damage | 22/24/26/28/30 | 11/12/13/14/15 |') == 2
# The runtime log confirmed the D2 numeric version. Keep the captured
# banner distinct from the on-disk HAM v2/v3 serialization version.
# Both provenance paragraphs must survive regeneration.
assert weapons.REFERENCE_RESOURCE_SCOPE in reference
assert weapons.REFERENCE_BUILD_BANNERS in reference
assert "Descent Registered v1.5 - Jan 5, 1996" in reference
d2_banner = "DESCENT 2 Full Version v1.2  Vertigo Enhanced  Oct 30 1996 11:46:00"
assert d2_banner in reference
assert "not the D2 HAM format version (v2 or v3)" in reference
inventory = (root.parent / "docs" / "file-formats" / "EXE_VERSION_INVENTORY.md").read_text(encoding="utf-8")
assert f"| `Descent2Vertigo-Venture-12/DESCENT2.EXE` | `{d2_banner}` (runtime) |" in inventory
assert "## D1 historical edition cross-check (examined releases)" in historical
expected_files = {
    "D1 Shareware 1.0": ("D1DEMO10/DESCENT.PIG", "D1DEMO10/DESCENT.HOG"),
    "D1 Shareware 1.4": ("D1DEMO14/DESCENT.PIG", "D1DEMO14/DESCENT.HOG"),
    "D1 Registered v1.5": ("DESCENT.PIG", "DESCENT.PIG"),
    "D2 Demo 1.0": ("D2DEMO.HAM", "D2DEMO.HAM"),
    "D2 Registered v1.2 (Vertigo Enhanced)": ("descent2.ham", "DESCENT2.HAM"),
}
for edition, (input_name, data_name) in expected_files.items():
    row = source_rows[edition]
    assert row[1] == f"`{input_name}`", (edition, row)
    assert row[2].replace(",", "").isdigit()
    assert len(row[3].strip("`")) == 64
    assert f"`{data_name}`" in row[4], (edition, row)


def native_editor_labels(table):
    """Parse the independent editor's static display-only raw ID table."""
    source = (root / "core" / "dms_laser_labels.c").read_text(encoding="ascii")
    pattern = (r"static const LaserEntry " + re.escape(table)
               + r"\[\] = \{(.*?)\};")
    match = re.search(pattern, source, flags=re.S)
    assert match is not None, table
    rows = {}
    for raw, label in re.findall(r'\{\s*(\d+)U,\s*"([^"]+)"\s*\}', match.group(1)):
        assert int(raw) not in rows, (table, raw)
        rows[int(raw)] = label
    return rows


def named_reference_rows(start_heading, next_heading, id_col, label_col):
    section = reference.split(start_heading, 1)[1].split(next_heading, 1)[0]
    names = {}
    for line in section.splitlines():
        if not line.startswith("| "):
            continue
        cells = [part.strip() for part in line.split("|")[1:-1]]
        if len(cells) <= max(id_col, label_col) or not cells[id_col].isdigit():
            continue
        label = cells[label_col]
        if label.startswith("(not listed") or label.startswith("UNCONFIGURED"):
            continue
        raw = int(cells[id_col])
        assert raw not in names, (start_heading, raw)
        names[raw] = label
    return names


# Confirm all current descriptive labels in the editable C89 editor match
# WEAPONS.md, not merely a few hand-picked names. The unconfigured D1 raw 7
# warning is intentionally a GUI-only caution, not a listed user weapon.
name_sections = (
    ("d1_registered", "## Descent I - registered (30 complete weapon records)",
     "### Original Descent Master 2.0 names - D1 Registered", 0, 1),
    ("d1_shareware", "## Descent I - Shareware demos 1.0 and 1.4",
     "### Original Descent Master 2.0 names - D1 Shareware demos 1.0/1.4", 0, 2),
    ("d2_registered", "### D2 registered - normal-Laser raw selections",
     "### D2 registered - other stored projectile types", 0, 2),
    ("d2_demo", "### D2 demo - normal-Laser raw selections",
     "### D2 demo - other stored projectile types", 0, 2),
)
expected_table_counts = {
    "d1_shareware": 23,
    "d1_registered": 30,
    "d2_demo": 20,
    "d2_registered": 36,
}
for table, start, end, id_col, label_col in name_sections:
    actual = native_editor_labels(table)
    current = named_reference_rows(start, end, id_col, label_col)
    if table == "d1_registered":
        assert actual.pop(7) == "Screw up"
    assert actual == current, (table, sorted(set(actual) ^ set(current)))
    assert len(actual) + (table == "d1_registered") == expected_table_counts[table]


def section_rows(heading, following):
    start = reference.index(heading) + len(heading)
    end = reference.index(following, start)
    rows = []
    for line in reference[start:end].splitlines():
        fields = [field.strip() for field in line.split("|")][1:-1]
        if len(fields) >= 2 and fields[0].lstrip("-").isdigit() and fields[1].isdigit():
            rows.append(fields)
        elif len(fields) >= 2 and fields[0] == "-" and fields[1].isdigit():
            rows.append(fields)
    return rows


for total, suffix, expected_selectable in ((62, "registered", 36), (53, "demo", 27)):
    selectable, other = weapons.d2_projectile_sections(total)
    assert selectable == [0, 1, 2, 3] + list(range(30, total))
    assert other == list(range(4, 30))
    assert len(selectable) == expected_selectable
    assert len(set(selectable) | set(other)) == total
    assert not (set(selectable) & set(other))

    first_heading = f"### D2 {suffix} - normal-Laser raw selections ({expected_selectable} entries)"
    other_heading = f"### D2 {suffix} - other stored projectile types (26 entries)"
    next_heading = ("### Original Descent Master 2.0 names - D2 Registered"
                    if suffix == "registered"
                    else "### Original Descent Master 2.0 names - D2 Demo 1.0")
    direct = section_rows(first_heading, other_heading)
    legacy = section_rows(other_heading, next_heading)
    assert len(direct) == expected_selectable, (suffix, len(direct))
    assert len(legacy) == 26, (suffix, len(legacy))
    assert [int(row[0]) for row in direct] == list(range(expected_selectable))
    assert [int(row[1]) for row in direct] == selectable
    assert [int(row[1]) for row in legacy] == other
    assert all(row[0] == "-" for row in legacy)

    if suffix == "demo":
        # D2 Demo stores zero-valued slots that must never be confused
        # with weapons merely absent from historical Descent Master names.
        assert all(len(row) == 14 for row in direct + legacy)
        def demo_status(rows, projectile_id):
            return next(row[-1] for row in rows
                        if int(row[1]) == projectile_id)
        for raw in (8, 9, 13, 14, 19, 20, 23, 26):
            proj_id = raw + 26
            assert demo_status(direct, proj_id) == (
                "**not configured in Demo; configured in Registered**")
        for proj_id in (14, 18, 28):
            assert demo_status(legacy, proj_id) == (
                "**not configured in Demo; configured in Registered**")
        assert demo_status(legacy, 7) == (
            "**not configured in Demo or Registered**")
        assert demo_status(direct, 48) == "configured in Demo"

    # Labels are deliberately NOT fixed: future wording/capitalization may
    # change independently of the raw byte, projectile ID and HAM stats.
    assert any(row[0] == "22" and row[1] == "48" for row in direct)
    assert any(row[0] == "4" and row[1] == "30" for row in direct)

assert weapons.d2_raw(29) == "-"
assert weapons.d2_raw(30) == "4"
assert weapons.d2_raw(48) == "22"
assert weapons.d2_raw(61) == "35"

# Historical Descent Master names must remain clearly separate from the
# editor's current labels and from actual PIG/HAM configuration status.
historical_heads = (
    "D1 Registered", "D1 Shareware demos 1.0/1.4",
    "D2 Registered", "D2 Demo 1.0",
)
assert reference.count("### Original Descent Master 2.0 names - ") == 4
for title in historical_heads:
    assert "### Original Descent Master 2.0 names - " + title in reference
assert "## What changed between D1 Shareware Demo 1.4 and D1 Registered?" in reference
d1_compare = reference.split("## What changed between D1 Shareware Demo 1.4", 1)[1].split(
    "## Descent II - laser-level to projectile-ID mapping", 1)[0]
for projectile_id in (12, 17, 20, 23, 28, 29):
    assert any(line.startswith(f"| {projectile_id} |")
               for line in d1_compare.splitlines())
assert "## Descent II - laser-level to projectile-ID mapping" in reference
assert r"\text{Rohwert}+26" in reference
assert r"0\le\text{Rohwert}\le3" in reference
assert "| 28 | Boss mega missile |" in reference
assert "| 29 | Robot smart missile tracker |" in reference



def numeric_weapon_record(seed):
    """Synthetic weapon data with nontrivial numeric values and all fields used."""
    record = {
        "homing": seed % 2,
        "bounce": seed % 3,
        "lifetime": (seed + 1) * 65536,
        "radius": (seed + 2) * 65536,
        "children": -1 if seed % 3 else (seed + 4) % 62,
    }
    for difficulty in range(5):
        record[f"speed_{difficulty}"] = (seed * 10 + difficulty + 1) * 65536
        record[f"strength_{difficulty}"] = (seed * 3 + difficulty + 1) * 65536
    return record


def assert_names_only(old_rows, new_rows, description_col, require_change=True):
    """All columns except the human-readable label must be byte-identical."""
    assert len(old_rows) == len(new_rows)
    changed = 0
    for old, new in zip(old_rows, new_rows):
        old_cells = old.split(" | ")
        new_cells = new.split(" | ")
        assert len(old_cells) == len(new_cells), (old, new)
        if old_cells[description_col] != new_cells[description_col]:
            changed += 1
        assert (old_cells[:description_col] + old_cells[description_col + 1:] ==
                new_cells[:description_col] + new_cells[description_col + 1:]), (old, new)
    if require_change:
        assert changed > 0, "The test must actually exercise a renamed label"


# Unit test the historic printed-number / true-raw mapping without private
# third-party files. D1 registered IDs 5+ were not one-based; the others were.
assert weapons.historical_raw("descent shareware", 5) == 4
assert weapons.historical_raw("descent registered", 4) == 3
assert weapons.historical_raw("descent registered", 5) == 5
assert weapons.historical_raw("descent 2 registered", 23) == 22
assert weapons.current_raw("descent shareware", 5) == 5
assert weapons.current_raw("descent registered", 28) == 28

historic = weapons.historical_name_notes(
    "descent 2 registered", {22: "Green plasma ball"},
    {23: "Glowballs"})
assert any("| 23 | 22 | 48 | **Glowballs** | **Green plasma ball** |"
           in row for row in historic)
assert not any("private historical file" in row for row in historic)


# Primary-weapon slots are distinct from projectile IDs, laser raw values
# and per-save ownership bits. The printed availability tables must be
# generated from actual demo/registered weapon records, not DMLASERS names.
d1_primary_demo = [dict(configured=True) for _ in range(28)]
for idx in (7, 13, 14, 18, 26):
    d1_primary_demo[idx] = None
d1_primary_reg = [numeric_weapon_record(i) for i in range(30)]
d2_primary_demo = [numeric_weapon_record(i) for i in range(53)]
d2_primary_reg = [numeric_weapon_record(i) for i in range(62)]
for idx in (14, 34, 35):
    d2_primary_demo[idx] = {key: 0 for key in d2_primary_demo[idx]}

source_rows = weapons.primary_weapon_availability(
    d1_primary_demo, d1_primary_demo,
    d1_primary_reg, d2_primary_demo, d2_primary_reg)
primary_section = reference.split(
    "## Primary weapon slots and availability", 1)[1].split(
    "## Descent I - registered", 1)[0]
expected_primary_section = "\n".join(source_rows).strip("\n")
expected_body = expected_primary_section.split(
    "## Primary weapon slots and availability", 1)[1].strip("\n")
actual_body = primary_section.strip("\n")
if actual_body != expected_body:
    import difflib
    print("".join(difflib.unified_diff(
        expected_body.splitlines(keepends=True),
        actual_body.splitlines(keepends=True),
        fromfile="regenerated-primary-availability",
        tofile="WEAPONS.md-primary-availability")))
    raise AssertionError("WEAPONS.md primary slot overview is stale")

def primary_table_rows(start, end):
    block = reference.split(start, 1)[1].split(end, 1)[0]
    result = {}
    for line in block.splitlines():
        cells = [x.strip() for x in line.split("|")[1:-1]]
        if len(cells) == 5 and cells[0].isdigit():
            result[int(cells[0])] = cells
    return result

d1_primary = primary_table_rows(
    "### Descent I: Shareware 1.0/1.4 versus Registered",
    "### Descent II: Demo 1.0 versus Registered")
d2_primary = primary_table_rows(
    "### Descent II: Demo 1.0 versus Registered",
    "## Descent I - registered")
assert len(d1_primary) == 5 and len(d2_primary) == 10
assert {i for i, row in d1_primary.items() if row[3].startswith("**")} == {3, 4}
assert {i for i, row in d2_primary.items() if row[3].startswith("**")} == {4, 8, 9}
assert d1_primary[3][2] == "13" and d1_primary[4][2] == "14"
assert d2_primary[3][2] == "13" and d2_primary[6][2] == "32"
assert d2_primary[7][2] == "33" and d2_primary[5][2] == "30, 31"

# Changes to the name in a table must not change any source-derived IDs
# or availability decisions, and source-data changes must be noticed.
renamed = [row.replace("Helix cannon", "Helix weapon")
           for row in source_rows]
assert source_rows != renamed
assert all(old.split(" | ")[0] == new.split(" | ")[0]
           for old, new in zip(source_rows, renamed))
d2_unsafe = copy.deepcopy(d2_primary_demo)
d2_unsafe[34] = numeric_weapon_record(34)
try:
    weapons.primary_weapon_availability(
        d1_primary_demo, d1_primary_demo, d1_primary_reg,
        d2_unsafe, d2_primary_reg)
except ValueError:
    pass
else:
    raise AssertionError("Unexpectedly configured D2 Phoenix must fail reference regeneration")


with TemporaryDirectory() as temp:
    root_temp = Path(temp)
    original = root_temp / "old_labels.txt"
    renamed = root_temp / "renamed_labels.txt"

    sections = {
        "Descent shareware": {0: "Laser 1", 5: "Blue plasma balls", 18: "Smart missiles"},
        "Descent registered": {0: "Laser 1", 9: "flares", 17: "Smart missiles"},
        "Descent 2 demo": {0: "Laser 1", 4: "Super laser 5", 22: "Smart mine trackers"},
        "Descent 2 registered": {0: "Laser 1", 4: "Super laser 5", 22: "Smart mine trackers"},
    }

    def write_names(path, change):
        lines = []
        for edition, entries in sections.items():
            lines.append(f"<{edition}>")
            for raw, label in entries.items():
                description = ("Renamed " + label) if change else label
                lines.append(f"{raw} - {description}")
            lines.append(f"</{edition}>")
        path.write_text("\n".join(lines) + "\n", encoding="utf-8")

    write_names(original, False)
    write_names(renamed, True)
    before = weapons.parse_names(original)
    after = weapons.parse_names(renamed)
    assert all(before[key].keys() == after[key].keys() for key in before)

    d1 = [numeric_weapon_record(i) for i in range(30)]
    d1_robots = {28: [(23, True)]}
    before_rows = weapons.md_rows_d1(d1, d1_robots, before["descent registered"])
    after_rows = weapons.md_rows_d1(d1, d1_robots, after["descent registered"])
    assert_names_only(before_rows, after_rows, 1)

    # Two different demo versions, including a deliberately different strength
    # at projectile 19, must retain that numeric difference after renaming.
    demo10 = [numeric_weapon_record(i) for i in range(28)]
    demo14 = copy.deepcopy(demo10)
    for missing in (7, 13, 14, 18, 26):
        demo10[missing] = None
        demo14[missing] = None
    def demo_record(r):
        return {
            "speed": [weapons.f16(r[f"speed_{i}"]) for i in range(5)],
            "strength": [weapons.f16(r[f"strength_{i}"]) for i in range(5)],
            "homing": r["homing"],
            "bounce": r["bounce"],
            "lifetime": weapons.f16(r["lifetime"]),
            "radius": weapons.f16(r["radius"]),
        }
    demo10 = [None if r is None else demo_record(r) for r in demo10]
    demo14 = [None if r is None else demo_record(r) for r in demo14]
    demo14[19]["strength"][0] += 1
    demo_robots = {19: [("robot-test", False)]}
    assert_names_only(
        weapons.md_rows_d1_demo(demo10, demo14, demo_robots, demo_robots,
                                before["descent shareware"]),
        weapons.md_rows_d1_demo(demo10, demo14, demo_robots, demo_robots,
                                after["descent shareware"]), 2)

    for count, edition in ((53, "descent 2 demo"), (62, "descent 2 registered")):
        records = [numeric_weapon_record(i) for i in range(count)]
        # Replicate HAM v2 absence of the children field; the generator must
        # still preserve the distinct "unknown" designation under renames.
        if count == 53:
            for record in records:
                del record["children"]
        primary = {48: [(24, False), (30, False)]}
        secondary = {49: [(59, True)]}
        for section in ("selectable", "other"):
            assert_names_only(
                weapons.md_rows_d2(records, primary, secondary, before[edition], section),
                weapons.md_rows_d2(records, primary, secondary, after[edition], section), 2,
                require_change=(section == "selectable")
            )

    # Configuration status follows the actual weapon data, never whether
    # the name was present in the original editor's historical list.
    reg = [numeric_weapon_record(i) for i in range(62)]
    d2_demo = [numeric_weapon_record(i) for i in range(53)]
    for record in d2_demo:
        del record["children"]
    for unavailable in (7, 8 + 26, 9 + 26):
        d2_demo[unavailable] = {
            key: (0 if not key.startswith("children") else -1)
            for key in d2_demo[unavailable]
        }
    reg[7] = {key: 0 for key in reg[7]}
    without_name = weapons.md_rows_d2(d2_demo, {}, {}, {}, "selectable",
                                      registered=reg)
    with_name = weapons.md_rows_d2(
        d2_demo, {}, {}, {8: "Demo-only name for Phoenix", 9: "Demo-only name for Omega"},
        "selectable", registered=reg)
    assert_names_only(without_name, with_name, 2)
    for row in with_name:
        fields = [cell.strip() for cell in row.split("|")[1:-1]]
        if fields[0] in ("8", "9"):
            assert fields[4] == "0 (all)" and fields[5] == "0 (all)"
            assert fields[-1] == (
                "**not configured in Demo; configured in Registered**")
    assert any("**not configured in Demo or Registered**" in row
               for row in weapons.md_rows_d2(
                   d2_demo, {}, {}, {}, "other", registered=reg))

    # Sanity check: the oracle is not blind to a genuine numeric edit.
    altered = copy.deepcopy(d1)
    altered[17]["speed_2"] += 65536
    assert (weapons.md_rows_d1(d1, d1_robots, before["descent registered"]) !=
            weapons.md_rows_d1(altered, d1_robots, before["descent registered"]))

print("PASS: complete D2 ordering and all five-edition name-only numeric invariants")

