#!/usr/bin/env python3
"""Read-only independent I6 coverage and raw DGSS checks, then pinned producer reviews."""
import argparse
from collections import Counter, defaultdict
from hashlib import sha1, sha256
import json
from pathlib import Path, PurePosixPath
import re
import struct
import subprocess
import sys
from zipfile import ZipFile

UNIT = 65536
LIMIT = 1 << 31
LANES = {
    "Clock": (10, "I1-I2"), "Door": (16, "I4-Door"),
    "Reactor": (9, "I4-Reactor"), "Boss": (13, "I4-Boss"),
    "Detonation": (5, "I6-Reactor"), "Slots": (11, "I6-Clock"),
    "Mixed": (19, "I6-Slots"), "Resources": (7, "I6-Clock"),
    "Sound": (21, "I6-Clock"), "Random": (7, "I6-Clock"),
}
RETAIL_ONLY = {"Sound", "Random"}
PIN = "4b028a1043459f6028e64f5a22d1a9e62a171fb8"


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def digest(data):
    return sha256(data).hexdigest()


def read_archive(path):
    """Bound member and aggregate inflation; reject ambiguous names before reading."""
    with ZipFile(path) as archive:
        infos = archive.infolist()
        names = [entry.filename for entry in infos]
        require(0 < len(names) <= 1200 and len(set(names)) == len(names)
                and len(set(n.casefold() for n in names)) == len(names), "ZIP name collision")
        require(sum(entry.file_size for entry in infos) <= 48 * 1024**2
                and all(0 <= entry.file_size <= 2 * 1024**2 for entry in infos), "ZIP size")
        require(all(not entry.is_dir() and not entry.flag_bits & 1
                    and not PurePosixPath(entry.filename).is_absolute()
                    and re.fullmatch(r"[A-Za-z0-9._/-]+", entry.filename)
                    and all(part not in ("", ".", "..") for part in entry.filename.split("/"))
                    and (entry.external_attr >> 16 & 0o170000) != 0o120000
                    for entry in infos), "Unsafe ZIP member")
        files = {name: archive.read(name) for name in names}
    expected = {}
    for line in files["SHA256SUMS.txt"].decode("ascii").splitlines():
        h, name = line.split("  ", 1)
        require(re.fullmatch(r"[0-9a-f]{64}", h) and name not in expected, "Manifest entry")
        expected[name] = h
    require(set(expected) == set(files) - {"SHA256SUMS.txt"}, "Manifest coverage")
    require(all(digest(files[n]) == h for n, h in expected.items()), "Payload digest")
    return files


def word(data, offset):
    return struct.unpack_from("<i", data, offset)[0]


def save(data):
    require(data[:8] == b"DGSS\x07\0\0\0" and len(data) >= 5187 and word(data, 5028) == 0,
            "DGSS v7 in-mine header")
    count = word(data, 5183)
    require(0 < count <= 350 and 5187 + count * 264 <= len(data), "Object extent")
    objects = [(i, data[p+4], data[p+5]) for i in range(count) for p in (5187 + 264*i,)]
    require(objects[0] == (0, 4, 0), "Pilot slot")
    return {"clock": word(data, 5049), "mine": word(data, 5041),
            "energy": word(data, 5085), "shield": word(data, 5089),
            "lives": data[5093], "score": word(data, 5125), "entry": word(data, 5121),
            "objects": objects, "live": sum(t != 255 for _, t, _ in objects)}


def groups(files, name):
    """Compare every common save, screenshot, input, and status within (engine, route)."""
    results = defaultdict(dict)
    for path in files:
        if path.endswith("/STATUS.TXT"):
            lane, trial, _ = path.rsplit("/", 2)
            require(files[path] == b"OK\r\n" and trial not in results[lane], "DOS completion")
            prefix = lane + "/" + trial + "/"
            results[lane][trial] = {n[len(prefix):]: data for n, data in files.items()
                                    if n.startswith(prefix)}
    expected = LANES[name][0]
    counts = Counter()
    projections = 0
    for lane, trials in results.items():
        engine = "retail" if name in RETAIL_ONLY else lane.split("/")[0]
        require(engine in ("retail", "ref"), "Unknown engine")
        blind = engine == "ref" or name in RETAIL_ONLY
        require(set(trials) == ({"1", "2", "blind"} if blind else {"1", "2"}), "Trial coverage")
        require(trials["1"] == trials["2"], "Observed repeat mismatch")
        if blind:
            require(set(trials["blind"]) <= set(trials["1"])
                    and all(v == trials["1"][k] for k, v in trials["blind"].items()),
                    "Observer changed shared outputs")
        require("COMPARE.SG1" in trials["1"], "Missing final save")
        for run in trials.values():
            for n, data in run.items():
                if re.fullmatch(r"COMPARE\.SG[12]", n):
                    save(data)
                    projections += 1
        counts[engine] += len(trials)
    require(counts == ({"retail": expected*3} if name in RETAIL_ONLY
                       else {"retail": expected*2, "ref": expected*3}), "Route count")
    return counts, projections


def raw_checks(name, files):
    def end(lane, engine="retail"):
        path = (lane if name in RETAIL_ONLY else engine+"/"+lane) + "/1/COMPARE.SG1"
        return save(files[path])
    for engine in ("retail", "ref") if name not in RETAIL_ONLY else ("retail",):
        if name == "Clock":
            for phase, bolts, flares, energy in (
                ("ordinary", 2, 1, (199*UNIT//2, 99*UNIT)),
                ("edge", 40, 2, (0, 98*UNIT)),
                ("resume", 2, 1, (199*UNIT//2, 99*UNIT)),
            ):
                for action, number, expected, charge in (
                    ("laser", 0, bolts, energy[0]), ("flares", 9, flares, energy[1])
                ):
                    s = end(phase+"-"+action, engine)
                    require(sum(t == 5 and w == number for _, t, w in s["objects"]) == expected
                            and s["energy"] == charge and (s["clock"] < 0) == (phase != "ordinary"),
                            "Independent weapon endpoint")
        elif name == "Detonation":
            for lane in ("ordinary", "zero", "white", "last", "handoff"):
                s = end(lane+"-exit", engine)
                require((s["mine"], s["lives"], s["score"], s["entry"], s["shield"], s["energy"])
                        == (2, 1, 10200, 10200, 100*UNIT, 100*UNIT), "Detonation continuation")
        elif name == "Reactor":
            for lane in ("ordinary-hit", "impact-hit", "ordinary-tick", "impact-tick",
                         "second-tick", "reload-carry", "negative-carry"):
                require(end(lane, engine)["score"] == 6800, "One reactor award")
            require(end("impact-hit", engine)["clock"] == -LIMIT, "Impact at boundary")
        elif name == "Slots":
            require(end("full-laser", engine)["energy"] == 199*UNIT//2
                    and end("full-idle", engine)["energy"] == 100*UNIT
                    and end("full-laser", engine)["live"] == 350, "Full slot accounting")
        elif name == "Mixed":
            for lane, live in (("front-idle", 330), ("back-idle", 330),
                               ("hold-idle", 331), ("crowded-idle", 346), ("drain-idle", 330)):
                require(end(lane, engine)["live"] == live, "Mixed occupancy")
        elif name == "Random":
            draws = 0
            initial = set()
            for path, data in files.items():
                if not path.endswith("/1/random.json"):
                    continue
                trace = json.loads(data)
                require(trace["seeds"] == [], "Explicit reseed")
                state = 1
                for v, result, caller, *life in trace["draws"]:
                    state = (1103515245*state + 12345) & 0xffffffff
                    require(v == state and result == (v >> 16) & 32767, "RNG recurrence")
                    if caller == "flare":
                        require(life == [5*UNIT + 4*(result-16384)], "Flare lifetime")
                        initial.add(life[0])
                    draws += 1
                if "resume" in trace["marks"]:
                    require(trace["marks"]["resume"][0] > trace["marks"]["flight"][0]
                            and trace["marks"]["resume"][1] < trace["marks"]["flight"][1],
                            "RNG progress across clock rollback")
            require(draws == 15945, "Random draw coverage")
            print("  RNG recurrence:", draws, "draws; flare lifetimes", len(initial))
        elif name == "Sound":
            audible = 0
            for path, data in files.items():
                if not path.endswith("/1/audio.json"):
                    continue
                meta = json.loads(data)
                pcm = files[path.removesuffix("audio.json")+"sound.s16le"]
                require(meta["rate"] == 44100, "Mixer rate")
                if pcm:
                    require(len(pcm) == 2*(meta["stop"]-meta["first"]), "Sample extent")
                    audible += 1
            require(audible == 10, "Audible route count")


def verify_pins(win):
    pins = json.loads(Path(__file__).with_name("d1_i6_producer_pins.json").read_text())
    require(pins["commit"] == PIN, "Producer pin")
    for path, expected in pins["blobs"].items():
        data = (win/path).read_bytes()
        require(sha1(f"blob {len(data)}\0".encode()+data).hexdigest() == expected,
                "Producer blob mismatch: "+path)
    return len(pins["blobs"])


def check_all(current, prior, win, pig):
    print("Producer source blobs:", verify_pins(win), flush=True)
    total, captures, projections = 0, Counter(), 0
    for name, (routes, predecessor) in LANES.items():
        path = current/f"Descent-Win64-DOS-I6-{name}.zip"
        files = read_archive(path)
        counts, slots = groups(files, name)
        raw_checks(name, files)
        total += len(files)-1
        captures.update(counts)
        projections += slots
        print(name, routes, dict(counts), "members", len(files)-1, "save projections", slots,
              "archive SHA256", digest(path.read_bytes()), flush=True)
        base = current if predecessor.startswith("I6-") else prior
        previous = base/f"Descent-Win64-DOS-{predecessor}.zip"
        diag = win/f"tools/diagnostics/dosbox/i6_{name.lower()}.py"
        cmd = [sys.executable, "-B", str(diag), str(path)]
        subprocess.run(cmd+["--previous", str(previous)], check=True)
        test = win/f"tools/tests/test_i6_{name.lower()}.py"
        subprocess.run([sys.executable, "-B", str(test), "--archive", str(path)], check=True)
        if pig and name in RETAIL_ONLY:
            subprocess.run(cmd+["--pig", str(pig)], check=True)
    print("I6 INDEPENDENT PASS", total, "manifest payloads", dict(captures),
          projections, "DGSS output projections")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--i6", type=Path, required=True)
    parser.add_argument("--prior", type=Path, required=True)
    parser.add_argument("--win64", type=Path, required=True)
    parser.add_argument("--pig", type=Path, help="Optional owner-supplied PC PIG; never exported")
    args = parser.parse_args()
    check_all(args.i6.resolve(), args.prior.resolve(), args.win64.resolve(), args.pig)


if __name__ == "__main__":
    main()
