#!/usr/bin/env python3
"""Read-only, bounded R4 retail evidence checker; no game execution or save admission."""
import argparse
import csv
from hashlib import sha256
from io import BytesIO, StringIO
from pathlib import Path
from struct import pack_into, unpack_from
from zipfile import BadZipFile

from inspect_d1_layout import Cursor, FIXED_END
from verify_d1_retail_bonus_pair import PLAYER, require
from verify_d1_retail_normal_handoff import Q, archive_members
from verify_d1_retail_post_respawn_handoff import position
from verify_d1_retail_respawn import read_state, reactor

# Segment/side identities, not an assumed wall-table index.
FACES = ((30, 4), (201, 5), (208, 4), (209, 5))
FIELDS = ("segment", "score", "lives", "flags", "red_keys_present", "on_board",
          "hostages_present", "wall_30_201_flags", "wall_30_201_state",
          "grate_208_209_flags")
SHOTS = {
    "nopass": "locked blocked stay",
    "red": "loaded pickup",
    "redcopy": "loaded retained",
    "after": "locked opening open long closing a b c rest shut",
    "return": "locked opening open long closing a b c cc d e f g h i j k passing clear",
    "gate": "grate blast clear first rescued",
    "hload": "loaded rescued",
    "hback": "loaded back outside beyond",
}
SAVE_NAMES = {
    "nopass": "seed.SG0 blocked.SG1", "red": "seed.SG0 acquired.SG1",
    "redcopy": "seed.SG0 retained.SG1",
    "after": "seed.SG0 near.SG1 check.SG2 target.SG3 status.SG4 closeup.SG5 rest.SG6",
    "return": "seed.SG0 through.SG1",
    "gate": "seed.SG0 side.SG1 turn.SG2 near.SG3 grate.SG4 blast.SG5 clear.SG6 first.SG7 both.SG8",
    "hload": "seed.SG0 both.SG1",
    "hback": "seed.SG0 reverse.SG1 outside.SG2 beyond.SG3",
}


def digest(data):
    return sha256(data).hexdigest()


def wall_projection(data, segments):
    cur = Cursor(data, FIXED_END)
    cur.counted(350, 264)
    count, start = cur.counted(175, 24)
    walls = {}
    for i in range(count):
        rec = unpack_from("<iiiiBBBbbB", data, start + 24*i)
        if rec[:2] in FACES:
            require(rec[:2] not in walls, "duplicate selected wall face")
            walls[rec[:2]] = (i, rec[2:])
    require(set(walls) == set(FACES), "missing selected wall face")
    count, start = cur.counted(50, 16)
    doors = [unpack_from("<ihhhhi", data, start + 16*i) for i in range(count)]
    cur.counted(100, 54)
    sides = cur.take(36*segments)
    for (seg, side), (index, _) in walls.items():
        require(unpack_from("<h", data, sides + 36*seg + 6*side)[0] == index,
                "selected side-to-wall reference mismatch")
    red, grate = [[walls[x][1] for x in group] for group in (FACES[:2], FACES[2:])]
    require(red[0] == red[1] and grate[0] == grate[1], "selected wall faces disagree")
    return red[0], grate[0], doors, tuple(walls[x][0] for x in FACES)


def decode(data, segments):
    p = read_state(data, 1, 2, segments)
    p["segment"] = position(data, p, segments)[0]
    p["reactor_identity"] = reactor(p, segments)
    p["red"], p["grate"], p["doors"], p["wall_ids"] = wall_projection(data, segments)
    p["keys"] = {slot: rec for slot, rec in p["objects"].items() if rec[1:3] == (7, 5)}
    p["hostage_objects"] = {slot: rec for slot, rec in p["objects"].items() if rec[1] == 3}
    require(all(0 <= rec[3] < segments and not rec[4] & 3
                for rec in (*p["keys"].values(), *p["hostage_objects"].values())),
            "non-live key or hostage object")
    require(p["hostages_level"] == 2 and p["rescued"] == 0 and
            p["passengers"] + len(p["hostage_objects"]) == 2,
            "passenger versus object ledger")
    return p


def check_state(p, *, segment, score, lives, key, passengers, door=(16, 0), grate=(100, 0)):
    require((p["segment"], p["score"], p["lives"], p["flags"], p["passengers"]) ==
            (segment, score, lives, 4*key, passengers), "selected player projection")
    require(len(p["keys"]) == 1-key, "key ownership versus world object")
    # hps, linked wall, type, flags, state, trigger, clip, keys; omit padding.
    require(p["red"] == (0, -1, 2, *door, -1, 1, 4), "red door projection")
    require(p["grate"] == (grate[0]*Q, -1, 1, grate[1], 0, -1, 6, 1),
            "grate projection")
    if door == (18, 2):
        require(len(p["doors"]) == 1, "waiting door missing active entry")
        parts, front, _, back, _, time = p["doors"][0]
        require(parts == 1 and {front, back} == set(p["wall_ids"][:2]) and
                0 <= time < 5*Q, "waiting door entry mismatch")
    else:
        require(not p["doors"], "unexpected active door in selected stable capture")


def inputs(m):
    for proc, shots in SHOTS.items():
        tokens = m[proc+"/inputs.txt"].decode("ascii").split()
        actual = [t[5:] for t in tokens if t.startswith("shot:")]
        wanted = shots.split()
        require([t for t in actual if t in wanted] == wanted, "shot order: "+proc)
        for name in wanted:
            require(m[proc+"/"+name+".png"].startswith(b"\x89PNG\r\n\x1a\n"),
                    "missing PNG evidence: "+proc+"/"+name)
    gate = m["gate/inputs.txt"].decode("ascii").split()
    load = m["hload/inputs.txt"].decode("ascii").split()
    # Independently compare the reported steering after the first checkpoint;
    # neither token timing nor released keys establish an identical tick schedule.
    a = gate[gate.index("get:7:first")+1:gate.index("shot:rescued")]
    b = load[load.index("shot:loaded")+1:load.index("shot:rescued")]
    require(a and a == b, "second hostage steering differs")
    back = m["hback/inputs.txt"].decode("ascii").split()
    require(not any("ctrl" in t or "space" in t for t in back), "reported reverse route fired")
    motion = m["return/inputs.txt"].decode("ascii").split()
    i, j = motion.index("shot:cc"), motion.index("shot:d")
    require(any(t.startswith("ctrl:") for t in motion[i+1:j]) and
            not any("ctrl" in t or "space" in t for t in motion[j:]),
            "reported reversal and subsequent passage input differs")


def rows(m, segments):
    names = {proc+"/"+name for proc, group in SAVE_NAMES.items() for name in group.split()}
    actual = {name for name in m if ".SG" in name}
    report = csv.DictReader(StringIO(m["observations.tsv"].decode("ascii")), delimiter="\t")
    require(report.fieldnames == ["file", *FIELDS, "sha256"], "unexpected report schema")
    seen, states = set(), {}
    for row in report:
        name = row["file"]
        require(name in names and name not in seen, "unexpected or duplicate observation")
        seen.add(name)
        data = m[name]
        require(digest(data) == row["sha256"], "observation digest mismatch")
        require(data[PLAYER:PLAYER+9] == m["nopass/seed.SG0"][PLAYER:PLAYER+9], "pilot mismatch")
        p = decode(data, segments)
        values = (p["segment"], p["score"], p["lives"], p["flags"], len(p["keys"]),
                  p["passengers"], len(p["hostage_objects"]), p["red"][3], p["red"][4],
                  p["grate"][3])
        require(values == tuple(int(row[x]) for x in FIELDS), "observation projection mismatch: "+name)
        states[name] = p
    require(seen == names == actual, "save observation coverage")
    return states


def anchor(m, prior, supplement):
    for target, source in (
            ("redcopy/seed.SG0", "red/acquired.SG1"),
            ("return/seed.SG0", "after/rest.SG6"),
            ("hload/seed.SG0", "gate/first.SG7"),
            ("hback/seed.SG0", "gate/first.SG7")):
        require(m[target] == m[source], "internal exact seed mismatch: "+target)
    require(m["nopass/seed.SG0"] == prior["C.SG1"] == supplement["R2b/A/C.SG1"],
            "R2b common seed mismatch")
    require(m["gate/seed.SG0"] == supplement["R2b/A/L1.SG2"], "R2b intermediate seed mismatch")


def semantic(s):
    # Independent endpoint expectations from the capture sequence and source.
    expected = {
        "nopass/seed.SG0": (0, 200, 2, 0, 0), "nopass/blocked.SG1": (30, 200, 2, 0, 0),
        "red/seed.SG0": (188, 1300, 2, 0, 0), "red/acquired.SG1": (193, 1300, 2, 1, 0),
        "redcopy/seed.SG0": (193, 1300, 2, 1, 0), "redcopy/retained.SG1": (193, 1300, 2, 1, 0),
        "after/seed.SG0": (0, 1300, 1, 1, 0), "after/near.SG1": (216, 1500, 1, 1, 0),
        "after/check.SG2": (4, 1500, 1, 1, 0), "after/target.SG3": (4, 1500, 1, 1, 0),
        "after/status.SG4": (4, 1800, 1, 1, 0), "after/closeup.SG5": (29, 1800, 1, 1, 0),
        "after/rest.SG6": (29, 1800, 1, 1, 0), "return/seed.SG0": (29, 1800, 1, 1, 0),
        "return/through.SG1": (39, 1800, 1, 1, 0),
        "gate/seed.SG0": (17, 200, 2, 0, 0), "gate/side.SG1": (22, 200, 2, 0, 0),
        "gate/turn.SG2": (22, 400, 2, 0, 0), "gate/near.SG3": (78, 400, 2, 0, 0),
        "gate/grate.SG4": (112, 400, 2, 0, 0), "gate/blast.SG5": (112, 400, 2, 0, 0),
        "gate/clear.SG6": (111, 400, 2, 0, 0), "gate/first.SG7": (213, 1400, 2, 0, 1),
        "gate/both.SG8": (215, 2400, 2, 0, 2), "hload/seed.SG0": (213, 1400, 2, 0, 1),
        "hload/both.SG1": (215, 2400, 2, 0, 2), "hback/seed.SG0": (213, 1400, 2, 0, 1),
        "hback/reverse.SG1": (208, 1400, 2, 0, 1), "hback/outside.SG2": (111, 1400, 2, 0, 1),
        "hback/beyond.SG3": (112, 1400, 2, 0, 1),
    }
    require(set(s) == set(expected), "semantic endpoint coverage")
    base = s["nopass/seed.SG0"]
    first = s["gate/first.SG7"]
    for name, p in s.items():
        seg, score, lives, key, passengers = expected[name]
        destroyed = name.startswith(("hload/", "hback/")) or name in (
            "gate/clear.SG6", "gate/first.SG7", "gate/both.SG8")
        grate = (10, 1) if destroyed else (60, 0) if name == "gate/blast.SG5" else (100, 0)
        door = (18, 2) if name == "return/through.SG1" else (16, 0)
        check_state(p, segment=seg, score=score, lives=lives, key=key,
                    passengers=passengers, door=door, grate=grate)
        require(p["wall_ids"] == base["wall_ids"] and
                p["reactor_identity"] == base["reactor_identity"], "selected identity changed")
        require(p["keys"] == ({} if key else base["keys"]), "key identity changed")
        hostages = base["hostage_objects"] if passengers == 0 else (
            first["hostage_objects"] if passengers == 1 else {})
        require(p["hostage_objects"] == hostages, "hostage identity changed")
    require(len(first["hostage_objects"]) == 1 and
            next(iter(first["hostage_objects"].values()))[3] == 215 and
            first["hostage_objects"].items() <= base["hostage_objects"].items(),
            "remaining hostage not the original second object")
    print("PASS 30 endpoints; paired wall HPS 100/60/10 with blasted bit 0/0/1;"
          " active waiting door; key and two hostage identities; 400/1400/2400"
          " score before settlement")


def contact_sheet(m, path):
    # Optional local-only aid for separate visual inspection, not a pixel oracle.
    from PIL import Image, ImageDraw
    files = [proc+"/"+name+".png" for proc, shots in SHOTS.items() for name in shots.split()]
    cols, width, height = 4, 320, 220
    result = Image.new("RGB", (cols*width, ((len(files)+cols-1)//cols)*height), "white")
    draw = ImageDraw.Draw(result)
    for i, name in enumerate(files):
        with Image.open(BytesIO(m[name])) as img:
            img.thumbnail((width, height-22))
            x, y = (i%cols)*width, (i//cols)*height
            result.paste(img.convert("RGB"), (x, y+20))
            draw.text((x+4, y+3), name, fill="black")
    result.save(path)


def negative_controls(m, s, prior, supplement, segments):
    def reject(fn, expected):
        try:
            fn()
        except ValueError as exc:
            require(expected in str(exc), "wrong negative rejection: "+str(exc))
        else:
            raise AssertionError("accepted negative: "+expected)
    target = "gate/clear.SG6"
    altered = bytearray(m[target])
    cur = Cursor(altered, FIXED_END)
    cur.counted(350, 264)
    _, start = cur.counted(175, 24)
    altered[start + 24*s[target]["wall_ids"][2]+17] = 0
    reject(lambda: decode(bytes(altered), segments), "wall faces disagree")
    altered = bytearray(m["return/through.SG1"])
    cur = Cursor(altered, FIXED_END)
    cur.counted(350, 264)
    cur.counted(175, 24)
    _, start = cur.counted(50, 16)
    pack_into("<h", altered, start+4, 0)
    reject(lambda: semantic(dict(s, **{"return/through.SG1": decode(bytes(altered), segments)})),
           "waiting door entry mismatch")
    for field, value, message in (
        ("grate", (0, -1, 1, 1, 0, -1, 6, 1), "grate projection"),
        ("passengers", 1, "selected player projection"),
        ("keys", {}, "key ownership versus world object")):
        reject(lambda: semantic(dict(s, **{target: dict(s[target], **{field: value})})), message)
    reject(lambda: anchor(dict(m, **{"hload/seed.SG0": m["gate/clear.SG6"]}), prior, supplement),
           "internal exact seed mismatch")
    reject(lambda: rows(dict(m, **{target: bytes(altered)}), segments), "observation digest mismatch")
    log = m["hback/inputs.txt"].replace(b"shot:back", b"ctrl:1:1 shot:back")
    reject(lambda: inputs(dict(m, **{"hback/inputs.txt": log})), "reverse route fired")
    print("PASS eight negative in-memory controls")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", required=True, type=Path)
    parser.add_argument("--r2b", required=True, type=Path)
    parser.add_argument("--supplement", required=True, type=Path)
    parser.add_argument("--segments", required=True, type=int, choices=[285])
    parser.add_argument("--negative-controls", action="store_true")
    parser.add_argument("--private-contact-sheet", type=Path)
    args = parser.parse_args()
    try:
        m = archive_members(args.archive, max_members=400)
        prior = archive_members(args.r2b)
        supplement = archive_members(args.supplement, max_members=400)
        catalog = csv.DictReader(StringIO(supplement["Bisherige-Archive.tsv"].decode("ascii")),
                                 delimiter="\t")
        records = {r["archive"]: (int(r["entries"]), r["sha256"]) for r in catalog}
        for path, members in ((args.archive, m), (args.r2b, prior)):
            require(records[path.name] == (len(members), digest(path.read_bytes())),
                    "supplement catalog linkage mismatch")
        print("PASS private archive manifest entries", len(m), len(prior), len(supplement))
        anchor(m, prior, supplement)
        inputs(m)
        s = rows(m, args.segments)
        semantic(s)
        if args.negative_controls:
            negative_controls(m, s, prior, supplement, args.segments)
        if args.private_contact_sheet:
            contact_sheet(m, args.private_contact_sheet)
        print("PASS exact seeds and reported input order; screenshots require independent review."
              " No exact-tick, provenance, resource-complete or save-admission claim.")
    except (ValueError, KeyError, OSError, BadZipFile) as exc:
        parser.exit(1, "FAIL: "+str(exc)+"\n")


if __name__ == "__main__":
    main()
