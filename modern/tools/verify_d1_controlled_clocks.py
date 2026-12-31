#!/usr/bin/env python3
"""Read-only, bounded I1 timing and I2 restore audit; no DOS code execution."""
import argparse
import csv
import json
from io import StringIO
from pathlib import Path
import re
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

from inspect_d1_layout import Cursor, FIXED_END
from verify_d1_i1_replay import end_row, table
from verify_d1_retail_bonus_pair import PLAYER, require
from verify_d1_retail_normal_handoff import archive_members, Q
from verify_d1_retail_respawn import read_state
from verify_d1_runtime_evidence import blob, decode_trace, manifest, player_position, sha, verify_pinned

ROLES = ("ref", "alias", "link", "ai", "fvi", "ai-fvi", "game",
         "ai-game", "fvi-game", "idle", "armed", "wit")
LANES = ("ref", "wit", "A", "B", "C", "D", "E", "F")
ZERO = "00"*34
PRESS = "00"*26 + "0101" + "00"*6
COUNTS = ("level_kills", "total_kills", "level_robots", "total_robots", "rescued", "hostages")
LEDGER = ("level", "skill", "lives", "entry", "score", "counts")
I0 = ("I0/RESULT.json", "I0/SOURCE.json", "I0/WITNESS.json")
WIN_TOOLS = {
    "bonus_pair.py": "46d69eac4e44236a265b4091b9770c2b818a6657",
    "checkpoint.py": "401d5f44790eeaf043e88c968712f68f2d49c04c",
    "clock_checks.py": "c8c3a22053cefd3bd8b3cd46a16d8ede1649ae63",
    "clock_trials.py": "34f2c7e64b387ad872421730bd28a4f7e2f68fd7",
    "flight_report.py": "889ef7bbcc8c45e1c7a6404b5b4ecb4ca9903c5a",
    "i1_alignment.py": "964651d201e9d0e0a601e5987e7f381080edce23",
    "i1_links.py": "bdd9d831052020d1d825dc19c7f8a90e0ae36d3e",
    "i1_timing.py": "e4c27f9d3a940632680ac0a5cc7936bd68dac55d",
    "mine_handoff.py": "f412bd589643e592f2222265b9ac9e1262e23fb1",
    "witness_report.py": "f37ba5c6fa7458fcf1b84219610ba1ea58e2b4c9",
}


def projection(data, level):
    """Independently decode player/bolt fields from exact DGSS v7 layout."""
    segments = {1: 285, 2: 403}[level]
    p = read_state(data, level, 2, segments)
    require(data[PLAYER+16:PLAYER+20] == b"\0"*4, "expected player slot zero")
    slot, x, y, z = player_position(data, p)
    count, start = Cursor(data, FIXED_END).counted(350, 264)
    signature = struct.unpack_from("<i", data, start)[0]
    bolts = []
    for i in range(1, count):
        o = start+i*264
        if data[o+4] == 5 and data[o+5] == 0 and data[o+10] == 9:
            if struct.unpack_from("<hhi", data, o+158) == (4, 0, signature):
                bolts.append([i, struct.unpack_from("<i", data, o)[0],
                              struct.unpack_from("<i", data, o+166)[0]])
    require(p["hours_level"] == p["hours_total"] == 0, "outside first-hour scope")
    return dict(level=level, skill=2, lives=p["lives"], entry=p["entry"], score=p["score"],
                game=p["game_time"], local=p["time_level"], total=p["time_total"],
                counts=[p[k] for k in COUNTS], shields=p["shields"], energy=p["energy"],
                segment=slot, xyz=[x,y,z], bolts=bolts, primary=p["selected"][0])


def match(row, projection):
    return all(row[k] == v for k,v in projection.items())


def sub(m, prefix):
    return {k[len(prefix)+1:]:v for k,v in m.items() if k.startswith(prefix+"/")}


def repeat(m, prefixes):
    runs = [sub(m, p) for p in prefixes]
    a,b,c = runs
    require(a == b and {"samples.json", "symbols.json"} <= a.keys(),
            "sampled repeats differ")
    require({k:v for k,v in a.items() if k not in ("samples.json","symbols.json")} == c,
            "blind exports differ")
    require(a["STATUS.TXT"] == b"OK\r\n" or a["STATUS.TXT"].strip() == b"OK", "DOS exit")
    require(all(v.startswith(b"\x89PNG\r\n\x1a\n") for k,v in a.items() if k.endswith(".png")),
            "PNG signature")
    nodes = json.loads(a["post.json"])["nodes"]
    sizes = {n["name"]:n["size"] for n in nodes}
    require(len(sizes) == len(nodes), "duplicate drive listing")
    for n in ("STATUS.TXT","D1WIT.TSV","COMPARE.SG1","DESCENT.HI"):
        if n in a:
            require(sizes[n] == len(a[n]), "drive export length")
    # COMPARE.SG1 may also be an input in D/F.
    require(("D1WIT.TSV" in sizes) == ("D1WIT.TSV" in a), "trace presence")
    return a


def schedule(run):
    waits = json.loads(run["schedule.json"])
    delays = []
    for stage, group in json.loads(run["inputs.json"]):
        for word in group.split():
            if word.isdigit():
                delays.append(int(word))
            elif word not in ("read", "+alt", "-alt"):
                key, hold, gap = word.split(":")
                delays.extend((int(hold),int(gap)))
    require(delays == [w[0] for w in waits], "declared route timing mismatch")
    require(all(len(w)==3 and all(type(v) is int and v>0 for v in w) for w in waits),
            "invalid virtual wait")
    require(all(b[1]-a[1]==b[0] for a,b in zip(waits,waits[1:])), "virtual clock skipped boundary")
    return [w[:2] for w in waits]


def rows(run):
    data = json.loads(run["samples.json"])
    require(data and data[0]["frame"] == data[0]["dt"] == 0, "missing initial state")
    require(all(re.fullmatch("[0-9a-f]{68}", r["controls"]) for r in data), "control bytes")
    require(all(b["ms"]>a["ms"] and b["frame"]-a["frame"] in (0,1)
                for a,b in zip(data,data[1:])), "sample order")
    return data


def advances(data, jump=None):
    """One clock advance per sampled transition, except an explicitly scoped restore."""
    changes=[]
    skipped=[]
    for i,(a,b) in enumerate(zip(data,data[1:]),1):
        delta=b["game"]-a["game"]
        if not delta:
            continue
        if jump is not None and b["game"]==jump and delta!=b["dt"]:
            skipped.append(i)
        else:
            require(delta==b["dt"] and Q//150<=delta<=Q//5, "unexpected clock advance")
            changes.append(b)
    require(len(skipped)==int(jump is not None),"restore jump cardinality")
    return changes,skipped


def frames(data):
    changes,_=advances(data)
    result={}
    for r in changes:
        t=r["timing"]
        require(r["frame"] not in result and t["turbo"]==0 and t["raw"]>0
                and r["dt"]==max(Q//150,min(t["raw"],Q//5)), "raw/applied clock mismatch")
        result[r["frame"]]=r
    require(all(n in result and result[n]["controls"]==ZERO for n in range(1,13)),
            "missing neutral early frame")
    return result


def first_change(a,b,field):
    return next((n for n in sorted(a.keys()|b.keys())
                 if n not in a or n not in b or field(a[n])!=field(b[n])),None)


def description_delta(a,b):
    require(len(a)==len(b) and a[:8]==b[:8] and a[28:]==b[28:], "non-title save difference")
    n=a[8:28].find(b"\0")
    require(n>=0 and b[8:28].find(b"\0")==n and a[8:8+n]==b[8:8+n],
            "different visible title")
    offsets=[i for i in range(8,28) if a[i]!=b[i]]
    require(all(i>8+n for i in offsets),"difference not after NUL")
    return offsets


def timing(m,c,prior,pinned,tmp):
    require(all(m[n]==c[n]==prior[n] for n in I0), "I0 report mismatch")
    require(m["COMPARE.SG0"]==c["I1/COMPARE.SG0"]==prior["I1/COMPARE.SG0"],"different I1 seeds")
    require(m["runtime.json"]==c["runtime.json"],"different virtual clock runtime")
    env=json.loads(m["runtime.json"])
    require((env["node"],env["python"],env["emulators"],env["pngjs"],env["reads_per_ms"],
             env["timezone"])==("v24.24.0","3.12.16","8.5.3","7.0.0",8,"UTC"),"runtime pin")
    programs=json.loads(m["links.json"])
    progs=programs["programs"]
    require(set(progs)==set(ROLES) and progs["ref"]==progs["alias"] and
            len({p["sha256"] for p in progs.values()})==11,"program identities")
    require(progs["idle"]["size"]==progs["armed"]["size"]
            and len(programs["selector_differences"])==2 and
            all(d[1:]==[7,8] for d in programs["selector_differences"]),"selector difference report")
    seed=m["COMPARE.SG0"]
    seed_p=projection(seed,1)
    runs, data, series = {},{},{}
    ref_input=manifest(prior["I1/ref1/start.sha256"])
    config=prior["I1/ref1/session.conf"]
    require(b"cycles=fixed 32000\n" in config,"not fixed cycle profile")
    for role in ROLES:
        a=repeat(m,[f"{role}/{n}" for n in ("1","2","blind")])
        exe="DESCREF.EXE" if role=="ref" else "DESCWIT.EXE"
        expected={k:v for k,v in ref_input.items() if k!="DESCREF.EXE"}
        expected[exe]=progs[role]["sha256"]
        require(expected==manifest(a["start.sha256"]) and expected["COMPARE.SG0"]==sha(seed)
                and a["session.conf"]==config.replace(b"DESCREF.EXE",exe.encode()),"timing start/config")
        require(a["inputs.json"]==prior["I1/ref1/inputs.json"] and
                schedule(a)==schedule(runs["ref"] if runs else a),"I1 route changed")
        r=rows(a); f=frames(r)
        end=projection(a["COMPARE.SG1"],1)
        require(match(r[0],seed_p) and any(match(x,end) for x in r if x["game"]==end["game"]),
                "timing endpoint/save projection")
        require(all(x["timing"]["pickup"]==[7,7] and x["timing"]["robot"][:3]==[8,2,3]
                    for x in r),"timing actor identity")
        runs[role],data[role],series[role]=a,r,f
        if "D1WIT.TSV" in a:
            witness=decode_trace(a["D1WIT.TSV"],pinned,tmp)
            require(witness["status"]==("complete_boundary_witness" if role in ("armed","wit")
                                       else "not_reached"),"trace reachability")
    require(data["ref"]==data["alias"] and runs["ref"]["COMPARE.SG1"]==runs["alias"]["COMPARE.SG1"],
            "filename control differs")
    for role in ("ref","wit"):
        older=sub(c,"I1/"+role+"1")
        compact=[]
        for r in data[role]:
            v={k:x for k,x in r.items() if k!="timing"}
            if not compact or any(v[k]!=compact[-1][k] for k in v if k!="ms"):
                compact.append(v)
        require(compact==json.loads(older["samples.json"]),"cross-package sample mismatch")
        require(all(runs[role][k]==v for k,v in older.items() if k not in ("samples.json","symbols.json"))
                and all(json.loads(runs[role]["symbols.json"])[k]==v
                        for k,v in json.loads(older["symbols.json"]).items()),"cross-package export mismatch")
    at=11
    fields=(lambda r:r["timing"]["raw"],lambda r:r["dt"],lambda r:r["game"])
    def contrast(x,y):return tuple(first_change(series[x],series[y],f) for f in fields)
    require(contrast("ref","alias")== (None,None,None) and contrast("alias","link")== (1,2,2)
            and contrast("idle","armed")== (12,12,12) and contrast("armed","wit")== (21,21,21),
            "unexpected control contrasts")
    require([r for r in data["idle"] if r["frame"]<=at]==
            [r for r in data["armed"] if r["frame"]<=at] and
            runs["idle"]["symbols.json"]==runs["armed"]["symbols.json"],"matched selector pre-boundary")
    traces=[runs[k]["D1WIT.TSV"].splitlines() for k in ("armed","wit")]
    require(traces[0][1:]==traces[1][1:],"selected trace payload differs")
    for role,trace in zip(("armed","wit"),traces):
        ctx=list(map(int,trace[2].split(b"\t")))
        point=list(map(int,trace[9].split(b"\t")))
        r=series[role][at]
        require(ctx[6:9]==[at,r["game"],r["dt"]] and point[6:9]==r["xyz"],"trace/sample alignment")
    for a,b in (("link","fvi"),("ai","ai-fvi"),("game","fvi-game"),("ai-game","idle")):
        require(contrast(a,b)==(2,2,2),"FVI-only contrast")
    for a,b in (("link","ai"),("fvi","ai-fvi"),("game","ai-game"),("fvi-game","idle")):
        require(contrast(a,b)==(12,12,12),"AI-only contrast")
    for (a,b),delta in zip((("link","game"),("ai","ai-game"),("fvi","fvi-game"),("ai-fvi","idle")),
                           ([24],[],[24],[25])):
        require(data[a]==data[b] and description_delta(runs[a]["COMPARE.SG1"],runs[b]["COMPARE.SG1"])==delta,
                "game-module comparison differs")
    header=("role","frame","ms","raw","step","game","controls","player_x","player_y","player_z",
            "robot_segment","robot_x","robot_y","robot_z")
    expected=[header]
    for role,f in series.items():
        for n,r in f.items():
            t=r["timing"]
            expected.append(tuple(map(str,(role,n,r["ms"],t["raw"],r["dt"],r["game"],r["controls"],
                                           *r["xyz"],t["robot"][3],*t["robotXYZ"]))))
    require(list(map(tuple,csv.reader(StringIO(m["frames.tsv"].decode()),delimiter="\t")))==expected,
            "derived frame table mismatch")
    ref_end=projection(runs["ref"]["COMPARE.SG1"],1)
    wit_end=projection(runs["wit"]["COMPARE.SG1"],1)
    require(wit_end["game"]-ref_end["game"]==167 and wit_end["shields"]-ref_end["shields"]==-36,
            "unexpected later controlled endpoint difference")
    print("I1 36 runs: sampled repeat and blind shared exports PASS; prior pair exact at old projection")
    print("I1 frame table",len(expected)-1,"observed advances; no invented missing frames")
    for role in ROLES:
        f=series[role]
        print(role, f[1]["timing"]["raw"], f[1]["dt"], f[2]["dt"], f[11]["game"], f[12]["dt"])
    print("I1 game-module isolated save differences: post-NUL offsets 24, none, 24, 25")
    return runs


def restore(c,prior,anchor,late):
    require(c["I2/COMPARE.SG0"]==anchor["A/N.SG4"] and c["I2/Score.SG0"]==late["C.SG4"],
            "retail anchor bytes mismatch")
    runs={}
    for lane in LANES:
        folder="I1/" if lane in ("ref","wit") else "I2/"
        a=repeat(c,[folder+lane+"1",folder+lane+"2","blind/"+lane])
        schedule(a)
        runs[lane]=a
    initial=c["I2/COMPARE.SG0"]
    saved=runs["B"]["COMPARE.SG1"]
    score=c["I2/Score.SG0"]
    require(saved==runs["D"]["COMPARE.SG1"] and score==runs["F"]["COMPARE.SG1"],
            "warm restore slot not byte-identical")
    seed,checkpoint,high=(projection(x,2) for x in (initial,saved,score))
    require((seed["entry"],seed["score"],seed["counts"],seed["lives"])==
            (12075,12075,[0,7,64,103,0,4],2) and
            all(checkpoint[k]==seed[k] for k in LEDGER) and checkpoint["energy"]==seed["energy"]-Q//2
            and checkpoint["game"]-seed["game"]==checkpoint["local"]-seed["local"]>0,
            "I2 snapshot ledger")
    base_manifest=manifest(prior["I1/ref1/start.sha256"])
    cfg=prior["I1/ref1/session.conf"]
    t=checkpoint["game"]; deadline=t+Q//4
    require(t==4342677 and not seed["bolts"] and len(checkpoint["bolts"])==2 and
            all(b[2]==t for b in checkpoint["bolts"]),"saved pair identity")
    aa,bb=rows(runs["A"]),rows(runs["B"])
    a=[r for r in aa if r["game"]==t]; b=[r for r in bb if r["game"]==t]
    require(a and b and a==b[:-1] and aa[:aa.index(a[-1])+1]==bb[:bb.index(a[-1])+1]
            and b[-1]["frame"]==a[-1]["frame"]+1 and
            all(b[-1][k]==v for k,v in a[-1].items() if k not in ("ms","frame")),
            "cancel/save frozen-clock boundary")
    require(match(a[-1],checkpoint) and a[-1]["next"]==deadline,"pending deadline")
    for lane in "ABCDEF":
        r=rows(runs[lane])
        first=checkpoint if lane=="C" else high if lane=="E" else seed
        replacement=checkpoint if lane=="D" else high if lane=="F" else None
        firstbytes=saved if lane=="C" else score if lane=="E" else initial
        expected=dict(base_manifest, **{"COMPARE.SG0":sha(firstbytes)})
        if replacement is not None:
            expected["COMPARE.SG1"]=sha(saved if lane=="D" else score)
        require(manifest(runs[lane]["start.sha256"])==expected and runs[lane]["session.conf"]==cfg
                and "D1WIT.TSV" not in runs[lane] and match(r[0],first),"I2 reference input or start")
        _,jumps=advances(r,replacement["game"] if replacement else None)
        target=checkpoint if lane in "ABCD" else high
        after=max(i for i,x in enumerate(r) if x["game"]==target["game"])
        require(after<len(r)-1 and match(r[after],target) and (not jumps or after>=jumps[0]),
                "missing settled restore/save projection")
        initial_dt=r[after+1]["dt"]
        require(r[after+1]["game"]==target["game"]+initial_dt,"first native step")
        if lane in "DF":
            outgoing=r[jumps[0]-1]
            require(r[after+1]["frame"]==outgoing["frame"] and initial_dt==outgoing["dt"],
                    "warm outgoing frame continuity")
            require(any(x["score"]==0 and x["entry"]==0 for x in r[jumps[0]:after]),
                    "warm intermediate sample absent")
        if lane in "ABCD":
            restored=lane in "CD"
            require(r[after]["last"]==t and r[after]["next"]==(t if restored else deadline),
                    "pending deadline reset/retention")
            changes,_=advances(r[after:])
            presses=[x for x in changes if x["controls"][52:56]!="0000"]
            require(len(presses)==1 and presses[0]["controls"]==PRESS,"primary request")
            press=presses[0]
            require(press["game"]<deadline and press["primary"]==press["dead"]==0
                    and press["energy"]==checkpoint["energy"],"request not in old cooldown")
            at=[x for x in r[after:] if x["game"]==press["game"]][-1]
            old=set(map(tuple,checkpoint["bolts"])); new=set(map(tuple,at["bolts"]))-old
            require(old<=set(map(tuple,at["bolts"])) and len(new)==(2 if restored else 0)
                    and all(b[2]==press["game"] for b in new)
                    and at["energy"]-press["energy"]==(-Q//2 if restored else 0)
                    and at["next"]==deadline and
                    at["last"]==(press["game"] if restored else t),"request consumer mismatch")
            require(all(match(x,{k:checkpoint[k] for k in LEDGER}) for x in r[after:]),"campaign ledger changed")
            print(lane,"first step",initial_dt,"old deadline minus press",deadline-press["game"],
                  "new bolts",len(new),"energy delta",at["energy"]-press["energy"])
        else:
            require((high["entry"],high["score"],high["counts"][:2])==(11530,20530,[16,24]),
                    "score anchor")
            ledger={k:high[k] for k in LEDGER}
            require(match(r[after+1],ledger) and any(match(x,dict(ledger,
                    local=high["local"]+initial_dt,total=high["total"]+initial_dt))
                    for x in r[after+1:] if x["game"]==r[after+1]["game"]), "first accounting step")
            last=r[-1]; h=runs[lane]["DESCENT.HI"]
            k,kt,rl,rt,hr,ht=high["counts"]
            expected=(high["score"],1,2,2,100*kt//rt,100*hr//ht,last["total"]//Q)
            require(last["lives"]==0 and len(h)==294 and h[:4]==b"DHS\x01"
                    and struct.unpack_from("<i3b2hi",h,63)==expected,"terminal high-score ledger")
            print(lane,"first step",initial_dt,"rank fields",expected)
    result=[end_row("start",c["I1/COMPARE.SG0"])[0]]
    for role in ("ref1","wit1","ref2","wit2"):
        result.append(end_row(role,c["I1/"+role+"/COMPARE.SG1"])[0])
    table(c,result)
    print("I2 and I1 clock batch: 24 runs; two exact retail anchor links, sampled repeat/blind, four I1 endpoints")


def negative_controls():
    def reject(fn):
        try:fn()
        except ValueError:return
        raise AssertionError("incorrectly accepted negative control")
    a=b"DGSS"+b"\x07\0\0\0"+b"T\0"+b"\0"*18+b"payload"
    b=bytearray(a);b[24]=1
    require(description_delta(a,b)==[24],"artificial tail positive")
    b[28]=1;reject(lambda:description_delta(a,b))
    b=bytearray(a);b[8]=81;reject(lambda:description_delta(a,b))
    reject(lambda:repeat({"a/samples.json":b"[]","a/symbols.json":b"{}",
                         "b/samples.json":b"[1]","b/symbols.json":b"{}"},["a","b","c"]))
    reject(lambda:advances([{"game":1},{"game":9,"dt":5}]))
    reject(lambda:schedule({"inputs.json":b'[["x","100"]]'}|{"schedule.json":b"[[101,101,1]]"}))
    print("five negative controls and artificial unused-title positive PASS")


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ("timing","clock","replay","r2b","mine02","pinned-tools","win-tools"):
        p.add_argument("--"+name,required=True,type=Path)
    p.add_argument("--negative-controls",action="store_true")
    args=p.parse_args()
    verify_pinned(args.pinned_tools)
    for name,expected in WIN_TOOLS.items():
        require(blob((args.win_tools/name).read_bytes())==expected,"Win64 pinned reader mismatch: "+name)
    m,c,prior,anchor,late=(archive_members(x,max_members=512) for x in
                           (args.timing,args.clock,args.replay,args.r2b,args.mine02))
    require((len(m),len(c))==(471,300),"new manifest counts")
    print("manifest payloads",len(m),len(c),"plus replay and retail anchors",len(prior),len(anchor),len(late))
    with TemporaryDirectory() as d:
        timing(m,c,prior,args.pinned_tools,Path(d))
    restore(c,prior,anchor,late)
    # Separate producer-side pinned offline validation, never --run.
    for script,params in (("clock_trials.py",[args.clock]),("i1_timing.py",[args.timing,"--previous",args.clock])):
        subprocess.run([sys.executable,str(args.win_tools/script),*map(str,params)],check=True,
                       stdout=subprocess.DEVNULL)
    print("pinned Win64 producer-side offline checks PASS")
    if args.negative_controls:negative_controls()


if __name__ == "__main__":
    main()
