#!/usr/bin/env python3
"""Independent lineage/active-budget validator and restricted research decoder."""
import argparse
from copy import deepcopy
import json
from pathlib import Path

from verify_d1_stock_placement_diff import canonical, unique, require, sha
from verify_d1_generated_robot_projection import (
    ONE, NS, ORIGIN, ZERO, IDENTITY, MOTION, typed_equal, integer, vector,
    time_at, roll, sparse, overlay,
)

HERE=Path(__file__).resolve().parent
FORMAT="d1-robot-lineage-research"
LANES={"chain":(346,6),"blocked":(347,1)}
PILOT={"score":1200,"kills":7,"energy":100*ONE,"shields":100*ONE,"lives":3}
PHASES=("killed","breakup","removed","quiet")
REJECTS={"wrong_generation_parent","self_parent","missing_generated_death","parent_before_breakup",
         "dead_marked_live","discarded_ancestor","reordered_ancestors","blast_wrong_parent"}


def points(gen):
    return 200+10*gen if gen else 500


def slot(prefix,gen):
    return prefix+gen-1 if gen else 1


def recipe(name):
    prefix,limit=LANES[name]
    return {"fixture":"stationary-synthetic-lineage-v1","prefix":prefix,"birth_limit":limit,
            "difficulty":2,"capacity":350,"step_ns":16666667,"origin":ORIGIN,
            "type_chain":[{"type":g,"strength":ONE,"radius":3*ONE,"movable":False,"drag":ONE,
                           "score":points(g),"death_clip_time":ONE//2,
                           "contents":g+1 if g<6 else None} for g in range(7)],
            "entry_pilot":PILOT,"initial_random":1,
            "source_pin":sha((HERE/"d1_stock_owner_source_pin.json").read_bytes()),
            "adapter":sha((HERE/"d1_robot_lineage_capture.cpp").read_bytes())}


def release_model(name,processed):
    """The prior blast expires before the next kill in each controlled lane."""
    prefix,_=LANES[name]
    requested=created=draws=0
    rng=1
    for g in range(min(processed,6)):
        # Prefix reserves the placed hull. A dead generated hull still costs
        # a place at its breakup, along with one pilot and the new blast.
        capacity=max(0,350-prefix-2-int(g>0))
        q,c,rng,d=roll(True,1,0,capacity,rng)
        requested+=q
        created+=c
        draws+=d
    return requested,created,rng,draws


def project(s):
    keys=("tick","remainder","time","prefix","robot_slots","score","kills","level_kills","energy","shields",
          "lives","offspring_random","item_random","factory_random","root","generated","deaths")
    return {k:deepcopy(s[k]) for k in keys}


def encode(name,s):
    children=[]
    for i,g in enumerate(s["generated"]):
        require(integer(g["slot"],s["prefix"]+i,s["prefix"]+i),"ordered child identity")
        children.append({"type":g["type"],"parent":g["parent"],"origin_segment":g["origin_segment"],
                         "origin":g["origin"],"delta":sparse({"shields":ONE},{"shields":g["shields"]}),
                         "motion":sparse(MOTION,g["motion"])})
    root=sparse({"shields":ONE},{"shields":s["root"]["shields"]})
    rng=sparse({"offspring":1,"item":1,"factory":1},
               {"offspring":s["offspring_random"],"item":s["item_random"],"factory":s["factory_random"]})
    return canonical({"format":FORMAT,"revision":1,"profile":name,"basis":sha(canonical(recipe(name))),
                      "clock":[s["tick"],s["remainder"]],
                      "pilot":sparse(PILOT,{k:s[k] for k in PILOT}),"root":root,
                      "offspring":children,"deaths":s["deaths"],"rng":rng})


def decode(raw):
    require(len(raw)<=32_768,"fragment limit")
    x=json.loads(raw.decode("ascii"),object_pairs_hook=unique)
    require(type(x) is dict and canonical(x)==raw and
            set(x)=={"format","revision","profile","basis","clock","pilot","root","offspring","deaths","rng"} and
            x["format"]==FORMAT and integer(x["revision"],1,1),"envelope")
    name=x["profile"]
    require(type(name) is str and name in LANES and x["basis"]==sha(canonical(recipe(name))),"basis")
    prefix,limit=LANES[name]
    clock=x["clock"]
    require(type(clock) is list and len(clock)==2 and integer(clock[0],1,2000) and
            integer(clock[1],0,NS-1) and clock[1]==20*clock[0],"controlled clock")
    tick=clock[0]
    deaths=x["deaths"]
    require(type(deaths) is list and len(deaths)<=limit+1,"death list")
    for g,d in enumerate(deaths):
        require(type(d) is list and len(d)==2 and integer(d[0],slot(prefix,g),slot(prefix,g)),"ordered death ID")
        age=d[1]
        if g+1<len(deaths):
            require(age is None,"earlier parent hull still active in sequential witness")
        if age is not None:
            require(integer(age,0,time_at(tick)) and
                    (tick>=2 and age==time_at(tick)-time_at(tick-1) or
                     tick>=16 and age==time_at(tick)-time_at(tick-15)==ONE//4),"sampled death age")
        else:
            require(tick>=36,"removed before earliest fixture removal")
    count=len(deaths)
    require(count>0 or tick==1,"entry snapshot")
    age=deaths[-1][1] if count else -1
    in_delay=count>0 and age is not None and age<ONE//4
    at_breakup=count>0 and age==ONE//4
    processed=count-int(in_delay)
    requested,created,state,_=release_model(name,processed)
    gs=x["offspring"]
    require(type(gs) is list and len(gs)==created<=limit and count<=created+1,"append/death closure")
    pilot=overlay(PILOT,x["pilot"])
    expected=dict(PILOT,score=PILOT["score"]+sum(points(g) for g in range(count)),
                  kills=PILOT["kills"]+count,energy=PILOT["energy"]-2*ONE*count)
    require(typed_equal(pilot,expected),"fixture pilot ledger")
    root=overlay({"shields":ONE},x["root"])
    require(typed_equal(root,{"shields":-9*ONE if count else ONE}),"root shields")
    rng=overlay({"offspring":1,"item":1,"factory":1},x["rng"])
    require(typed_equal(rng,{"offspring":state,"item":1,"factory":1}),"random continuation")
    death_map={d[0]:d[1] for d in deaths}
    generated=[]
    for i,g in enumerate(gs):
        require(type(g) is dict and set(g)=={"type","parent","origin_segment","origin","delta","motion"},"child fields")
        idx=prefix+i
        parent=slot(prefix,i)
        require(integer(g["type"],i+1,i+1) and integer(g["parent"],parent,parent) and parent<idx and
                integer(g["origin_segment"],0,0) and typed_equal(g["origin"],ORIGIN),"ordered parent/source")
        require(parent in death_map and (death_map[parent] is None or death_map[parent]>=ONE//4),"parent not broken up")
        shields=overlay({"shields":ONE},g["delta"])["shields"]
        require(integer(shields,-9*ONE,-9*ONE) if idx in death_map else integer(shields,ONE,ONE),"child life/death")
        m=overlay(MOTION,g["motion"])
        require(typed_equal({k:v for k,v in m.items() if k!="velocity"},
                            {k:v for k,v in MOTION.items() if k!="velocity"}) and vector(m["velocity"]),"stationary fixture motion")
        new=at_breakup and i+1==len(gs) and created>release_model(name,processed-1)[1]
        require((m["velocity"]!=ZERO) if new else typed_equal(m["velocity"],ZERO),"birth velocity phase")
        generated.append({"slot":idx,"type":g["type"],"parent":parent,"origin_segment":0,"origin":ORIGIN,
                          "shields":shields,"hull":idx not in death_map or death_map[idx] is not None,
                          "motion":m,"awareness":[0,4,3*ONE],"pose":[3,3]})
    # The physical budget and logical ledger length are DIFFERENT. Validate
    # occupants, not an arbitrary slot < 350 assertion.
    active=sum(g["hull"] for g in generated)
    require(prefix+1+active+int(in_delay)+int(at_breakup)<=350,"fixture capacity")
    return dict(tick=tick,remainder=clock[1],time=time_at(tick),prefix=prefix,robot_slots=prefix+created,
                level_kills=count,**pilot,offspring_random=rng["offspring"],item_random=rng["item"],
                factory_random=rng["factory"],root={"shields":root["shields"],
                "hull":not count or deaths[0][1] is not None,"motion":MOTION},generated=generated,deaths=deaths)


def validate_trace(rows,kills,births):
    summary={}
    for name,(prefix,limit) in LANES.items():
        entry=rows[name,0,"entry"]
        require(entry["tick"]==1 and not entry["deaths"] and not entry["generated"],"entry")
        previous=entry
        peak=0
        for g in range(limit+1):
            k,b,r,q=(rows[name,g,p] for p in PHASES)
            target=slot(prefix,g)
            require(previous["tick"]<k["tick"] and b["tick"]==k["tick"]+14 and
                    r["tick"]==b["tick"]+15 and q["tick"]==b["tick"]+120,"phase timing")
            require(k["deaths"][-1]==[target,time_at(k["tick"])-time_at(k["tick"]-1)] and
                    b["deaths"][-1]==[target,ONE//4] and r["deaths"][-1]==q["deaths"][-1]==[target,None],
                    "native death age/identity")
            require(typed_equal(kills[name,g],[target,points(g),PILOT["score"]+sum(points(i) for i in range(g+1))]),
                    "kill credit")
            cap=max(0,350-prefix-2-int(g>0))
            expected=[target,1,min(1,cap),prefix+g] if g<6 else None
            require(typed_equal(births[name,g],expected),"birth attempt and budget")
            require(len(b["generated"])==g+(min(1,cap) if g<6 else 0),"actual append")
            require(b["impacts"]==1 and b["bolts"]==0 and len(b["blasts"])==1 and
                    b["blasts"][0][1:]==[target,0] and r["blasts"]==[[b["blasts"][0][0],target,ONE//4]] and
                    not q["blasts"] and q["impacts"]==q["bolts"]==0,"blast owner/expiry")
            require(all(s["shot_sequence"]==2*(g+1) for s in (k,b,r,q)),"shot count observation")
            require(r["robot_slots"]==q["robot_slots"]==b["robot_slots"],"hull removal erased identity")
            require([c["parent"] for c in r["generated"]]==[c["parent"] for c in b["generated"]],"lineage drift")
            for phase,s in zip(PHASES,(k,b,r,q)):
                pending=int(phase=="killed")
                occupancy=prefix+1+sum(c["hull"] for c in s["generated"])+s["bolts"]+s["impacts"]+pending
                require(occupancy<=350,"observed physical occupancy")
                peak=max(peak,occupancy)
            previous=q
        final=rows[name,limit,"final"]
        require(final["tick"]==previous["tick"]+60 and final["robot_slots"]==prefix+limit and
                all(not c["hull"] for c in final["generated"]) and
                all(age is None for _,age in final["deaths"]) and
                typed_equal(final["generated"],previous["generated"]) and
                final["offspring_random"]==previous["offspring_random"] and
                not final["blasts"] and final["bolts"]==final["impacts"]==0,"final retained history")
        attempts,created,rng,draws=release_model(name,limit+1)
        summary[name]={"logical_ids":[g["slot"] for g in final["generated"]],"deaths":final["level_kills"],
                       "kill_total":final["kills"],"score":final["score"],"peak_sampled_budget_occupancy":peak,
                       "final_budget_occupancy":prefix+1,"final_logical_slots":final["robot_slots"],
                       "attempts":attempts,"created":created,"rng":rng,"rng_draws":draws}
    return summary


def negatives(final,breakup,blocked):
    tests=[]
    def add(data,label,change):
        v=json.loads(data)
        change(v)
        tests.append((label,canonical(v)))
    add(final,"basis",lambda x:x.update(basis="0"*64))
    add(final,"clock",lambda x:x["clock"].__setitem__(1,NS))
    add(final,"clock_schedule",lambda x:x["clock"].__setitem__(1,0))
    add(final,"redundant_count",lambda x:x.update(robot_slots=352))
    add(final,"redundant_id",lambda x:x["offspring"][-1].update(slot=351))
    add(final,"redundant_hull",lambda x:x["offspring"][-1].update(hull=False))
    add(final,"erase_ancestor",lambda x:x["offspring"].pop(0))
    add(final,"erase_last",lambda x:x["offspring"].pop())
    add(final,"reorder",lambda x:x["offspring"].reverse())
    add(final,"renumber_parent",lambda x:x["offspring"][-1].update(parent=0))
    add(final,"future_parent",lambda x:x["offspring"][-1].update(parent=352))
    add(final,"root_parent_mismatch",lambda x:x["offspring"][0].update(parent=346))
    add(final,"type_mismatch",lambda x:x["offspring"][-1].update(type=1))
    add(final,"origin_mismatch",lambda x:x["offspring"][-1]["origin"].__setitem__(1,1))
    add(final,"missing_death",lambda x:x["deaths"].pop(-1))
    add(final,"duplicate_death",lambda x:x["deaths"].append(x["deaths"][-1]))
    add(final,"death_id",lambda x:x["deaths"][-1].__setitem__(0,350))
    add(final,"dead_child_live",lambda x:x["offspring"][-1].update(delta={}))
    add(final,"credit_again",lambda x:x["pilot"].update(score=3370))
    add(final,"kill_again",lambda x:x["pilot"].update(kills=15))
    add(final,"rng_reset",lambda x:x.update(rng={}))
    add(blocked,"empty_failed_birth_rng",lambda x:x["rng"].update(offspring=662824084))
    add(breakup,"earlier_active_ancestor",lambda x:x["deaths"][0].__setitem__(1,0))
    add(breakup,"premature_parent",lambda x:x["deaths"][-1].__setitem__(1,1092))
    add(breakup,"wrong_birth_motion",lambda x:x["offspring"][-1].update(motion={}))
    tests.extend([("whitespace",final+b" "),("duplicate_revision",b'{"revision":1,'+final[1:])])
    for label,bad in tests:
        try:
            decode(bad)
        except (ValueError,TypeError,KeyError):
            continue
        raise ValueError(f"accepted malformed projection: {label}")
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
            receipt["adapter_sha256"]==sha((HERE/"d1_robot_lineage_capture.cpp").read_bytes()) and
            receipt["observations_sha256"]==sha(raw) and
            all(pin["files"].get(k)==v for k,v in deps.items()) and
            all(k in deps for k in ("src/core/d1_robot_offspring.cpp","src/core/robot_checkpoint.cpp",
                                    "src/core/matcen_checkpoint.cpp","src/core/flight_checkpoint.cpp")),"receipt")
    rows={};kills={};births={};rejects=set();status=0
    for line in raw.decode("ascii").splitlines():
        x=json.loads(line,object_pairs_hook=unique)
        if "state" in x:
            key=(x["lane"],x["generation"],x["phase"])
            require(key not in rows,"duplicate state")
            rows[key]=x["state"]
        elif "kill" in x or "birth" in x:
            dest=kills if "kill" in x else births
            key=(x["lane"],x["generation"])
            require(key not in dest,"duplicate event")
            dest[key]=x["kill"] if "kill" in x else x["birth"]
        elif "reject" in x:
            key=(x["lane"],x["reject"])
            require(key not in rejects,"duplicate native rejection")
            rejects.add(key)
        else:
            require(x=={"status":"PASS"},"unknown record");status+=1
    keys={(name,g,p) for name,(_,limit) in LANES.items() for g in range(limit+1) for p in PHASES}
    keys|={(name,0,"entry") for name in LANES}|{(name,limit,"final") for name,(_,limit) in LANES.items()}
    events={(n,g) for n,(_,limit) in LANES.items() for g in range(limit+1)}
    require(status==1 and set(rows)==keys and set(kills)==set(births)==events and
            rejects=={("chain",r) for r in REJECTS},"observation coverage")
    summary=validate_trace(rows,kills,births)
    args.output.mkdir()
    files={}
    for (name,g,phase),s in rows.items():
        data=encode(name,s)
        path=args.output/f"{name}-{g}-{phase}.json"
        path.write_bytes(data)
        require(typed_equal(decode(path.read_bytes()),project(s)),"independent readback")
        files[path.name]={"bytes":len(data),"sha256":sha(data)}
    n=negatives((args.output/"chain-6-final.json").read_bytes(),
                (args.output/"chain-1-breakup.json").read_bytes(),
                (args.output/"blocked-1-breakup.json").read_bytes())
    summary=dict(status="PASS",lanes=summary,files=files,native_dependencies=len(deps),
                 native_rejections=len(rejects),independent_rejections=n)
    (args.output/"summary.json").write_bytes(canonical(summary))
    print(json.dumps(summary,indent=2,sort_keys=True))


if __name__=="__main__":
    main()
