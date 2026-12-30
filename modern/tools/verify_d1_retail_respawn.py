#!/usr/bin/env python3
"""Read-only, bounded DGSS v7 ordinary-death anchor comparison.

Checks quiet single-player trial projections, not game execution, provenance,
full save validity, identity lifetime proofs, or permission to edit saves.
"""
import argparse
from hashlib import sha256
from pathlib import Path
from struct import pack_into, unpack_from
from tempfile import TemporaryDirectory
from zipfile import BadZipFile, ZipFile

from inspect_d1_layout import Cursor, FIXED_END, AI_BYTES, MAP_BYTES, FOOTER_BYTES, MAX_FILE_BYTES, probe
from verify_d1_retail_bonus_pair import PLAYER, PLAYER_BYTES, require
from verify_d1_retail_normal_handoff import (
    Q, HOUR, prefix, total_time, level_time, archive_members, member,
)

RESET_FLAGS = 1 | 1024 | 2048 | 4096
KEY_FLAGS = 2 | 4 | 8
LEDGER = ("entry", "score", "starting_level", "level_kills", "total_kills",
          "level_robots", "total_robots", "hostages_level", "hostages", "rescued")
WITNESS_TYPES = (2, 3, 7)  # robot, hostage, powerup
REACTOR = 9


def read_state(data, level, difficulty, segments):
    require(probe(data, segments) == [segments], "not exact specified in-level layout")
    p = prefix(data, level, difficulty)
    p["selected"] = tuple(data[PLAYER + PLAYER_BYTES:PLAYER + PLAYER_BYTES + 2])
    cur = Cursor(data, FIXED_END)
    count, start = cur.counted(350, 264)
    objects = {}
    for slot in range(count):
        rec = start + slot * 264
        typ = data[rec + 4]
        if typ == 255:
            continue
        signature = unpack_from("<i", data, rec)[0]
        seg = unpack_from("<h", data, rec + 14)[0]
        objects[slot] = (signature, typ, data[rec + 5], seg, data[rec + 13])
    cur.counted(175, 24)
    cur.counted(50, 16)
    cur.counted(100, 54)
    cur.take(36 * segments)
    p["reactor_destroyed"] = unpack_from("<i", data, cur.take(4))[0]
    p["objects"] = objects
    return p


def reactor(p, segments):
    require(p["reactor_destroyed"] == 0, "reactor not intact at anchor")
    candidates = [(slot, rec) for slot, rec in p["objects"].items() if rec[1] == REACTOR]
    require(len(candidates) == 1, "requires one reactor object")
    slot, rec = candidates[0]
    require(0 <= rec[3] < segments and not rec[4] & 3, "reactor object not live")
    return slot, rec[:4]


def witness(p, slot, segments):
    rec = p["objects"].get(slot)
    require(rec is not None and rec[1] in WITNESS_TYPES and
            0 <= rec[3] < segments and not rec[4] & 3,
            "missing or ineligible retained object witness")
    # Moving robots need not remain in the same segment.
    return rec[:3]


def compare(common, after, difficulty, segments, slots):
    require(common["lives"] >= 2, "last-life trial excluded")
    require(reactor(common, segments) == reactor(after, segments),
            "reactor snapshot identity or segment changed")
    for slot in slots:
        require(witness(common, slot, segments) == witness(after, slot, segments),
                "retained object snapshot identity changed")
    for field in LEDGER:
        require(after[field] == common[field], "quiet-case ledger changed: " + field)
    require(after["lives"] == common["lives"] - 1, "not exactly one life debit")
    for field in ("energy", "shields"):
        require(after[field] == 100 * Q, "new ship " + field + " differs")
    require(after["laser"] == 0 and after["weapon_flags"] == (1, 1) and
            after["selected"] == (0, 0), "new ship weapon selection/ownership differs")
    require(after["ammo"] == (0,) * 5 + (7 - difficulty,) + (0,) * 4,
            "new ship ammunition differs")
    require(after["flags"] == common["flags"] & ~RESET_FLAGS,
            "cleared ship flags or retained flags differ")
    require(after["passengers"] == after["cloak"] == after["invulnerable"] == 0 and
            after["killer"] == -1, "new ship passengers/timers/killer differ")
    dt = total_time(after) - total_time(common)
    require(dt > 0 and dt == level_time(after) - level_time(common),
            "same-mine clock projection differs")
    return {"elapsed_raw": dt, "lives": after["lives"],
            "key_retention_observable": bool(common["flags"] & KEY_FLAGS),
            "equipment_reset_observable": bool(common["laser"] or
                common["weapon_flags"] != (1, 1) or common["selected"] != (0, 0) or
                common["ammo"] != after["ammo"] or common["flags"] & RESET_FLAGS),
            "passenger_loss_observable": bool(common["passengers"]),
            "ledger_retention_observable": bool(common["score"] or common["total_kills"]),
            "retained_optional_object_count": len(slots)}


def verify(common_data, captures, level, difficulty, segments, slots):
    require(1 <= level <= 26 and 0 <= difficulty <= 4, "ordinary non-final mine domain")
    require(len(set(slots)) == len(slots), "duplicate witness slot")
    common = read_state(common_data, level, difficulty, segments)
    for label, data in captures:
        require(data[PLAYER:PLAYER+9] == common_data[PLAYER:PLAYER+9], "pilot mismatch")
        result = compare(common, read_state(data, level, difficulty, segments),
                         difficulty, segments, slots)
        print(label, "PASS quiet respawn projections", result)
    print("Capture conditions require independent observation; no lifetime, exact-tick or full save claim.")


def read_file(path):
    with path.open("rb") as f:
        return f.read(MAX_FILE_BYTES + 1)


def archive_inputs(path):
    members = archive_members(path)
    common = member(members, r"C\.SG[0-9]")
    report = member(members, r"README\.txt").decode("utf-8")
    require(sha256(common).hexdigest() in report, "common hash missing from report")
    captures = []
    for label in ("A", "B"):
        for screen in ("death", "respawn"):
            image = member(members, label + "/" + screen + r"\.png")
            require(image.startswith(b"\x89PNG\r\n\x1a\n"), "not a PNG evidence member")
        captures.append((label, member(members, label + r"/R\.SG[0-9]")))
    print("PASS", len(members), "archive member digests; screenshots need independent review")
    return common, captures


def calibrate_handoff(path, level, difficulty):
    """Prior #353 controls only: locate known destroyed/intact anchors.

    Candidate segment counts inferred here are calibration aids, not an
    independent resource count for a future respawn trial.
    """
    members = archive_members(path)
    for pattern, expected, mine in (
        (r"C\.SG[0-9]", 1, level),
        (r"A/X\.SG[0-9]", 1, level),
        (r"B/X\.SG[0-9]", 1, level),
        (r"A/N\.SG[0-9]", 0, level+1),
        (r"B/N\.SG[0-9]", 0, level+1),
    ):
        data = member(members, pattern)
        candidates = probe(data)
        require(len(candidates) == 1 and candidates[0] is not None, "ambiguous calibration layout")
        segments = candidates[0]
        state = read_state(data, mine, difficulty, segments)
        require(state["reactor_destroyed"] == expected, "calibration reactor flag differs")
        if expected == 0:
            reactor(state, segments)
        print(pattern, "mine", mine, "candidate segments", segments, "destroyed", expected)
    print("PASS five prior handoff anchors; not a respawn experiment")


def fixture(respawn=False):
    """Artificial layout bytes only; not a playable or admitted save."""
    h = bytearray(FIXED_END)
    h[:8] = b"DGSS\x07\0\0\0"
    pack_into("<i", h, 5041, 2)
    h[PLAYER+41] = 2
    h[PLAYER+43] = 1
    h[PLAYER+40] = 2 if respawn else 3
    h[PLAYER+42] = 0 if respawn else 1
    h[PLAYER+46:PLAYER+48] = bytes((1, 1) if respawn else (3, 1))
    pack_into("<Iii", h, PLAYER+28, 2 if respawn else 1026, 100*Q, 100*Q)
    pack_into("<h", h, PLAYER+44, -1)
    pack_into("<10H", h, PLAYER+48, *((0,)*5+(5 if respawn else 3,)+(0,)*4))
    pack_into("<iiii", h, PLAYER+68, 100, 200, (12 if respawn else 8)*Q,
              (32 if respawn else 28)*Q)
    pack_into("<hhhhHH", h, PLAYER+96, 2, 3, 6, 12, 1, 4)
    h[PLAYER+108:PLAYER+110] = bytes((0 if respawn else 1, 2))
    pack_into("<i", h, PLAYER+PLAYER_BYTES+2, 2)
    records = bytearray(3*264)
    for slot, typ in enumerate((4, REACTOR, 3)):
        pack_into("<iBB", records, slot*264, slot+10, typ, 0)
    body = (b"\x03\0\0\0" + records + bytes(12 + 36*3) +
            bytes(8 + 4 + 42 + 4 + 20 + AI_BYTES + MAP_BYTES + FOOTER_BYTES))
    return bytes(h + body)


def self_test():
    c, r = fixture(), fixture(True)
    p = read_state(c, 2, 2, 3)
    result = compare(p, read_state(r, 2, 2, 3), 2, 3, [2])
    require(result["elapsed_raw"] == 4*Q and all(result[k] for k in (
        "key_retention_observable", "equipment_reset_observable",
        "passenger_loss_observable", "ledger_retention_observable")), "positive fixture")
    cases = (
        (PLAYER+40, b"\x03", "life debit"),
        (PLAYER+32, b"\0\0\0\0", "energy"),
        (PLAYER+36, b"\0\0\0\0", "shields"),
        (PLAYER+42, b"\x01", "weapon selection"),
        (PLAYER+46, b"\x03", "weapon selection"),
        (PLAYER+PLAYER_BYTES, b"\x01", "weapon selection"),
        (PLAYER+58, b"\x04", "ammunition"),
        (PLAYER+28, b"\x00", "flags"),
        (PLAYER+29, b"\x04", "flags"),
        (PLAYER+108, b"\x01", "passengers"),
        (PLAYER+84, b"\x01", "timers"),
        (PLAYER+44, b"\x00", "killer"),
        (PLAYER+72, b"\xc9", "ledger changed"),
        (PLAYER+98, b"\x04", "ledger changed"),
        (PLAYER+114, b"\x01", "clock projection"),
        (FIXED_END+4+3*264+12+36*3, b"\x01", "reactor not intact"),
        (FIXED_END+4+264, b"\x0f", "reactor snapshot"),
        (FIXED_END+4+2*264, b"\x0f", "object snapshot"),
        (FIXED_END+4+2*264+4, b"\xff", "object witness"),
        (5041, b"\x03", "expected mine"),
        (PLAYER+PLAYER_BYTES+2, b"\x03", "difficulty"),
        (5028, b"\x01", "layout"),
    )
    for offset, replacement, expected in cases:
        altered = r[:offset]+replacement+r[offset+len(replacement):]
        try:
            compare(p, read_state(altered, 2, 2, 3), 2, 3, [2])
        except ValueError as exc:
            require(expected in str(exc), "unexpected negative result: " + str(exc))
        else:
            raise AssertionError("accepted negative: " + expected)
    for data, count in ((r[:-1], 3), (r, 2)):
        try:
            read_state(data, 2, 2, count)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted invalid layout")
    try:
        compare(dict(p, lives=1), read_state(r, 2, 2, 3), 2, 3, [2])
    except ValueError as exc:
        require("last-life" in str(exc), "wrong last-life result")
    else:
        raise AssertionError("last life accepted")
    # Hour carry does not alter the difference of the two absolute clocks.
    q = dict(p, time_level=HOUR-Q, time_total=HOUR-Q, hours_total=1)
    after = dict(read_state(r, 2, 2, 3), time_level=Q, time_total=Q,
                 hours_level=1, hours_total=2)
    require(compare(q, after, 2, 3, [2])["elapsed_raw"] == 2*Q, "hour carry")
    # Synthetic archive with header-only PNG markers: tests the input contract,
    # never represents screenshots or actual game execution.
    with TemporaryDirectory() as tmp:
        path = Path(tmp) / "trial.zip"
        records = {"C.SG0": c, "A/R.SG0": r, "B/R.SG0": r,
                   "README.txt": sha256(c).hexdigest().encode()}
        for label in ("A", "B"):
            for name in ("death", "respawn"):
                records[label+"/"+name+".png"] = b"\x89PNG\r\n\x1a\n"
        def write_archive(contents, bad_digest=False):
            lines = []
            with ZipFile(path, "w") as archive:
                for name, value in contents.items():
                    archive.writestr(name, value)
                    digest = "0"*64 if bad_digest else sha256(value).hexdigest()
                    lines.append(digest+"  "+name)
                archive.writestr("SHA256SUMS.txt", "\n".join(lines))
        write_archive(records)
        require(archive_inputs(path) == (c, [("A", r), ("B", r)]), "archive fixture")
        for bad, bad_digest, expected in (
            (records, True, "digest mismatch"),
            (dict(records, **{"README.txt": b"absent"}), False, "hash missing"),
            (dict(records, **{"A/death.png": b"invalid"}), False, "not a PNG"),
            ({k:v for k,v in records.items() if k != "B/respawn.png"}, False, "missing or ambiguous"),
        ):
            write_archive(bad, bad_digest)
            try:
                archive_inputs(path)
            except ValueError as exc:
                require(expected in str(exc), "unexpected archive negative: "+str(exc))
            else:
                raise AssertionError("accepted archive negative")
    print("PASS positive, hour carry and", len(cases)+3, "negative controls; archive positive and 4 negatives")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--calibrate-handoff", type=Path, help="prior known #353 controls only")
    parser.add_argument("--common", type=Path)
    parser.add_argument("--a-respawn", type=Path)
    parser.add_argument("--b-respawn", type=Path)
    parser.add_argument("--level", type=int)
    parser.add_argument("--difficulty", type=int)
    parser.add_argument("--segments", type=int, help="independent original mine segment count")
    parser.add_argument("--retain-slot", action="append", type=int, default=[])
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return
    try:
        if args.calibrate_handoff is not None:
            require(args.level is not None and args.difficulty is not None and
                    args.archive is None and all(x is None for x in
                    (args.common, args.a_respawn, args.b_respawn)), "calibration requires level and difficulty only")
            calibrate_handoff(args.calibrate_handoff, args.level, args.difficulty)
            return
        require(None not in (args.level, args.difficulty, args.segments),
                "level, difficulty and independent segment count required")
        separate = (args.common, args.a_respawn, args.b_respawn)
        if args.archive is not None:
            require(all(x is None for x in separate), "choose archive or three files")
            common, captures = archive_inputs(args.archive)
        else:
            require(all(x is not None for x in separate), "three files required")
            common = read_file(args.common)
            captures = [(label, read_file(path)) for label, path in zip(("A", "B"), separate[1:])]
        verify(common, captures, args.level, args.difficulty, args.segments, args.retain_slot)
    except (ValueError, OSError, BadZipFile) as exc:
        parser.exit(1, "INCOMPARABLE: " + str(exc) + "\n")


if __name__ == "__main__":
    main()
