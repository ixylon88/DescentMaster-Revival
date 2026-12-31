#!/usr/bin/env python3
"""Read-only supplement H/T: actual death, restored reactor exit and hostage settlement."""
import argparse
import csv
from hashlib import sha256
from io import BytesIO, StringIO
from pathlib import Path
from zipfile import BadZipFile

from verify_d1_retail_bonus_pair import PLAYER, require
from verify_d1_retail_normal_handoff import (
    Q, archive_members, handoff, level_time, settled, total_time,
)
from verify_d1_retail_post_respawn_handoff import position
from verify_d1_retail_respawn import compare, read_state, reactor

H_APPROACH = ("seed.SG0", "turn.SG1", "top.SG2", "bottom.SG3", "shoot.SG4")
T_ROUTE = (
    "base.SG1", "way1.SG2", "way2.SG2", "way3.SG2", "way4.SG2", "align.SG3",
    "way5.SG4", "way6.SG4", "way7.SG4", "way8.SG4", "deeper.SG5", "got.SG6",
    "R.SG7", "hall.SG8", "pass.SG9", "align2.SG9", "blast.SG9", "first.SG9",
    "both.SG9", "exitroom.SG9", "passage.SG9", "junction.SG9", "hallback.SG9",
    "hall2.SG9", "hall3.SG9", "hall4.SG9", "hall5.SG9", "lid.SG9", "lid2.SG9",
    "reactor.SG9", "reactor2.SG9", "reactor3.SG9", "reactor4.SG9", "C.SG9", "X.SG9", "N.SG9",
)
SCREEN_ROWS = {
    "H": (240, 1245, 0, 3600, 0, 5085, 12285),
    "T": (540, 490, 1000, 0, 2000, 4030, 12230),
}
SHOTS = ("H/A/bonus.png", "H/B/bonus.png", "T/A/bonus.png", "T/B/bonus.png",
         "T/A/got.png", "T/A/death.png", "T/A/R.png", "T/A/first.png", "T/A/both.png",
         "T/A/common.png", "T/B/loaded.png", "H/A/mine2.png", "H/B/mine2.png",
         "T/A/mine2.png", "T/B/mine2.png")


def decode(data, mine, difficulty, common):
    count = 285 if mine == 1 else 403
    require(data[PLAYER:PLAYER+9] == common[PLAYER:PLAYER+9], "pilot mismatch")
    p = read_state(data, mine, difficulty, count)
    p["segment"] = position(data, p, count)[0]
    p["hostage_objects"] = {slot: rec for slot, rec in p["objects"].items() if rec[1] == 3}
    p["keys"] = {slot: rec for slot, rec in p["objects"].items() if rec[1:3] == (7, 5)}
    require(all(0 <= rec[3] < count and not rec[4] & 3
                for rec in (*p["hostage_objects"].values(), *p["keys"].values())),
            "non-live selected object")
    require((p["level_robots"], p["hostages_level"], p["total_robots"], p["hostages"]) ==
            ((39, 2, 39, 2) if mine == 1 else (64, 2, 103, 4)), "resource denominator")
    require(p["passengers"] + len(p["hostage_objects"]) == 2, "passenger versus object ledger")
    if p["reactor_destroyed"] == 0:
        reactor(p, count)
    else:
        require(mine == 1 and p["reactor_destroyed"] == 1, "unexpected reactor phase")
    print("  save", mine, "segment", p["segment"], "score", p["score"],
          "lives", p["lives"], "passengers/rescued", p["passengers"], p["rescued"])
    return p


def check_path(states, *, allow_death=False):
    for old, new in zip(states, states[1:]):
        require(old["entry"] == new["entry"] == 0 and
                0 <= old["score"] <= new["score"] and old["total_kills"] <= new["total_kills"],
                "outgoing score or kill ledger")
        require(old["rescued"] == new["rescued"] == 0 and
                old["passengers"] <= new["passengers"], "outgoing hostage credit")
        require(old["reactor_destroyed"] <= new["reactor_destroyed"], "reactor phase reversed")
        require(total_time(new) >= total_time(old) and
                total_time(new)-total_time(old) == level_time(new)-level_time(old),
                "outgoing clock projection")
        require(new["lives"] == old["lives"] or
                (allow_death and new["lives"] == old["lives"]-1), "unexpected life change")
        require(new["hostage_objects"].items() <= old["hostage_objects"].items(),
                "hostage identity changed or reappeared")
        require(new["keys"].items() <= old["keys"].items(), "key identity changed or reappeared")


def check_t_death(states):
    base, deeper, got, respawn = (states["T/A/"+x] for x in
                                   ("base.SG1", "deeper.SG5", "got.SG6", "R.SG7"))
    require((base["score"], base["lives"], base["flags"], base["segment"]) == (0, 3, 0, 0),
            "fresh Trainee base")
    require((deeper["score"], deeper["flags"], len(deeper["keys"])) == (500, 0, 1) and
            (got["score"], got["flags"], len(got["keys"])) == (500, 4, 0), "key acquisition")
    # Existing quiet respawn comparator: observed stable key and zero carried passengers.
    result = compare(got, respawn, 0, 285, list(got["hostage_objects"]))
    require(respawn["segment"] == 0 and respawn["lives"] == 2 and respawn["score"] == 500,
            "T respawn endpoint")
    require(got["hostage_objects"] == respawn["hostage_objects"], "hostage identity at respawn")
    print("PASS T pre-death / respawn", result)
    blast, first, both, common = (states["T/A/"+x] for x in
                                  ("blast.SG9", "first.SG9", "both.SG9", "C.SG9"))
    require([(p["score"], p["passengers"], len(p["hostage_objects"]), p["rescued"])
             for p in (blast, first, both, common)] ==
            [(900, 0, 2, 0), (1900, 1, 1, 0), (2900, 2, 0, 0), (8200, 2, 0, 0)],
            "T pickup versus campaign ledger")
    require(all(p["lives"] == 2 and p["flags"] == 4 for p in (blast, first, both, common)),
            "T survivor life or key ledger")


def bounded_handoff(common, old, new, row, skill):
    """Reuse strict handoff with only the shield field projected from its observed row.

    The saved X is not the final shield snapshot; the screen supplies its integer
    floor, not the exact raw value. This is a bounded compatibility check, not an
    independent measurement of the missing raw shield value.
    """
    require(common["reactor_destroyed"] == old["reactor_destroyed"] == 1 and
            new["reactor_destroyed"] == 0, "reactor phases")
    for field in ("entry", "score", "lives", "flags", "passengers", "rescued",
                  "total_kills", "level_kills", "hostage_objects"):
        require(old[field] == common[field], "C/X continuation differs: "+field)
    require(len(row) == 7, "missing bonus row")
    factor = 10*(skill+1)
    require(row[0] >= 0 and row[0] % factor == 0, "shield bonus quantization")
    shield_floor = row[0] // factor
    require(0 <= shield_floor <= old["shields"]//Q < 100 and
            0 <= old["shields"]-shield_floor*Q < 10*Q,
            "shield floor incompatible with bounded final reduction")
    # The next-mine minimum is 100; every admissible final raw shield in
    # [floor, floor+1) yields exactly the same new-mine minimum.
    projected = dict(old, shields=shield_floor*Q)
    result = handoff(common, projected, new, row, skill, (64, 2))
    print("PASS bounded settlement", result, "X raw shield", old["shields"],
          "screen-implied integer shield", shield_floor, "X-to-screen raw net reduction interval",
          (max(0, old["shields"]-((shield_floor+1)*Q-1)), old["shields"]-shield_floor*Q))
    return result


def exact_anchors(m, prior):
    for dest, source in (
            ("H/A/seed.SG0", "H/Anflug/shoot.SG4"),
            ("H/B/seed.SG0", "H/A/C.SG1"),
            ("T/B/seed.SG0", "T/A/C.SG9")):
        require(m[dest] == m[source], "exact internal seed mismatch: "+dest)
    require(m["H/Anflug/seed.SG0"] == prior["A/R.SG2"], "collateral A/R seed mismatch")


def verify(m, prior, *, negatives=False):
    exact_anchors(m, prior)
    pairs = {
        "H": (2, "H/A/C.SG1", ("H/A/X.SG2", "H/B/X.SG1"), ("H/A/N.SG3", "H/B/N.SG2")),
        "T": (0, "T/A/C.SG9", ("T/A/X.SG9", "T/B/X2.SG2"), ("T/A/N.SG9", "T/B/N.SG3")),
    }
    expected = {"H/Anflug/"+x for x in H_APPROACH}
    expected |= {"H/A/"+x for x in ("seed.SG0", "C.SG1", "X.SG2", "N.SG3")}
    expected |= {"H/B/"+x for x in ("seed.SG0", "X.SG1", "N.SG2")}
    expected |= {"T/A/"+x for x in T_ROUTE}
    expected |= {"T/B/"+x for x in ("seed.SG0", "X.SG1", "X2.SG2", "N.SG3")}
    require(expected == {name for name in m if name.startswith(("H/", "T/")) and ".SG" in name},
            "H/T snapshot coverage")
    states = {}
    for case, (skill, c, xs, ns) in pairs.items():
        print(case)
        names = {name for name in m if name.startswith(case+"/") and ".SG" in name}
        for name in sorted(names):
            states[name] = decode(m[name], 2 if name in ns else 1, skill, m[c])
        rows = [tuple(map(int, x.split())) for x in m[case+"/screens.txt"].decode("ascii").splitlines()]
        require(rows == [SCREEN_ROWS[case]]*2, "independent screenshot rows differ")
        require(m[case+"/A/bonus.png"] == m[case+"/B/bonus.png"], "bonus pictures differ")
        common = states[c]
        require((common["score"], common["lives"], common["passengers"], common["rescued"]) ==
                ((7200, 1, 0, 0) if case == "H" else (8200, 2, 2, 0)), "common ledger")
        for x, n, row in zip(xs, ns, rows):
            result = bounded_handoff(common, states[x], states[n], row, skill)
            require(result["credited_passengers"] == (0 if case == "H" else 2), "passenger credit")
            require(states[n]["segment"] == 326 and states[n]["rescued"] == (0 if case == "H" else 2),
                    "next mine arrival")
    hnames = ["H/Anflug/"+x for x in H_APPROACH] + ["H/A/seed.SG0", "H/A/C.SG1", "H/A/X.SG2"]
    check_path([states[x] for x in hnames])
    collateral = decode(prior["C.SG1"], 1, 2, prior["A/R.SG2"])
    hseed = states[hnames[0]]
    require((collateral["score"], hseed["score"], collateral["lives"], hseed["lives"],
             collateral["total_kills"], hseed["total_kills"]) == (1200, 1400, 2, 1, 5, 6),
            "collateral seed ledger")
    require(reactor(collateral, 285) == reactor(hseed, 285) and
            collateral["hostage_objects"] == hseed["hostage_objects"], "collateral identity")
    tnames = ["T/A/"+x for x in T_ROUTE[:-1]]
    check_path([states[x] for x in tnames], allow_death=True)
    require(sum(states[b]["lives"] < states[a]["lives"] for a,b in zip(tnames, tnames[1:])) == 1,
            "not exactly one T death")
    check_t_death(states)
    check_path([states["T/B/"+x] for x in ("seed.SG0", "X.SG1", "X2.SG2")])
    check_path([states["H/B/"+x] for x in ("seed.SG0", "X.SG1")])
    for name in SHOTS:
        require(m[name].startswith(b"\x89PNG\r\n\x1a\n"), "missing screenshot header")
    # Compare only the recorded common first steering leg, not all inputs/ticks.
    for case, marker in (("H", "get:1:C"), ("T", "get:9:C")):
        a = m[case+"/A/inputs.txt"].decode("ascii").split()
        b = m[case+"/B/inputs.txt"].decode("ascii").split()
        require(a[a.index(marker)+1:a.index("shot:X")] ==
                b[b.index("shot:loaded")+1:b.index("shot:X")], "reported first exit steering")
    print("PASS", len(states), "H/T snapshots, four exact seed links, four bounded handoffs, one T death")
    if negatives:
        negative_controls(m, prior, states)
    return states


def negative_controls(m, prior, s):
    def reject(fn, expected):
        try:
            fn()
        except ValueError as exc:
            require(expected in str(exc), "wrong negative rejection: "+str(exc))
        else:
            raise AssertionError("accepted negative: "+expected)
    c, x, n = (s["T/A/"+a] for a in ("C.SG9", "X.SG9", "N.SG9"))
    row = SCREEN_ROWS["T"]
    for field, value, message in (
        ("rescued", 4, "hostage credit or passenger reset"),
        ("passengers", 2, "hostage credit or passenger reset"),
        ("score", 12231, "entry/current score"),
        ("hostages", 6, "hostage denominator"),
        ("lives", 1, "lives differ"),
    ):
        reject(lambda: bounded_handoff(c,x,dict(n, **{field:value}),row,0), message)
    reject(lambda: bounded_handoff(c,x,n,(541,*row[1:]),0), "shield bonus quantization")
    reject(lambda: bounded_handoff(c,x,n,(580,*row[1:]),0), "shield floor incompatible")
    reject(lambda: bounded_handoff(c,x,n,(*row[:2],0,*row[3:]),0), "observed bonus differs: hostage")
    reject(lambda: exact_anchors(dict(m, **{"T/B/seed.SG0":m["T/A/X.SG9"]}),prior),
           "exact internal seed mismatch")
    reject(lambda: check_t_death(dict(s, **{"T/A/R.SG7":dict(s["T/A/R.SG7"],flags=0)})),
           "cleared ship flags or retained flags")
    # Low-skill arithmetic controls independent from private files.
    p = dict(score=8200,entry=0,shields=54*Q,energy=98*Q,passengers=2,hostages_level=2)
    require(settled(p,0)==row and settled(p,1)[3]==0 and settled(p,2)[3]==4100,
            "source-derived skill gate")
    print("PASS 10 negative in-memory controls and Trainee/Rookie/Hotshot skill gate")


def contact_sheet(m, path):
    from PIL import Image, ImageDraw
    # The first four pictures are kept at twice native resolution for reading the rows.
    width, height, cols = 640, 425, 2
    sheet = Image.new("RGB",(width*cols,height*((len(SHOTS)+cols-1)//cols)),"white")
    draw=ImageDraw.Draw(sheet)
    for i,name in enumerate(SHOTS):
        with Image.open(BytesIO(m[name])) as img:
            img=img.convert("RGB")
            img.thumbnail((width,height-23))
            img=img.resize((width, min(height-23,round(width*img.height/img.width))),Image.Resampling.NEAREST)
            x,y=i%cols*width,i//cols*height
            sheet.paste(img,(x,y+20))
            draw.text((x+4,y+3),name,fill="black")
    sheet.save(path)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--supplement",type=Path,required=True)
    parser.add_argument("--collateral",type=Path,required=True)
    parser.add_argument("--negative-controls",action="store_true")
    parser.add_argument("--private-contact-sheet",type=Path)
    args=parser.parse_args()
    try:
        m=archive_members(args.supplement,max_members=400)
        prior=archive_members(args.collateral)
        catalog={r["archive"]:(int(r["entries"]),r["sha256"]) for r in
                 csv.DictReader(StringIO(m["Bisherige-Archive.tsv"].decode("ascii")),delimiter="\t")}
        require(catalog[args.collateral.name] == (len(prior),sha256(args.collateral.read_bytes()).hexdigest()),
                "collateral catalog mismatch")
        print("PASS manifest payloads",len(m),len(prior))
        verify(m,prior,negatives=args.negative_controls)
        if args.private_contact_sheet:
            contact_sheet(m,args.private_contact_sheet)
        print("No game execution, exact-final-shield, timing, complete validity, or provenance claim.")
    except (ValueError, KeyError, OSError, BadZipFile) as exc:
        parser.exit(1,"FAIL: "+str(exc)+"\n")


if __name__=="__main__":
    main()
