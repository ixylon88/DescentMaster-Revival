#!/usr/bin/env python3
"""Independent station/quota/morph witness and bounded research fragment reader."""
import argparse
from copy import deepcopy
import json
from pathlib import Path
from verify_d1_generated_robot_projection import (
    ONE, canonical, unique, require, sha, integer, vector, step_rng, time_at, typed_equal,
)

HERE=Path(__file__).resolve().parent
FORMAT="d1-factory-morph-research"
LANES={"free":(2,1,1,6),"pressure":(348,1,1,6),"occupied":(2,1,0,6),"quota":(2,16,1,2)}
PHASES={"free":{"entry":1,"activated":1,"grid":2,"waiting":12,"attempt":33,"child_growing":53,"mature":92},
        "pressure":{"entry":1,"activated":1,"grid":2,"waiting":12,"attempt":33,"suffix":53},
        "occupied":{"entry":1,"activated":1,"repelled":2,"repelled_again":53},
        "quota":{"entry":1,"activated":1,"grid":2,"quota_full":33,"expired":1561,
                 "reactivated":1561,"frozen":1573,"quota_released":1579,"suffix":1639}}
REJECTS={"capacity","lives","types","deadline","pending_timer","grid_age",
         "source_station","hidden_child","point_time","point_count"}
PILOT={"score":0,"kills":0,"level_kills":0,"energy":100*ONE,"shields":100*ONE}
FIELDS={"tick","time","remainder","prefix","factory_random","offspring_random","path_random",
        "ship","stations","changes","generated","effects","deaths"}|set(PILOT)


def base(lane):
    prefix,count,start,mask=LANES[lane]
    return [[start+i,mask,False,False,3,0,0,-1] for i in range(count)]


def recipe(lane):
    return {"scenario":lane,"prefix":LANES[lane][0],"stations":base(lane),"difficulty":2,
            "object_budget":350,"production_allowance":15,"active_morph_limit":5,"grid_duration":ONE,
            "station_duration":26*ONE,"root_targets":[[2*ONE,0,0],[-2*ONE,0,0]],
            "child_target":[0,2*ONE,0],"child_parent":0,"initial_factory_rng":1,
            "entry_pilot":PILOT,"source_pin":sha((HERE/"d1_stock_owner_source_pin.json").read_bytes()),
            "adapter":sha((HERE/"d1_factory_morph_capture.cpp").read_bytes())}


def morph(birth,tick,enabled):
    if not enabled: return []
    root=ONE//3
    child=2*ONE//3
    pos=ONE
    cy=0
    for t in range(birth+1,tick+1):
        dt=time_at(t)-time_at(t-1)
        if root:
            root=max(0,root-dt)
            pos=pos+3*dt if root else 2*ONE
        if not root:
            child=max(0,child-dt)
            cy=cy+3*dt if child else 2*ONE
        if not child: return []
    if root: return [[1,[[[pos,0,0],root],[[-pos,0,0],root]]],[0,[]]]
    return [[2,[]],[1,[[[0,cy,0],child]]]]


class Model:
    def __init__(self,lane):
        self.lane=lane
        self.stations=base(lane)
        self.tick=1
        self.rng=1
        self.births=[]
        self.pilot=deepcopy(PILOT)
        self.grid_births=[]
        self.repel_births=[]

    def draw(self):
        self.rng,value=step_rng(self.rng)
        return value

    def activation(self,i):
        s=self.stations[i]
        require(not s[2] and s[4]>0,"independent activation")
        s[2]=True; s[4]-=1; s[5]=5; s[6]=26*ONE; s[7]=1000*ONE

    def advance(self,until,event_y):
        while self.tick<until:
            self.tick+=1
            t=self.tick
            dt=time_at(t)-time_at(t-1)
            if self.lane=="quota" and t==1579:
                self.pilot.update(score=500,kills=1,level_kills=1,energy=98*ONE)
            for i,s in enumerate(self.stations):
                if not s[2]: continue
                s[6]-=dt
                if s[6]<=0: s[2]=False
                if not s[5] or len(self.births)>=15+self.pilot["kills"]: continue
                s[7]+=dt
                if s[3]:
                    if s[7]<=ONE//2: continue
                    s[3]=False; s[5]-=1; s[7]=0
                    typ=1 if s[1]==2 else 1+(self.draw()*2//32768)
                    if self.lane!="pressure":
                        active=sum(bool(morph(b,t,enabled)) for _,_,b,enabled in self.births)
                        self.births.append((i,typ,t,active<5))
                    continue
                # Only t=2 and the occupied-room repel events cross a delay
                # threshold in these lanes. At other ticks use the axial
                # lower bound (and verify that it cannot trigger a new grid).
                y=abs(event_y) if t==until else 0
                z=s[0]*40*ONE
                major,minor=max(z,y),min(z,y)
                part=minor//4
                distance=major+part+part//2
                delay=distance//64+self.draw()*2+2*ONE
                if delay>5*ONE: delay=5*ONE+self.draw()
                if delay<2*ONE: delay=3*ONE//2+self.draw()*2
                if s[7]<=delay: continue
                require(t==until,"unexpected intervening threshold")
                if self.lane=="occupied":
                    s[7]=delay//2
                    self.pilot["shields"]-=4*ONE
                    self.repel_births.append(t)
                else:
                    s[3]=True; s[7]=0
                    self.grid_births.append((i,t))

    def verify(self,phase,s):
        require(set(s)==FIELDS and s["tick"]==PHASES[self.lane][phase],"state schema/tick")
        require(vector(s["ship"]) and s["ship"][0]==s["ship"][2]==0 and abs(s["ship"][1])<=ONE,
                "controlled pilot axis")
        self.advance(s["tick"],s["ship"][1])
        if phase=="activated":
            for i in range(len(self.stations)): self.activation(i)
        if phase=="reactivated": self.activation(15)
        require(typed_equal(s["stations"],self.stations),f"{self.lane}/{phase}: station arithmetic")
        require(s["factory_random"]==self.rng,"factory RNG")
        require(s["offspring_random"]==1 and integer(s["path_random"],0,2**32-1),"separate RNGs")
        require(s["prefix"]==LANES[self.lane][0] and s["time"]==time_at(self.tick)
                and s["remainder"]==20*self.tick,"fixed tick/remainder")
        require(typed_equal({k:s[k] for k in PILOT},self.pilot),"pilot totals")
        require(s["changes"]==[i for i,x in enumerate(self.stations) if x!=base(self.lane)[i]],"sparse stations")
        require(len(s["generated"])==len(self.births),"append count")
        for idx,(g,(i,typ,b,enabled)) in enumerate(zip(s["generated"],self.births)):
            require(set(g)=={"slot","type","station","initial_orientation","shields","segment","position",
                             "velocity","orientation","spin","path_count","pursuit","memory","parts"},"robot fields")
            require(g["slot"]==s["prefix"]+idx and g["type"]==typ and g["station"]==i
                    and g["segment"]==self.stations[i][0] and g["shields"]==1000*ONE,"birth identity")
            require(g["position"]==[0,0,g["segment"]*40*ONE] and g["velocity"]==[0,0,0],"stationary fixture")
            require(typed_equal(g["parts"],morph(b,self.tick,enabled)),f"morph hierarchy {self.lane}/{phase}/{idx}")
            require(all(type(g[k]) is list and len(g[k])==3 and all(vector(v,-ONE-32,ONE+32) for v in g[k])
                        for k in ("orientation","initial_orientation")) and vector(g["spin"])
                    and integer(g["path_count"],0,350) and integer(g["pursuit"],0,10)
                    and integer(g["memory"],0,2**31-1),"bounded observed motion/AI")
        grids=[(i,time_at(self.tick)-time_at(t)) for i,t in self.grid_births
               if time_at(self.tick)-time_at(t)<=3*ONE//2]
        require([(owner,age) for _,age,kind,owner in s["effects"] if kind=="grid"]==grids,"grid ages and owners")
        require([(owner,age) for _,age,kind,owner in s["effects"] if kind=="pilot"]==
                [(0,time_at(self.tick)-time_at(t)) for t in self.repel_births],"repel feedback")
        require(all(kind in ("grid","pilot","death") and integer(slot,0,349) and integer(age,0,2**31-1)
                    and integer(owner,0,349) for slot,age,kind,owner in s["effects"]),"effect metadata")
        require(s["deaths"]==([] if self.pilot["kills"]==0 else [[1,1093 if self.tick==1579 else None]]),
                "placed death remains bound to its original ID")


def encode(lane,phase,s):
    changes=[[i,row] for i,row in enumerate(s["stations"]) if row!=base(lane)[i]]
    return {"format":FORMAT,"revision":1,"profile":sha(canonical(recipe(lane))),"lane":lane,"phase":phase,
            "clock":[s["tick"],s["time"],s["remainder"]],
            "stations":changes,"pilot":{k:s[k] for k in PILOT if s[k]!=PILOT[k]},
            "rng":{k:s[k] for k in ("factory_random","offspring_random","path_random") if s[k]!=1},
            "ship":s["ship"],"generated":[{k:v for k,v in g.items() if k!="slot"} for g in s["generated"]],
            "effects":s["effects"],"deaths":s["deaths"]}


def decode(raw,lane,phase,expected):
    require(len(raw)<=262144,"fragment size")
    d=json.loads(raw,object_pairs_hook=unique)
    require(raw==canonical(d) and type(d) is dict,"canonical fragment")
    require(set(d)=={"format","revision","profile","lane","phase","clock","stations","pilot","rng","ship",
                     "generated","effects","deaths"} and d["format"]==FORMAT and type(d["revision"]) is int
            and d["revision"]==1 and d["profile"]==sha(canonical(recipe(lane))) and d["lane"]==lane
            and d["phase"]==phase,"fragment identity")
    stations=base(lane)
    indices=[]
    for i,row in d["stations"]:
        require(integer(i,0,len(stations)-1) and (not indices or i>indices[-1]) and
                not typed_equal(row,stations[i]),"sparse station order")
        indices.append(i); stations[i]=row
    require(set(d["pilot"])<=set(PILOT) and all(not typed_equal(PILOT[k],v) for k,v in d["pilot"].items()),"pilot delta")
    rng=dict.fromkeys(("factory_random","offspring_random","path_random"),1)
    require(set(d["rng"])<=set(rng) and all(integer(v,0,2**32-1) and v!=1 for v in d["rng"].values()),"rng delta")
    rng.update(d["rng"])
    s={"tick":d["clock"][0],"time":d["clock"][1],"remainder":d["clock"][2],"prefix":LANES[lane][0],
       **PILOT,**d["pilot"],**rng,"ship":d["ship"],"stations":stations,"changes":indices,
       "generated":[{"slot":LANES[lane][0]+i,**g} for i,g in enumerate(d["generated"])],
       "effects":d["effects"],"deaths":d["deaths"]}
    # All station/RNG/identity/morph fields have already been independently
    # established by Model; other exact fields are observation-bound, not
    # arbitrary writable native save values.
    require(typed_equal(s,expected) and canonical(encode(lane,phase,s))==raw,"observation binding")
    return s


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--native",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    a=p.parse_args()
    raw=(a.native/"observations.jsonl").read_bytes()
    receipt=json.loads((a.native/"native-run.json").read_text())
    pin=json.loads((HERE/"d1_stock_owner_source_pin.json").read_text())
    deps=receipt["source_blobs"]
    require(receipt["status"]=="PASS" and receipt["win64_commit"]==pin["win64_commit"]
            and receipt["adapter_sha256"]==sha((HERE/"d1_factory_morph_capture.cpp").read_bytes())
            and receipt["observations_sha256"]==sha(raw) and all(pin["files"].get(k)==v for k,v in deps.items())
            and all(k in deps for k in ("src/core/d1_matcen.cpp","src/core/d1_robot_factory.cpp",
                                        "src/core/matcen_checkpoint.cpp")),"native source binding")
    a.output.mkdir()
    models={lane:Model(lane) for lane in LANES}
    seen={lane:[] for lane in LANES}
    rejected=set(); audio={}; negatives=0; count=0
    rows=list(map(json.loads,raw.splitlines()))
    require(rows[-1]=={"status":"PASS"} and all("status" not in row for row in rows[:-1]),"native footer")
    for row in rows:
        if "status" in row:
            require(row=={"status":"PASS"},"native footer"); continue
        lane=row["lane"]
        if "reject" in row:
            require(lane=="free" and row["reject"] not in rejected,"native negative uniqueness")
            rejected.add(row["reject"]); continue
        if "grid_audio" in row:
            require(lane not in audio and row["grid_audio"]==[LANES[lane][1],0],"presentation boundary")
            audio[lane]=row["grid_audio"]; continue
        phase,s=row["phase"],row["state"]
        seen[lane].append(phase)
        models[lane].verify(phase,s)
        fragment=encode(lane,phase,s)
        data=canonical(fragment)
        path=a.output/f"{lane}-{phase}.json"
        path.write_bytes(data)
        require(typed_equal(decode(path.read_bytes(),lane,phase,s),s),"persisted roundtrip")
        count+=1
        controls=[("wrong_profile",lambda x:x.update(profile="0"*64)),
                  ("wrong_clock",lambda x:x["clock"].__setitem__(1,x["clock"][1]+1))]
        if fragment["stations"]:
            controls.extend([("station_capacity",lambda x:x["stations"][0][1].__setitem__(5,6)),
                             ("station_duplicate",lambda x:x["stations"].append(x["stations"][0]))])
        if fragment["generated"]:
            controls.append(("wrong_station",lambda x:x["generated"][0].update(station=99)))
        if fragment["generated"] and fragment["generated"][0]["parts"]:
            controls.append(("morph_phase",lambda x:x["generated"][0]["parts"][1].__setitem__(0,2)))
        for label,mutate in controls:
            bad=deepcopy(fragment); mutate(bad)
            try: decode(canonical(bad),lane,phase,s)
            except (ValueError,TypeError,KeyError,IndexError): negatives+=1
            else: raise ValueError(f"accepted {lane}/{phase}/{label}")
    require(seen=={k:list(v) for k,v in PHASES.items()} and rejected==REJECTS
            and audio=={"free":[1,0],"pressure":[1,0],"quota":[16,0]},"complete experiment")
    result={"status":"PASS","fragments":count,"native_rejections":len(rejected),
            "independent_rejections":negatives,"source_dependencies":len(deps),"grid_audio":audio,
            "observations_sha256":sha(raw)}
    (a.output/"summary.json").write_bytes(canonical(result))
    print(json.dumps(result,sort_keys=True))


if __name__=="__main__":
    main()
