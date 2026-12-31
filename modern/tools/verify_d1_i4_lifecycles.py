#!/usr/bin/env python3
"""Read-only I4 lifecycle audit: independent DGSS anchors and observed clock epochs."""
import argparse
from copy import deepcopy
from itertools import groupby
import json
from pathlib import Path
import struct
import subprocess
import sys

from inspect_d1_layout import Cursor, FIXED_END
from verify_d1_controlled_clocks import I0, Q, advances, match, repeat, rows, schedule
from verify_d1_retail_bonus_pair import PLAYER, require
from verify_d1_retail_normal_handoff import archive_members
from verify_d1_retail_respawn import read_state
from verify_d1_runtime_evidence import blob, manifest, sha

KINDS = ("door", "factory", "explosion", "boss", "reactor")
ROOT = "COMPARE.SG0"
SLOT = "/1/COMPARE.SG1"
ROUTES = {
    "door": dict.fromkeys(("idle","through","save"), ROOT) | dict.fromkeys(("cold","warm"),"save"+SLOT),
    "factory": dict.fromkeys(("idle","through","save","morph"),ROOT) |
        dict.fromkeys(("cold","warm"),"save"+SLOT) | {"formed":"morph"+SLOT},
    "explosion": dict.fromkeys(("hit","through","delay","flash","late"),ROOT) |
        dict.fromkeys(("cold","warm"),"delay"+SLOT) | dict.fromkeys(("visible","inside"),"flash"+SLOT) |
        {"tail":"late"+SLOT},
    "boss": dict.fromkeys(("direct","cloak","hit"),ROOT) |
        dict.fromkeys(("cold","warm"),"cloak"+SLOT) | dict.fromkeys(("after","again"),"hit"+SLOT) |
        {"deathA":"A.SG2","deathB":"B.SG2"},
    "reactor": dict.fromkeys(("direct","idle","live","open"),ROOT) |
        dict.fromkeys(("cold","warm"),"live"+SLOT) | dict.fromkeys(("late","again"),"open"+SLOT) |
        {"intact":"BEFORE.SG2","after":"AFTER.SG2","easy":"EASY.SG9"},
}
WARM = {"door":{"warm"}, "factory":{"warm"}, "explosion":{"warm","inside"},
        "boss":{"warm","again"}, "reactor":{"warm","again"}}
PINS = {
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
    "i3_view.py": "6417c6b0a31740a756cb538d7084b7faf5de1e45",
    "i4_boss.py": "f5672b906ef8186aa08db6e1b31cededa63c5d3d",
    "i4_boss_checks.py": "fc8f1266fc8c66eb49cabde2fede21d35579ccb0",
    "i4_door.py": "40a7c6a6588d8f86d1814407b38745b28516ee73",
    "i4_door_checks.py": "645c6c04aad8ff5e4acc7e56a55b37fe29f8fd78",
    "i4_explosion.py": "ed2b362ac349d88b5c11ca725a250d679aac1b1d",
    "i4_explosion_checks.py": "e5a54d975f19a53d6fbb047b1242d7d68a8fdf9b",
    "i4_factory.py": "63edf69d96d98241b86c4a789a0ed362d531bf38",
    "i4_factory_checks.py": "afdb29d6db5ecf2cd29ae68f663dc28825f5b225",
    "i4_reactor.py": "385d70fd71bfcb021fe11da279130b446ce042a1",
    "i4_reactor_checks.py": "e5b56de3059f18df91adb57634259a3039044b9d",
    "map_variants.py": "8fc61055596ac9de5d6191121bc0974b850858ce",
    "mine_handoff.py": "f412bd589643e592f2222265b9ac9e1262e23fb1",
    "route.py": "ebe5a6978d58d6ceeb3a74b88d44bb4444105884",
    "witness_report.py": "c191e3d704a134816d8515465fd12edf970b4bd0",
}


def unpack(fmt, data, pos):
    return list(struct.unpack_from("<"+fmt, data, pos))


def number(data,pos):
    return unpack("i",data,pos)[0]


def save_projection(data,kind):
    """Independent packed table cursor, selected typed owner payloads and shared pilot."""
    level,skill=number(data,5041),number(data,5171)
    segments={1:285,3:498,27:313}[level]
    p=read_state(data,level,skill,segments)
    require(number(data,PLAYER+16)==0 and p["objects"][0][1]==4, "player identity")
    c=Cursor(data,FIXED_END)
    count,start=c.counted(350,264)
    nw,walls=c.counted(175,24)
    nd,doors=c.counted(50,16)
    nt,triggers=c.counted(100,54)
    sides=c.take(segments*36)
    reactor=c.take(8)
    def obj(i): return start+i*264
    def records(slot):
        o=obj(slot)
        return [number(data,o),*data[o+4:o+6]]
    pc=dict(level=level,skill=skill,game=p["game_time"],local=p["time_level"],total=p["time_total"],
            lives=p["lives"],score=p["score"],entry=p["entry"],shields=p["shields"],energy=p["energy"],
            counts=[p[k] for k in ("level_kills","total_kills","level_robots","total_robots","rescued","hostages")],
            segment=unpack("h",data,obj(0)+14)[0],xyz=unpack("3i",data,obj(0)+18),
            primary=p["selected"][0],
            bolts=[[i,number(data,obj(i)),number(data,obj(i)+166)] for i in p["objects"]
                   if data[obj(i)+4:obj(i)+6]==bytes((5,0)) and data[obj(i)+10]==9
                   and unpack("hhi",data,obj(i)+158)==[4,0,number(data,obj(0))]])
    if kind in ("door","reactor"):
        face_ids=(2,3) if kind=="door" else (6,7)
        require(nw==30 and nt==1 and nd<=1, "wall table topology")
        faces=[]
        for i in face_ids:
            o=walls+24*i
            seg,side=unpack("2i",data,o)
            require(0<=seg<segments and 0<=side<6, "wall face range")
            tex=unpack("3h",data,sides+6*(6*seg+side))
            require(tex[0]==i, "side link")
            faces.append([seg,side,*data[o+16:o+19],data[o+20],*tex])
        active=[unpack("ih2xh2xi",data,doors+16*i) for i in range(nd)]
        require(all(a[:3]==[1,*face_ids] for a in active),"active door ownership")
        wall_state=dict(faces=faces,active=active)
        if kind=="door":
            return pc,wall_state
        ai=len(data)-(8+350*184+2500*16+8*16+13*4+900+24)
        o=obj(70)
        require(records(70)==[70,9,25] and number(data,reactor+8)==0,"physical reactor identity")
        target=[*records(70),data[o+10],data[o+13],unpack("h",data,o+14)[0],
                number(data,o+70),number(data,o+188)]
        state=dict(flags=unpack("2i",data,reactor)+unpack("5i",data,ai-20),
                   station=[number(data,reactor+n) for n in (54,58,62,78)],
                   target=target,shots=[[i,number(data,obj(i)),number(data,obj(i)+166)] for i in p["objects"]
                   if data[obj(i)+4:obj(i)+6]==bytes((5,6)) and data[obj(i)+10]==9 and
                   unpack("hhi",data,obj(i)+158)==[9,70,70]])
        state["exit"]=wall_state
        return pc,state
    if kind=="factory":
        centers=reactor+8
        station=centers+4+2*16+42
        require(level==3 and nt==6 and number(data,centers)==2 and number(data,station)==6,
                "paired factory topology")
        children=[[data[obj(i)+89]&127,i,number(data,obj(i)),data[obj(i)+5],
                   unpack("h",data,obj(i)+14)[0],*data[obj(i)+10:obj(i)+13]]
                  for i in p["objects"] if data[obj(i)+4]==2 and data[obj(i)+89]&128]
        return pc,dict(stations=[unpack("I8xhh",data,centers+4+16*i)+
                                 unpack("ii3Bx4i",data,station+4+40*i) for i in range(2)],
                       children=children)
    if kind=="boss":
        tail=len(data)-(13*4+900+24)
        o=obj(7)
        require(records(7)==[7,2,23],"boss generation")
        return pc,dict(clocks=unpack("13i",data,tail),
                       target=[*records(7),data[o+10],data[o+13],unpack("h",data,o+14)[0],
                               number(data,o+70),data[o+165],*unpack("3i",data,o+18),
                               *unpack("3i",data,o+130)],
                       helpers=[[i,number(data,obj(i)),data[obj(i)+5],data[obj(i)+10],
                                 unpack("h",data,obj(i)+14)[0]] for i in p["objects"]
                                if data[obj(i)+4]==2 and data[obj(i)+89]==255])
    require(kind=="explosion","unknown observer")
    o=obj(8)
    target=([*records(8),*data[o+10:o+14],unpack("h",data,o+14)[0],number(data,o+70),
             *unpack("3i",data,o+18),*data[o+86:o+89]] if 8 in p["objects"] else None)
    effects=[[i,number(data,obj(i)),data[obj(i)+5],*data[obj(i)+11:obj(i)+14],
              number(data,obj(i)+90),*unpack("iihh",data,obj(i)+158)]
             for i in p["objects"] if data[obj(i)+4]==1 and data[obj(i)+10]==2]
    items=[[i,number(data,obj(i)),data[obj(i)+5]] for i in p["objects"] if data[obj(i)+4]==7]
    return pc,dict(target=target,effects=effects,items=items)


def anchor(row,data,kind):
    pc,expected=save_projection(data,kind)
    actual=dict(row[kind])
    if kind=="explosion":
        actual["effects"]=[e[:-1] for e in actual["effects"]]
    if kind=="reactor":
        require(match(actual["exit"],expected.pop("exit")),"saved exit state")
    require(match(row,pc) and match(actual,expected), "joint DGSS anchor: "+kind)


def groups(raw):
    return [list(g) for _,g in groupby(raw,key=lambda x:x["game"])]


def epoch(raw,rewind):
    """A new epoch may reuse game time, slots and generation counters."""
    cuts=[i for i in range(1,len(raw)) if raw[i]["game"]<raw[i-1]["game"]]
    require(len(cuts)==int(rewind),"restore epochs")
    return [raw[:cuts[0]],raw[cuts[0]:]] if cuts else [raw]


def observations(m,kind):
    series,raws={},{}
    anchors=positive=0
    for lane,seed in ROUTES[kind].items():
        run=repeat(m,[f"{lane}/{i}" for i in ("1","2","blind")])
        require(manifest(run["start.sha256"])[ROOT]==sha(m[seed]),"seed manifest")
        schedule(run)
        raw=rows(run)
        steps,jumps=advances(raw,number(m[seed],5049) if lane in WARM[kind] else None)
        es=epoch(raw,lane in WARM[kind])
        for e in es:
            anchor(groups(e)[0][-1],m[seed],kind)
            anchors+=1
        if "COMPARE.SG1" in run:
            saved=run["COMPARE.SG1"]
            at=[g[-1] for g in groups(es[-1]) if g[-1]["game"]==number(saved,5049)]
            require(len(at)==1,"save clock absent or ambiguous")
            anchor(at[0],saved,kind)
            anchors+=1
        series[lane]=groups(es[-1])
        raws[lane]=es[-1]
        positive+=len(steps)
    print(kind,"anchors",anchors,"positive steps",positive)
    return series,raws,anchors,positive


def door_checks(series):
    for lane,gl in series.items():
        d=[g[-1]["door"] for g in gl]
        states=[[f[4] for f in x["faces"]] for x in d]
        if lane=="idle":
            require(all(x==[0,0] for x in states),"idle door moved")
            continue
        wait=states.index([2,2])
        close=states.index([3,2])
        require(wait<close and states[close+1]==[3,3] and states[-1]==[0,0],
                "door phase order")
        require(d[wait]["active"][0][3]>0 and d[close]["active"][0][3]==0 and
                d[close-1]["active"][0][3]<=5*Q and
                d[close-1]["active"][0][3]+gl[close][-1]["game"]-gl[close-1][-1]["game"]>5*Q,
                "waiting inherited time/strict threshold")
        print(lane,"wait entry timer",d[wait]["active"][0][3],"closing split",
              gl[close][-1]["game"],gl[close+1][-1]["game"])


def factory_checks(series,raws,m):
    def child(r):return r["factory"]["children"]
    def ids(r):return sorted(c[:4] for c in child(r))
    slots={}
    for lane,gl in series.items():
        seq=[g[-1] for g in gl]
        if lane=="idle":
            require(all(not child(r) for r in seq),"idle factory produced")
            continue
        born=next(r for r in seq if child(r))
        init=seq[0]
        if lane!="formed":
            require(len(child(born))==2 and init["counts"][2:4]==[n-2 for n in born["counts"][2:4]],
                    "factory pair ledger")
            require(all(c[5:]==[11,1,6] for c in child(born)),"birth control")
        require(all(ids(r)==ids(born) for r in seq if child(r)),"child generation changed")
        slots[lane]=ids(born)
    require(len({slots[lane][1][1] for lane in ("through","cold","warm")})==3,"slot lineage contrast")
    original,altered=m["A/N.SG4"],m[ROOT]
    _,start=Cursor(original,FIXED_END).counted(350,264)
    allowed=set(range(start+14,start+30))|set(range(start+42,start+66))|set(range(start+74,start+86))
    require(len(original)==len(altered) and all(i in allowed for i,(a,b) in enumerate(zip(original,altered))
                                                if a!=b),"non-pose factory edit")
    clock=number(m["morph"+SLOT],5049)
    at=[r for r in raws["morph"] if r["game"]==clock and len(child(r))==2]
    after=at[-1]
    before=next(r for r in at if r["factory"]["stations"]==after["factory"]["stations"] and
                all(c[5:]==[11,1,6] for c in child(r)))
    require(ids(before)==ids(after) and before["counts"]==after["counts"] and
            before["factory"]["stations"]==after["factory"]["stations"] and
            all(c[5:]==[1,1,1] for c in child(after)), "same-clock morph commit")
    control=next(g[-1] for g in series["through"] if g[-1]["game"]==clock)
    require(control["factory"]==before["factory"] and control["counts"]==before["counts"],
            "uninterrupted morph control")
    print("factory pose only, save completes pair before next advance; slots",
          [slots[n][1][1] for n in ("through","cold","warm")])


def explosion_checks(series):
    def energy(r):
        return {tuple(x) for x in r["explosion"]["items"] if x[2]==1}
    base=series["through"][0][-1]
    for lane,gl in series.items():
        seq=[g[-1] for g in gl]
        end=seq[-1]
        loss=int(lane!="hit")
        require(end["score"]==base["score"]+200*loss and
                end["counts"][:2]==[x+loss for x in base["counts"][:2]],"kill ledger")
        extra=energy(end)-energy(base)
        require(len(extra)==int(lane in ("cold","warm")),"drop contrast")
        require((end["explosion"]["target"] is None)==bool(loss),"hull retirement")
        if lane in ("cold","warm","visible","inside","tail"):
            require(all(r["score"]==end["score"] and r["counts"][:2]==end["counts"][:2] for r in seq),
                    "kill credit repeated after restore")
    print("explosion: kill once, extra energy only on pre-breakup restore")


def boss_checks(series,raws,m):
    for lane,gl in series.items():
        seq=[g[-1] for g in gl]
        if lane.startswith("death"):
            first=seq[0]
            start=first["boss"]["clocks"][8]
            i=next(i for i,r in enumerate(seq) if r["boss"]["reactor"][0])
            require(seq[i-1]["game"]-start<=6*Q<seq[i]["game"]-start and
                    seq[i]["boss"]["reactor"][1]==30 and seq[-1]["boss"]["reactor"][1]==29 and
                    seq[-1]["score"]==first["score"],"boss terminal clock or ledger")
            print(lane,"death edge",seq[i-1]["game"]-start,seq[i]["game"]-start)
            continue
        for a,b in zip(seq,seq[1:]):
            x,y=a["boss"]["clocks"],b["boss"]["clocks"]
            if x[6]!=y[6]:
                if y[6]==b["game"]:
                    require(b["counts"][2:4]==[n+1 for n in a["counts"][2:4]],"helper birth credit")
                else:
                    require(y[6]==b["game"]-3*x[7]//4 and b["counts"][2:4]==a["counts"][2:4],
                            "retry charged as birth")
    # Same-room teleport is a time reset, not necessarily a change of segment.
    cloak=[g[-1] for g in series["cloak"]]
    require(any(a["boss"]["target"][5]==b["boss"]["target"][5] and
                a["boss"]["clocks"][2]!=b["boss"]["clocks"][2]==b["game"]
                for a,b in zip(cloak,cloak[1:])),"same-room jump control")
    for lane in ("cloak","hit"):
        t=number(m[lane+SLOT],5049)
        at=[r for r in raws[lane] if r["game"]==t]
        require(any(h[:2]==[311,9555] and h[3]==11 for r in at for h in r["boss"]["helpers"]) and
                any(h[:2]==[311,9555] and h[3]==1 for h in at[-1]["boss"]["helpers"]),
                "boss helper finished on save")


def reactor_checks(series):
    clamped=0
    for lane,gl in series.items():
        for g,h in zip(gl,gl[1:]):
            a,b=g[-1],h[-1]
            x,y=a["reactor"],b["reactor"]
            delta=b["game"]-a["game"]
            real=h[0]["reactor"]["real"]
            require(delta==max(Q//150,min(Q//5,real)),"bounded vs raw clock")
            edge=y["flags"][0]-x["flags"][0]
            require(edge in (0,1) and b["score"]-a["score"]==5000*edge,"reactor credit")
            if y["flags"][0]:
                require(y["station"][3]-x["station"][3]==real,"station raw step")
                if x["exit"]["active"] and y["exit"]["active"]:
                    require(y["exit"]["active"][0][3]-x["exit"]["active"][0][3]==delta,"exit bounded step")
                if edge:
                    require(y["exit"]["active"][0][3]==0,"new exit aged on lethal step")
                clamped+=int(real!=delta)
            if x["flags"][0]:
                require(x["flags"][4]==y["flags"][4],"fire clock changed after destruction")
        first,last=gl[0][-1],gl[-1][-1]
        require(last["counts"]==first["counts"],"reactor incremented robot count")
    for lane in ("after","easy"):
        exit_door=series[lane][-1][-1]["reactor"]["exit"]
        require(not exit_door["active"] and all(f[4]==1 and f[3]&2 and f[8]==458
                                               for f in exit_door["faces"]),
                "terminal nonautomatic exit representation")
    require(clamped>0,"no raw/clamped countdown contrast")
    print("reactor clamped countdown steps",clamped)


def negatives(samples,archives):
    def reject(label,fn):
        try:
            fn()
        except ValueError:
            print("negative PASS",label)
            return
        raise ValueError("accepted wrong "+label)
    altered=dict(archives["door"])
    altered["cold/blind/STATUS.TXT"]=b"BAD"
    reject("blind",lambda:repeat(altered,["cold/1","cold/2","cold/blind"]))
    raw=samples["door"][0]["cold"][0][-1]
    changed=deepcopy(raw)
    changed["door"]["active"][0][1]=3
    reject("door pair",lambda:anchor(changed,archives["door"]["save"+SLOT],"door"))
    changed=deepcopy(samples["factory"][0]["formed"][0][-1])
    changed["factory"]["children"][0][2]+=1
    reject("factory generation",lambda:anchor(changed,archives["factory"]["morph"+SLOT],"factory"))
    changed=deepcopy(samples["explosion"][0]["cold"][0][-1])
    changed["score"]+=200
    reject("double kill credit",lambda:anchor(changed,archives["explosion"]["delay"+SLOT],"explosion"))
    changed=deepcopy(samples["boss"][0]["cold"][0][-1])
    changed["boss"]["clocks"][6]+=1
    reject("gate time",lambda:anchor(changed,archives["boss"]["cloak"+SLOT],"boss"))
    changed=deepcopy(samples["reactor"][0]["late"][0][-1])
    changed["reactor"]["station"][3]+=1
    reject("countdown time",lambda:anchor(changed,archives["reactor"]["open"+SLOT],"reactor"))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for n in (*KINDS,"motion","retail","mine03","mine27","win-tools"):
        parser.add_argument("--"+n,type=Path,required=True)
    parser.add_argument("--negative-controls",action="store_true")
    args=parser.parse_args()
    require(all(blob((args.win_tools/n).read_bytes())==h for n,h in PINS.items()) and
            {p.name for p in args.win_tools.glob("*.py")}==set(PINS),"producer pin")
    archive={k:archive_members(getattr(args,k),max_members=512) for k in KINDS}
    motion=archive_members(args.motion,max_members=512)
    retail=archive_members(args.retail,max_members=512)
    mine03=archive_members(args.mine03,max_members=512)
    mine27=archive_members(args.mine27,max_members=512)
    require(all(a[n]==motion[n] for a in archive.values() for n in (*I0,"runtime.json")),"I0/runtime chain")
    require(archive["door"][ROOT]==retail["R2b/B/L15.SG1"] and
            archive["factory"]["A/N.SG4"]==mine03["A/N.SG4"] and
            archive["explosion"][ROOT]==motion["TURN.SG0"] and
            all(archive["boss"][a]==mine27[b] for a,b in
                ((ROOT,"start.SG1"),("A.SG2","A/exit.SG2"),("B.SG2","B/exit.SG2"))) and
            all(archive["reactor"][a]==retail[b] for a,b in
                ((ROOT,"R2b/A/L21.SG2"),("BEFORE.SG2","R2b/A/L20.SG2"),
                 ("AFTER.SG2","R2b/A/L22.SG2"),("EASY.SG9","T/A/reactor4.SG9"))),"earlier exact anchors")
    prior={"door":[args.motion,args.retail],"factory":[args.door,args.mine03],
           "explosion":[args.motion],"boss":[args.explosion,args.mine27],"reactor":[args.boss,args.retail]}
    samples={}
    anchors=positive=0
    for k in KINDS:
        subprocess.run([sys.executable,"-B",str(args.win_tools/("i4_"+k+".py")),str(getattr(args,k)),
                        "--previous",*map(str,prior[k])],check=True)
        s,r,a,p=observations(archive[k],k)
        samples[k]=(s,r)
        anchors+=a
        positive+=p
    door_checks(samples["door"][0])
    factory_checks(*samples["factory"],archive["factory"])
    explosion_checks(samples["explosion"][0])
    boss_checks(*samples["boss"],archive["boss"])
    reactor_checks(samples["reactor"][0])
    if args.negative_controls:
        negatives(samples,archive)
    print("I4 independent PASS",sum(map(len,archive.values())),"payloads,",
          sum(map(len,ROUTES.values()))*3,"captures,",anchors,"DGSS anchors,",positive,"positive steps")


if __name__=="__main__":
    main()
