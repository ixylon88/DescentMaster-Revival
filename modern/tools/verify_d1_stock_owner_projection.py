#!/usr/bin/env python3
"""Independent owner projection and clock/feedback/death oracle, not a save reader."""
import argparse
from dataclasses import replace
import json
from pathlib import Path

from verify_d1_stock_placement_diff import canonical, unique, require, reject, sha
from verify_d1_stock_pilot_diff import (
    ONE, MAX_KILLS, PIN, probe_entry, mines_from, decode as decode_core,
    encode as encode_core, expand_pilot, contact_values, project
)

FORMAT="d1-stock-owner-research"
NS=1_000_000_000
TICK_MAX=((2**63-1)//ONE-32768)*60
DEATH_DELAY=ONE//4
REMOVAL=DEATH_DELAY+ONE//4 # synthetic clip is exactly ONE/2
CONTACTS={"shield": (13,), "hostage": (34,), "pair": (2,6)}
PHASES=("pending","delivered","delivered_reload","subtick","next")


def integer(x,min_value,max_value):
    return type(x) is int and min_value<=x<=max_value


def time_at(tick):
    return tick*ONE//60


def on_tick(t):
    if type(t) is not int or t<0:
        return False
    n=(t*60+ONE-1)//ONE
    return time_at(n)==t


def elapsed_on_tick(tick,elapsed):
    return integer(elapsed,0,time_at(tick)) and on_tick(time_at(tick)-elapsed)


def advance(tick,remainder,ns):
    n,r=divmod(remainder+ns*60,NS)
    return tick+n,r


def feedback(value):
    keys={"added","score_time","message_time","messages","sounds","selections"}
    require(type(value) is dict and set(value)==keys,"feedback shape")
    require(integer(value["added"],-(1<<31),(1<<31)-1) and
            integer(value["score_time"],0,4*ONE) and
            integer(value["message_time"],0,3*ONE) and
            (not value["added"] or value["score_time"]>0),"feedback counters")
    messages,sounds,selections=(value[k] for k in ("messages","sounds","selections"))
    require(type(messages) is list and len(messages)<=3 and
            type(sounds) is list and len(sounds)<=350 and
            type(selections) is list and len(selections)<=350,"feedback counts")
    for item in messages:
        require(type(item) is list and len(item)==4 and integer(item[0],0,6)
                and integer(item[1],0,25) and type(item[2]) is bool
                and integer(item[3],-(1<<31),(1<<31)-1),"message fields")
        kind,ident,_,_=item
        require((ident<=6 or 10<=ident<=23 or ident==25) if kind==0 else ident<5,
                "message identity")
    require(all(integer(s,0,(1<<31)-1) for s in sounds),"pending sound")
    for item in selections:
        require(type(item) is list and len(item)==2 and integer(item[0],153,156)
                and type(item[1]) is bool,"selection cue")
    return value


def owner_fields(state):
    return {key:state[key] for key in ("tick","remainder","input","last_rescue","feedback","deaths")}


def check_owner(owner, pilot, prefix_hosts, death_slots, clip_removal):
    require(type(owner) is dict and set(owner)=={"tick","remainder","input","last_rescue","feedback","deaths"},
            "owner shape")
    t,r=owner["tick"],owner["remainder"]
    require(integer(t,1,TICK_MAX-1) and integer(r,0,NS-1),"clock domain")
    inp=owner["input"]
    require(type(inp) is list and len(inp)==4 and all(type(x) is bool for x in inp[:3])
            and integer(inp[3],0,10),"pending controls")
    boarded=pilot["hostages_on_board"]
    rescue=owner["last_rescue"]
    require((boarded==0 and rescue is None) or
            (0<boarded<=prefix_hosts and integer(rescue,1,time_at(t)) and on_tick(rescue)),"rescue authority")
    feedback(owner["feedback"])
    deaths=owner["deaths"]
    require(type(deaths) is list and len(deaths)<=len(death_slots),"death count")
    prior=-1
    for d in deaths:
        require(type(d) is dict and set(d)=={"slot","elapsed"} and
                type(d["slot"]) is int and d["slot"] in death_slots and d["slot"]>prior,
                "ordinary death identity/order")
        prior=d["slot"]
        age=d["elapsed"]
        require((age is None and time_at(t)>=clip_removal) or
                (elapsed_on_tick(t,age) and age<clip_removal),"death age/grid")
    return time_at(t)


def read_fragment(raw,mine,entry,synthetic_entry):
    require(len(raw)<=32768,"fragment size")
    obj=json.loads(raw.decode("ascii"),object_pairs_hook=unique)
    require(type(obj) is dict and set(obj)=={"format","revision","profile","core","owners"}
            and obj["format"]==FORMAT and type(obj["revision"]) is int and obj["revision"]==1,
            "fragment schema")
    require(raw==canonical(obj),"noncanonical")
    profile=obj["profile"]
    owner=obj["owners"]
    if profile=="stock":
        core=obj["core"]
        q=decode_core(canonical(core),mine,entry,0)
        hosts=sum(r.type==3 for r in mine.prefix if r.ordinal in core["removed"])
        now=check_owner(owner,q["pilot"],hosts,set(),0)
        return q["pilot"], q["total_kills"],now
    require(profile=="ordinary-death-fixture","unknown profile")
    core=obj["core"]
    require(type(core) is dict and set(core)=={"entry_sha256","pilot"} and
            core["entry_sha256"]==synthetic_entry.digest,"synthetic recipe")
    pilot=expand_pilot(synthetic_entry,core["pilot"])
    now=check_owner(owner,pilot,0,{1},REMOVAL)
    return pilot,min(MAX_KILLS,synthetic_entry.kills+len(owner["deaths"])),now


def selected(pilot,kills):
    return dict(energy=pilot["energy"],shields=pilot["shields"],score=pilot["score"],
                lives=pilot["lives"],hostages=pilot["hostages_on_board"],kills=kills)


def fragment(profile,core,owner):
    return canonical(dict(format=FORMAT,revision=1,profile=profile,core=core,owners=owner))


def same_except(a,b,key):
    return {k:v for k,v in a.items() if k!=key}=={k:v for k,v in b.items() if k!=key}


def check_contact_phases(rows,label):
    p,d,l,s,n=(rows[(label,name)] for name in PHASES)
    require((p["tick"],p["remainder"],p["game_time"])==(2,40,2184),"contact anchor")
    require(d==l and same_except(p,d,"feedback") and
            same_except(p["feedback"],d["feedback"],"sounds") and
            p["feedback"]["sounds"] and not d["feedback"]["sounds"],"delivery is not reward")
    require(same_except(d,s,"remainder") and (s["tick"],s["remainder"])==advance(d["tick"],d["remainder"],1),
            "subtick must change only fraction")
    require((n["tick"],n["remainder"])==advance(s["tick"],s["remainder"],16666666)
            and n["game_time"]==time_at(n["tick"]),"next clock")
    for key in ("pilot","entry","pilot_delta","removed_slots","last_rescue","deaths"):
        require(p[key]==n[key],"duplicate/nonstable contact authority")
    f=p["feedback"]
    require(n["feedback"]["messages"]==f["messages"] and n["feedback"]["sounds"]==[]
            and n["feedback"]["message_time"]==f["message_time"]-(n["game_time"]-p["game_time"]),
            "HUD/sound continuation")
    # A zero added-score line keeps its timer; positive lines count down.
    expected=f["score_time"]-(n["game_time"]-p["game_time"]) if f["added"] else f["score_time"]
    require(n["feedback"]["score_time"]==expected and n["feedback"]["added"]==f["added"],"score display clock")
    required={"shield": [[0,2,True,112]], "hostage": [[1,0,True,0]],
              "pair": [[0,2,True,112],[0,1,True,112]]}[label]
    # The exact order is captured and compared across restores. For the pair
    # the independent contact model proves membership, not collision ordering.
    require(sorted(f["messages"])==sorted(required) and len(f["sounds"])==len(required)
            and f["message_time"]==3*ONE and f["score_time"]==2*ONE*len(required),
            "contact feedback model")
    require((f["added"],p["last_rescue"])==((1000,time_at(2)) if label=="hostage" else (0,None)),
            "score display or rescue timestamp")


def check_death_phases(rows,report):
    b,k,d,x,r,l=(rows[("death",phase)] for phase in ("before","killed","report_drained","breakup","removed","removed_reload"))
    require(not b["deaths"] and b["pilot"]["kills"]==7 and b["pilot"]["score"]==1200,"death entry")
    require(k==d and r==l and report=={"slot":1,"credited":True,"points":500},"report vs durable owner")
    for row in (k,x,r):
        require(row["pilot"]["kills"]==8 and row["pilot"]["score"]==1700 and
                len(row["deaths"])==1 and row["deaths"][0]["slot"]==1,"one death/credit")
    require(0<=k["deaths"][0]["elapsed"]<DEATH_DELAY and
            DEATH_DELAY<=x["deaths"][0]["elapsed"]<REMOVAL and r["deaths"][0]["elapsed"] is None,
            "death phase partition")
    require(time_at(x["tick"])-x["deaths"][0]["elapsed"]==time_at(k["tick"])-k["deaths"][0]["elapsed"],
            "breakup age has another origin")


def negative_controls(stock,death,mine,entry,syn):
    tests=[]
    s=json.loads(stock);d=json.loads(death)
    from copy import deepcopy
    def owner_mut(base,key,value):
        modified=deepcopy(base)
        modified["owners"][key]=value
        return canonical(modified)
    for k,v in (("tick",0),("tick",True),("remainder",NS),("remainder",-1),
                ("last_rescue",None),("last_rescue",2185),("last_rescue",3276),
                ("input",[False,False,False,11])):
        tests.append(owner_mut(s,k,v))
    for k,v in (("added",1),("message_time",3*ONE+1),("sounds",[-1]),
                ("selections",[[160,True]]),("messages",[[0,99,True,0]])):
        f=deepcopy(s["owners"]["feedback"]);f[k]=v
        if k=="added": f["score_time"]=0
        tests.append(owner_mut(s,"feedback",f))
    for deaths in ([{"slot":0,"elapsed":0}],[{"slot":1,"elapsed":1}],
                   [{"slot":1,"elapsed":0},{"slot":1,"elapsed":0}],
                   [{"slot":1,"elapsed":REMOVAL}]):
        tests.append(owner_mut(d,"deaths",deaths))
    tests+=[stock[:-1],stock.replace(b'"revision":1',b'"revision":1,"revision":1',1)]
    for bad in tests:
        reject(lambda:read_fragment(bad,mine,entry,syn))
        read_fragment(stock,mine,entry,syn)
        read_fragment(death,mine,entry,syn)
    return len(tests)


def run(hog,pig,native,output):
    trace=(native/"observations.jsonl").read_bytes()
    receipt=json.loads((native/"native-run.json").read_text())
    require(receipt["status"]=="PASS" and receipt["win64_commit"]==PIN and
            receipt["observations_sha256"]==sha(trace),"native receipt")
    h,p=hog.read_bytes(),pig.read_bytes()
    require(receipt["inputs"]=={hog.name:sha(h),pig.name:sha(p)},"resource receipt")
    mines,masks=mines_from(h,p);mine=mines["level01.rdl"];entry=probe_entry()
    sv=entry.values;sv["score"]=1200
    syn=replace(entry,fields=tuple(sorted(sv.items())),kills=7)
    rows={};negatives=set();report=None
    for line in trace.decode("ascii").splitlines():
        obj=json.loads(line,object_pairs_hook=unique)
        if "state" in obj:
            key=(obj["lane"],obj["phase"])
            require(key not in rows,"duplicate observation")
            rows[key]=obj["state"]
        elif "reject" in obj:
            key=(obj["lane"],obj["reject"])
            require(key not in negatives,"duplicate native negative")
            negatives.add(key)
        elif "report" in obj:
            require(report is None and obj["lane"]=="death","unexpected report")
            report=obj["report"]
        else: require(obj=={"status":"PASS"},"unknown record")
    expected={("stock","entry")}|{(label,phase) for label in CONTACTS for phase in PHASES}
    expected|={("death",phase) for phase in ("before","killed","report_drained","breakup","removed","removed_reload")}
    require(set(rows)==expected,"incomplete trace")
    for label in CONTACTS:
        check_contact_phases(rows,label)
    check_death_phases(rows,report)
    for label in CONTACTS:
        required={"remainder_range","hud_timer_range","negative_sound","nonfresh_receiver"}
        if label=="hostage": required|={"rescue_missing","rescue_off_tick","passenger_missing","rescue_future"}
        require({n for l,n in negatives if l==label}==required,"missing native contact rejects")
    require({n for l,n in negatives if l=="death"}=={"death_off_tick","nonrobot_slot","duplicate_death","kill_count"},
            "missing native death rejects")
    output.mkdir()
    fragments={}
    for (lane,phase),state in rows.items():
        owner=owner_fields(state)
        if lane=="death":
            profile="ordinary-death-fixture"
            require(state["level_slots"]==2 and state["generated"]==0 and not state["removed_slots"],
                    "synthetic identity")
            base=syn
            core={"entry_sha256":syn.digest,"pilot":state["pilot_delta"]}
        else:
            profile="stock"
            ordinals=CONTACTS.get(lane,())
            base=entry
            records=[r for r in mine.prefix if r.ordinal in ordinals]
            current=contact_values(entry,records)
            expected_slots=[i for i,r in enumerate(mine.prefix) if r.ordinal in ordinals]
            require(state["level_slots"]==len(mine.records) and state["generated"]==0 and
                    [x[0] for x in state["removed_slots"]]==expected_slots and
                    state["pilot_delta"]==project(entry,current),"native placement/pilot")
            occupied=tuple(r.present and r.ordinal not in ordinals for r in mine.prefix)
            core=json.loads(encode_core(mine,entry,occupied,current))
        raw=fragment(profile,core,owner)
        name=lane+"-"+phase+".json"
        path=output/name;path.write_bytes(raw)
        pilot,kills,now=read_fragment(path.read_bytes(),mine,entry,syn)
        require(state["entry"]==selected(base.values,base.kills) and state["pilot"]==selected(pilot,kills)
                and now==state["game_time"],"native readback mismatch")
        fragments[name]={"bytes":len(raw),"sha256":sha(raw)}
    checks=negative_controls((output/"hostage-pending.json").read_bytes(),
                             (output/"death-killed.json").read_bytes(),mine,entry,syn)
    require(hog.read_bytes()==h and pig.read_bytes()==p,"inputs changed")
    result=dict(status="PASS",stock_fragments=16,synthetic_fragments=6,
                native_rejections=len(negatives),independent_rejections=checks,
                native_dependencies=len(receipt["source_blobs"]),wall_masks=masks,
                fragments=fragments)
    (output/"summary.json").write_bytes(canonical(result))
    print(json.dumps(result,indent=2,sort_keys=True))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("hog","pig","native","output"):
        parser.add_argument("--"+name,type=Path,required=True)
    args=parser.parse_args()
    run(args.hog,args.pig,args.native,args.output)


if __name__=="__main__":
    main()
