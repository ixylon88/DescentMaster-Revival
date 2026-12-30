#!/usr/bin/env python3
"""Read the specific private Registered DOS v7 bonus trial; never extract or run it.

This is a fixed-prefix, read-only research check, not a complete save validator,
write-admission check, executable identity verifier, or general-purpose parser.
"""
import argparse
from hashlib import sha256
from pathlib import Path
from struct import pack_into, unpack_from
from zipfile import ZipFile

# DMR dms_fields.c and the packed historical player structure in PLAYER.H.
PLAYER = 0x13BD
PLAYER_BYTES = 116
COMMON = "PR349.SG1"
CONTROLS = {"A": "Kontrolle/A/PR349.SG2", "B": "Kontrolle/B/PR349.SG2"}
IMAGES = {"A": "Descent-349-Bonus-A.png", "B": "Descent-349-Bonus-B.png"}
# Independently transcribed from the supplied two result screenshots, in row order.
OBSERVED = {
    "A": (1267750, 790125, 0, 112200, 0, 1450000, 3620075, 3755640),
    "B": (1368050, 792575, 0, 98700, 0, 1450000, 3709325, 3835890),
}


def require(condition, label):
    if not condition:
        raise ValueError(label)


def digest(data):
    return sha256(data).hexdigest()


def parse(data, expected_level=27, expected_difficulty=4):
    def i(offset):
        return unpack_from("<i", data, offset)[0]

    require(len(data) >= PLAYER + PLAYER_BYTES + 14, "short fixed prefix")
    require(data[:4] == b"DGSS" and i(4) == 7, "not the expected v7 prefix")
    require(1 <= expected_level <= 27 and i(5028) == 0 and
            i(5041) == expected_level and data[PLAYER + 41] == expected_level,
            "not the specified ordinary save in the expected mine")
    require(0 <= expected_difficulty <= 4 and
            i(PLAYER + PLAYER_BYTES + 2) == expected_difficulty and
            i(PLAYER + PLAYER_BYTES + 6) == 0, "difficulty or cheat flag")
    p = PLAYER
    level_kills, total_kills, level_robots, total_robots = unpack_from("<hhhh", data, p + 96)
    rescued, hostages = unpack_from("<HH", data, p + 104)
    values = dict(entry=i(p + 68), score=i(p + 72), time_level=i(p + 76),
                  time_total=i(p + 80), shields=i(p + 36), energy=i(p + 32),
                  lives=data[p + 40], passengers=data[p + 108],
                  hostages_level=data[p + 109], level_kills=level_kills,
                  total_kills=total_kills, level_robots=level_robots,
                  total_robots=total_robots, rescued=rescued, hostages=hostages,
                  hours_level=unpack_from("<b", data, p + 114)[0],
                  hours_total=unpack_from("<b", data, p + 115)[0],
                  game_time=i(5049))
    require(values["score"] >= values["entry"] >= 0 and
            values["energy"] >= 0 and values["shields"] >= 0 and
            values["lives"] > 0, "outside the positive trial domain")
    return values


def skill(score, base):
    require(score >= base >= 0, "outside positive score domain")
    return ((score - base) * 3 // 2 // 100) * 100


def bonus(p):
    # GAMESEQ.C:1059-1094; final mine, single-player, difficulty 4, cheats off.
    s = (p["shields"] >> 16) * 50
    e = (p["energy"] >> 16) * 25
    h = p["passengers"] * 2500
    k = skill(p["score"], p["entry"])
    f = p["passengers"] * 5000 if p["passengers"] == p["hostages_level"] else 0
    ships = p["lives"] * 10000
    total = s + e + h + k + f + ships
    return (s, e, h, k, f, ships, total, p["score"] + total)


def previous(p):
    return (p["total_kills"] - p["level_kills"],
            p["total_robots"] - p["level_robots"],
            p["time_total"] - p["time_level"], p["hours_total"] - p["hours_level"])


def verify(archive, standalone_save=None, standalone_a=None, standalone_b=None):
    with ZipFile(archive) as z:
        names = z.namelist()
        require(len(names) == len(set(names)), "duplicate archive member")
        manifest = {}
        for line in z.read("SHA256SUMS.txt").decode("ascii").splitlines():
            h, name = line.split("  ", 1)
            require(name not in manifest and name != "SHA256SUMS.txt", "duplicate checksum")
            manifest[name] = h
        require(set(manifest) == set(names) - {"SHA256SUMS.txt"}, "manifest coverage")
        for name, h in manifest.items():
            require(digest(z.read(name)) == h, "archive member digest mismatch")
        checked = 0
        for local, member in ((standalone_save, COMMON), (standalone_a, IMAGES["A"]),
                              (standalone_b, IMAGES["B"])):
            if local is not None:
                require(local.read_bytes() == z.read(member), "standalone/archive mismatch")
                checked += 1
        common_bytes = z.read(COMMON)
        common = parse(common_bytes)
        require((common["entry"], common["score"]) == (60765, 106865), "unexpected shared score")
        require(previous(common) == (2571, 2495, 80180735, 4), "unexpected prior aggregate")
        print("PASS", len(manifest), "member digests;", checked, "standalone copies identical")
        print("common", common)
        for run, member in CONTROLS.items():
            data = z.read(member)
            require(data[PLAYER:PLAYER + 9] == common_bytes[PLAYER:PLAYER + 9], "pilot differs")
            p = parse(data)
            require(p["entry"] == common["entry"] and previous(p) == previous(common),
                    "entry or pre-mine aggregate changed")
            require(p["hostages"] == common["hostages"] and p["rescued"] == common["rescued"],
                    "campaign hostage aggregate changed")
            increments = tuple(p[k] - common[k] for k in ("game_time", "time_level", "time_total"))
            require(increments[0] == increments[1] == increments[2] > 0 and
                    p["hours_total"] == common["hours_total"] and
                    p["hours_level"] == common["hours_level"], "inconsistent time increments")
            calculated = bonus(p)
            require(calculated == OBSERVED[run], "bonus does not match transcribed screen")
            wrong = (skill(p["score"], 0), skill(p["score"], common["score"]))
            require(calculated[3] not in wrong, "alternative bases not discriminated")
            print(run, "PASS", p)
            print(run, "bonus", calculated, "wrong bases", wrong, "delta_clock_raw", increments[0])
    print("PASS: read-only private evidence; no game run or full save validation")


def self_test():
    # Synthetic fixed-prefix fixture, deliberately not a complete save.
    data = bytearray(PLAYER + PLAYER_BYTES + 14)
    data[:4] = b"DGSS"
    for offset, value in ((4, 7), (5041, 27), (PLAYER + 68, 1000),
                          (PLAYER + 72, 2223), (PLAYER + 32, 90 << 16),
                          (PLAYER + 36, 80 << 16), (PLAYER + PLAYER_BYTES + 2, 4)):
        pack_into("<i", data, offset, value)
    data[PLAYER + 40] = 3
    data[PLAYER + 41] = 27
    data[PLAYER + 108] = data[PLAYER + 109] = 1
    p = parse(data)
    expected = (4000, 2250, 2500, 1800, 5000, 30000, 45550, 47773)
    require(bonus(p) == expected, "synthetic bonus")
    rejected = 0
    for offset, value in ((4, 6), (5028, 1), (5041, 26),
                          (PLAYER + PLAYER_BYTES + 2, 0),
                          (PLAYER + PLAYER_BYTES + 6, 1), (PLAYER + 68, 3000)):
        changed = bytearray(data)
        pack_into("<i", changed, offset, value)
        try:
            parse(changed)
        except ValueError:
            rejected += 1
        else:
            raise ValueError("synthetic invalid prefix accepted")
    try:
        parse(data[:-15])
    except ValueError:
        rejected += 1
    else:
        raise ValueError("synthetic truncated prefix accepted")
    require(rejected == 7, "negative controls")
    print("PASS: one synthetic positive bonus, seven rejected prefix controls")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--standalone-save", type=Path)
    parser.add_argument("--standalone-a", type=Path)
    parser.add_argument("--standalone-b", type=Path)
    args = parser.parse_args()
    if args.self_test:
        if args.archive or args.standalone_save or args.standalone_a or args.standalone_b:
            parser.error("Choose self-test or private archive comparison")
        self_test()
    elif args.archive:
        verify(args.archive, args.standalone_save, args.standalone_a, args.standalone_b)
    else:
        parser.error("Supply --archive or --self-test")


if __name__ == "__main__":
    main()
