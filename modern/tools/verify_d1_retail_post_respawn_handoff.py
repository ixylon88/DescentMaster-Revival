#!/usr/bin/env python3
"""Read-only ordinary R2b continuation linked to a verified quiet R2a pair.

Reuses the source-derived respawn and settlement checks; does not execute
the game, establish provenance, validate all save fields or admit edits.
"""
import argparse
from hashlib import file_digest, sha256
from pathlib import Path
from struct import pack_into, unpack_from
from tempfile import TemporaryDirectory
from zipfile import BadZipFile, ZipFile

from inspect_d1_layout import Cursor, FIXED_END
from verify_d1_retail_bonus_pair import PLAYER, require
from verify_d1_retail_normal_handoff import (
    Q, archive_members, member, handoff, level_time, total_time, settled,
)
from verify_d1_retail_respawn import (
    archive_inputs, compare, fixture, read_state, reactor, witness,
)

PNG = b"\x89PNG\r\n\x1a\n"


def digest(data):
    return sha256(data).hexdigest()


def position(data, state, segments):
    slot = unpack_from("<i", data, PLAYER + 16)[0]
    rec = state["objects"].get(slot)
    require(rec is not None and rec[1] == 4 and not rec[4] & 3
            and 0 <= rec[3] < segments, "invalid live player snapshot")
    count, start = Cursor(data, FIXED_END).counted(350, 264)
    require(0 <= slot < count, "player slot outside table")
    return rec[3], *unpack_from("<iii", data, start + slot * 264 + 18)


def decode(data, common, level, difficulty, segments):
    require(data[PLAYER:PLAYER+9] == common[PLAYER:PLAYER+9], "pilot mismatch")
    state = read_state(data, level, difficulty, segments)
    position(data, state, segments)
    return state


def reanchor(source, common, level, difficulty, segments, slots):
    r = decode(source, common, level, difficulty, segments)
    c = decode(common, common, level, difficulty, segments)
    require(reactor(r, segments) == reactor(c, segments), "reactor changed at recapture")
    require(position(source, r, segments) == position(common, c, segments),
            "player position changed at recapture")
    for slot in slots:
        require(witness(r, slot, segments) == witness(c, slot, segments),
                "retained object changed at recapture")
    clocks = {"time_level", "time_total", "hours_level", "hours_total", "game_time", "objects"}
    for field in r.keys() - clocks:
        require(r[field] == c[field], "recapture changed " + field)
    dt = total_time(c) - total_time(r)
    require(dt >= 0 and dt == level_time(c) - level_time(r),
            "recapture clock projection differs")
    return c, dt


def branch(common, old, new, observed, difficulty, next_counts, old_counts):
    require(common["reactor_destroyed"] == 0 and old["reactor_destroyed"] == 1
            and new["reactor_destroyed"] == 0, "reactor phase is not 0/1/0")
    require((common["level_robots"], common["hostages_level"]) == old_counts
            and (old["level_robots"], old["hostages_level"]) == old_counts,
            "outgoing denominator differs from independent counts")
    # No further death or life pickup in the selected flight; ordinary point
    # thresholds remain permitted. Endpoint equality alone cannot prove this.
    expected_lives = common["lives"] + old["score"] // 50000 - common["score"] // 50000
    require(old["lives"] == expected_lives, "unexpected life change before exit")
    result = handoff(common, old, new, observed, difficulty, next_counts)
    # A hypothetical rebase is an arithmetic control, not a third flight.
    alternative = settled(dict(old, entry=common["score"]), difficulty)[3]
    return result, alternative


def verify(archive, prior, source_branch, level, difficulty,
           segments, next_segments, old_counts, next_counts, slots, rows):
    require(1 <= level <= 26 and 2 <= difficulty <= 4, "ordinary non-final skill domain")
    require(len(set(slots)) == len(slots), "duplicate witness slot")
    previous, captures = archive_inputs(prior)
    p = decode(previous, previous, level, difficulty, segments)
    for label, saved in captures:
        state = decode(saved, previous, level, difficulty, segments)
        compare(p, state, difficulty, segments, slots)
        print("Prior", label, "PASS quiet respawn")
    selected = dict(captures)[source_branch]
    items = archive_members(archive)
    source = member(items, r"R\.SG[0-9]")
    common = member(items, r"C\.SG[0-9]")
    require(source == selected, "R is not the selected prior respawn bytes")
    report = member(items, r"README\.txt").decode("utf-8")
    with prior.open("rb") as stream:
        prior_digest = file_digest(stream, "sha256").hexdigest()
    require(all(value in report for value in (digest(source), digest(common), prior_digest)),
            "private source/common/archive linkage missing from report")
    screen_rows = [tuple(map(int, x.split())) for x in
                   member(items, r"screens\.txt").decode("ascii").splitlines() if x.strip()]
    require(screen_rows == [tuple(x) for x in rows], "independent screen transcription differs")
    c, dt = reanchor(source, common, level, difficulty, segments, slots)
    print("PASS", len(items), "R2b member digests; exact prior R; recapture clock delta", dt)
    for label, observed in zip(("A", "B"), rows):
        for pattern in (r"bonus\.png", rf"(?:entry|mine{level+1:02})\.png"):
            require(member(items, label + "/" + pattern).startswith(PNG),
                    "missing PNG evidence header")
        x = member(items, label + r"/X\.SG[0-9]")
        n = member(items, label + r"/N\.SG[0-9]")
        old = decode(x, common, level, difficulty, segments)
        new = decode(n, common, level+1, difficulty, next_segments)
        reactor(new, next_segments)
        result, alternative = branch(c, old, new, observed, difficulty, next_counts, old_counts)
        print(label, "PASS ordinary post-respawn handoff", result,
              "actual/rebased skill", observed[3], alternative,
              "lives C/X/N", (c["lives"], old["lives"], new["lives"]),
              "player segments C/X/N", (position(common, c, segments)[0],
                                         position(x, old, segments)[0],
                                         position(n, new, next_segments)[0]),
              "outgoing score/kills", old["score"], old["total_kills"],
              "outgoing raw shields/energy", old["shields"], old["energy"])
    print("Reported capture conditions and independent resource counts required;"
          " no exact-tick, complete save validation or authenticity claim.")


def self_test():
    # Artificial layout fixtures, never playable saves or actual screenshots.
    p, r = fixture(), fixture(True)
    c = r
    x = bytearray(r)
    pack_into("<i", x, PLAYER+72, 400)
    pack_into("<ii", x, PLAYER+76, 15*Q, 35*Q)
    pack_into("<hh", x, PLAYER+96, 3, 4)
    x[PLAYER+108] = 1
    pack_into("<i", x, FIXED_END+4+3*264+12+36*3, 1)
    n = bytearray(r)
    pack_into("<i", n, 5041, 3)
    n[PLAYER+41] = 3
    pack_into("<I", n, PLAYER+28, 0)
    pack_into("<iiii", n, PLAYER+68, 6500, 6500, Q, 36*Q)
    pack_into("<hhhhHH", n, PLAYER+96, 0, 4, 8, 20, 2, 7)
    n[PLAYER+109] = 3
    x, n = bytes(x), bytes(n)
    rows = (3000, 1500, 1500, 100, 0, 6100, 6500)
    with TemporaryDirectory() as tmp:
        prior, trial = (Path(tmp)/name for name in ("prior.zip", "trial.zip"))

        def package(path, entries):
            with ZipFile(path, "w") as z:
                for name, value in entries.items():
                    z.writestr(name, value)
                z.writestr("SHA256SUMS.txt", "\n".join(
                    digest(value)+"  "+name for name, value in entries.items()))

        previous = {"C.SG0": p, "A/R.SG0": r, "B/R.SG0": r,
                    "README.txt": digest(p).encode()}
        for label in ("A", "B"):
            for name in ("death", "respawn"):
                previous[label+"/"+name+".png"] = PNG
        package(prior, previous)
        entries = {"R.SG0": r, "C.SG1": c,
                   "README.txt": " ".join(digest(v) for v in (r, c, prior.read_bytes())).encode(),
                   "screens.txt": ((" ".join(map(str, rows))+"\n")*2).encode()}
        for label in ("A", "B"):
            entries.update({label+"/X.SG2": x, label+"/N.SG3": n,
                            label+"/bonus.png": PNG, label+"/entry.png": PNG})

        def run(items, row_a=rows, counts=(8, 3)):
            package(trial, items)
            verify(trial, prior, "A", 2, 2, 3, 3, (6, 2), counts, [2], (row_a, rows))

        def change(data, offset, value):
            return data[:offset]+value+data[offset+len(value):]

        run(entries)
        negatives = [
            (dict(entries, **{"R.SG0": p}), "selected prior"),
            (dict(entries, **{"C.SG1": change(c, PLAYER+72, b"\xc9")}), "linkage"),
            (dict(entries, **{"A/X.SG2": r}), "reactor phase"),
            (dict(entries, **{"A/X.SG2": change(x, PLAYER+40, b"\x01")}), "life change"),
            (dict(entries, **{"B/N.SG3": change(n, PLAYER+98, b"\x05")}), "kill ledger"),
            (dict(entries, **{"B/N.SG3": change(n, PLAYER+102, b"\x15")}), "denominator"),
            (dict(entries, **{"B/N.SG3": n[:-1]}), "layout"),
            (dict(entries, **{"B/bonus.png": b"not PNG"}), "PNG evidence"),
            (dict(entries, **{"B/N.SG3": change(n, PLAYER, b"X")}), "pilot mismatch"),
        ]
        for altered, expected in negatives:
            try:
                run(altered)
            except ValueError as exc:
                require(expected in str(exc), "unexpected negative: "+str(exc))
            else:
                raise AssertionError("accepted negative: "+expected)
        for kwargs in ({"row_a": rows[:-1]+(6501,)}, {"counts": (9,3)}):
            try:
                run(entries, **kwargs)
            except ValueError:
                pass
            else:
                raise AssertionError("accepted independent oracle mismatch")
        try:
            reanchor(r, change(c, PLAYER+72, b"\xc9"), 2, 2, 3, [2])
        except ValueError as exc:
            require("recapture changed score" in str(exc), "wrong recapture rejection")
        else:
            raise AssertionError("accepted changed recapture")
    print("PASS artificial R2b pair (positive passenger credit), 12 negative controls")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--respawn-archive", type=Path)
    parser.add_argument("--respawn-branch", choices=("A", "B"), default="A")
    parser.add_argument("--level", type=int, default=1)
    parser.add_argument("--difficulty", type=int, default=2)
    parser.add_argument("--segments", type=int)
    parser.add_argument("--next-segments", type=int)
    parser.add_argument("--old-counts", type=int, nargs=2)
    parser.add_argument("--next-counts", type=int, nargs=2)
    parser.add_argument("--retain-slot", type=int, action="append", default=[])
    parser.add_argument("--a-bonus", type=int, nargs=7)
    parser.add_argument("--b-bonus", type=int, nargs=7)
    args = parser.parse_args()
    try:
        if args.self_test:
            self_test()
        if args.archive is not None:
            require(all(x is not None for x in (
                args.respawn_archive, args.segments, args.next_segments,
                args.old_counts, args.next_counts, args.a_bonus, args.b_bonus)),
                "both archives, independent segment/count and bonus oracles required")
            verify(args.archive, args.respawn_archive, args.respawn_branch,
                   args.level, args.difficulty, args.segments, args.next_segments,
                   tuple(args.old_counts), tuple(args.next_counts), args.retain_slot,
                   (args.a_bonus, args.b_bonus))
        else:
            require(args.self_test, "archive or self-test required")
    except (ValueError, OSError, BadZipFile) as exc:
        parser.exit(1, "INCOMPARABLE: "+str(exc)+"\n")


if __name__ == "__main__":
    main()
