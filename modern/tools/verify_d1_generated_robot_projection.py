#!/usr/bin/env python3
"""Independent restricted generated-robot fragment decoder and RNG witness."""
import argparse
from copy import deepcopy
import json
from pathlib import Path

from verify_d1_stock_placement_diff import canonical, unique, require, sha

HERE=Path(__file__).resolve().parent
ONE=65536
NS=1_000_000_000
FORMAT="d1-generated-robot-research"
# Independent fixture recipe: the original placement prefix stays immutable.
# No DOS resources, no implicit arbitrary-mine identity.
LANES={
    "fixed":(2,True,2,0),
    "none":(2,False,8,0),
    "random":(2,False,8,16),
    "partial":(347,True,2,0),
    "pressure":(348,True,2,0),
}
PHASES={"before":1,"killed":7,"release":21,"reload":21,"removed":36,
        "suffix":66,"suffix_reload":66}
MUTATIONS={"self_parent","nonrobot_parent","origin_room","type","sibling_origin",
           "too_many_children","shields","path","missing_parent_death"}
PILOT={"score":1200,"kills":7,"energy":100*ONE,"shields":100*ONE}
ORIGIN=[0,0,10*ONE]
IDENTITY=[[ONE,0,0],[0,ONE,0],[0,0,ONE]]
ZERO=[0,0,0]
AI={"intent":0,"pursuit":0,"goal_side":-1,"visibility":0,"previous_visibility":0,
    "since_check":0,"memory":0,"alert":0,"last_seen":ZERO,"skip":0,
    "pursuing":False,"danger_shot":0,"next_fire":0,"gun":0,"rapid":0,"stimulus":0,
    "path":{"index":0,"direction":1,"submode":-1,"points":[]}}
JOINTS={"current":1,"goal":2,"angles":[ZERO]*10,"goals":[ZERO]*10,"rates":[ZERO]*10}
MOTION={"segment":0,"position":ORIGIN,"velocity":ZERO,"rotational_velocity":ZERO,
        "orientation":IDENTITY,"turnroll":0}
PARENT={"shields":ONE,"motion":MOTION,"ai":AI,"joints":JOINTS}


def typed_equal(a,b):
    # JSON's numeric equality otherwise treats true and 1 as equal.
    return canonical(a)==canonical(b)


def recipe(name):
    prefix,fixed,count,probability=LANES[name]
    return {"fixture":"one-invented-corridor-v1","prefix":prefix,"difficulty":2,
            "parent":{"slot":1,"origin":ORIGIN,"type":0,"strength":ONE,"radius":3*ONE,
                      "score":500,"death_clip_time":ONE//2,
                      "contents":{"type":1,"fixed":fixed,"count":count,"probability":probability}},
            "child":{"type":1,"strength":4*ONE,"radius":ONE//2,"drag":ONE//16,
                     "score":200,"movable":True},
            "entry_pilot":PILOT,"initial_random":1,"box_halfwidth":20*ONE,
            "step_ns":16666667,"source_pin":sha((HERE/"d1_stock_owner_source_pin.json").read_bytes()),
            "adapter":sha((HERE/"d1_generated_robot_capture.cpp").read_bytes())}


def time_at(tick):
    return tick*ONE//60


def step_rng(state):
    value=(1103515245*state+12345)%(2**32)
    return value,(value>>16)&32767


def roll(fixed,count,probability,available,seed=1):
    """Independently count random draws, including the first failed allocation."""
    state=seed
    draws=0
    def draw():
        nonlocal state,draws
        state,value=step_rng(state)
        draws+=1
        return value
    requested=count
    if not fixed and count:
        if draw()*16//32768>=probability:
            return 0,0,state,draws
        requested=draw()*count//32768+1
    created=min(requested,available)
    for _ in range(min(requested,available+1)*3):
        draw()
    return requested,created,state,draws


def expected_release(name):
    prefix,fixed,count,probability=LANES[name]
    # The controlled release tick has one fireball, no active shots or
    # generated hulls, no pickups/debris, and one pilot. The prefix counts
    # even its empty slots.
    available=max(0,350-prefix-2)
    return roll(fixed,count,probability,available)


def integer(x,lo,hi):
    return type(x) is int and lo<=x<=hi


def vector(x,lo=-(2**31),hi=2**31-1):
    return type(x) is list and len(x)==3 and all(integer(v,lo,hi) for v in x)


def child_record(x):
    require(type(x) is dict and set(x)=={"type","parent","origin_segment","origin","shields","motion","ai","joints"},
            "child shape")
    require(integer(x["type"],1,1) and integer(x["parent"],1,1) and
            integer(x["origin_segment"],0,0) and typed_equal(x["origin"],ORIGIN),"child lineage")
    require(integer(x["shields"],0,4*ONE),"child shields")
    # This fixture has no active gun/path/animated model. Keep the actual
    # field values but admit only its known decision/pose and room.
    require(typed_equal(x["ai"],dict(AI,alert=3*ONE,stimulus=4)),"child AI fixture")
    require(typed_equal(x["joints"],dict(JOINTS,current=3,goal=3)),"child pose fixture")
    m=x["motion"]
    require(type(m) is dict and set(m)==set(MOTION) and integer(m["segment"],0,0) and
            vector(m["position"],-20*ONE,20*ONE) and vector(m["velocity"]) and
            vector(m["rotational_velocity"]) and integer(m["turnroll"],-32768,32767),"child motion")
    require(type(m["orientation"]) is list and len(m["orientation"])==3 and
            all(vector(v,-2*ONE,2*ONE) and 9*ONE*ONE//10<=sum(q*q for q in v)<=11*ONE*ONE//10
                for v in m["orientation"]),"child axes")
    require(typed_equal(m["orientation"],IDENTITY) and typed_equal(m["rotational_velocity"],ZERO)
            and m["turnroll"]==0,"fixture orientation")
    return x


def projected_state(s):
    # Copy only the research-owned fields; blast/shot metadata is a separate
    # observation and must not become a second persistent authority.
    return {key:deepcopy(s[key]) for key in ("tick","remainder","time","score","kills","energy","shields",
            "prefix","offspring_random","item_random","factory_random","parent","generated","deaths")}


def sparse(base,current):
    return {k:deepcopy(v) for k,v in current.items() if not typed_equal(v,base[k])}


def encode(name,s):
    records=[]
    for i,g in enumerate(s["generated"]):
        require(type(g["slot"]) is int and g["slot"]==s["prefix"]+i,"append identity")
        records.append({k:deepcopy(v) for k,v in g.items() if k!="slot"})
    return canonical({"format":FORMAT,"revision":1,"basis":sha(canonical(recipe(name))),"profile":name,
        "clock":[s["tick"],s["remainder"]],
        "pilot":sparse(PILOT,{k:s[k] for k in PILOT}),
        "parent":sparse(PARENT,s["parent"]),
        "offspring":records,"deaths":s["deaths"],
        "rng":sparse({"offspring":1,"item":1,"factory":1},
                     {"offspring":s["offspring_random"],"item":s["item_random"],"factory":s["factory_random"]})})


def overlay(base,changes):
    require(type(changes) is dict and set(changes)<=set(base) and
            all(not typed_equal(v,base[k]) for k,v in changes.items()),"noncanonical or unknown delta")
    return dict(deepcopy(base),**changes)


def decode(raw):
    require(len(raw)<=32_768,"fragment limit")
    x=json.loads(raw.decode("ascii"),object_pairs_hook=unique)
    require(canonical(x)==raw and type(x) is dict and
            set(x)=={"format","revision","basis","profile","clock","pilot","parent","offspring","deaths","rng"} and
            x["format"]==FORMAT and integer(x["revision"],1,1),"envelope")
    name=x["profile"]
    require(type(name) is str and name in LANES and x["basis"]==sha(canonical(recipe(name))),"basis")
    prefix=LANES[name][0]
    clock=x["clock"]
    require(type(clock) is list and len(clock)==2 and integer(clock[0],1,66) and
            integer(clock[1],0,NS-1) and clock[0] in PHASES.values() and clock[1]==20*clock[0],"clock")
    tick=clock[0]
    pilot=overlay(PILOT,x["pilot"])
    parent=overlay(PARENT,x["parent"])
    rng=overlay({"offspring":1,"item":1,"factory":1},x["rng"])
    require(all(integer(v,0,2**32-1) for v in rng.values()) and rng["item"]==rng["factory"]==1,"random stream")
    require(typed_equal(pilot,PILOT if tick==1 else dict(PILOT,score=1700,kills=8,energy=98*ONE)),"pilot ledger")
    require(typed_equal(parent,PARENT if tick==1 else dict(PARENT,shields=-9*ONE)),"parent overlay")
    # Validate death age using the earlier killing tick, not wall-clock seconds.
    age=None if tick>=36 else time_at(tick)-time_at(6)
    require(typed_equal(x["deaths"],[] if tick==1 else [[1,age]]),"death record")
    requested,created,state,_=expected_release(name)
    require(rng["offspring"]==(state if tick>=21 else 1),"offspring random continuation")
    gs=x["offspring"]
    require(type(gs) is list and len(gs)==(created if tick>=21 else 0),"birth count/budget")
    generated=[]
    for i,g in enumerate(gs):
        child_record(g)
        if tick==21:
            require(typed_equal(g["motion"]["position"],g["origin"]) and
                    g["motion"]["velocity"]!=ZERO,"birth motion")
        generated.append(dict(g,slot=prefix+i))
    return dict(tick=tick,remainder=clock[1],time=time_at(tick),prefix=prefix,**pilot,
                offspring_random=rng["offspring"],item_random=rng["item"],factory_random=rng["factory"],
                parent=parent,generated=generated,deaths=x["deaths"])


def negatives(raw,empty):
    tests=[]
    def add(source,label,fn):
        x=json.loads(source)
        fn(x)
        tests.append((label,canonical(x)))
    add(raw,"basis",lambda x:x.update(basis="0"*64))
    add(raw,"unknown_profile",lambda x:x.update(profile="new"))
    add(raw,"bad_clock",lambda x:x["clock"].__setitem__(1,NS))
    add(raw,"fraction_not_schedule",lambda x:x["clock"].__setitem__(1,421))
    add(raw,"bool_version",lambda x:x.update(revision=True))
    add(raw,"duplicate_authority",lambda x:x.update(time=22937))
    add(raw,"sparse_default",lambda x:x["pilot"].update(shields=100*ONE))
    add(raw,"pilot_credit",lambda x:x["pilot"].update(score=2200))
    add(raw,"parent_live",lambda x:x["parent"].update(shields=ONE))
    add(raw,"death_removed_early",lambda x:x["deaths"][0].__setitem__(1,None))
    add(raw,"death_missing",lambda x:x.update(deaths=[]))
    add(raw,"rng_omission",lambda x:x.update(rng={}))
    add(empty,"failed_attempt_rng_omission",lambda x:x.update(rng={}))
    add(raw,"duplicate_child",lambda x:x["offspring"].append(deepcopy(x["offspring"][0])))
    add(raw,"slot_authority",lambda x:x["offspring"][0].update(slot=2))
    add(raw,"self_parent",lambda x:x["offspring"][0].update(parent=2))
    add(raw,"origin_room",lambda x:x["offspring"][0].update(origin_segment=1))
    add(raw,"sibling_origin",lambda x:x["offspring"][1]["origin"].__setitem__(0,1))
    add(raw,"child_type",lambda x:x["offspring"][0].update(type=2))
    add(raw,"child_shields",lambda x:x["offspring"][0].update(shields=4*ONE+1))
    add(raw,"child_room",lambda x:x["offspring"][0]["motion"].update(segment=99))
    add(raw,"child_position",lambda x:x["offspring"][0]["motion"]["position"].__setitem__(0,21*ONE))
    add(raw,"child_axis",lambda x:x["offspring"][0]["motion"]["orientation"].__setitem__(0,ZERO))
    add(raw,"child_path",lambda x:x["offspring"][0]["ai"]["path"].update(index=1))
    add(raw,"child_pose",lambda x:x["offspring"][0]["joints"].update(current=7))
    tests.append(("whitespace",raw+b" "))
    tests.append(("duplicate_key",b'{"revision":1,'+raw[1:]))
    for label,bad in tests:
        try:
            decode(bad)
        except (ValueError,TypeError,KeyError):
            continue
        raise ValueError(f"accepted independent negative {label}")
    return len(tests)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--native",type=Path,required=True)
    parser.add_argument("--output",type=Path,required=True)
    args=parser.parse_args()
    raw=(args.native/"observations.jsonl").read_bytes()
    receipt=json.loads((args.native/"native-run.json").read_text())
    pin=json.loads((HERE/"d1_stock_owner_source_pin.json").read_text())
    deps=receipt["source_blobs"]
    require(receipt["status"]=="PASS" and receipt["win64_commit"]==pin["win64_commit"] and
            receipt["adapter_sha256"]==sha((HERE/"d1_generated_robot_capture.cpp").read_bytes()) and
            receipt["observations_sha256"]==sha(raw) and len(deps)==203 and
            all(pin["files"].get(k)==v for k,v in deps.items()) and
            all(k in deps for k in ("src/core/d1_robot_offspring.cpp","src/core/robot_checkpoint.cpp",
                                    "src/core/matcen_checkpoint.cpp","src/core/flight_checkpoint.cpp")),"receipt")
    rows={};reports={};rejects=set();alloc={};status=0
    for line in raw.decode("ascii").splitlines():
        x=json.loads(line,object_pairs_hook=unique)
        if "state" in x:
            key=(x["lane"],x["phase"])
            require(key not in rows,"duplicate state")
            rows[key]=x["state"]
        elif "report" in x:
            require(x["lane"] not in reports,"duplicate report")
            reports[x["lane"]]=x["report"]
        elif "reject" in x:
            key=(x["lane"],x["reject"])
            require(key not in rejects,"duplicate native rejection")
            rejects.add(key)
        elif "allocation" in x:
            cap,requested,created,rng=x["allocation"]
            require(cap not in alloc,"duplicate allocation")
            alloc[cap]=(requested,created,rng)
        else:
            require(x=={"status":"PASS"},"unknown record");status+=1
    require(status==1 and set(rows)=={(n,p) for n in LANES for p in PHASES} and
            set(reports)==set(LANES) and rejects=={("fixed",n) for n in MUTATIONS} and
            set(alloc)==set(range(4)),"incomplete observations")
    args.output.mkdir()
    files={};summary={}
    for name in LANES:
        req,created,rng,draws=expected_release(name)
        require(typed_equal(reports[name],[1,req,created,LANES[name][0]]),"native birth report")
        release=rows[name,"release"];suffix=rows[name,"suffix"]
        require(release["impacts"]==1 and release["bolts"]==0 and
                release["blasts"]==[[1,1,0]],"release capacity witness")
        require(typed_equal(release,rows[name,"reload"]) and typed_equal(suffix,rows[name,"suffix_reload"]),
                "reload observations")
        require(len(suffix["generated"])==created and all(
            {k:g[k] for k in ("slot","type","parent","origin_segment","origin")}==
            {k:h[k] for k in ("slot","type","parent","origin_segment","origin")} and
            g["motion"]["position"]!=h["motion"]["position"] for g,h in zip(release["generated"],suffix["generated"])),
            "identity versus current motion")
        for phase,tick in PHASES.items():
            state=rows[name,phase]
            require(state["tick"]==tick,"phase tick")
            data=encode(name,state)
            path=args.output/f"{name}-{phase}.json"
            path.write_bytes(data)
            require(typed_equal(decode(path.read_bytes()),projected_state(state)),"independent readback")
            files[path.name]={"bytes":len(data),"sha256":sha(data)}
        summary[name]={"requested":req,"created":created,"random":rng,"draws":draws}
    for cap,data in alloc.items():
        require(tuple(roll(True,3,0,cap)[:3])==data,"allocation RNG")
    counter=negatives((args.output/"fixed-release.json").read_bytes(),
                      (args.output/"pressure-release.json").read_bytes())
    summary=dict(status="PASS",lanes=summary,files=files,native_dependencies=len(deps),
                 native_rejections=len(rejects),independent_rejections=counter,allocation_probes=len(alloc))
    (args.output/"summary.json").write_bytes(canonical(summary))
    print(json.dumps(summary,indent=2,sort_keys=True))


if __name__=="__main__":
    main()
