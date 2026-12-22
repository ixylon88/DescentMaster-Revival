#!/usr/bin/env python3
"""Read-only D1 state-table extraction and bounded phase witnesses."""
import argparse
from collections import Counter
import ctypes as C
from dataclasses import dataclass, replace
from itertools import product
from pathlib import Path
import re
import subprocess
from xml.sax.saxutils import escape

from verify_d1_awareness_history import Q, decay, deliver
from verify_d1_player_weapon_relation import REV

BLOBS = {
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/AISTRUCT.H": "e21563cfd7e3e5839e3c2672674fed3ff620916b",
    "MAIN/AI.H": "30a83719971fb9d778b126e0336b6e14640c4825",
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/ROBOT.H": "348df42c7122178906a5cd9ca2f56ad3f080a4d8",
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
}
NONE, REST, SRCH, LOCK, FLIN, FIRE, RECO, ERR = range(8)
NAMES = ("NONE", "REST", "SRCH", "LOCK", "FLIN", "FIRE", "RECO", "ERR")
SHORT = ("N", "R", "S", "L", "Fl", "Fi", "Re", "!")
SYMBOLS = {"AIS_"+name: i for i, name in enumerate(NAMES[:7])}
SYMBOLS["AIS_ERR_"] = ERR


def probe(source):
    def git(*args):
        return subprocess.check_output(["git", "-C", str(source), *args]).decode().strip()
    assert git("rev-parse", "HEAD") == REV
    for name, blob in BLOBS.items():
        assert git("rev-parse", f"HEAD:{name}") == blob, name
        assert git("hash-object", name) == blob, name
    header = (source/"MAIN/AISTRUCT.H").read_text(encoding="latin1")
    ai = (source/"MAIN/AI.C").read_text(encoding="latin1")
    for sym, value in {**SYMBOLS, "AI_MAX_STATE": 7, "AI_MAX_EVENT": 4,
                       "PA_NEARBY_ROBOT_FIRED": 1, "PA_WEAPON_WALL_COLLISION": 2,
                       "PA_PLAYER_COLLISION": 3, "PA_WEAPON_ROBOT_COLLISION": 4}.items():
        assert re.search(r"^#define\s+"+sym+r"\s+"+str(value)+r"\b", header, re.M), sym
    assert re.search(r"^#define\s+AIS_MAX\s+8\b", ai, re.M)
    raw = ai.split("byte Ai_transition_table", 1)[1].split("};", 1)[0]
    raw = re.sub(r"//[^\n]*|/\*.*?\*/", "", raw, flags=re.S)
    tokens = re.findall(r"\bAIS_[A-Z_]+\b", raw)
    assert len(tokens) == 196
    flat = [SYMBOLS[t] for t in tokens]
    table = tuple(tuple(tuple(flat[49*e+7*c:49*e+7*c+7])
                        for c in range(7)) for e in range(4))
    print(f"{len(BLOBS)} pinned source blobs and working files match; 4*7*7 entries extracted")
    return table


def reduced(a, c, g):
    """Derived decision rules, independently checked against all source cells."""
    if g == NONE:
        return ERR
    if a == 4:
        return FLIN
    if c == FLIN:
        if g == FLIN:
            return LOCK
        if a == 3:
            return FLIN
        if a == 2:
            return FLIN if g in (FIRE, RECO) else LOCK
        if g == REST:
            return REST
    if c == FIRE:
        if a == 1 and g in (REST, SRCH, LOCK):
            return FIRE
        if a != 1 and g in (REST, FLIN):
            return REST if g == REST else LOCK
    if c == RECO and g == RECO:
        return FIRE
    return LOCK if g in (REST, SRCH, LOCK) else g


@dataclass(frozen=True)
class Local:
    c: int
    g: int
    a: int
    t: int
    n: int  # relative fire clock


def age(s, f):
    a, t = decay((s.a, s.t), f)
    return replace(s, a=a, t=t, g=REST if s.a == 0 else s.g)


def entry(s, f, skip, boss, far, group0_ready):
    """Supplied far branch or near gun-zero completion; no intervening routines."""
    if skip:
        return s
    if s.g == FLIN and s.n < 0:
        s = replace(s, g=FIRE)
    if s.n > -8*Q:
        s = replace(s, n=s.n-f)
    s = age(s, f)
    if s.g == s.c == FLIN:
        s = replace(s, g=LOCK)
    if far or group0_ready:
        s = replace(s, c=s.g)
    if boss:
        s = replace(s, c=FIRE if s.c == FLIN else s.c,
                    g=FIRE if s.g == FLIN else s.g)
    return s


def request_fire(s, v, dot, cloaked):
    if v >= 1:
        if dot >= 7*Q//8 or cloaked:
            if s.g in (NONE, REST, SRCH, LOCK):
                s = replace(s, g=FIRE)
                if s.a <= 1:
                    s = replace(s, a=1, t=3*Q)
        elif dot >= Q//2 and s.g in (NONE, REST, SRCH):
            s = replace(s, g=LOCK)
    return s


def sliced(a, d, since, station_exception):
    if a >= 3:
        return False
    if d > 250*Q and since <= 2*Q:
        return True
    if station_exception:
        return False
    return (d > 150*Q and since <= Q) or (d > 100*Q and since <= Q//2)


def late(s, v, animated, guns, brain, dot, lookup):
    """Reached post-mode tail, before called turn/firing routines."""
    if v == 2 and s.a == 0:
        s = replace(s, a=3)  # notably no timer write
    if not animated:
        s = replace(s, c=s.g)
    assert 0 <= s.c < 7 and 0 <= s.g < 7 and 0 <= s.a <= 4
    if s.a:
        raw = lookup(s.a, s.c, s.g)
        s = replace(s, g=REST if raw == ERR else raw,
                    c=REST if s.c == NONE else s.c,
                    a=3 if s.a == 4 else s.a,
                    t=3*Q if s.a == 4 else s.t)
    latch = tuple(FIRE if i < guns and s.g == FIRE else RECO for i in range(10))
    if s.n < 0 and s.g == FIRE:
        s = replace(s, c=FIRE)
    dispatch = None if brain or s.g == FLIN else s.c
    if dispatch == NONE and dot >= Q//2 and s.g == REST:
        s = replace(s, g=SRCH)
    elif dispatch == REST and s.g == REST and s.n <= 0 and v:
        s = replace(s, g=FIRE)
    return s, latch, dispatch


def table_witness(table):
    for a, c, g in product(range(1,5), range(7), range(7)):
        assert table[a-1][c][g] == reduced(a,c,g), (a,c,g)
    all_outputs = Counter()
    for a, plane in enumerate(table, 1):
        counts = Counter(NAMES[x] for row in plane for x in row)
        assert counts["ERR"] == 7
        all_outputs.update(counts)
        print(f"awareness {a}: {dict(sorted(counts.items()))}")
    assert all_outputs["ERR"] == 28 and "NONE" not in all_outputs and "SRCH" not in all_outputs
    assert all(table[e][c] == table[0][0] for e in range(3) for c in range(4))
    print("196 rule/source comparisons; total", dict(sorted(all_outputs.items())))
    print("ERR only for goal NONE; no table output NONE or SEARCH")


def phase_witness(table):
    lookup = lambda a,c,g: table[a-1][c][g]
    count = 0
    for c,g,a,v,animated,n,guns,brain,dot in product(
            range(7),range(7),range(5),range(3),(False,True),
            (-1,0,1),(0,2,8),(False,True),(Q//2-1,Q//2)):
        s = Local(c,g,a,1,n)
        result = late(s,v,animated,guns,brain,dot,lookup)
        assert result == late(s,v,animated,guns,brain,dot,reduced)
        out, labels, dispatch = result
        assert out.c in range(7) and out.g in range(7) and out.a in range(4)
        assert labels[guns:] == (RECO,)*(10-guns)
        assert dispatch is None or dispatch in range(7)
        count += 1
    print(f"{count} reached-tail combinations against reduced rules")

    f = 1092
    raw = Local(LOCK,LOCK,4,f,1)
    expiring = entry(raw,f,False,False,False,False)
    surviving = entry(replace(raw,t=f+1),f,False,False,False,False)
    assert late(expiring,0,True,2,False,0,lookup)[0].g == LOCK
    assert late(surviving,0,True,2,False,0,lookup)[0] == Local(LOCK,FLIN,3,3*Q,1-f)
    # Type 4 can be manufactured by visible fleeing, without a hit.
    fleeing = replace(Local(LOCK,LOCK,0,0,1),a=4)
    assert late(fleeing,1,True,2,False,0,lookup)[0] == Local(LOCK,FLIN,3,3*Q,1)
    sight = late(Local(LOCK,LOCK,0,0,1),2,True,2,False,0,lookup)[0]
    assert sight == Local(LOCK,LOCK,3,0,1)
    assert age(sight,f) == Local(LOCK,LOCK,2,2*Q,1)
    # Equal-strength global delivery does not refresh; local request can.
    assert deliver((1,1),1) == (1,1)
    assert request_fire(Local(LOCK,LOCK,1,1,0),1,7*Q//8,False) == Local(LOCK,FIRE,1,3*Q,0)
    # Entry checks pre-decrement negative clock; late force checks post-decrement clock.
    assert entry(Local(LOCK,FLIN,1,Q,0),f,False,False,False,False).g == FLIN
    assert entry(Local(LOCK,FLIN,1,Q,-1),f,False,False,False,False).g == FIRE
    assert entry(raw,f,True,False,False,True) == raw
    # Far/nonanimating copy can precede a newly selected goal.
    assert late(Local(REST,LOCK,4,Q,1),0,False,2,False,0,lookup)[0] == Local(LOCK,FLIN,3,3*Q,1)
    # A boss can have a new FLIN goal written after its earlier suppression.
    boss = entry(Local(FLIN,FLIN,4,Q,10*Q),f,False,True,False,False)
    assert boss.c == FIRE
    assert late(boss,0,True,2,False,0,lookup)[0].g == FLIN
    # REST dispatcher can write FIRE after the earlier all-gun label update.
    post, labels, dispatch = late(Local(REST,REST,0,0,0),1,True,2,False,0,lookup)
    assert post.g == FIRE and labels == (RECO,)*10 and dispatch == REST
    # NONE can produce SEARCH in the later dispatcher, not the table.
    assert late(Local(NONE,REST,0,0,0),0,True,2,False,Q//2,lookup)[0].g == SRCH
    # Type 4 goal NONE: table ERR -> REST, but event consumed regardless.
    assert late(Local(NONE,NONE,4,0,1),0,True,2,False,0,lookup)[0] == Local(REST,REST,3,3*Q,1)
    print("Explicit phase witnesses: expiry, synthetic awareness, timer/label order, boss and ERR")

    cases = 0
    for a,d,t,station in product(range(5),
            tuple(x*Q+e for x in (100,150,250) for e in (-1,0,1)),
            tuple(x+e for x in (Q//2,Q,2*Q) for e in (-1,0,1)),(False,True)):
        expected = a < 3 and any(d>limit and t<=hold
            for limit,hold in ((250*Q,2*Q),) + (() if station else ((150*Q,Q),(100*Q,Q//2))))
        assert sliced(a,d,t,station) == expected
        cases += 1
    print(f"{cases} strict distance/time-slice boundary cases")
    cases = 0
    for g,a,v,dot,cloak in product(range(7),range(5),range(3),
            (Q//2-1,Q//2,Q//2+1,7*Q//8-1,7*Q//8,7*Q//8+1),(False,True)):
        actual = request_fire(Local(REST,g,a,1,0),v,dot,cloak)
        fires = v>0 and (dot>=7*Q//8 or cloak) and g<=LOCK
        locks = v>0 and not cloak and Q//2<=dot<7*Q//8 and g<=SRCH
        promote = fires and a<=1
        assert actual == Local(REST,FIRE if fires else LOCK if locks else g,
                               1 if promote else a,3*Q if promote else 1,0)
        cases+=1
    print(f"{cases} local firing-goal boundary cases")


def c89_witness(path):
    if path is None:
        print("C89 state-domain comparison skipped (no --ai-library)")
        return
    class Refs(C.Structure):
        _fields_ = [("objects", C.c_ubyte*44), ("points", C.c_ubyte*313),
                    ("steps", C.c_ubyte*313)]
    lib = C.CDLL(str(path.resolve()))
    lib.dms_d1_ai_object.argtypes = [C.POINTER(Refs), C.c_uint, C.POINTER(C.c_ubyte)]
    lib.dms_d1_ai_object.restype = C.c_int
    lib.dms_d1_ai_local.argtypes = [C.POINTER(Refs), C.c_uint, C.POINTER(C.c_ubyte)]
    lib.dms_d1_ai_local.restype = C.c_int
    r = Refs()
    obj = (C.c_ubyte*264)()
    obj[4],obj[10],obj[158] = 2,1,0x80
    for c,g in product(range(256), repeat=2):
        obj[160],obj[161] = c,g
        before = bytes(obj)
        assert bool(lib.dms_d1_ai_object(C.byref(r),0,obj)) == (c<7 and g<7)
        assert bytes(obj)==before
    local = (C.c_ubyte*184)()
    # First valid pair marked slot zero; slot one is unreferenced.
    for a, idx in product(range(256), (0,1)):
        local[0] = a
        before = bytes(local)
        assert bool(lib.dms_d1_ai_local(C.byref(r),idx,local)) == (idx==1 or a<=4)
        assert bytes(local)==before
    print("65536 C89 current/goal byte pairs and 512 local awareness encodings; records unchanged")


def figure(table, directory):
    directory.mkdir(parents=True, exist_ok=True)
    colors = {ERR:"#e2e8f0",REST:"#e0e7ff",LOCK:"#dbeafe",FLIN:"#fde5ab",
              FIRE:"#bbf7d0",RECO:"#ddd6fe"}
    content = ['<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="850" viewBox="0 0 1200 850">',
               '<rect width="1200" height="850" rx="18" fill="#f8fafc"/>',
               '<g font-family="DejaVu Sans, sans-serif" fill="#17283c">']
    def txt(x,y,s,size=16,bold=False,anchor="start"):
        content.append(f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{700 if bold else 400}" text-anchor="{anchor}">{escape(s)}</text>')
    def rect(x,y,w,h,fill,stroke="#cbd5e1",r=5):
        content.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{fill}" stroke="{stroke}"/>')
    txt(30,40,"Die KI-Zustandsübergangstabelle: 4 × 7 × 7",28,True)
    txt(30,67,"Zeile = aktueller Zustand · Spalte = Zielzustand · Zelle = neuer Zielzustand",17)
    headings=("1 – Schuss in der Nähe","2 – Treffer in der Nähe","3 – Zusammenstoß / Sicht","4 – Robotertreffer-Awareness")
    for a in range(4):
        x=30+(a%2)*580; y=90+(a//2)*335
        rect(x,y,550,315,"#ffffff",r=12)
        txt(x+18,y+28,headings[a],20,True)
        for i in range(7):
            txt(x+129+i*57,y+61,SHORT[i],16,True,"middle")
            txt(x+65,y+88+i*32,SHORT[i],16,True,"middle")
        for c,g in product(range(7),repeat=2):
            out=table[a][c][g]; xx=x+103+g*57; yy=y+70+c*32
            rect(xx,yy,52,29,colors[out],"#dae2ec",4)
            txt(xx+26,yy+20,SHORT[out],16,True,"middle")
    for i, (sym,desc) in enumerate(((REST,"Ruhe"),(LOCK,"Fixieren"),(FLIN,"Zusammenzucken"),
            (FIRE,"Feuer"),(RECO,"Rückstoß"),(ERR,"Fehler → Ruhe"))):
        x=30+i*190
        rect(x,772,32,28,colors[sym])
        txt(x+16,792,SHORT[sym],15,True,"middle")
        txt(x+39,791,desc,14)
    txt(30,825,"N = NONE, S = SEARCH. Beide kommen als Eingaben vor, aber niemals als Tabellenausgabe.",16)
    content.append("</g></svg>")
    (directory/"d1-robot-state-table.svg").write_text("\n".join(content)+"\n",encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--ai-library", type=Path)
    parser.add_argument("--figure-dir", type=Path)
    args = parser.parse_args()
    table = probe(args.source)
    table_witness(table)
    phase_witness(table)
    c89_witness(args.ai_library)
    if args.figure_dir:
        figure(table,args.figure_dir)
    print("PASS: bounded robot transition-table and phase witnesses")


if __name__ == "__main__":
    main()
