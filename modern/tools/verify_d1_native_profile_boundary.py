#!/usr/bin/env python3
"""Verify the exact portable Win64 profile/menu/storage graph and run its data-free witness."""
import argparse
import concurrent.futures
import json
from pathlib import Path
import re
import subprocess
import tempfile

from verify_d1_native_tick_observer import blob_id

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "docs/file-formats/D1_NATIVE_PROFILE_BOUNDARY_EVIDENCE.json"
PROBE = Path(__file__).with_name("d1_native_profile_boundary_observer.cpp")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--win-root", type=Path, required=True)
    parser.add_argument("--dos-root", type=Path, help="optional pinned DOS source export for the static evidence")
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("--check-only", action="store_true")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    paths = [entry["path"] for entry in manifest["blobs"]]
    if len(set(paths)) != len(paths) or not re.fullmatch(r"[a-f0-9]{40}", manifest["revision"]):
        raise ValueError("invalid evidence manifest")
    if any(not re.fullmatch(r"src/(?:core|formats|scene|renderer)/[a-zA-Z0-9_]+\.(?:cpp|h)", p) for p in paths):
        raise ValueError("unexpected evidence path")
    if sorted(p for p in paths if p.endswith(".cpp")) != manifest["sources"]:
        raise ValueError("unexpected compilation graph")
    static_win = manifest["static_win"]
    dos = manifest["dos"]
    if {e["path"] for e in static_win} != {"src/app/main.cpp", "CMakeLists.txt", "src/core/flight_checkpoint.h", "src/core/flight_checkpoint.cpp", "src/core/d1_pickups.cpp"} or not re.fullmatch(r"[a-f0-9]{40}", dos["revision"]):
        raise ValueError("unexpected static Win64 evidence")
    if {e["path"] for e in dos["blobs"]} != {"MAIN/STATE.C", "MAIN/PLAYSAVE.C", "MAIN/GAMESEQ.C", "MAIN/GAME.C", "MAIN/MENU.C", "MAIN/CONFIG.C"}:
        raise ValueError("unexpected static DOS evidence")
    for base, entries in ((args.win_root, static_win), (args.dos_root, dos["blobs"])):
        if base is not None:
            for entry in entries:
                if blob_id((base / entry["path"]).read_bytes()) != entry["sha"]:
                    raise ValueError("pinned static blob mismatch: " + entry["path"])
    print(f"{len(static_win)} Win64 static blobs verified; DOS static blobs " +
          (f"verified: {len(dos['blobs'])}" if args.dos_root else "not supplied"), flush=True)
    with tempfile.TemporaryDirectory(prefix="d1-profile-boundary-") as directory:
        root = Path(directory)
        for entry in manifest["blobs"]:
            path = entry["path"]
            data = (args.win_root / path).read_bytes()
            if blob_id(data) != entry["sha"]:
                raise ValueError("pinned blob mismatch: " + path)
            out = root / path
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_bytes(data)
        print(f"{len(paths)} exact Win64 blobs verified; {len(manifest['sources'])} portable sources", flush=True)
        if args.check_only:
            return
        flags = ["-std=c++17", "-O2", "-ffunction-sections", "-fdata-sections", "-I", str(root / "src")]
        if args.sanitize:
            flags += ["-fsanitize=undefined", "-fno-sanitize-recover=all"]
        subprocess.run([args.cxx, "--version"], check=True)
        probe = root / "probe.cpp"
        probe.write_bytes(PROBE.read_bytes())
        sources = [root / p for p in manifest["sources"]] + [probe]

        def compile_one(pair):
            index, source = pair
            obj = root / f"{index}.o"
            subprocess.run([args.cxx, *flags, "-c", str(source), "-o", str(obj)], check=True)
            return obj

        with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as executor:
            objects = list(executor.map(compile_one, enumerate(sources)))
        executable = root / "observer"
        subprocess.run([args.cxx, *flags, "-Wl,--gc-sections", *(str(x) for x in objects), "-o", str(executable)], check=True)
        subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
