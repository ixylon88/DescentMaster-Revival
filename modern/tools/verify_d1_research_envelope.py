#!/usr/bin/env python3
"""Exercise the deliberately partial ANSI C89 transport gate against PR375."""
import argparse
import collections
import hashlib
import io
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
EVIDENCE_SHA = "ce56e915d27c566486dc087d8e7a576b381cdad6b0a5dd355adf79f2a35da614"
RULES = "9e5f9c170830d58f0566a850b975109b0a899019"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def need(condition, message):
    if not condition:
        raise ValueError(message)


def canon(value):
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=True).encode("ascii")


def archive(manifest, delta):
    """Independent standard-library ZIP writer, no C code shared."""
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", compression=zipfile.ZIP_STORED) as z:
        for name, data in (("manifest.json", manifest), ("delta.json", delta)):
            member = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            member.create_system = 0
            member.external_attr = 0x20
            z.writestr(member, data)
    return out.getvalue()


def manifest(profile, basis, delta, anchor="first"):
    return {"anchor": anchor, "basis_sha256": sha(basis), "delta_sha256": sha(delta),
            "format": "d1-three-room-research", "profile": profile, "rules": RULES,
            "version": 1}


def inherited_expected(row, cpp):
    name = row["description"]
    if row["accept"]:
        return "ENVELOPE_ONLY"
    physical = {"truncation", "trailing", "CRC", "compression", "encryption",
                "size bomb", "central offset", "duplicate member", "unsafe member",
                "third member", "outer size", "leading byte", "EOCD comment",
                "central attributes"}
    if name in physical:
        return "ZIP"
    if not cpp and name.startswith("manifest "):
        if name in {"manifest basis_sha256", "manifest profile"}:
            return "BASIS"
        if name == "manifest delta_sha256":
            return "DELTA_DIGEST"
        # The valid but incorrect anchor label requires the logical phase
        # validator. A transport gate must not claim to verify this.
        if name == "manifest anchor" and row["file"] == "018.zip":
            return "ENVELOPE_ONLY"
        return "MANIFEST"
    # Includes invalid delta JSON (not parsed), invalid semantics, and
    # legal-but-different authority. Success here is NOT admission.
    return "ENVELOPE_ONLY"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence", required=True, type=Path,
                        help="original PR375 Codec-Interop-Evidence.zip; no game assets")
    parser.add_argument("--cc", default="cc")
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    if args.report:
        need(args.report.resolve() != args.evidence.resolve() and
             not (args.report.exists() and args.report.samefile(args.evidence)),
             "report must not overwrite the retained evidence")
    evidence = args.evidence.read_bytes()
    need(sha(evidence) == EVIDENCE_SHA, "wrong retained evidence archive")
    rows = []
    stats = collections.Counter()
    with zipfile.ZipFile(io.BytesIO(evidence)) as z, tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        names = z.namelist()
        need(len(names) == len(set(names)), "duplicate evidence member")
        sums = {}
        for line in z.read("SHA256SUMS.txt").decode("ascii").splitlines():
            digest, name = line.split("  ", 1)
            need(name not in sums and sha(z.read(name)) == digest, f"evidence mismatch: {name}")
            sums[name] = digest
        need(set(names) == set(sums) | {"SHA256SUMS.txt"}, "evidence checksum inventory differs")
        executable = tmp / "probe"
        command = [args.cc, "-std=c89", "-pedantic-errors", "-Wall", "-Wextra", "-Werror",
                   "-O2", str(ROOT / "modern/core/dms_research_envelope.c"),
                   str(ROOT / "modern/tools/d1_research_envelope_probe.c"),
                   "-o", str(executable)]
        if args.sanitize:
            command[1:1] = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-pie", "-no-pie"]
        subprocess.run(command, check=True)

        def run(label, data, basis, expected, category, expected_metadata=None):
            archive_path, basis_path = tmp / "input.zip", tmp / "basis.tsv"
            archive_path.write_bytes(data)
            basis_path.write_bytes(basis)
            p = subprocess.run([str(executable), str(archive_path), str(basis_path)],
                               capture_output=True, text=True, timeout=5)
            if expected == "ENVELOPE_ONLY":
                need(p.returncode == 0 and p.stdout.startswith("ENVELOPE_ONLY "),
                     f"{label}: {p.returncode} {p.stdout} {p.stderr}")
                # Independently inspect exact metadata and bytes, not just exit code.
                with zipfile.ZipFile(io.BytesIO(data)) as a:
                    m = json.loads(a.read("manifest.json"))
                    delta = a.read("delta.json")
                metadata = [m["profile"], m["anchor"], str(len(delta)), sha(basis), sha(delta)]
                need(p.stdout.strip().split()[1:] == metadata, f"{label}: metadata differs")
                if expected_metadata:
                    need(metadata[:2] == expected_metadata, f"{label}: unexpected profile/anchor")
            else:
                need(p.returncode == 1 and p.stdout.strip() == "REFUSE " + expected,
                     f"{label}: expected {expected}, got {p.returncode} {p.stdout} {p.stderr}")
            need(not p.stderr, f"{label}: diagnostic on stderr: {p.stderr}")
            need(archive_path.read_bytes() == data and basis_path.read_bytes() == basis,
                 f"{label}: input changed")
            rows.append({"case": label, "category": category, "result": expected,
                         "sha256": sha(data)})
            stats[category] += 1

        bases = {p: z.read(f"neutral/{p}/basis.tsv") for p in "AP"}
        for profile in "AP":
            basis = bases[profile]
            anchors = ["first", "buffered"] + [f"tick{i}" for i in range(2, 41)]
            if profile == "P":
                anchors.append("cue-consumed")
            for anchor in anchors:
                name = anchor + ".d1research.zip"
                python_zip = z.read(f"neutral/{profile}/archives/{name}")
                cpp_zip = z.read(f"win-final/disk-{profile}/{name}")
                need(python_zip == cpp_zip, f"{profile}/{anchor}: old pair differs")
                for origin, data in (("python", python_zip), ("cpp", cpp_zip)):
                    run(f"{origin}/{profile}/{anchor}", data, basis, "ENVELOPE_ONLY",
                        f"positive_{origin}", [profile, anchor])
            for cpp in (False, True):
                prefix = f"win-final/cases-{profile}" if cpp else f"neutral/{profile}"
                for row in json.loads(z.read(prefix + "/cases.json")):
                    name = prefix + ("/" if cpp else "/cases/") + row["file"]
                    data = z.read(name)
                    need(sha(data) == row["file_sha256"], f"{name}: case hash differs")
                    result = inherited_expected(row, cpp)
                    category = ("inherited_legal" if row["accept"] else
                                "inherited_envelope_only_invalid" if result == "ENVELOPE_ONLY"
                                else "inherited_refused")
                    run(name + " " + row["description"], data, basis, result, category)

            # Exact bounds, SHA padding and binary digest, independently generated.
            # These bytes are deliberately NOT asserted to be valid delta JSON.
            for length in (0, 1, 55, 56, 63, 64, 65, 511, 512, 513, 262144):
                delta = bytes(i % 251 for i in range(length))
                data = archive(canon(manifest(profile, basis, delta)), delta)
                run(f"{profile}/hash-length-{length}", data, basis,
                    "ENVELOPE_ONLY", "new_hash_boundary", [profile, "first"])
            delta = b"{}"
            m = manifest(profile, basis, delta)
            good = archive(canon(m), delta)
            for label, wrong in (("other-profile", bases["P" if profile == "A" else "A"]),
                                 ("truncated", basis[:-1]), ("appended", basis + b"x")):
                run(f"{profile}/basis-{label}", good, wrong, "BASIS", "new_refused")
            wrong = basis + b"x"
            run(f"{profile}/self-asserted-basis", archive(canon(manifest(profile, wrong, delta)), delta),
                wrong, "BASIS", "new_refused")
            bad_manifest = [
                ("duplicate", canon(m)[:-1] + b',"version":1}'),
                ("null", canon(m) + b"\x00"),
                ("space", canon(m) + b" "),
                ("anchor-leading-zero", canon(dict(m, anchor="tick02"))),
                ("anchor-large", canon(dict(m, anchor="tick41"))),
                ("upper-digest", canon(dict(m, delta_sha256=m["delta_sha256"].upper()))),
            ]
            if profile == "A":
                bad_manifest.append(("foreign-anchor", canon(dict(m, anchor="cue-consumed"))))
            for label, value in bad_manifest:
                run(f"{profile}/manifest-{label}", archive(value, delta), basis,
                    "MANIFEST", "new_refused")
            run(f"{profile}/wrong-delta-hash", archive(canon(m), b"{ }"), basis,
                "DELTA_DIGEST", "new_refused")
            too_big = b"x" * 262145
            run(f"{profile}/oversize-member", archive(canon(manifest(profile, basis, too_big)), too_big),
                basis, "ZIP", "new_refused")
            # Individually damage exact local/central/end metadata, with CRC
            # and member data untouched; no unsafe extraction occurs.
            central = struct.unpack_from("<I", good, len(good)-6)[0]
            for label, offset in (("local-date", 12), ("local-version", 4),
                                  ("central-date", central+14), ("central-disk", central+34),
                                  ("central-ext", central+38), ("end-disk", len(good)-18),
                                  ("count", len(good)-12)):
                bad = bytearray(good)
                bad[offset] ^= 1
                run(f"{profile}/zip-{label}", bytes(bad), basis, "ZIP", "new_refused")

        need(sha(args.evidence.read_bytes()) == EVIDENCE_SHA, "source evidence changed")
        need(stats["positive_python"] == stats["positive_cpp"] == 83, "positive inventory differs")
        need(stats["inherited_refused"] == 46 and stats["inherited_envelope_only_invalid"] == 74
             and stats["inherited_legal"] == 6, "inherited case split differs")
        report = {"scope": "envelope only; delta syntax and semantics unvalidated",
                  "evidence_sha256": EVIDENCE_SHA, "evidence_entries": len(sums),
                  "compiler": subprocess.check_output([args.cc, "--version"], text=True).splitlines()[0],
                  "sanitizers": args.sanitize,
                  "leak_detection_disabled": args.sanitize and "detect_leaks=0" in os.environ.get("ASAN_OPTIONS", "").split(":"),
                  "counts": dict(stats), "cases": rows,
                  "source_sha256": {str(p.relative_to(ROOT)): sha(p.read_bytes()) for p in
                    [ROOT / "modern/core/dms_research_envelope.h",
                     ROOT / "modern/core/dms_research_envelope.c",
                     ROOT / "modern/core/dms_research_hash_internal.h",
                     ROOT / "modern/tools/d1_research_envelope_probe.c", Path(__file__).resolve()]}}
        if args.report:
            args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps({k:v for k,v in report.items() if k != "cases"}, indent=2))


if __name__ == "__main__":
    main()
