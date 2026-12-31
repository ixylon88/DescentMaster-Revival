#!/usr/bin/env python3
"""Read-only R3 review of two actual retail menu/profile experiment formats.

No archive extraction, game execution, provenance attestation, complete save
validation or claim about unobserved writes. Scope: the two captured stock
Hotshot trials, fresh disposable pilot/scoreboard and six numbered slots.
"""
import argparse
import csv
import re
from hashlib import file_digest, sha256
from io import StringIO
from pathlib import Path
from struct import pack_into, unpack_from
from zipfile import BadZipFile

from verify_d1_retail_bonus_pair import PLAYER, require
from verify_d1_retail_normal_handoff import Q, archive_members, member, level_time, total_time
from verify_d1_retail_respawn import read_state, reactor
from verify_d1_retail_post_respawn_handoff import position

P1 = ("boot pilot alias confirm profile list cancel skill newflight savechoice "
      "cancelsave saveedit editcancel saved abort abortno restore cancelgame "
      "confirmrestore restoreno resume abortyes select repeat mine2list mine2 "
      "probe mine2save fight lost respawn last gameover scoremsg highscore menu "
      "unlock secondskill secondnew secondslot secondfile finalmenu quit end").split()
P2 = "boot menu scores retained unlock slots restored verify control finished".split()
STEPS = [(proc, step) for proc, seq in (("p1", P1), ("p2", P2)) for step in seq]
CFG = "DESCENT.CFG"
HI = "DESCENT.HI"
PNG = b"\x89PNG\r\n\x1a\n"


def digest(data):
    return sha256(data).hexdigest()


def file_names(stem):
    require(re.fullmatch(r"[A-Z0-9_]{1,8}", stem), "bounded neutral DOS filename stem")
    return [stem+".PLR", HI, CFG] + [stem+".SG"+str(i) for i in range(10)]


def rows_for(items, compact):
    if compact:
        rows = []
        for proc in ("p1", "p2"):
            for line in items["R3/"+proc+"/files.tsv"].decode("ascii").splitlines():
                step, name, size, hash_value = line.split("\t")
                if size == "-":
                    payload = "absent"
                elif name == CFG:
                    payload = "digest-only"
                else:
                    payload = "R3/files/"+hash_value+"/"+name
                rows.append((proc, step, name, size, hash_value, payload))
        return rows
    reader = csv.reader(StringIO(items["observations.tsv"].decode("ascii")), delimiter="\t")
    require(next(reader, []) == ["process", "step", "file", "bytes", "sha256", "payload"],
            "invalid observation header")
    return [tuple(row) for row in reader]


def decode_timeline(items, rows, stem, compact=False):
    names = file_names(stem)
    expected = [(proc, step, name) for proc, step in STEPS for name in names]
    require([tuple(row[:3]) for row in rows] == expected, "observation grid/order differs")
    captures = {}
    used = set()
    for proc, step, name, size, hash_value, payload in rows:
        state = captures.setdefault((proc, step), {})
        if size == "-":
            require(hash_value == "-" and payload == "absent", "inconsistent absence")
            state[name] = None
            continue
        require(size.isdecimal() and re.fullmatch(r"[0-9a-f]{64}", hash_value),
                "invalid size or digest")
        if name == CFG:
            require(payload == "digest-only", "configuration evidence is digest-only")
            state[name] = (int(size), hash_value)
            continue
        root = "R3/files/" if compact else "files/"
        require(payload.startswith(root) and payload.rsplit("/", 1)[-1] == name
                and payload in items, "wrong or missing payload")
        data = items[payload]
        require(len(data) == int(size) and digest(data) == hash_value, "observation payload mismatch")
        used.add(payload)
        state[name] = data
    root = "R3/files/" if compact else "files/"
    require(used == {name for name in items if name.startswith(root)},
            "unreferenced or missing payload inventory")
    for proc, seq in (("p1", P1), ("p2", P2)):
        key = ("R3/" if compact else "")+proc+"/inputs.txt"
        labels = [line.split()[0] for line in items[key].decode("utf-8").splitlines() if line.strip()]
        require(labels == seq[1:], "input/observation step order differs")
    return captures


def check_profile(initial, skill, unlocked):
    for data, difficulty, highest in ((initial, 1, 1), (skill, 2, 1), (unlocked, 2, 2)):
        require(len(data) == 522 and unpack_from("<4sHHiii", data) ==
                (b"RLPD", 7, 16, 1, difficulty, 1), "unexpected stock v7 pilot header")
        require(data[20] == 0 and data[29] == highest, "stock highest-level entry differs")
    require(initial[:12]+b"\x02"+initial[13:] == skill, "difficulty change touched other bytes")
    require(skill[:29]+b"\x02"+skill[30:] == unlocked, "unlock touched other bytes")


def check_score(data, stem, observed_score, observed_seconds):
    require(len(data) == 294 and data[:4] == b"DHS\x01", "not the bounded DHS v1 table")
    require(data[4:54].split(b"\0", 1)[0].lower() == b"r3", "first-place message differs")
    rows = [unpack_from("<9sibbbhhi", data, 54+i*24) for i in range(10)]
    name, score, first, last, difficulty, kills, rescue, seconds = rows[0]
    require(name.split(b"\0", 1)[0].upper() == stem.encode(), "highscore pilot differs")
    require((score, first, last, difficulty, seconds) == (observed_score, 1, 2, 2, observed_seconds),
            "highscore row differs from independent screen")
    require(0 <= kills <= 100 and rescue == 0, "unexpected terminal percentage in this trial")
    require([row[1] for row in rows[1:]] == list(range(10000, 1000, -1000))
            and score > rows[1][1], "default table insertion differs")
    require(sum(row[0].split(b"\0", 1)[0].upper() == stem.encode() for row in rows) == 1,
            "duplicate pilot ranking")
    return score, kills, rescue, seconds


def check_timeline(captures, stem):
    profile, _, _, *slots = file_names(stem)
    old = captures["p1", "boot"]
    require(old[slots[0]] is not None and old[slots[1]] is not None, "missing two seeds")
    expected = {name: None for name in file_names(stem) if name != CFG}
    expected.update({name: old[name] for name in slots[:2]})
    events = {
        ("p1", "profile"): profile, ("p1", "newflight"): profile,
        ("p1", "saved"): slots[2], ("p1", "mine2"): profile,
        ("p1", "mine2save"): slots[3], ("p1", "highscore"): HI,
        ("p1", "secondfile"): slots[4], ("p2", "control"): slots[5],
    }
    for key in STEPS:
        current = captures[key]
        if key in events:
            name = events[key]
            require(current[name] is not None and current[name] != expected[name],
                    "missing expected file transition: "+"/".join(key))
            expected[name] = current[name]
        for name, value in expected.items():
            require(current[name] == value, "unexpected file transition: "+"/".join(key)+"/"+name)
    require(captures["p1", "end"] == captures["p2", "boot"], "fresh process seed differs")
    # Configuration is reported by size/digest only; it is a separate owner.
    previous = None
    changed = []
    for key in STEPS:
        value = captures[key][CFG]
        require(value is not None, "configuration digest missing")
        if previous is not None and value != previous:
            changed.append(key)
        previous = value
    require(changed == [("p1", "profile"), ("p2", "scores")],
            "reported configuration transition differs")
    return [expected[name] for name in slots[:6]]


def save_state(data, level, segments):
    state = read_state(data, level, 2, segments)
    reactor(state, segments)
    position(data, state, segments)
    return state


def fresh(state, level, counts):
    require((state["entry"], state["score"], state["lives"], state["starting_level"]) ==
            (0, 0, 3, level), "new campaign score/lives/start differs")
    require(all(state[k] == 0 for k in ("level_kills", "total_kills", "rescued", "passengers",
                                        "hours_level", "hours_total")), "stale campaign counter")
    require((state["level_robots"], state["total_robots"], state["hostages_level"], state["hostages"]) ==
            (counts[0], counts[0], counts[1], counts[1]), "new campaign denominator differs")
    require(state["time_level"] == state["time_total"], "new campaign clock not local")
    require((state["energy"], state["shields"], state["flags"], state["laser"],
             state["weapon_flags"], state["ammo"], state["selected"]) ==
            (100*Q, 100*Q, 0, 0, (1, 1), (0,)*5+(5,)+(0,)*4, (0, 0)),
            "new campaign inventory differs")


def restored(before_data, after_data, before, after, segments):
    ignored = {"objects", "time_level", "time_total", "hours_level", "hours_total", "game_time"}
    require(all(before[field] == after[field] for field in before.keys()-ignored),
            "restored player/ledger projection differs")
    require(reactor(before, segments) == reactor(after, segments), "restored reactor differs")
    # Capture occurs after resumed ticks, not at publication of the restore.
    a, b = position(before_data, before, segments), position(after_data, after, segments)
    require(a[0] == b[0], "restored segment differs")
    dt = total_time(after)-total_time(before)
    require(dt >= 0 and dt == level_time(after)-level_time(before), "restored clock projection differs")
    return dt, tuple(y-x for x,y in zip(a[1:], b[1:]))


def check_saves(saves, seeds, stem, segments=(285, 403), counts=((39, 2), (64, 2))):
    require(saves[:2] == seeds, "R2b seed bytes differ")
    levels = (1, 2, 1, 2, 2, 1)
    states = []
    for data, level in zip(saves, levels):
        require(data[PLAYER:PLAYER+9].split(b"\0", 1)[0].upper() == stem.encode(),
                "save pilot differs")
        states.append(save_state(data, level, segments[level-1]))
    for slot in (2, 4):
        level = levels[slot]
        fresh(states[slot], level, counts[level-1])
    return (restored(saves[1], saves[3], states[1], states[3], segments[1]),
            restored(saves[2], saves[5], states[2], states[5], segments[0]),
            states[4]["game_time"], states[4]["time_total"])


def verify_case(items, compact, seeds, stem, observed_score, observed_seconds):
    captures = decode_timeline(items, rows_for(items, compact), stem, compact)
    saves = check_timeline(captures, stem)
    profile = stem+".PLR"
    check_profile(*(captures["p1", key][profile] for key in ("profile", "newflight", "mine2")))
    score = check_score(captures["p1", "highscore"][HI], stem, observed_score, observed_seconds)
    values = check_saves(saves, seeds, stem)
    for name in ("p1/list", "p1/cancelsave", "p1/editcancel", "p1/abortno", "p1/restoreno",
                 "p1/abortyes", "p1/mine2list", "p1/mine2", "p1/gameover", "p1/scoremsg",
                 "p1/highscore", "p1/unlock", "p1/secondnew", "p2/retained", "p2/unlock",
                 "p2/restored", "p2/control"):
        require(items[("R3/" if compact else "")+name+".png"].startswith(PNG),
                "missing PNG evidence header")
    print("PASS", "repeat" if compact else "primary", len(captures), "steps",
          len(captures)*len(file_names(stem)), "file observations",
          "highscore/kill%/hostage%/seconds", score,
          "restore time/position deltas raw (mine2, mine1)", values[:2],
          "new campaign absolute/local clock", values[2:])
    return captures, saves


def self_test():
    stem = "TEST"
    names = file_names(stem)
    profile, _, _, *slots = names
    p = bytearray(522)
    pack_into("<4sHHiii", p, 0, b"RLPD", 7, 16, 1, 1, 1)
    p[29] = 1
    initial = bytes(p)
    p[12] = 2
    skill = bytes(p)
    p[29] = 2
    unlocked = bytes(p)
    h = bytearray(294)
    h[:6] = b"DHS\x01r3"
    pack_into("<9sibbbhhi", h, 54, b"test", 12000, 1, 2, 2, 7, 0, 100)
    for rank in range(1, 10):
        pack_into("<i", h, 54+rank*24+9, 11000-rank*1000)
    h = bytes(h)
    check_profile(initial, skill, unlocked)
    check_score(h, stem, 12000, 100)
    # Invented snapshots with the exact logical step contract, no real game data.
    base = {name: None for name in names}
    base.update({CFG: (1, "a"), slots[0]: b"a", slots[1]: b"b"})
    changes = {("p1", "profile"): {profile: initial, CFG: (2, "b")},
               ("p1", "newflight"): {profile: skill},
               ("p1", "mine2"): {profile: unlocked},
               ("p1", "saved"): {slots[2]: b"c"},
               ("p1", "mine2save"): {slots[3]: b"d"},
               ("p1", "highscore"): {HI: h},
               ("p1", "secondfile"): {slots[4]: b"e"},
               ("p2", "scores"): {CFG: (2, "c")},
               ("p2", "control"): {slots[5]: b"f"}}
    caps = {}
    for key in STEPS:
        base.update(changes.get(key, {}))
        caps[key] = dict(base)
    require(check_timeline(caps, stem) == [bytes((97+i,)) for i in range(6)], "synthetic timeline")
    tests = [
        lambda: check_profile(initial, skill, unlocked[:-1]),
        lambda: check_profile(initial, skill, skill),
        lambda: check_profile(initial, skill, unlocked[:30]+b"x"+unlocked[31:]),
        lambda: check_score(h, stem, 12001, 100),
        lambda: check_score(h, stem, 12000, 101),
        lambda: check_score(h[:-1], stem, 12000, 100),
    ]
    for key, name, value in ((("p1", "editcancel"), slots[2], b"early"),
                             (("p1", "restoreno"), slots[0], b"wrong"),
                             (("p1", "scoremsg"), HI, h),
                             (("p1", "secondnew"), profile, skill),
                             (("p2", "boot"), HI, None),
                             (("p2", "finished"), slots[4], None)):
        altered = dict(caps)
        altered[key] = dict(caps[key], **{name: value})
        tests.append(lambda altered=altered: check_timeline(altered, stem))
    for test in tests:
        try:
            test()
        except ValueError:
            pass
        else:
            raise AssertionError("accepted negative timeline/profile/score")
    print("PASS artificial profile, highscore and timeline; 12 negative controls")


def private_negatives(items, compact, seeds, stem, saves):
    # Mutate in memory only. Do not copy, edit or repackage private evidence.
    rows = rows_for(items, compact)
    mutations = [rows[:-1], rows[:1]+rows[:1]+rows[2:]]
    row = list(rows[3])
    row[4] = "0"*64
    mutations.append(rows[:3]+[tuple(row)]+rows[4:])
    for altered in mutations:
        try:
            decode_timeline(items, altered, stem, compact)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted bad observation grid/payload")
    for index, offset in ((0, PLAYER+72), (3, PLAYER+72), (4, PLAYER+40), (5, PLAYER+72)):
        altered = list(saves)
        data = bytearray(altered[index])
        data[offset] ^= 1
        altered[index] = bytes(data)
        try:
            check_saves(altered, seeds, stem)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted bad seed/campaign/restore")
    print("PASS 7 in-memory private negative controls")


def inventory_link(items, archive, count):
    with archive.open("rb") as stream:
        actual = file_digest(stream, "sha256").hexdigest()
    rows = csv.reader(StringIO(items["Bisherige-Archive.tsv"].decode("utf-8")), delimiter="\t")
    require(next(rows, []) == ["archive", "entries", "sha256"], "invalid supplement inventory")
    matches = [row for row in rows if len(row) == 3 and row[2] == actual]
    require(len(matches) == 1 and int(matches[0][1]) == count, "supplement inventory link differs")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--supplement", type=Path)
    parser.add_argument("--r2b", type=Path)
    parser.add_argument("--pilot-stem")
    parser.add_argument("--scores", type=int, nargs=2)
    parser.add_argument("--seconds", type=int, nargs=2)
    args = parser.parse_args()
    try:
        if args.self_test:
            self_test()
        if args.archive is not None:
            require(all(x is not None for x in (args.supplement, args.r2b, args.pilot_stem,
                                                args.scores, args.seconds)), "missing private evidence/oracles")
            prior = archive_members(args.r2b)
            seeds = [member(prior, r"C\.SG[0-9]"), member(prior, r"A/N\.SG[0-9]")]
            print("PASS", len(prior), "R2b seed archive manifest members")
            primary = archive_members(args.archive, max_members=400)
            supplement = archive_members(args.supplement, max_members=400)
            inventory_link(supplement, args.r2b, len(prior))
            inventory_link(supplement, args.archive, len(primary))
            require(all(primary[proc+"/inputs.txt"] == supplement["R3/"+proc+"/inputs.txt"]
                        for proc in ("p1", "p2")), "repeat input records differ")
            print("PASS supplement inventory links to primary and R2b; both input logs byte-identical")
            for items, compact, score, seconds in zip((primary, supplement), (False, True),
                                                      args.scores, args.seconds):
                print("PASS", len(items), "archive member digests",
                      "(only R3 subsection interpreted)" if compact else "")
                captures, saves = verify_case(items, compact, seeds, args.pilot_stem, score, seconds)
                private_negatives(items, compact, seeds, args.pilot_stem, saves)
        else:
            require(args.self_test, "archive or self-test required")
    except (ValueError, KeyError, OSError, BadZipFile) as exc:
        parser.exit(1, "INCOMPARABLE: "+str(exc)+"\n")


if __name__ == "__main__":
    main()
