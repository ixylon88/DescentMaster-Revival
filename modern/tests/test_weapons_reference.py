"""Check D2 numbering and published WEAPONS.md without private game assets.

The raw laser-level dropdown is not equivalent to the HAM projectile index.
Keep the 0..3 / 30+ D2 records separated from the inherited 4..29 IDs.
"""
from __future__ import annotations

import importlib.util
from pathlib import Path

root = Path(__file__).resolve().parents[1]
module_file = root / "tools" / "generate_weapons.py"
spec = importlib.util.spec_from_file_location("generate_weapons", module_file)
assert spec is not None and spec.loader is not None
weapons = importlib.util.module_from_spec(spec)
spec.loader.exec_module(weapons)

reference = (root / "WEAPONS.md").read_text(encoding="ascii")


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
    next_heading = ("## Descent II - demo 1.0" if suffix == "registered"
                    else "## What changed between D2 demo and registered?")
    direct = section_rows(first_heading, other_heading)
    legacy = section_rows(other_heading, next_heading)
    assert len(direct) == expected_selectable, (suffix, len(direct))
    assert len(legacy) == 26, (suffix, len(legacy))
    assert [int(row[0]) for row in direct] == list(range(expected_selectable))
    assert [int(row[1]) for row in direct] == selectable
    assert [int(row[1]) for row in legacy] == other
    assert all(row[0] == "-" for row in legacy)

    assert any(row[0] == "22" and row[1] == "48" and
               row[2] == "Green plasma balls" for row in direct)
    assert any(row[0] == "4" and row[1] == "30" and
               row[2] == "Super laser 5" for row in direct)

assert weapons.d2_raw(29) == "-"
assert weapons.d2_raw(30) == "4"
assert weapons.d2_raw(48) == "22"
assert weapons.d2_raw(61) == "35"

print("PASS: D2 raw selection order, correct names and all HAM records preserved")
