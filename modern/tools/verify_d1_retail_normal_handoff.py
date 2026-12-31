#!/usr/bin/env python3
"""Read-only ordinary-mine handoff comparison of explicitly supplied DOS v7 prefixes.

This checks a bounded, positive, single-player, stock-mission evidence case,
not full file validity, save admission, authentic provenance, or live execution.
Observed bonus rows are supplied independently from each result screen.
"""
import argparse
import re
from hashlib import sha256
from io import BytesIO
from pathlib import Path
from struct import pack_into, unpack_from
from zipfile import BadZipFile, ZipFile

from verify_d1_retail_bonus_pair import PLAYER, PLAYER_BYTES, parse, require

Q = 65536
HOUR = 3600 * Q
INT_MAX = 2**31 - 1
END = PLAYER + PLAYER_BYTES + 14
CLEAR_FLAGS = 1 | 2 | 4 | 8 | 2048
ROW_NAMES = ("shield", "energy", "hostage", "skill", "full_rescue", "total_bonus", "total_score")


def prefix(data, level, difficulty):
    p = parse(data, level, difficulty)
    require(data[5032] == 0, "not the stock mission name")
    p.update(flags=unpack_from("<I", data, PLAYER + 28)[0],
             laser=data[PLAYER + 42], starting_level=data[PLAYER + 43],
             weapon_flags=tuple(data[PLAYER + 46:PLAYER + 48]),
             ammo=unpack_from("<10H", data, PLAYER + 48),
             cloak=unpack_from("<i", data, PLAYER + 84)[0],
             invulnerable=unpack_from("<i", data, PLAYER + 88)[0],
             killer=unpack_from("<h", data, PLAYER + 44)[0])
    require(0 <= p["time_level"] <= HOUR and 0 <= p["time_total"] <= HOUR and
            p["hours_level"] >= 0 and p["hours_total"] >= 0,
            "time outside non-wrapping trial domain")
    require(0 <= p["level_kills"] <= p["total_kills"] and
            0 <= p["level_robots"] <= p["total_robots"] and
            p["passengers"] <= p["hostages_level"] <= p["hostages"] and
            p["rescued"] <= p["hostages"], "counts outside trial domain")
    return p


def total_time(p):
    return HOUR * p["hours_total"] + p["time_total"]


def level_time(p):
    return HOUR * p["hours_level"] + p["time_level"]


def settled(p, difficulty):
    require(0 <= difficulty <= 4, "difficulty outside retail domain")
    # GAMESEQ.C:1062-1066 bypasses the product for Trainee and Rookie.
    require(0 <= p["entry"] <= p["score"], "entry score outside positive domain")
    raw_skill = (p["score"] - p["entry"]) * (difficulty - 1) if difficulty > 1 else 0
    require(0 <= raw_skill <= INT_MAX, "skill product outside signed domain")
    multiplier = difficulty + 1
    shield = (p["shields"] // Q) * 10 * multiplier
    energy = (p["energy"] // Q) * 5 * multiplier
    hostage = p["passengers"] * 500 * multiplier
    skill = raw_skill // 2 // 100 * 100
    full = p["passengers"] * 1000 * multiplier if p["passengers"] == p["hostages_level"] else 0
    total = shield + energy + hostage + skill + full
    score = p["score"] + total
    require(0 <= score <= INT_MAX, "settlement outside signed domain")
    return shield, energy, hostage, skill, full, total, score


def handoff(common, old, new, observed, difficulty, next_counts=None, max_entry_seconds=30):
    # The control save must be the last attributable player state before exit;
    # one must record no intervening scoring, pickups, deaths, damage or births.
    require(old["entry"] == common["entry"], "entry score changed within outgoing mine")
    require(old["score"] >= common["score"] and old["total_kills"] >= common["total_kills"],
            "outgoing progress reversed")
    for total, local in (("total_kills", "level_kills"), ("total_robots", "level_robots")):
        require(old[total] - old[local] == common[total] - common[local],
                "earlier campaign counts changed: " + total)
    require(old["rescued"] == common["rescued"] and old["hostages"] == common["hostages"] and
            old["hostages_level"] == common["hostages_level"], "outgoing hostage aggregates changed")
    require(total_time(old) >= total_time(common) and
            level_time(old) >= level_time(common) and
            total_time(old) - level_time(old) == total_time(common) - level_time(common),
            "earlier campaign clock projection changed")
    rows = settled(old, difficulty)
    require(len(observed) == len(ROW_NAMES), "missing observed bonus row")
    for k, expected, actual in zip(ROW_NAMES, rows, observed):
        require(expected == actual, "observed bonus differs: " + k)
    require(new["score"] == new["entry"] == rows[-1], "new entry/current score differs from settlement")
    life = old["lives"] + rows[-1] // 50000 - old["score"] // 50000
    require(0 < life <= 255, "life award outside byte domain (SCO-01)")
    require(new["lives"] == life, "new lives differ from settlement award")
    require(new["total_kills"] == old["total_kills"] and new["level_kills"] == 0,
            "kill ledger or local reset differs")
    require(new["total_robots"] - new["level_robots"] == old["total_robots"],
            "robot denominator did not add the new mine exactly once")
    require(new["hostages"] - new["hostages_level"] == old["hostages"],
            "hostage denominator did not add the new mine exactly once")
    if next_counts is not None:
        require((new["level_robots"], new["hostages_level"]) == next_counts,
                "new denominator differs from independent resource counts")
    require(new["rescued"] == old["rescued"] + old["passengers"] and new["passengers"] == 0,
            "hostage credit or passenger reset differs")
    for field in ("shields", "energy"):
        require(new[field] == max(100 * Q, old[field]), field + " floor differs")
    require(new["ammo"] == old["ammo"][:5] + (max(7 - difficulty, old["ammo"][5]),) + old["ammo"][6:],
            "ammo floor or preservation differs")
    for field in ("weapon_flags", "laser", "starting_level"):
        require(new[field] == old[field], field + " carry-over differs")
    require(new["flags"] == old["flags"] & ~CLEAR_FLAGS and new["cloak"] == new["invulnerable"] == 0
            and new["killer"] == -1, "local flag/timer or killer reset differs")
    # LVL-01 leaves the previous hour byte intact. This bounded observation
    # allows no hour rollover between last outgoing capture and new entry,
    # or within the short new-mine capture window. Do not equate GameTime.
    require(new["time_level"] <= max_entry_seconds * Q, "new entry capture too late")
    remaining = total_time(new) - new["time_level"] - total_time(old)
    require(remaining >= 0 and old["time_level"] + remaining <= HOUR,
            "clock incomparable: time reversed or outgoing hour crossed")
    require(new["hours_level"] == old["hours_level"], "historic LVL-01 hour carry differs")
    return dict(settlement=rows[-1], awarded_lives=life-old["lives"],
                prior_kills=new["total_kills"], prior_robot_count=old["total_robots"],
                prior_hostage_count=old["hostages"], credited_passengers=old["passengers"],
                previous_campaign_time_at_handoff_raw=total_time(new)-new["time_level"],
                outgoing_uncaptured_time_raw=remaining, new_mine_time_raw=new["time_level"],
                carried_level_hours=new["hours_level"], independent_counts=next_counts is not None)


def read_prefix(path):
    # No screenshot bytes or entire save are exported; no modification.
    with path.open("rb") as f:
        return f.read(END)


def compare(common_data, captures, level, difficulty, next_counts, max_entry_seconds):
    require(2 <= level <= 26 and 2 <= difficulty <= 4, "requires later non-final normal mine and skill >= 2")
    common = prefix(common_data, level, difficulty)
    require(common["entry"] > 0 and common["total_kills"] > common["level_kills"] and
            common["total_robots"] > common["level_robots"] and
            common["hostages"] > common["hostages_level"], "missing earlier campaign evidence")
    entry_counts = None
    for label, old_data, new_data, observed in captures:
        require(old_data[PLAYER:PLAYER+9] == new_data[PLAYER:PLAYER+9] == common_data[PLAYER:PLAYER+9],
                "pilot identity mismatch")
        old, new = prefix(old_data, level, difficulty), prefix(new_data, level+1, difficulty)
        counts = (new["level_robots"], new["hostages_level"])
        require(entry_counts is None or entry_counts == counts, "branches disagree on initial next-mine counts")
        entry_counts = counts
        result = handoff(common, old, new, observed, difficulty, next_counts, max_entry_seconds)
        print(label, "PASS within stated capture conditions", result)
    print("No game execution, provenance proof, complete save validation or exact-tick claim.")
    if next_counts is None:
        print("Resource count oracle absent: ledger arithmetic only, initial denominator not independently verified.")


def archive_members(archive, *, max_members=64):
    """Verify a bounded private evidence ZIP; never extract or run a member."""
    with ZipFile(archive) as z:
        infos = z.infolist()
        require(0 < len(infos) <= max_members and
                all(not i.is_dir() and 0 <= i.file_size <= 8*1024*1024 for i in infos) and
                sum(i.file_size for i in infos) <= 32*1024*1024,
                "archive outside bounded evidence domain")
        names = [i.filename for i in infos]
        require(len(names) == len(set(names)) and "SHA256SUMS.txt" in names,
                "duplicate member or missing manifest")
        manifest = {}
        for line in z.read("SHA256SUMS.txt").decode("ascii").splitlines():
            parts = line.split("  ", 1)
            require(len(parts) == 2 and re.fullmatch(r"[0-9a-f]{64}", parts[0]), "invalid manifest row")
            digest, name = parts
            require(name not in manifest and name != "SHA256SUMS.txt", "duplicate manifest row")
            manifest[name] = digest
        require(set(manifest) == set(names) - {"SHA256SUMS.txt"}, "manifest coverage")
        members = {name: z.read(name) for name in manifest}
        require(all(sha256(data).hexdigest() == manifest[name] for name, data in members.items()),
                "archive member digest mismatch")
        return members


def member(members, pattern):
    names = [n for n in members if re.fullmatch(pattern, n, re.IGNORECASE)]
    require(len(names) == 1, "missing or ambiguous evidence member: " + pattern)
    return members[names[0]]


def preparation_link(start, common, level, difficulty):
    earlier, current = prefix(start, level, difficulty), prefix(common, level, difficulty)
    require(start[PLAYER:PLAYER+9] == common[PLAYER:PLAYER+9], "preparation pilot mismatch")
    require(earlier["entry"] == earlier["score"] == current["entry"] and
            earlier["level_kills"] == 0 and 1 <= earlier["starting_level"] < level and
            current["starting_level"] == earlier["starting_level"], "preparation entry mismatch")
    for total, local in (("total_kills", "level_kills"), ("total_robots", "level_robots")):
        require(earlier[total]-earlier[local] == current[total]-current[local], "preparation prior count mismatch")
    require(earlier["hostages"]-earlier["hostages_level"] == current["hostages"]-current["hostages_level"] and
            earlier["rescued"] == current["rescued"], "preparation hostage projection mismatch")
    previous_time = total_time(earlier)-level_time(earlier)
    require(previous_time == total_time(current)-level_time(current) and
            total_time(current) >= total_time(earlier), "preparation clock projection mismatch")
    print("Preparation link PASS: previous kills", earlier["total_kills"],
          "robots", earlier["total_robots"]-earlier["level_robots"],
          "hostages", earlier["hostages"]-earlier["hostages_level"],
          "time raw", previous_time, "new mine score", current["entry"])


def compare_archives(archive, preparation, level, difficulty, rows_a, rows_b, next_counts, max_entry_seconds):
    members = archive_members(archive)
    print("PASS", len(members), "pair archive member digests")
    common = member(members, r"C\.SG[0-9]")
    report = member(members, r"README\.txt").decode("utf-8")
    require(sha256(common).hexdigest() in report, "common hash absent from trial record")
    screens = member(members, r"screens\.txt").decode("ascii").splitlines()
    transcribed = [tuple(map(int, row.split())) for row in screens if row.strip()]
    require(transcribed == [tuple(rows_a), tuple(rows_b)], "independent screenshot rows disagree with archive transcription")
    images = [member(members, label+r"/bonus\.png") for label in ("A", "B")]
    print("Bonus image bytes identical:", images[0] == images[1])
    if preparation is not None:
        prep = archive_members(preparation)
        print("PASS", len(prep), "preparation archive member digests")
        start = member(prep, r"Start/[^/]+\.SG[0-9]")
        require(sha256(start).hexdigest() in report, "preparation hash absent from trial record")
        preparation_link(start, common, level, difficulty)
    captures = [(label, member(members, label+r"/X\.SG[0-9]"),
                 member(members, label+r"/N\.SG[0-9]"), rows)
                for label, rows in (("A", rows_a), ("B", rows_b))]
    compare(common, captures, level, difficulty, next_counts, max_entry_seconds)
    # The numerical baseline counterfactuals are not additional game runs.
    for label, old_bytes, _, observed in captures:
        p = prefix(old_bytes, level, difficulty)
        def alternative(base):
            raw = (p["score"]-base)*(difficulty-1)
            return raw//200*100 if 0 <= raw <= INT_MAX else "outside signed domain"
        zero = alternative(0)
        current = alternative(prefix(common, level, difficulty)["score"])
        print(label, "skill actual / zero base / common-save score base:", observed[3], zero, current)
    print("Archive/PREFIX comparison only; source independently counted initial resources are supplied arguments.")


def archive_self_test():
    def package(rows, entries):
        b = BytesIO()
        with ZipFile(b, "w") as z:
            for name, data in entries:
                z.writestr(name, data)
            z.writestr("SHA256SUMS.txt", rows)
        b.seek(0)
        return b
    digest=sha256(b"a").hexdigest()
    row=digest+"  one.txt\n"
    require(archive_members(package(row,[("one.txt",b"a")])) == {"one.txt":b"a"}, "archive synthetic positive")
    rejected=0
    for rows, entries in ((row,[("one.txt",b"b")]), (row+row,[("one.txt",b"a")]),
                          (row,[("one.txt",b"a"),("extra.txt",b"x")]),
                          ("bad  one.txt\n",[("one.txt",b"a")])):
        try:
            archive_members(package(rows,entries))
        except ValueError:
            rejected+=1
        else:
            raise ValueError("bad archive accepted")
    print("PASS: one synthetic manifest archive;", rejected, "rejected archive controls")


def self_test():
    # Invented scalar prefix fixtures in memory; no complete save generated.
    def fixture(level, **changes):
        data = bytearray(END)
        data[:4] = b"DGSS"
        defaults = dict(entry=41000, score=47000, time_level=100*Q, time_total=600*Q,
                        energy=70*Q, shields=120*Q, flags=1039, lives=3, laser=2,
                        level_kills=5, total_kills=17, level_robots=12, total_robots=40,
                        passengers=2, hostages_level=2, rescued=3, hostages=7,
                        hours_level=0, hours_total=0, cloak=0, invulnerable=0, killer=-1)
        defaults.update(changes)
        for off, value in ((4, 7), (5041, level), (PLAYER+PLAYER_BYTES+2, 3)):
            pack_into("<i", data, off, value)
        data[PLAYER+41] = level
        data[PLAYER+43] = 1
        data[PLAYER+46:PLAYER+48] = bytes((7, 3))
        pack_into("<10H", data, PLAYER+48, 0, 60, 0, 0, 0, 1 if level == 4 else 4, 2, 0, 0, 0)
        for name, fmt, off in (("entry","i",68),("score","i",72),("time_level","i",76),
                               ("time_total","i",80),("energy","i",32),("shields","i",36),
                               ("flags","I",28),("lives","B",40),("laser","B",42),
                               ("level_kills","h",96),("total_kills","h",98),
                               ("level_robots","h",100),("total_robots","h",102),
                               ("rescued","H",104),("hostages","H",106),("passengers","B",108),
                               ("hostages_level","B",109),("hours_level","b",114),("hours_total","b",115),
                               ("cloak","i",84),("invulnerable","i",88),("killer","h",44)):
            pack_into("<"+fmt, data, PLAYER+off, defaults[name])
        return prefix(data, level, 3), data
    common, c = fixture(4, score=45000, level_kills=3, total_kills=15,
                        passengers=1, time_level=90*Q, time_total=590*Q)
    old, a = fixture(4)
    # 4800 shield + 1400 energy + 4000 hostage + 6000 skill + 8000 full = 24200.
    observed = (4800, 1400, 4000, 6000, 8000, 24200, 71200)
    new, b = fixture(5, entry=71200, score=71200, lives=4, energy=100*Q, flags=1024,
                     level_kills=0, level_robots=16, total_robots=56, passengers=0,
                     rescued=5, hostages_level=3, hostages=10, time_level=2*Q, time_total=607*Q)
    result=handoff(common, old, new, observed, 3, (16,3))
    require(result["outgoing_uncaptured_time_raw"] == 5*Q and result["awarded_lives"] == 1,
            "positive handoff projection")
    # B has less combat score, a partial rescue, shields under the floor and
    # a different settlement; identical previous ledger.
    old_b, a_b = fixture(4, score=46000, passengers=1, shields=80*Q,
                        time_level=96*Q, time_total=596*Q, level_kills=4, total_kills=16)
    observed_b = (3200,1400,2000,5000,0,11600,57600)
    new_b, b_b = fixture(5, entry=57600, score=57600, lives=4, energy=100*Q,
                         shields=100*Q, flags=1024, level_kills=0, total_kills=16,
                         level_robots=16, total_robots=56, passengers=0,
                         rescued=4, hostages_level=3, hostages=10, time_level=3*Q, time_total=601*Q)
    # 46,000 -> 57,600 crosses one threshold too, with a different bonus.
    compare(c, (("synthetic A",a,b,observed),("synthetic B",a_b,b_b,observed_b)), 4, 3, (16,3), 30)
    require(not handoff(common,old_b,new_b,observed_b,3)["independent_counts"], "optional count oracle")
    # Preserve the already documented LVL-01 behavior without treating it as correct.
    long_common = dict(common, hours_level=1, hours_total=2)
    long_old = dict(old, hours_level=1, hours_total=2)
    long_new = dict(new, hours_level=1, hours_total=2)
    require(handoff(long_common,long_old,long_new,observed,3)["carried_level_hours"] == 1, "LVL-01")
    mutations = (("entry", old["score"]), ("score", new["score"]+100), ("lives",3),
                 ("total_kills",18), ("level_kills",1), ("total_robots",72),
                 ("hostages",13), ("rescued",7), ("passengers",2), ("energy",70*Q),
                 ("shields",100*Q), ("flags",1039), ("time_total",599*Q),
                 ("time_level",31*Q), ("hours_level",1), ("ammo",old["ammo"]))
    rejected=0
    for field, value in mutations:
        try:
            handoff(common,old,dict(new,**{field:value}),observed,3,(16,3))
        except ValueError:
            rejected+=1
        else:
            raise ValueError("bad handoff accepted: "+field)
    boundary_common = dict(common, time_level=HOUR-11*Q, time_total=489*Q, hours_total=1)
    boundary_old = dict(old, time_level=HOUR-Q, time_total=499*Q, hours_total=1)
    boundary_new = dict(new, time_total=506*Q, hours_total=1)
    for args in ((common,old,new,observed[:-1]+(71201,),3,(16,3)),
                 (common,old,new,observed,3,(17,3)),
                 (common,old,dict(new, score=95400, entry=95400),observed,3,(16,3)),
                 (common,old,new,observed[:-1],3,(16,3)),
                 (boundary_common,boundary_old,boundary_new,observed,3,(16,3)),
                 (common,dict(old,lives=255),new,observed,3,(16,3))):
        try:
            handoff(*args)
        except ValueError:
            rejected+=1
        else:
            raise ValueError("bad independent observation accepted")
    # Prefix-domain and identity negatives use the same bytes as the positive pair.
    for offset, value in ((4,6),(5028,1),(5041,27),(5032,65),(PLAYER+PLAYER_BYTES+2,2),
                          (PLAYER+PLAYER_BYTES+6,1)):
        bad=bytearray(a)
        pack_into("<i",bad,offset,value)
        try:
            prefix(bad,4,3)
        except ValueError:
            rejected+=1
        else:
            raise ValueError("bad prefix accepted")
    bad=bytearray(b)
    bad[PLAYER]=65
    try:
        compare(c,(("bad pilot",a,bad,observed),),4,3,(16,3),30)
    except ValueError:
        rejected+=1
    else:
        raise ValueError("wrong pilot accepted")
    print("PASS: two synthetic branches, LVL-01 and absent-count control;", rejected, "rejected controls")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    parser.add_argument("--common",type=Path)
    parser.add_argument("--archive",type=Path)
    parser.add_argument("--preparation",type=Path)
    parser.add_argument("--level",type=int)
    parser.add_argument("--difficulty",type=int)
    for run in ("a","b"):
        parser.add_argument("--"+run+"-exit",type=Path)
        parser.add_argument("--"+run+"-entry",type=Path)
        parser.add_argument("--"+run+"-bonus",type=int,nargs=7,metavar="ROW")
    parser.add_argument("--next-counts",type=int,nargs=2,metavar=("ROBOTS","HOSTAGES"))
    parser.add_argument("--max-entry-seconds",type=int,default=30)
    args=parser.parse_args()
    supplied=(args.common,args.level,args.difficulty,args.a_exit,args.a_entry,args.a_bonus,
              args.b_exit,args.b_entry,args.b_bonus)
    if args.self_test:
        if any(x is not None for x in supplied) or args.next_counts is not None or args.archive or args.preparation:
            parser.error("choose self-test or pair comparison")
        self_test()
        archive_self_test()
    else:
        if not 1 <= args.max_entry_seconds <= 60 or any(x is None for x in (args.level,args.difficulty,args.a_bonus,args.b_bonus)):
            parser.error("supply level, difficulty, and seven independently observed bonus rows each")
        if args.next_counts is not None and not (0 <= args.next_counts[0] <= 32767 and 0 <= args.next_counts[1] <= 255):
            parser.error("next counts outside field domain")
        counts = tuple(args.next_counts) if args.next_counts is not None else None
        try:
            if args.archive is not None:
                if any(x is not None for x in (args.common,args.a_exit,args.a_entry,args.b_exit,args.b_entry)):
                    parser.error("choose archive or five separate save inputs")
                compare_archives(args.archive,args.preparation,args.level,args.difficulty,
                                 args.a_bonus,args.b_bonus,counts,args.max_entry_seconds)
            else:
                if args.preparation is not None or any(x is None for x in supplied):
                    parser.error("preparation requires archive; otherwise supply all five save inputs")
                captures=(("A",read_prefix(args.a_exit),read_prefix(args.a_entry),args.a_bonus),
                          ("B",read_prefix(args.b_exit),read_prefix(args.b_entry),args.b_bonus))
                compare(read_prefix(args.common),captures,args.level,args.difficulty,counts,args.max_entry_seconds)
        except (ValueError, BadZipFile, OSError, UnicodeError) as exc:
            parser.exit(1,"NOT AGREED OR NOT COMPARABLE: "+str(exc)+"\n")


if __name__ == "__main__":
    main()
