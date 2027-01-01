#!/usr/bin/env python3
"""Independent controlled gate schedule, RNG, origin and morph witness."""
import argparse
from copy import deepcopy
import json
from pathlib import Path
from verify_d1_generated_robot_projection import (
    ONE, canonical, unique, require, sha, integer, vector, step_rng, time_at, typed_equal,
)

HERE=Path(__file__).resolve().parent
FORMAT="d1-boss-gate-research"
LANES={"free":(6,12,1809),"pilot_block":(6,12,380),"object_full":(349,12,380),
       "effect_pressure":(345,12,1809),"shared":(6,19,362)}
TYPES=(0,1,8,9,10,11,12,15,16,18,19,20,22,0,8,11,19,20,8,20,8)
PILOT={"score":0,"kills":0,"energy":100*ONE,"shields":100*ONE,"drops":0}
RNG={"factory_random":1,"offspring_random":1,"path_random":1}
STATIC={"prefix","rooms"}
REJECTS={"missing_gate","future_gate","zero_gate","invalid_signal","lost_birth",
         "duplicate_birth","wrong_type","wrong_room","outside_origin","missing_part","factory_after_quota"}
CUTS={1,150,151,300,302,330,376,1576,1590,1605,1656}
I=5*ONE
CORNERS=((-20,20,-20),(20,20,-20),(20,-20,-20),(-20,-20,-20),
         (-20,20,20),(20,20,20),(20,-20,20),(-20,-20,20))


def rooms(name):
    # Ordered BFS, with start seeded into result but not the visited set.
    n=LANES[name][1]
    result=[1]; queue=[1]; visited=set()
    for r in queue:
        for next_room in (r+1,r-1):
            if 0<=next_room<n and next_room not in visited:
                visited.add(next_room); queue.append(next_room); result.append(next_room)
    return result


def arrival(rng,name,active):
    rng,a=step_rng(rng); rng,b=step_rng(rng)
    typ=TYPES[a*len(TYPES)//32768]
    order=rooms(name); room=order[b*len(order)//32768]
    if active>=4:
        return rng,None
    rng,c=step_rng(rng); rng,d=step_rng(rng)
    corner=CORNERS[c*8//32768]
    point=[corner[0]*d,corner[1]*d,room*40*ONE+corner[2]*d]
    return rng,(typ,room,point)


def base_stations(name):
    if name!="shared": return []
    first=arrival(1,name,0)[1][1]
    return [[r,4,False,False,3,0,0,-1] for r in range(2,19) if r!=first]


def recipe(name):
    prefix,n,_=LANES[name]
    return {"scenario":name,"prefix":prefix,"rooms":rooms(name),"room_count":n,
            "difficulty":0,"boss_slot":2,"gate_interval":I,"helper_limit":4,"budget":350,
            "production_allowance":15,"gate_types":TYPES,"initial_gate_rng":1,
            "corners":CORNERS,"stations":base_stations(name),"root_targets":[[2*ONE,0,0],[-2*ONE,0,0],[0,0,0]],
            "child_targets":[[0,ONE,0],[0,0,0]],"morph_limit":5,"grid_effect":10,"warning_effect":53,
            "source_pin":sha((HERE/"d1_stock_owner_source_pin.json").read_bytes()),
            "adapter":sha((HERE/"d1_boss_gate_capture.cpp").read_bytes())}


def morph(first_tick,tick,enabled):
    if not enabled: return []
    root=ONE//3; child=ONE//3; x=ONE; y=0
    for t in range(first_tick,tick+1):
        dt=time_at(t)-time_at(t-1)
        if root:
            root=max(0,root-dt)
            x=x+3*dt if root else 2*ONE
        if not root:
            child=max(0,child-dt)
            y=y+3*dt if child else ONE
        if not child: return []
    if root: return [[1,[[[x,0,0],root],[[-x,0,0],root],[[0,0,0],0]]],[0,[]]]
    return [[2,[]],[1,[[[0,y,0],child],[[0,0,0],0]]]]


def quick(v):
    a,b,c=sorted(map(abs,v))
    part=b//4+a//8
    return c+part+part//2


class Model:
    def __init__(self,name):
        self.name=name; self.prefix,_,self.end=LANES[name]
        self.tick=0
        self.last=0; self.rng=1; self.signal=0
        self.warning=[False,0,ONE//8,2]
        self.births=[]     # kind, source, type, first motion tick, morph enabled
        self.grid_births=[] # (room, point, tick before first age)
        self.attempts=[]
        self.pilot=deepcopy(PILOT)
        self.stations=base_stations(name)
        self.factory_rng=1
        self.last_activated=False
        self.event=(0,-1)
        if self.stations:
            for i in range(15): self.activate(i)

    def activate(self,i):
        row=self.stations[i]; row[2]=True; row[4]-=1
        row[5]=3; row[6]=30*ONE; row[7]=1000*ONE

    def active_helper_count(self,tick):
        return sum(kind=="gate" and not (i==0 and self.name in ("free","effect_pressure") and tick>1605)
                   for i,(kind,_,_,_,_) in enumerate(self.births))

    def advance(self,until):
        while self.tick<until:
            self.tick+=1; t=self.tick; now=time_at(t); dt=now-time_at(t-1)
            self.event=(0,-1)
            w=self.warning
            if not w[0]:
                w[2]-=dt
                while w[2]<0: w[2]+=ONE//8; w[1]=(w[1]+1)%3
            # The boss stays within the eligible range during this measured
            # fixture; this is not an independent AI/sight simulation.
            elapsed=now-self.last
            self.signal=2 if elapsed>I//2 else 1
            if self.signal==1: w[0]=True; w[1]=0
            else: w[0]=False
            w[3]=w[1]+2
            if elapsed>I:
                self.last=now-3*I//4
                active=self.active_helper_count(t)
                self.rng,candidate=arrival(self.rng,self.name,active)
                reason="helper_limit"
                if candidate is not None:
                    typ,room,point=candidate
                    # At tested call boundaries no new shots or debris
                    # are active. A removed helper's blast occupies one
                    # effect place until its own two-second expiry.
                    blast=(self.name in ("free","effect_pressure") and 1590<=t and
                           time_at(t-1)-time_at(1590)<2*ONE)
                    occupied=self.prefix+1+active+sum(b[0]=="factory" for b in self.births)+int(blast)
                    if occupied>=350:
                        reason="object_budget"
                    elif self.name=="pilot_block" and t==301:
                        initial=arrival(1,self.name,0)[1]
                        require(room==initial[1] and quick([x-y for x,y in zip(point,initial[2])])<2*ONE,
                                "independent pilot overlap")
                        reason="pilot_overlap"
                    else:
                        reason="created"
                        self.last=now
                        slot=self.prefix+len(self.births)
                        self.births.append(("gate",[room,point],typ,t,True))
                        self.grid_births.append((room,point,t-1))
                        self.event=(1,slot)
                if reason!="created": self.event=(1,-1)
                self.attempts.append((t,reason,self.rng))
            # The factory update follows the robot walk. All 15 single-
            # type sites start at tick 1 and finish after strictly > 1/2 s.
            for i,row in enumerate(self.stations):
                if not row[2]: continue
                row[6]-=dt
                if len(self.births)>=15: continue
                row[7]+=dt
                if row[3]:
                    if row[7]<=ONE//2: continue
                    row[3]=False; row[5]-=1; row[7]=0
                    self.births.append(("factory",[i],2,t+1,i<5))
                    continue
                self.factory_rng,draw=step_rng(self.factory_rng)
                delay=abs(row[0]*40-15)*ONE//64+2*draw+2*ONE
                if delay>5*ONE: self.factory_rng,draw=step_rng(self.factory_rng); delay=5*ONE+draw
                require(t==1 and row[7]>delay,"unexpected station threshold")
                row[3]=True; row[7]=0
                self.grid_births.append((row[0],[0,0,row[0]*40*ONE],t))
            if self.name in ("free","effect_pressure"):
                if t==1571: self.pilot["energy"]=100*ONE-ONE//2
                if t==1576: self.pilot["kills"]=1; self.pilot["score"]=123

    def verify(self,row):
        s=row["state"]; tick=s["tick"]
        self.advance(tick)
        if row["phase"]=="activated_last":
            require(self.name=="shared" and tick==301 and not self.last_activated,"activation cut")
            self.activate(len(self.stations)-1); self.last_activated=True; self.event=(0,-1)
        require(typed_equal(s["gate"],[self.last,self.rng,self.signal]),f"{self.name}/{tick}: gate schedule/RNG")
        require(typed_equal(s["warning"],self.warning),"warning phase")
        require((row["attempt"],row["created"])==self.event,"native observer event")
        require(s["prefix"]==self.prefix and s["rooms"]==rooms(self.name) and
                s["time"]==time_at(tick) and s["remainder"]==20*tick and s["boss"][:3]==[2,2,time_at(tick)],
                "identity/tick/ordered rooms")
        require(typed_equal(s["stations"],self.stations) and s["factory_random"]==self.factory_rng and
                s["offspring_random"]==1 and integer(s["path_random"],0,2**32-1),"separate factory/offspring/path RNG")
        require(typed_equal({k:s[k] for k in PILOT},self.pilot),"pilot totals")
        require(len(s["generated"])==len(self.births),"append count")
        for i,(g,(kind,source,typ,first,forming)) in enumerate(zip(s["generated"],self.births)):
            require(g["slot"]==self.prefix+i and g["type"]==typ and g["origin"][0]==kind,"append identity/type/tag")
            if kind=="gate": require(g["origin"][1:]==source,"independently selected room and origin")
            else: require(g["origin"][1]==source[0],"station source")
            killed=i==0 and self.pilot["kills"]==1
            require(g["alive"]==(not killed or tick<1605) and
                    g["shields"]==(-ONE if killed else (100*ONE if kind=="factory" else 0)),"death and hull distinction")
            require(typed_equal(g["parts"],morph(first,tick,forming and not killed)),"morph points")
            require(vector(g["position"]) and vector(g["velocity"]) and vector(g["spin"]) and
                    len(g["orientation"])==3 and all(vector(v) for v in g["orientation"]),"observed motion shape")
        require(s["deaths"]==([] if not self.pilot["kills"] else
                [[self.prefix,time_at(tick)-time_at(1575) if tick<1605 else None]]),"persistent death")
        grids=[(room,point,time_at(tick)-time_at(first)) for room,point,first in self.grid_births
               if time_at(tick)-time_at(first)<2*ONE]
        # A slot can be reused; compare effect semantic source rather than slot order.
        actual=[(e[4],e[5],e[1]) for e in s["effects"] if e[2]==10]
        require(sorted(grids)==sorted(actual),"grid birth/age")
        blast=[e[1] for e in s["effects"] if e[2]==3]
        require(blast==([time_at(tick)-time_at(1590)] if self.pilot["kills"] and 1590<=tick and
                        time_at(tick)-time_at(1590)<2*ONE else []),"blast lifetime")
        require(len(s["effects"])==len(grids)+len(blast),"unexpected fixture effects")
        require(s["bolts"]==0 and s["debris"]==0,"selected quiet object cuts")
        require(row["pending_audio"]==(row["phase"]=="pending"),"pending cue label")


def encode(name,phase,s):
    changes=[[i,r] for i,r in enumerate(s["stations"]) if r!=base_stations(name)[i]]
    return {"format":FORMAT,"revision":1,"profile":sha(canonical(recipe(name))),"lane":name,"phase":phase,
            "clock":[s["tick"],s["time"],s["remainder"]],
            "stations":changes,"pilot":{k:s[k] for k in PILOT if s[k]!=PILOT[k]},
            "rng":{k:s[k] for k in RNG if s[k]!=RNG[k]},
            "boss":s["boss"],"gate":s["gate"],"warning":s["warning"],
            "generated":[{k:v for k,v in g.items() if k!="slot"} for g in s["generated"]],
            "deaths":s["deaths"],"effects":s["effects"],
            "observed":{k:v for k,v in s.items() if k not in STATIC|set(PILOT)|set(RNG)|
                        {"tick","time","remainder","stations","boss","gate","warning","generated","deaths","effects"}}}


def decode(raw,name,phase,expected):
    require(len(raw)<=262144,"fragment size")
    d=json.loads(raw,object_pairs_hook=unique)
    require(raw==canonical(d) and set(d)==set(encode(name,phase,expected)) and
            d["format"]==FORMAT and type(d["revision"]) is int and d["revision"]==1 and
            d["profile"]==sha(canonical(recipe(name))) and d["lane"]==name and d["phase"]==phase,
            "canonical fixture identity")
    stations=base_stations(name)
    last=-1
    for i,r in d["stations"]:
        require(integer(i,last+1,len(stations)-1) and not typed_equal(r,stations[i]),"sparse stations")
        stations[i]=r; last=i
    require(set(d["pilot"])<=set(PILOT) and all(not typed_equal(PILOT[k],v) for k,v in d["pilot"].items()),"pilot delta")
    require(set(d["rng"])<=set(RNG) and all(integer(v,0,2**32-1) and v!=1 for v in d["rng"].values()),"RNG delta")
    s={"prefix":LANES[name][0],"rooms":rooms(name),"tick":d["clock"][0],"time":d["clock"][1],
       "remainder":d["clock"][2],"stations":stations,**PILOT,**d["pilot"],**RNG,**d["rng"],
       "boss":d["boss"],"gate":d["gate"],"warning":d["warning"],"deaths":d["deaths"],"effects":d["effects"],
       "generated":[{"slot":LANES[name][0]+i,**g} for i,g in enumerate(d["generated"])],**d["observed"]}
    require(typed_equal(s,expected) and canonical(encode(name,phase,s))==raw,"observation binding")
    return s


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--native",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    a=p.parse_args()
    raw=(a.native/"observations.jsonl").read_bytes()
    receipt=json.loads((a.native/"native-run.json").read_text())
    pin=json.loads((HERE/"d1_stock_owner_source_pin.json").read_text()); deps=receipt["source_blobs"]
    require(receipt["status"]=="PASS" and receipt["win64_commit"]==pin["win64_commit"] and
            receipt["adapter_sha256"]==sha((HERE/"d1_boss_gate_capture.cpp").read_bytes()) and
            receipt["observations_sha256"]==sha(raw) and all(pin["files"].get(k)==v for k,v in deps.items()) and
            all(k in deps for k in ("src/core/d1_robot_boss.cpp","src/core/d1_robot_factory.cpp",
                                    "src/core/robot_checkpoint.cpp","src/core/d1_effects.cpp")),"source binding")
    rows=list(map(json.loads,raw.splitlines()))
    require(rows[-1]=={"status":"PASS"} and all("status" not in r for r in rows[:-1]),"footer")
    a.output.mkdir()
    models={n:Model(n) for n in LANES}; seen={n:[] for n in LANES}
    count=negatives=0; rejects=set(); boundaries=[]; visibility=[]; audio=[]; pending=0
    for row in rows[:-1]:
        if "reject" in row:
            require(row["reject"] not in rejects,"duplicate native rejection")
            rejects.add(row["reject"]); continue
        if "boundary" in row:
            offset,elapsed,due,last,signal=row["boundary"]
            require([due,last,signal]==[elapsed>I,offset+(elapsed-3*I//4 if elapsed>I else 0),
                                         2 if elapsed>I//2 else 1],"wide standalone gate clock")
            boundaries.append((offset,elapsed)); continue
        if "visibility" in row:
            seen_flag,due,last,signal=row["visibility"]
            require([due,last,signal]==[seen_flag,I//4+1 if seen_flag else 0,2 if seen_flag else 0],
                    "distance and visibility gate")
            visibility.append(seen_flag); continue
        if "state" not in row:
            audio.append(row["pending_audio"]);continue
        name=row["lane"]; phase=row["phase"]; s=row["state"]
        if phase=="pending":
            Model("free").verify(row); pending+=1
        else:
            models[name].verify(row); seen[name].append((s["tick"],phase))
        fragment=encode(name,phase,s); data=canonical(fragment)
        path=a.output/f"{name}-{s['tick']}-{phase}.json"; path.write_bytes(data)
        require(typed_equal(decode(path.read_bytes(),name,phase,s),s),"roundtrip")
        count+=1
        controls=[lambda x:x.update(profile="0"*64),lambda x:x["gate"].__setitem__(0,x["gate"][0]+1),
                  lambda x:x["gate"].__setitem__(1,x["gate"][1]^1),lambda x:x["warning"].__setitem__(1,99)]
        if fragment["generated"]:
            controls.extend([lambda x:x["generated"][0].update(slot=999),lambda x:x["generated"].pop(0)])
            if fragment["generated"][-1]["origin"][0]=="gate":
                controls.append(lambda x:x["generated"][-1]["origin"].__setitem__(1,-1))
        if fragment["deaths"]:
            controls.append(lambda x:x["deaths"].clear())
        if fragment["stations"]:
            controls.append(lambda x:x["stations"][0][1].__setitem__(5,99))
        for mutate in controls:
            bad=deepcopy(fragment); mutate(bad)
            try: decode(canonical(bad),name,phase,s)
            except (ValueError,TypeError,KeyError,IndexError): negatives+=1
            else: raise ValueError(f"admitted malformed {name}/{phase}")
    for n,m in models.items():
        expected=sorted((t,"tick") for t in (CUTS|{m.end}|{t for t,_,_ in m.attempts}|
                                            ({32,33} if n=="shared" else set())) if t<=m.end)
        if n=="shared": expected.insert(expected.index((301,"tick"))+1,(301,"activated_last"))
        require(seen[n]==expected,f"missing or extra cuts for {n}")
    require(rejects==REJECTS and audio==[[1,0]] and pending==1 and visibility==[False,True] and
            boundaries==[(o,t) for o in (0,65536*ONE) for t in (I//2,I//2+1,I,I+1)],"complete boundaries")
    report={"status":"PASS","fragments":count,"source_dependencies":len(deps),"native_rejections":len(rejects),
            "independent_rejections":negatives,"clock_visibility_controls":len(boundaries)+len(visibility),
            "attempts":{n:m.attempts for n,m in models.items()},"observations_sha256":sha(raw)}
    (a.output/"summary.json").write_bytes(canonical(report))
    print(json.dumps({k:v for k,v in report.items() if k!="attempts"},sort_keys=True))


if __name__=="__main__":
    main()
