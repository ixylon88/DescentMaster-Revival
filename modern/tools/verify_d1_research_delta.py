#!/usr/bin/env python3
"""Independent C89 delta-grammar check over the exact retained A/P corpus."""
import argparse
import collections
import copy
import io
import json
import os
from pathlib import Path
import subprocess
import tempfile
import zipfile

from verify_d1_research_envelope import (
    EVIDENCE_SHA, ROOT, archive, canon, inherited_expected, manifest, need, sha,
)

LOGICAL_REFUSALS = {"SYNTAX", "TYPE", "FIELD", "EXTENT", "ANCHOR", "VALUE", "REDUNDANT", "PHASE"}
# These are explicitly deferred cross-owner semantic predicates, not
# legal candidates. The earlier full independent oracle rejected them.
DEFERRED = {"invalid bolt frontier", "missing pending cue"}
SOURCE_FILES = [
    "modern/core/dms_research_envelope.h", "modern/core/dms_research_envelope.c",
    "modern/core/dms_research_stream.h", "modern/core/dms_research_delta.h",
    "modern/core/dms_research_delta.c", "modern/tools/d1_research_delta_probe.c",
    "modern/tools/verify_d1_research_envelope.py", "modern/tools/verify_d1_research_delta.py",
    "modern/core/dms_research_delta_internal.h",
    "modern/core/dms_research_hash_internal.h",
]
COLLECTIONS = (
    "feedback.messages", "feedback.selections", "feedback.sounds", "items.removed",
    "launcher.alerts", "launcher.bolts", "launcher.free_slots",
    "launcher.rendered.candidates", "launcher.rendered.drawn", "launcher.sounds", "palette.mixed",
)


def verify_basis_shape(data, profile):
    """Independently verify the empty/identity collection baseline and
    canonical sorted basis assumed by the bounded C89 grammar."""
    lines = data.decode("ascii").splitlines()
    need(lines[0] == f"D1-RESEARCH-BASIS\t1\t{profile}" and lines[-1] == "END", "basis format")
    rows = {}
    order = []
    for line in lines[1:-1]:
        tag, key, typ, val = line.split("\t")
        need(tag == "F" and key not in rows, "basis identity")
        rows[key] = (typ, val)
        order.append(key)
    need(order == sorted(order), "basis key order")
    need(rows["flight.secondary"] == ("bool", "false") and
         rows["launcher.appearance_sound_pending"] == ("bool", "false") and
         rows["flight.pilot.flags"] == ("u32", "0"), "basis phase defaults")
    for owner in COLLECTIONS:
        actual = {k[len(owner)+1:]: v for k, v in rows.items() if k.startswith(owner+".")}
        if owner == "launcher.free_slots":
            expected = {str(i): ("u32", str(i)) for i in range(256)}
            expected["count"] = ("u32", "256")
        elif owner == "palette.mixed":
            expected = {"present": ("bool", "false")}
        else:
            expected = {"count": ("u32", "0")}
        need(actual == expected, f"{profile}: baseline owner differs: {owner}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence", required=True, type=Path)
    parser.add_argument("--cc", default="cc")
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    if args.report:
        need(args.report.resolve() != args.evidence.resolve() and
             not (args.report.exists() and args.report.samefile(args.evidence)),
             "report must not overwrite retained evidence")
    raw = args.evidence.read_bytes()
    need(sha(raw) == EVIDENCE_SHA, "wrong retained exchange")
    counts = collections.Counter()
    statuses = collections.Counter()
    rows = []
    with zipfile.ZipFile(io.BytesIO(raw)) as z, tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        names = z.namelist()
        need(len(names) == len(set(names)), "duplicate evidence member")
        sums = {}
        for line in z.read("SHA256SUMS.txt").decode("ascii").splitlines():
            digest, name = line.split("  ", 1)
            need(name not in sums and sha(z.read(name)) == digest, f"source hash: {name}")
            sums[name] = digest
        need(set(names) == set(sums) | {"SHA256SUMS.txt"}, "source inventory")
        exe = tmp / "probe"
        cmd = [args.cc, "-std=c89", "-pedantic-errors", "-Wall", "-Wextra", "-Werror",
               "-O2", str(ROOT / SOURCE_FILES[1]), str(ROOT / SOURCE_FILES[4]),
               str(ROOT / SOURCE_FILES[5]), "-o", str(exe)]
        if args.sanitize:
            cmd[1:1] = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-pie", "-no-pie"]
        subprocess.run(cmd, check=True)

        def run(label, data, basis, expected, category):
            a, b = tmp / "input.zip", tmp / "basis.tsv"
            a.write_bytes(data); b.write_bytes(basis)
            p = subprocess.run([str(exe), str(a), str(b)], capture_output=True, text=True, timeout=5)
            words = p.stdout.strip().split()
            if expected == "FIELDS_ONLY":
                need(p.returncode == 0 and words[:1] == ["FIELDS_ONLY"], f"{label}: {p.stdout} {p.stderr}")
                with zipfile.ZipFile(io.BytesIO(data)) as src:
                    m = json.loads(src.read("manifest.json"))
                    delta_bytes = src.read("delta.json")
                    d = json.loads(delta_bytes)
                # Independent counts, not echoes from a C parser or same implementation.
                expected_meta = [m["profile"], m["anchor"], str(len(d["set"])), str(len(d["replace"])),
                                 str(sum(len(x) for x in d["replace"].values())), str(len(delta_bytes)),
                                 sha(basis), sha(delta_bytes)]
                need(words[1:] == expected_meta, f"{label}: reported metadata differs")
                status = words[0]
            else:
                need(p.returncode == 1 and len(words) == 2 and words[0] == "REFUSE",
                     f"{label}: expected refusal {expected}, got {p.returncode} {p.stdout} {p.stderr}")
                status = words[1]
                need(status in LOGICAL_REFUSALS if expected == "LOGICAL" else status == expected,
                     f"{label}: expected {expected}, got {status}")
            need(not p.stderr, f"{label}: sanitizer/diagnostic: {p.stderr}")
            need(a.read_bytes() == data and b.read_bytes() == basis, "input mutation")
            counts[category] += 1
            statuses[status] += 1
            rows.append({"case": label, "category": category, "result": status, "sha256": sha(data)})

        bases = {p: z.read(f"neutral/{p}/basis.tsv") for p in "AP"}
        for profile in "AP":
            basis = bases[profile]
            verify_basis_shape(basis, profile)
            anchors = ["first", "buffered"] + [f"tick{i}" for i in range(2, 41)]
            if profile == "P":
                anchors.append("cue-consumed")
            for anchor in anchors:
                name = anchor + ".d1research.zip"
                py = z.read(f"neutral/{profile}/archives/{name}")
                cpp = z.read(f"win-final/disk-{profile}/{name}")
                need(py == cpp, "retained writer pair differs")
                run(f"python/{profile}/{anchor}", py, basis, "FIELDS_ONLY", "positive_python")
                run(f"cpp/{profile}/{anchor}", cpp, basis, "FIELDS_ONLY", "positive_cpp")
            for cpp in (False, True):
                folder = f"win-final/cases-{profile}" if cpp else f"neutral/{profile}"
                for row in json.loads(z.read(folder + "/cases.json")):
                    name = folder + ("/" if cpp else "/cases/") + row["file"]
                    data = z.read(name)
                    need(sha(data) == row["file_sha256"], f"case hash: {name}")
                    prior = inherited_expected(row, cpp)
                    if row["accept"]:
                        expected, cat = "FIELDS_ONLY", "inherited_legal"
                    elif prior != "ENVELOPE_ONLY":
                        expected, cat = prior, "inherited_envelope_refused"
                    elif row["description"] in DEFERRED:
                        expected, cat = "FIELDS_ONLY", "inherited_deferred_invalid"
                    else:
                        expected, cat = "LOGICAL", "inherited_logical_refused"
                    run(name + " " + row["description"], data, basis, expected, cat)

            # New independent cases: recompute both physical CRC and manifest
            # digest. These are isolated stage tests, not played snapshots.
            original = z.read(f"neutral/{profile}/archives/first.d1research.zip")
            with zipfile.ZipFile(io.BytesIO(original)) as a:
                raw_delta = a.read("delta.json")
                good = json.loads(raw_delta)
            def made(data):
                return archive(canon(manifest(profile, basis, data)), data)

            def mutate(label, change, expected):
                value = copy.deepcopy(good)
                change(value)
                run(f"{profile}/new/{label}", made(canon(value)), basis, expected,
                    "new_fields_only" if expected == "FIELDS_ONLY" else "new_refused")

            def scalar(label, key, typ, value, expected):
                mutate(label, lambda d: d["set"].__setitem__(key, [typ, value]), expected)

            # All bounded integer widths actually used by A/P; lexical decimal
            # comparison must be exact beyond JS/IEEE double and 32-bit-long.
            for key, typ, low, high in (
                ("launcher.shot_sequence", "u64", 0, 2**64-1),
                ("launcher.clock.last", "i64", -2**63, 2**63-1),
                ("launcher.weapon_random", "u32", 0, 2**32-1),
                ("launcher.offset", "i32", -2**31, 2**31-1),
                ("flight.pilot.inventory.secondary_ammo.1", "u16", 0, 65535),
                ("flight.ship.turnroll", "i16", -32768, 32767),
                ("flight.pilot.inventory.secondary", "u8", 0, 255),
            ):
                for label, value, expected in (("min", low, "FIELDS_ONLY"), ("max", high, "FIELDS_ONLY"),
                                               ("below", low-1, "TYPE"), ("above", high+1, "TYPE")):
                    scalar(f"{typ}-{label}", key, typ, value, expected)
            scalar("u64-over-2pow53", "launcher.shot_sequence", "u64", 9007199254740993, "FIELDS_ONLY")
            scalar("wrong-type", "launcher.shot_sequence", "i64", 123, "TYPE")
            scalar("quoted-number", "launcher.shot_sequence", "u64", "123", "TYPE")
            scalar("boolean-as-integer", "launcher.shot_sequence", "u64", True, "TYPE")
            scalar("unknown-symbol", "launcher.targets.1.awareness.intent", "enum", "Unknown", "VALUE")
            scalar("unknown-field", "z.nonexistent", "i32", 1, "FIELD")
            scalar("entry-change", "flight.entry.energy", "i32", 1, "VALUE")
            scalar("redundant-scalar", "flight.difficulty", "u32", 2, "REDUNDANT")
            scalar("wrong-phase", "flight.remainder", "u64", 200000001, "PHASE")
            mutate("missing-anchor", lambda d: d["set"].pop("launcher.weapon_random"), "ANCHOR")

            for label, value in (
                ("trailing-space", raw_delta+b" "), ("leading-space", b" "+raw_delta),
                ("truncated", raw_delta[:-1]),
                ("swapped-root", b'{"set":'+canon(good["set"])+b',"replace":'+canon(good["replace"])+b"}"),
                ("duplicate-root", raw_delta[:-1]+b',"set":{}}'),
                ("escaped-member", raw_delta.replace(b'"replace"',b'"repl\\u0061ce"',1)),
                ("duplicate-scalar", raw_delta.replace(b'"flight.entry.cloak_time":',b'"flight.entry.cloak_time":["i64",0],"flight.entry.cloak_time":',1)),
            ):
                run(f"{profile}/new/{label}", made(value), basis, "SYNTAX", "new_refused")
            # Replace a known required token with noncanonical numbers.
            needle = b'"flight.ticks":["u64",1]'
            need(needle in raw_delta, "unexpected first tick bytes")
            for token in (b"-0", b"01", b"1.0", b"1e0", b"+1", b"null", b"9"*22):
                value = raw_delta.replace(needle,b'"flight.ticks":["u64",'+token+b"]",1)
                run(f"{profile}/new/number-{token.decode()}", made(value), basis, "SYNTAX", "new_refused")

            # Valid lexicographic order is NOT numeric sequence order.
            mutate("unknown-owner", lambda d: d["replace"].update({"z.owner": {"count": ["u32", 1]}}), "FIELD")
            mutate("empty-unchanged-owner", lambda d: d["replace"].update({"launcher.alerts": {"count": ["u32", 0]}}), "REDUNDANT")
            mutate("missing-bolt-leaf", lambda d: d["replace"]["launcher.bolts"].pop("0.age"), "EXTENT")
            mutate("extra-bolt-leaf", lambda d: d["replace"]["launcher.bolts"].update({"0.zz": ["i32", 0]}), "FIELD")
            mutate("count-exceeds-limit", lambda d: d["replace"]["launcher.bolts"].update({"count": ["u32", 129]}), "EXTENT")
            mutate("free-index-hole", lambda d: d["replace"]["launcher.free_slots"].pop("10"), "EXTENT")
            mutate("noncanonical-index", lambda d: d["replace"]["launcher.free_slots"].update({"01": ["u32", 1]}), "EXTENT")
            mutate("free-index-over-capacity", lambda d: d["replace"]["launcher.free_slots"].update({"256": ["u32", 1]}), "EXTENT")
            mutate("free-slot-value", lambda d: d["replace"]["launcher.free_slots"].update({"0": ["u32", 256]}), "VALUE")
            mutate("duplicate-slot", lambda d: d["replace"]["launcher.free_slots"].update({"0": d["replace"]["launcher.free_slots"]["1"]}), "VALUE")
            mutate("duplicate-bolt-slot", lambda d: d["replace"]["launcher.bolts"].update({"0.slot": d["replace"]["launcher.bolts"]["1.slot"]}), "VALUE")
            mutate("missing-palette-component", lambda d: d["replace"].update({"palette.mixed": {"present": ["bool", True], "0": ["i32", 0], "1": ["i32", 0]}}), "EXTENT")
            mutate("palette-present-false-with-values", lambda d: d["replace"].update({"palette.mixed": {"present": ["bool", False], "0": ["i32", 0], "1": ["i32", 0], "2": ["i32", 0]}}), "EXTENT")
            mutate("unknown-ref", lambda d: d["replace"]["launcher.bolts"].update({"0.goal": ["robot-ref", "placed:0"]}), "VALUE")
            mutate("wrong-owner", lambda d: d["replace"]["launcher.bolts"].update({"0.owner_robot": ["owner", "placed:1"]}), "VALUE")
            mutate("full-identity-free-order", lambda d: d["replace"].update({"launcher.free_slots": {
                **{str(i): ["u32", i] for i in range(256)}, "count": ["u32", 256]}}), "REDUNDANT")
            mutate("large-complete-selections", lambda d: d["replace"].update({"feedback.selections": {
                **{f"{i}.{key}": val for i in range(350) for key, val in
                   (("id", ["i32", 153]), ("restart", ["bool", True]))}, "count": ["u32", 350]}}), "FIELDS_ONLY")
            def bolt_burst(d, n):
                original = d["replace"]["launcher.bolts"]
                leaves = {k[2:]: v for k, v in original.items() if k.startswith("0.")}
                need(len(leaves) == 34, "bolt record field count")
                d["replace"]["launcher.bolts"] = {
                    **{f"{i}.{key}": ([typ, i] if key == "slot" else
                                      [typ, i+1] if key == "pilot_shot" else [typ, val])
                       for i in range(n) for key, (typ, val) in leaves.items()},
                    "count": ["u32", n]}
                count = sum(len(x) for x in d["replace"].values())
                need((count < 4096) == (n == 111), "isolated global extent control")
            mutate("replacement-leaf-budget", lambda d: bolt_burst(d, 128), "EXTENT")
            mutate("absolute-authority-budget", lambda d: bolt_burst(d, 111), "EXTENT")
            wrong_basis = bases["P" if profile == "A" else "A"]
            run(f"{profile}/new/envelope-precedence-basis", made(b"not-json"), wrong_basis,
                "BASIS", "new_refused")
            run(f"{profile}/new/envelope-precedence-digest",
                archive(canon(manifest(profile,basis,raw_delta)), b"not-json"),basis,
                "DELTA_DIGEST","new_refused")

        need(sha(args.evidence.read_bytes()) == EVIDENCE_SHA, "source evidence changed")
        expected = {"positive_python":83,"positive_cpp":83,"inherited_envelope_refused":46,
                    "inherited_logical_refused":71,"inherited_deferred_invalid":3,"inherited_legal":6}
        need(all(counts[k]==v for k,v in expected.items()), "inherited corpus outcome differs")
        report = {"scope": "fields only; not a reconstructed authority or save admission",
                  "evidence_sha256": EVIDENCE_SHA, "verified_entries": len(sums),
                  "compiler": subprocess.check_output([args.cc,"--version"],text=True).splitlines()[0],
                  "sanitizers": args.sanitize,
                  "leak_detection_disabled": args.sanitize and
                    "detect_leaks=0" in os.environ.get("ASAN_OPTIONS","").split(":"),
                  "counts":dict(counts),"statuses":dict(statuses),"cases":rows,
                  "source_sha256":{name:sha((ROOT/name).read_bytes()) for name in SOURCE_FILES}}
        if args.report:
            args.report.write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
        print(json.dumps({k:v for k,v in report.items() if k!="cases"},indent=2))


if __name__=="__main__":
    main()
