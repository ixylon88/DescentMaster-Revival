#!/usr/bin/env python3
"""Check the frozen D1 integration register; not a save reader or gameplay test."""
import argparse
import collections
import copy
import csv
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
DOC = ROOT / "docs/file-formats"
MATRIX = DOC / "D1_INTEGRATION_MATRIX.tsv"
CATALOG = DOC / "D1_INTEGRATION_EVIDENCE.json"
MARKDOWN = DOC / "D1_INTEGRATION_MATRIX.md"
CLASSES = {"CONTEXT": 5, "ANCHOR": 6, "PATCH": 31, "LIFE": 7,
           "ORDER": 18, "DERIVE": 6, "EXTERNAL": 7, "GATE": 3, "FEEDBACK": 3}
STATES = {"Held": 61, "Basis": 5, "Rebuild": 6, "Separate": 7,
          "Guard": 3, "Open": 2, "Fixed": 2}
FRAGMENTS = {"STOCK", "PILOT", "OWNER", "GEN", "LINEAGE", "FACTORY",
             "GATE", "CYCLE", "REACTOR", "SETTLE", "CHAIN"}
FIELDS = ["id", "class", "native_owner_status", "native_owner", "evidence",
          "native_section", "research_refs", "disk", "product", "remaining", "audits"]


def require(ok, message):
    if not ok:
        raise ValueError(message)


def table(path):
    with path.open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def git_blob(data):
    return hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest()


def refs(row, field):
    return row[field].split(",") if row[field] else []


def slug(heading):
    return re.sub(r"[^a-z0-9 -]", "", heading.lower()).replace(" ", "-")


def link(source, anchor=""):
    return f"https://github.com/{source['repo']}/blob/{source['commit']}/{source['path']}" + (
        "#" + slug(anchor) if anchor else "")


def verify_sources(catalog, win_root):
    for key, source in catalog["sources"].items():
        require(re.fullmatch(r"[a-f0-9]{40}", source["commit"]) and
                re.fullmatch(r"[a-f0-9]{40}", source["blob"]), f"{key}: malformed pin")
        local = ROOT if source["repo"] == "ixylon88/DescentMaster-Revival" else win_root
        if local:
            require(git_blob((local / source["path"]).read_bytes()) == source["blob"],
                    f"{key}: pinned source blob differs")
    if win_root:
        native = (win_root / catalog["sources"]["REVIEW"]["path"]).read_text()
        review = {}
        for line in native.splitlines():
            if not re.match(r"^\| [A-Z]+-\d\d \| ", line):
                continue
            group, role, owner_status, _, owner, _ = [
                part.strip() for part in line.strip("|").split("|")]
            match = re.fullmatch(r"\[\`(.+?)\`\]\(\.\./(.+?)\)", owner)
            require(match and group not in review, f"{group}: invalid native review row")
            review[group] = (role, owner_status, f"{match[1]} @ {match[2]}")
        headings = {}
        for key in ("CONT", "SAVE"):
            for line in (win_root / catalog["sources"][key]["path"]).read_text().splitlines():
                if re.match(r"^#{1,6} ", line):
                    heading = line.split(" ", 1)[1]
                    headings.setdefault(heading, key)
        return review, headings
    return None, None


def verify(rows, catalog, classification, historical, fields, review=None, headings=None):
    ids = [r["id"] for r in classification]
    require(len(ids) == len(set(ids)) == 86, "classification must contain 86 unique groups")
    require(set(ids) == {r["id"] for r in historical} and len(historical) == 86,
            "historical register differs")
    require([r["id"] for r in rows] == ids, "missing, duplicate, foreign or reordered group")
    require(dict(collections.Counter(r["class"] for r in classification)) == CLASSES,
            "classification totals differ")
    require(dict(collections.Counter(r["native_owner_status"] for r in rows)) == STATES,
            "native register totals differ")
    if review is not None:
        require(set(review) == set(ids), "native owner register differs")
    ap_groups = {g for f in fields if f["mode"] != "OUTSIDE"
                 for g in f["groups"].split(",")}
    audits = catalog["audits"]
    for row, original in zip(rows, classification):
        g, role, evidence, disk = (row[k] for k in ("id", "class", "evidence", "disk"))
        require(list(row) == FIELDS and None not in row.values(), f"{g}: invalid columns")
        require(role == original["class"], f"{g}: role changed")
        if review is not None:
            require(review[g] == (role, row["native_owner_status"], row["native_owner"]),
                    f"{g}: native owner differs")
        if headings is not None:
            require(row["native_section"] in headings, f"{g}: unknown native evidence section")
        require(row["remaining"].strip() and row["native_owner"].strip() and
                row["native_section"].strip(), f"{g}: missing obligation or native evidence")
        source_refs = refs(row, "research_refs")
        require(len(source_refs) == len(set(source_refs)) and
                set(source_refs) <= set(catalog["sources"]), f"{g}: invalid evidence reference")
        expected_audits = [key for key, audit in audits.items() if g in audit["groups"]]
        require(refs(row, "audits") == expected_audits, f"{g}: audit linkage differs")
        if role in {"GATE", "EXTERNAL"}:
            require((evidence, disk, row["product"]) ==
                    ("G" if role == "GATE" else "X", "OUT", "OUTSIDE"),
                    f"{g}: excluded phase/state admitted")
        else:
            require(evidence in {"R", "P", "C"} and disk in {"AP", "F", "AF", "NONE"}
                    and row["product"] == "BLOCKED", f"{g}: unsupported evidence or product admission")
        if disk in {"AP", "AF"}:
            require(g in ap_groups and {"DISK", "INTEROP"} <= set(source_refs),
                    f"{g}: missing A/P contract and independent codec evidence")
        if disk in {"F", "AF"}:
            require(set(source_refs) & FRAGMENTS, f"{g}: missing restricted fragment evidence")
        require(not (evidence == "C" and disk != "NONE"),
                f"{g}: contract-only row cannot claim disk coverage")
    for audit in audits.values():
        require(set(audit["groups"]) <= set(ids), "unknown audit group")
    return collections.Counter(r["evidence"] for r in rows), collections.Counter(r["disk"] for r in rows)


def render(rows, catalog, classification, headings):
    evidence = collections.Counter(r["evidence"] for r in rows)
    disk = collections.Counter(r["disk"] for r in rows)
    sources = catalog["sources"]
    result = [
        "# D1 integration matrix — 86 semantic save groups",
        "",
        "Consolidation after DescentMaster #386; Win64 at `" + sources["REVIEW"]["commit"] + "`.",
        "This is an evidence register, not a save schema or a product approval.",
        "[Historical matrix](D1_PERSISTENCE_MATRIX.md) · [Storage roles](D1_LOGICAL_DIFF_CLASSIFICATION.md) · "
        "[Acceptance gates](D1_NATIVE_DIFF_ACCEPTANCE.md) · "
        "[Machine-readable rows](D1_INTEGRATION_MATRIX.tsv) · [Exact evidence pins](D1_INTEGRATION_EVIDENCE.json).",
        "",
        "## Reading the three independent dimensions",
        "",
        "- **Class / native owner:** unchanged primary policy and owner classification from the "
        "[Win64 owner review](" + link(sources["REVIEW"]) + "). Held or Fixed is not product acceptance.",
        "- **Evidence:** R = bounded paired flight or next-consumer comparison for a relevant subset; "
        "P = bounded projection, identity or value check (no group-wide continuation demonstrated); "
        "C = contract only here; G = admission guard; X = external/excluded state.",
        "- **Disk:** AP = some A/P research codec fields (including fixed, basis or derived clauses); "
        "F = restricted independently persisted fragment or observation-bound projection; "
        "AF = both; NONE = no qualified active/selected representation credited here; OUT = excluded from live delta. "
        "Fixed/absent A/P clauses never establish active variants. F does not imply a general decoder "
        "or a native load from those bytes.",
        "- **Product:** all 76 non-guard/non-external rows are BLOCKED; ten guards/external groups are OUTSIDE the live delta. "
        "This does not waive their required admission or external-transaction checks.",
        "",
        "| Dimension | Distribution |",
        "| --- | --- |",
        "| Evidence | " + ", ".join(f"{key}: {evidence[key]}" for key in ("R","P","C","G","X")) + " |",
        "| Disk | " + ", ".join(f"{key}: {disk[key]}" for key in ("AP","F","AF","NONE","OUT")) + " |",
        "| Product | BLOCKED: 76, OUTSIDE: 10, admitted: 0 |",
        "",
        "The row is a pointer to a tested subset or remaining contract, not a claim that every member, "
        "every input or every cross-owner combination has been exercised. Source pins preserve the "
        "documented experiment boundaries; old measurements were not rerun at the current Win64 pin.",
        "",
        "## Register",
        "",
    ]
    groups = {"CTX":"Context", "TIME":"Time", "PLY":"Pilot and campaign", "OBJ":"Objects",
              "WPN":"Weapons", "AI":"AI and boss", "WALL":"Walls", "FAC":"Factories",
              "RCT":"Reactor", "FX":"Effects", "OBS":"Observations", "RNG":"Random streams", "HUD":"Feedback"}
    category = None
    for index, (row, original) in enumerate(zip(rows, classification)):
        group = row["id"].split("-")[0]
        if group != category:
            category = group
            result += ["### " + groups[group], "",
                       "| Group / role | Native owner | Evidence / disk | Remaining obligation |",
                       "| --- | --- | --- | --- |"]
        section = row["native_section"]
        source_key = headings.get(section, "CONT")
        # SAVE-only headings are known and explicit, so offline rendering is deterministic.
        if section in {"Format and research policy", "Campaign and file boundaries",
                       "Independent research disk codec", "Resource identity", "Why the last draw matters"}:
            source_key = "SAVE"
        owner, path = row["native_owner"].split(" @ ")
        owner_link = f"https://github.com/{sources['REVIEW']['repo']}/blob/{sources['REVIEW']['commit']}/{path}"
        references = [f"[{k}]({link(sources[k])})" for k in refs(row,"research_refs")]
        audit_refs = [f"[{k}]({catalog['audits'][k]['issue']})" for k in refs(row,"audits")]
        ev = f"{row['evidence']} / {row['disk']}; [Win64]({link(sources[source_key],section)})"
        if references: ev += ", " + ", ".join(references)
        remaining = row["remaining"]
        if audit_refs: remaining += " Audit: " + ", ".join(audit_refs) + "."
        result.append(f"| {row['id']} / {row['class']} | [{owner}]({owner_link}) ({row['native_owner_status']}) | {ev} | {remaining} |")
        if row["id"] == rows[-1]["id"] or rows[index+1]["id"].split("-")[0] != group:
            result.append("")
    result += ["## Cross-owner gates and audit disposition", "",
               "1. **Production basis / identity:** both whole-file HOG and PIG SHA-256 values must match exactly for write/edit, together with logical identity, rules, full candidate validation and transactional verification. EquivalentInputs is diagnostic only; read/restore policy remains separate.",
               "2. **Capture / reconstruct:** enforce completed live single-player boundary without advancing input or publishing rendering; independently build B, apply stable typed identities, preserve order and streams, validate references, rebuild derived values, compare the next consumer. Include a combined lane with moving door, projectile, factory, Fusion and reactor, plus visibility/timing.",
               "3. **Product disk / editor:** versioned deterministic ZIP/JSON, independent readers/writers, fresh full candidate, atomic activation and preservation of old slot, then read-only editor admission and a controlled Full Map round trip. A/P interoperability is qualified only for the registered research profiles.",
               "4. **Further coverage:** arbitrary original missions, active complex owners in the same file, real user menu and Windows runtime, performance/durability and negative tests. None of these follow automatically from a restricted fragment.",
               "", "Selected directly related audits (status frozen at this consolidation, not a live issue query):", ""]
    for key,audit in catalog["audits"].items():
        dos = f" · [DOS issue]({audit['dos']})" if "dos" in audit else ""
        result.append(f"- [{key}]({audit['issue']}){dos}: {audit['disposition']}. Groups: {', '.join(audit['groups'])}.")
    result += ["", "## Source register", ""]
    for key, source in sources.items():
        pr = (f" · [PR #{source['pr']}](https://github.com/{source['repo']}/pull/{source['pr']})"
              if "pr" in source else "")
        result.append(f"- [{key}]({link(source)}): `{source['blob']}`{pr}.")
    result += ["", "No newly established DOS or Win64 defect; existing audits remain linked. "
               "[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) remains open.",
               ""]
    return "\n".join(result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--win64-root", type=Path, help="verify pinned native documents and all owner rows")
    parser.add_argument("--write", action="store_true", help="regenerate Markdown instead of checking it")
    args = parser.parse_args()
    catalog = json.loads(CATALOG.read_text())
    rows, classification, historical, fields = (
        table(p) for p in (MATRIX, DOC / "D1_LOGICAL_DIFF_CLASSIFICATION.tsv",
                          DOC / "D1_PERSISTENCE_MATRIX.tsv", DOC / "D1_THREE_ROOM_FIELDS.tsv"))
    review, headings = verify_sources(catalog, args.win64_root)
    counts = verify(rows, catalog, classification, historical, fields, review, headings)
    failures = 0

    def negative(change):
        nonlocal failures
        mutant = copy.deepcopy(rows)
        change(mutant)
        try:
            verify(mutant, catalog, classification, historical, fields, review, headings)
        except ValueError:
            failures += 1
        else:
            raise ValueError("invalid matrix accepted")

    negative(lambda r: r.pop())
    negative(lambda r: r.insert(0, r[0]))
    negative(lambda r: r[0].update(id="CTX-99"))
    negative(lambda r: r[0].update(class_ignored="foreign"))
    negative(lambda r: r[0].update(**{"class": "PATCH"}))
    negative(lambda r: r[0].update(research_refs="UNKNOWN"))
    negative(lambda r: r[0].update(research_refs="DISK"))
    negative(lambda r: r[1].update(product="BLOCKED", disk="AP"))
    negative(lambda r: r[0].update(product="ADMITTED"))
    negative(lambda r: next(x for x in r if x["id"] == "WPN-03").update(disk="F"))
    negative(lambda r: next(x for x in r if x["id"] == "AI-12").update(audits=""))
    if review is not None:
        negative(lambda r: r[0].update(native_owner="wrong"))
        negative(lambda r: r[0].update(native_section="wrong"))
    rendered = render(rows, catalog, classification, headings or {})
    if args.write:
        MARKDOWN.write_text(rendered, encoding="utf-8")
    else:
        require(MARKDOWN.read_text(encoding="utf-8") == rendered, "generated Markdown differs")
    print("86 groups; 76 blocked, 10 outside; no production admission")
    print("Evidence:", dict(counts[0]), "Disk:", dict(counts[1]))
    print(f"{failures} negative matrix mutations rejected; "
          + ("all pinned sources and native owner rows verified" if args.win64_root else
             "local pins verified; native source verification requires --win64-root"))


if __name__ == "__main__":
    main()
