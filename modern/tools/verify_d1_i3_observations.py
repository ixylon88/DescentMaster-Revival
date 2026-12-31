#!/usr/bin/env python3
"""Read-only independent I3 endpoint and phase audit; no DOS execution."""
import argparse
from copy import deepcopy
import json
from pathlib import Path
import struct
import subprocess
import sys

from inspect_d1_layout import Cursor, FIXED_END
from verify_d1_controlled_clocks import (
    I0, Q, ZERO, advances, frames, match, projection, repeat, rows, schedule
)
from verify_d1_retail_bonus_pair import require
from verify_d1_retail_normal_handoff import archive_members
from verify_d1_runtime_evidence import blob, manifest, sha

VIEW = ("view", "turn", "wide", "early", "shot")
MOTION = ("coast", "bump", "straight", "bend", "sham", "cloak", "expiry", "warm")
CLOAK = 1 << 11
VIEW_TOOLS = {
    "bonus_pair.py": "46d69eac4e44236a265b4091b9770c2b818a6657",
    "checkpoint.py": "401d5f44790eeaf043e88c968712f68f2d49c04c",
    "clock_checks.py": "3937942dba1eaff3209a12ce324f8d381a47dff2",
    "clock_trials.py": "34f2c7e64b387ad872421730bd28a4f7e2f68fd7",
    "flight_report.py": "889ef7bbcc8c45e1c7a6404b5b4ecb4ca9903c5a",
    "i1_alignment.py": "964651d201e9d0e0a601e5987e7f381080edce23",
    "i1_links.py": "bdd9d831052020d1d825dc19c7f8a90e0ae36d3e",
    "i1_timing.py": "e4c27f9d3a940632680ac0a5cc7936bd68dac55d",
    "i3_observations.py": "35f46c8591219a3d94a41ffe64c286eb66d340ad",
    "i3_view.py": "7e6d64fb0e41309da1be3aa102fcfb46cc6d300e",
    "mine_handoff.py": "f412bd589643e592f2222265b9ac9e1262e23fb1",
    "witness_report.py": "c191e3d704a134816d8515465fd12edf970b4bd0",
}
MOTION_TOOLS = {
    "bonus_pair.py": "46d69eac4e44236a265b4091b9770c2b818a6657",
    "checkpoint.py": "401d5f44790eeaf043e88c968712f68f2d49c04c",
    "clock_checks.py": "3937942dba1eaff3209a12ce324f8d381a47dff2",
    "clock_trials.py": "34f2c7e64b387ad872421730bd28a4f7e2f68fd7",
    "flight_report.py": "889ef7bbcc8c45e1c7a6404b5b4ecb4ca9903c5a",
    "i1_alignment.py": "964651d201e9d0e0a601e5987e7f381080edce23",
    "i1_links.py": "bdd9d831052020d1d825dc19c7f8a90e0ae36d3e",
    "i1_timing.py": "e4c27f9d3a940632680ac0a5cc7936bd68dac55d",
    "i3_motion.py": "798603de5d5a3940750845a7b2a055ca9ec5cbc0",
    "i3_motion_checks.py": "814b65495aac4d6ccce5224f09ad9e40b2b05919",
    "i3_observations.py": "307c1d72a4b79800257838cdc31df1fd23305cbd",
    "i3_view.py": "22251cd39ae998c67465130156c9de1155e52302",
    "map_variants.py": "8fc61055596ac9de5d6191121bc0974b850858ce",
    "mine_handoff.py": "f412bd589643e592f2222265b9ac9e1262e23fb1",
    "route.py": "ebe5a6978d58d6ceeb3a74b88d44bb4444105884",
    "witness_report.py": "c191e3d704a134816d8515465fd12edf970b4bd0",
}


def saved(data, motion):
    """Independently decode the selected generation and its active point slice."""
    # The existing retail-only projection rejects the cheat-enable word.
    # For the three explicitly controlled cheat lanes, project an in-memory
    # copy with just that word masked; compare the real word separately.
    cheats=struct.unpack_from("<i",data,5175)[0]
    require(cheats in ((0,1) if motion else (0,)), "unexpected cheat word")
    p = projection(data[:5175]+bytes(4)+data[5179:], 1)
    count, start = Cursor(data, FIXED_END).counted(350, 264)
    o = start + 8*264
    end = len(data) - (900 + 24 + 13*4 + 8*16 + 2500*16)
    local = end - 350*184 + 8*184
    a = o + 158
    def ints(at, n=1):
        v = list(struct.unpack_from("<"+"i"*n, data, at))
        return v if n != 1 else v[0]
    def short(at):
        return struct.unpack_from("<h", data, at)[0]
    require(count > 8 and local >= start+count*264 and
            ints(o) == 8 and data[o+4:o+6] == b"\x02\x03" and
            data[o+10:o+12] == b"\x01\x01", "selected save generation")
    size, cursor = short(a+16), short(a+18)
    index = short(a+14)
    require(0 <= size <= 2500 and
            (not size or 0 <= cursor < size and 0 <= index <= 2500-size),
            "active saved path bounds")
    v = dict(forward=ints(start+54, 3), velocity=ints(o+94, 3), shields=ints(o+70),
             danger=[short(a+28), ints(a+24)], state=list(data[a+2:a+4]),
             path=[size,cursor], cloaked=data[a+7], awareness=data[local],
             retries=data[local+1], mode=data[local+3], visibility=data[local+4],
             seen=ints(local+28), elapsed=ints(local+40))
    t = dict(robot=[8,2,3,short(o+14)], robotXYZ=ints(o+18,3))
    m = dict(flags=ints(5081), since=ints(5137), cheats=ints(5175), velocity=ints(start+94,3),
             index=index, direction=struct.unpack_from("<b",data,a+4)[0],
             goal=short(local+6), points=[ints(end+i*16,4) for i in range(index,index+size)],
             memory=[ints(end+2500*16+i*16,4) for i in range(8)])
    require(not motion or all(0 <= pt[0] < 285 for pt in m["points"]), "saved point segment")
    return p,t,v,m if motion else {}


def anchor(data, state, motion=False):
    p,t,v,m = saved(state, motion)
    require(any(match(r,p) and match(r["timing"],t) and match(r["view"],v) and
                (not motion or match(r["motion"],m))
                for r in data if r["game"]==p["game"]), "no simultaneous saved-state anchor")


def waits(run):
    # Existing I1 helper ignores explicit modifier transitions, but not right.
    normalized = dict(run)
    actions = json.loads(run["inputs.json"])
    normalized["inputs.json"] = json.dumps([
        [stage, " ".join(w for w in words.split() if w not in ("+right","-right"))]
        for stage,words in actions])
    return schedule(normalized)


def load_group(members, lanes, motion=False):
    runs, data, series = {}, {}, {}
    config = members[lanes[0]+"/1/session.conf"]
    for lane in lanes:
        r = repeat(members, [f"{lane}/{n}" for n in ("1","2","blind")])
        seed = members["TURN.SG0" if motion and lane!="expiry" else "COMPARE.SG0"]
        require(manifest(r["start.sha256"])["COMPARE.SG0"]==sha(seed) and
                r["session.conf"]==config and b"cycles=fixed 32000\n" in config,
                "seed/configuration mismatch")
        waits(r)
        d = rows(r)
        require(lane=="warm" or all(x["timing"]["robot"][:3]==[8,2,3] for x in d),
                "sample generation")
        jump = None if lane!="warm" else saved(seed,True)[0]["game"]
        seq, skips = advances(d,jump)
        anchor(d,seed,motion)
        if lane=="warm":
            anchor(d[skips[0]:],seed,True)
            require(d[skips[0]-1]["game"]>jump, "warm load not a rewind")
            d=d[skips[0]:]
            settled=next(i for i,r in enumerate(d) if r["game"]!=jump)
            require(all(r["timing"]["robot"][:3]==[8,2,3] for r in d[settled:]),
                    "warm post-step generation")
        else:
            anchor(d,r["COMPARE.SG1"],motion)
        runs[lane],data[lane],series[lane]=r,d,{x["frame"]:x for x in seq}
        if lane!="warm":
            require(len(seq)==len(series[lane]) and all(
                x["timing"]["turbo"]==0 and x["timing"]["raw"]>0 and
                x["dt"]==max(Q//150,min(x["timing"]["raw"],Q//5)) for x in seq),
                "advance/frame accounting")
            if not motion:
                require(frames(d)==series[lane], "initial neutral frame accounting")
    return runs,data,series


def sight_and_shots(data, series):
    for lane,d in data.items():
        first = d[0]
        sight = next(r for r in d if r["view"]["visibility"]==2)
        chase = next(r for r in d if r["view"]["mode"]==3)
        motion = next(r for r in d if r["timing"]["robotXYZ"]!=first["timing"]["robotXYZ"])
        require([r["frame"] for r in (sight,chase,motion)]==[69,70,71] and
                sight["view"]["seen"]==sight["game"], "sight/chase/motion")
    for lane in ("wide","early","shot"):
        d,f = data[lane],series[lane]
        press, = [r for r in f.values() if r["controls"][52:56]=="0101"]
        n=press["frame"]
        require(all(f[k]==series["turn"][k] for k in f if k<n), "pre-press prefix")
        require(press["game"]!=series["turn"][n]["game"], "unexpected native time equality")
        reset=next(r for r in d if r["game"]==press["game"] and
                   r["view"]["fired"]>=0 and not r["view"]["order"])
        eye=next(r for r in d if r["ms"]>reset["ms"] and r["game"]==press["game"] and
                 r["view"]["fired"]==reset["view"]["fired"] and 8 in r["view"]["order"] and
                 r["view"]["camera"] and r["view"]["camera"][0]==r["xyz"])
        delta=[a-b for a,b in zip(eye["timing"]["robotXYZ"],eye["xyz"])]
        point=[sum(a*b for a,b in zip(axis,delta))>>16 for axis in eye["view"]["camera"][1:]]
        bolt,=[b for b in eye["bolts"] if b[0]==eye["view"]["fired"] and b[2]==press["game"]]
        warned=[r for r in d if r["ms"]>=press["ms"] and r["view"]["danger"][0]>=0]
        require(bool(warned)==(point[2]>0 and max(abs(point[0]),abs(point[1]))<4*Q)==(lane!="wide"),
                "projection/warning contrast")
        if warned:
            require(all(r["view"]["danger"]==bolt[:2] for r in warned) and bolt in warned[0]["bolts"],
                    "warning generation")
            absent=next(r for r in warned if bolt not in r["bolts"])
            new=next(r for r in warned if r["game"]>press["game"] and bolt in r["bolts"] and
                     r["view"]["velocity"]!=warned[0]["view"]["velocity"])
            clear=next(r for r in d if r["ms"]>warned[-1]["ms"])
            require(new["ms"]<absent["ms"]<clear["ms"] and clear["view"]["danger"][0]==-1,
                    "warning lifecycle")
        loss=press["view"]["shields"]-d[-1]["view"]["shields"]
        require(loss==(10*Q if lane=="shot" else 0), "damage contrast")
        print(lane, "press", n, "camera", point, "warning", bool(warned), "damage raw", loss)


def prefix(a,b,runs,series):
    require(waits(runs[a])==waits(runs[b]), "wait boundaries")
    return next(i for i in series[b] if series[a].get(i)!=series[b][i])-1


def motion_checks(data,seed):
    # The source divides force magnitude by mass and then by eight;
    # normal robots receive half that damage, while ship force is quartered.
    _,start=Cursor(seed,FIXED_END).counted(350,264)
    pm,rm=(struct.unpack_from("<i",seed,start+k*264+118)[0] for k in (0,8))
    hits=[]
    for a,b in zip(data["bump"],data["bump"][1:]):
        if a["view"]["shields"]==b["view"]["shields"]:
            continue
        p=a["shields"]-b["shields"]
        r=a["view"]["shields"]-b["view"]["shields"]
        e=[e for e in b["motion"]["events"] if e[1]==3]
        require(p>0 and r>0 and len(e)==1 and
                b["motion"]["memory"]==[[b["game"],*e[0][2:]]]*8, "joint collision and refresh")
        hits.append((b["frame"],p,r))
    require(hits==[(23,44001,234676),(28,18616,99287),(29,3540,18884)] and
            all(abs(r*rm-2*p*pm)<8*rm for _,p,r in hits), "contact force partition")
    print("contact",hits,"mass raw",pm,rm)
    bend=data["bend"]
    active=[r for r in bend if r["motion"]["index"]==8]
    require(active and all(r["motion"]["points"]==active[0]["motion"]["points"] and
                r["motion"]["direction"]==1 for r in active), "active path changed")
    points=active[0]["motion"]["points"]
    cursors=[(r["frame"],r["view"]["path"][1]) for i,r in enumerate(active)
             if not i or r["view"]["path"]!=active[i-1]["view"]["path"]]
    require([p[0] for p in points]==[14,15,15,24,24,25,25] and
            cursors==list(zip([56,62,72,88,105,117,132],range(7))), "complete path cursor")
    replacement=next(r for r in bend if r["motion"]["index"]==15)
    require(replacement["frame"]==143 and replacement["view"]["path"]==[13,0] and
            next(r for r in bend if r["ms"]>replacement["ms"] and r["view"]["mode"]==3 and
                 r["view"]["visibility"]==2)["frame"]==153, "replacement then chase")
    require(all(r["view"]["path"][1]==0 for r in data["straight"]), "straight control")
    print("path allocation",8,len(points),"->",15,len(replacement["motion"]["points"]), "chase 153")
    for lane in ("cloak","expiry"):
        d=data[lane]
        begin=next(i for i,r in enumerate(d) if r["motion"]["flags"]&CLOAK)
        since=d[begin]["motion"]["since"]
        active=[r for r in d[begin:] if r["motion"]["flags"]&CLOAK]
        require(d[begin]["motion"]["memory"]==[[since,*d[begin]["xyz"]]]*8 and
                all(r["motion"]["since"]==since for r in active), "cloak initialization")
        changes=[r["motion"]["memory"][0][0] for a,r in zip(active,active[1:])
                 if r["motion"]["memory"][0]!=a["motion"]["memory"][0]]
        require(len(changes)==(2 if lane=="cloak" else 14) and
                all(b-a>2*Q for a,b in zip([since,*changes],changes)), "strict estimate interval")
        if lane=="expiry":
            off=next(r for r in d[begin:] if not r["motion"]["flags"]&CLOAK)
            prior=next(r for r in reversed(active) if r["game"]<off["game"])
            require(prior["game"]-since==1966072 and off["game"]-since==1969212 and
                    prior["game"]-since<=30*Q<off["game"]-since, "expiry threshold")
        print(lane,"slot zero changes",len(changes))
    require(all(not r["motion"]["flags"]&CLOAK for r in data["sham"]), "sham activated cloak")
    p,_,v,m=saved(seed,True)
    require(any(m["velocity"]) and any(v["velocity"]), "stationary restore seed")
    for lane in ("coast","warm"):
        d=data[lane]
        first=next(i for i,r in enumerate(d) if r["game"]!=p["game"])
        a,b=d[first-1:first+1]
        anchor(d[:first],seed,True)
        require(a["motion"]["velocity"]==([0]*3 if lane=="coast" else m["velocity"]) and
                a["view"]["velocity"]==v["velocity"] and b["controls"]==ZERO and
                b["game"]-a["game"]==b["dt"], "restore pre-step velocity")
        print(lane,"pre-step pilot",a["motion"]["velocity"],"robot",a["view"]["velocity"],"step",b["dt"])


def negative_controls(members,data,seed):
    # Never edit the original private payloads.
    def rejected(label,call):
        try:
            call()
        except ValueError:
            print("negative PASS:",label)
            return
        raise ValueError("accepted wrong "+label)
    bad=dict(members)
    bad["coast/blind/STATUS.TXT"]=b"wrong"
    rejected("blind export",lambda:repeat(bad,["coast/1","coast/2","coast/blind"]))
    bad=bytearray(seed)
    _,start=Cursor(seed,FIXED_END).counted(350,264)
    struct.pack_into("<i",bad,start+8*264,9)
    rejected("robot generation",lambda:saved(bytes(bad),True))
    bad=bytearray(seed)
    struct.pack_into("<h",bad,start+8*264+158+16,2501)
    rejected("path bounds",lambda:saved(bytes(bad),True))
    bad=deepcopy(data["coast"])
    k=next(i for i,r in enumerate(bad) if r["game"]!=bad[0]["game"])
    bad[k]["dt"]+=1
    rejected("clock delta",lambda:advances(bad))
    bad=deepcopy(data)
    for r in bad["warm"]:
        r["motion"]["velocity"]=[0,0,0]
    rejected("lost warm velocity",lambda:motion_checks(bad,seed))


def producer(directory, pins, entry, archive, earlier):
    require({p.name for p in directory.glob("*.py")}==set(pins), "unexpected producer modules")
    require(all(blob((directory/n).read_bytes())==h for n,h in pins.items()), "producer blob mismatch")
    subprocess.run([sys.executable,"-B",str(directory/entry),str(archive),"--previous",str(earlier)],
                   check=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("timing","view","motion","view-tools","motion-tools"):
        parser.add_argument("--"+name,required=True,type=Path)
    parser.add_argument("--negative-controls",action="store_true")
    args=parser.parse_args()
    prior,first,second=(archive_members(x,max_members=512) for x in (args.timing,args.view,args.motion))
    require(all(prior[k]==first[k]==second[k] for k in (*I0,"COMPARE.SG0","runtime.json")),
            "I0/seed/runtime chain")
    require(second["TURN.SG0"]==first["turn/1/COMPARE.SG1"],"motion turnover seed")
    producer(args.view_tools,VIEW_TOOLS,"i3_view.py",args.view,args.timing)
    producer(args.motion_tools,MOTION_TOOLS,"i3_motion.py",args.motion,args.view)
    _,vd,vs=load_group(first,VIEW)
    mr,md,ms=load_group(second,MOTION,True)
    require(sum(map(len,vs.values()))==1113 and
            [prefix(a,b,mr,ms) for a,b in (("coast","bump"),("straight","bend"),("sham","cloak"))]==[5,48,35],
            "advance or control accounting")
    sight_and_shots(vd,vs)
    motion_checks(md,second["TURN.SG0"])
    if args.negative_controls:
        negative_controls(second,md,second["TURN.SG0"])
    print("I3 independent PASS:",len(first)+len(second),"new payloads; 39 captures; advance rows",
          sum(map(len,vs.values())),sum(map(len,ms.values())))


if __name__=="__main__":
    main()
