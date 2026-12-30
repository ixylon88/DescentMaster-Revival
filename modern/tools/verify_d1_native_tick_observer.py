#!/usr/bin/env python3
"""Build a narrow data-free observer against a supplied, pinned Win64 tree.

No checkout mutation, network, proprietary game assets, instrumented engine
or game packaging. Only exact checked source blobs are built. Trust the
supplied compiler and the explicitly pinned project revision.
"""
import argparse
import concurrent.futures
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "docs/file-formats/D1_NATIVE_TICK_EVIDENCE.json"
PROBE = Path(__file__).with_name("d1_native_tick_observer.cpp")


def blob_id(data):
    return hashlib.sha1(b"blob " + str(len(data)).encode("ascii") + b"\0" + data).hexdigest()


def validate_manifest(manifest):
    assert re.fullmatch(r"[a-f0-9]{40}", manifest["revision"])
    paths = [entry["path"] for entry in manifest["blobs"]]
    if len(paths) != len(set(paths)):
        raise ValueError("duplicate blob path")
    for entry in manifest["blobs"]:
        path = entry["path"]
        if not (path in {"CMakeLists.txt", "tests/collision_fixtures.h", "src/scene/movement_report.h", "src/app/wall_action_report.h"}
                or re.fullmatch(r"src/core/[a-zA-Z0-9_]+\.(?:cpp|h)", path)):
            raise ValueError("unexpected evidence path: " + path)
        if not re.fullmatch(r"[a-f0-9]{40}", entry["sha"]):
            raise ValueError("invalid Git blob ID")
    cpp = sorted(p for p in paths if p.endswith(".cpp"))
    if cpp != manifest["sources"] or not {
            "CMakeLists.txt", "tests/collision_fixtures.h", "src/scene/movement_report.h",
            "src/app/wall_action_report.h"
            }.issubset(paths):
        raise ValueError("compile graph does not match manifest")
    return paths


def verified_copy(manifest, source, copy):
    for entry in manifest["blobs"]:
        path = entry["path"]
        data = (source / path).read_bytes()
        if blob_id(data) != entry["sha"]:
            raise ValueError("pinned blob mismatch: " + path)
        destination = copy / path
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(data)
    # Check that the library declaration and target_sources agree with the
    # manifest rather than compiling an arbitrary subset of implementation.
    cmake = (copy / "CMakeLists.txt").read_text(encoding="utf-8")
    core = re.search(r"add_library\(DescentCore STATIC.*?\n(?=descent_target\(DescentCore\))",
                     cmake, re.S)
    if core is None or sorted(set(re.findall(r"src/core/\w+\.cpp", core[0]))) != manifest["sources"]:
        raise ValueError("DescentCore source declaration mismatch")


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--win-root", type=Path, required=True,
                        help="trusted Win64 checkout or complete source export at the recorded revision")
    parser.add_argument("--series", choices=("tick", "generated", "offspring", "boss", "boss-lifecycle", "boss-exit", "settlement", "respawn", "respawn-ai"), default="tick",
                        help="select the exact evidence series and its matching observer")
    parser.add_argument("--cxx", default="g++", help="GNU-compatible C++17 compiler")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--sanitize", action="store_true", help="undefined behavior sanitizer")
    parser.add_argument("--check-only", action="store_true", help="verify pinned source bytes only")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    manifests = {"tick": MANIFEST, "generated": MANIFEST.with_name("D1_NATIVE_GENERATED_EVIDENCE.json"),
                 "offspring": MANIFEST.with_name("D1_NATIVE_OFFSPRING_EVIDENCE.json"),
                 "boss": MANIFEST.with_name("D1_NATIVE_OFFSPRING_EVIDENCE.json"),
                 "boss-lifecycle": MANIFEST.with_name("D1_NATIVE_BOSS_LIFECYCLE_EVIDENCE.json"),
                 "boss-exit": MANIFEST.with_name("D1_NATIVE_BOSS_EXIT_EVIDENCE.json"),
                 "settlement": MANIFEST.with_name("D1_NATIVE_BOSS_EXIT_EVIDENCE.json"),
                 "respawn": MANIFEST.with_name("D1_NATIVE_BOSS_EXIT_EVIDENCE.json"),
                 "respawn-ai": MANIFEST.with_name("D1_NATIVE_RESPAWN_AI_EVIDENCE.json")}
    probes = {"tick": PROBE, "generated": PROBE.with_name("d1_native_generated_observer.cpp"),
              "offspring": PROBE.with_name("d1_native_offspring_observer.cpp"),
              "boss": PROBE.with_name("d1_native_boss_gate_observer.cpp"),
              "boss-lifecycle": PROBE.with_name("d1_native_boss_lifecycle_observer.cpp"),
              "boss-exit": PROBE.with_name("d1_native_boss_exit_observer.cpp"),
              "settlement": PROBE.with_name("d1_native_level_settlement_observer.cpp"),
              "respawn": PROBE.with_name("d1_native_respawn_observer.cpp"),
              "respawn-ai": PROBE.with_name("d1_native_respawn_ai_observer.cpp")}
    manifest_path, probe_path = manifests[args.series], probes[args.series]
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    validate_manifest(manifest)
    with tempfile.TemporaryDirectory(prefix="d1-tick-observer-") as directory:
        root = Path(directory)
        copied = root / "win"
        verified_copy(manifest, args.win_root.resolve(), copied)
        print(f"{len(manifest['blobs'])} exact Win64 blobs verified; {len(manifest['sources'])} core sources", flush=True)
        if args.check_only:
            return
        flags = ["-std=c++17", "-O2", "-I", str(copied / "src"), "-I", str(copied / "tests")]
        if args.sanitize:
            flags += ["-fsanitize=undefined", "-fno-sanitize-recover=all"]
        subprocess.run([args.cxx, "--version"], check=True)
        probe = root / "probe.cpp"
        probe.write_bytes(probe_path.read_bytes())
        sources = [copied / p for p in manifest["sources"]] + [probe]

        def compile_one(pair):
            index, source = pair
            obj = root / f"{index}.o"
            subprocess.run([args.cxx, *flags, "-c", str(source), "-o", str(obj)], check=True)
            return obj

        with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as executor:
            objects = list(executor.map(compile_one, enumerate(sources)))
        executable = root / "observer"
        subprocess.run([args.cxx, *flags, *(str(obj) for obj in objects), "-o", str(executable)], check=True)
        subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    run()
