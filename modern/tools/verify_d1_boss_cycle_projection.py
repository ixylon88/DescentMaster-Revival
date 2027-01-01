#!/usr/bin/env python3
"""Independent clock/roll/flash/arrival witness plus a quarantined restore mismatch."""
import argparse
from copy import deepcopy
import json
from pathlib import Path
from verify_d1_generated_robot_projection import (
    ONE, canonical, unique, require, sha, integer, vector, step_rng, time_at, typed_equal,
)
from verify_d1_boss_gate_projection import TYPES, CORNERS

HERE=Path(__file__).resolve().parent
FORMAT="d1-boss-cycle-research"
# The shot and damage ticks are controlled flight observations. This model
# checks decisions conditional on contact and boss-shot events, not FVI.
LANES={"live":(1195,True,False,{32,62,172}),"live_super":(1195,True,True,{32,62,172}),
       "early_roll":(540,False,True,{12}),"late_roll":(732,False,True,{311}),
       "terminal":(603,False,True,{182}),"cloaked_roll":(520,False,True,{12,101})}
REJECTS={"future_cloak","future_teleport","missing_boss","wrong_gate","roll_rng_at_start",
         "missing_roll","roll_elapsed","removed_while_rolling","early_countdown","flash_owner"}
I=3*ONE
ROLL=6*ONE
VOICE=ROLL-0x2ae14
LIVE_SHOTS={1,173,294,474,654,834,1014,1194,1195}


def room_order(name):
    if not LANES[name][1]: return [0]
    queue=[0]; result=[0]; visited=set()
    for r in queue:
        for c in (r+1,r-1):
            if 0<=c<5 and c not in visited:
                visited.add(c); result.append(c); queue.append(c)
    return result


def recipe(name):
    _,live,super_boss,damage=LANES[name]
    return {"scenario":name,"difficulty":4,"prefix":6,"boss_slot":3 if live else 2,
            "boss_kind":2 if super_boss else 1,"rooms":room_order(name),
            "gate_rooms":room_order(name) if super_boss else [],"damage_ticks":sorted(damage),
            "gate_interval":I,"roll_duration":ROLL,"voice_threshold":VOICE,"cloak_duration":7*ONE,
            "cloak_interval":10*ONE,"teleport_interval":8*ONE,"gate_types":TYPES,"corners":CORNERS,
            "source_pin":sha((HERE/"d1_stock_owner_source_pin.json").read_bytes()),
            "adapter":sha((HERE/"d1_boss_cycle_capture.cpp").read_bytes())}


def gate_arrival(rng,name):
    rng,a=step_rng(rng); rng,b=step_rng(rng); rng,c=step_rng(rng); rng,d=step_rng(rng)
    order=room_order(name); room=order[b*len(order)//32768]
    corner=CORNERS[c*8//32768]
    return rng,(TYPES[a*len(TYPES)//32768],room,[corner[0]*d,corner[1]*d,room*40*ONE+corner[2]*d])


def gate_morph(birth,tick):
    left=ONE//3; x=ONE
    for t in range(birth,tick+1):
        dt=time_at(t)-time_at(t-1)
        left=max(0,left-dt)
        if not left: return []
        x+=3*dt
    return [[1,[[[x,0,0],left],[[-x,0,0],left],[[0,0,0],0]]]]


class Model:
    def __init__(self,name):
        self.name=name
        self.end_tick,self.live,self.super,self.damage_ticks=LANES[name]
        self.tick=0
        self.time=self.start=self.end=self.teleport=0
        self.rng=1; self.hit=False; self.cloaked=False
        self.roll=-1; self.roll_rng=1
        self.shields=(100 if self.live else 375 if name=="cloaked_roll" else 125)*ONE
        self.room=0; self.visible=True; self.exploding=False
        self.gate_last=0; self.gate_rng=1; self.signal=0
        self.warning=[False,0,ONE//8,2] if self.super else None
        self.births=[]; self.flashes=[]; self.kill_tick=None; self.handoff=None
        self.countdown=[False,-1,0,0,1,0,0,False] if not self.live else None
        self.last_core=None; self.last_events=None; self.last_cue=None

    def step(self,t):
        require(t==self.tick+1,"step sequence")
        self.tick=t; now=time_at(t); dt=now-time_at(t-1)
        jump=-1; shots=0; flashes=0; attempt=0; created=-1; doors=0; cues=[]
        w=self.warning
        if w is not None and not w[0]:
            w[2]-=dt
            while w[2]<0: w[2]+=ONE//8; w[1]=(w[1]+1)%3
        self.signal=0
        # The death controller runs before normal AI. At the terminal
        # invocation the latter is skipped, including the gate.
        if 0<=self.roll<=ROLL:
            playing=self.roll>VOICE
            self.roll+=dt
            voice_edge=not playing and self.roll>VOICE
            if voice_edge:
                cues.append(185)
            else:
                self.roll_rng,draw=step_rng(self.roll_rng)
                if draw<dt*(16 if playing else 8):
                    self.roll_rng,scale_draw=step_rng(self.roll_rng)
                    scale=((ONE if playing else ONE//2)+scale_draw)*8
                    for _ in range(3): self.roll_rng,_=step_rng(self.roll_rng)
                    self.roll_rng,size_draw=step_rng(self.roll_rng)
                    size=scale*(ONE+4*size_draw)//ONE
                    # The controlled radius-three death flashes remain
                    # inside the synthetic room. The silent sound draw
                    # is still consumed. Exact position is observed.
                    self.roll_rng,_=step_rng(self.roll_rng)
                    self.flashes.append((t,size)); flashes=1
            if self.roll>ROLL:
                self.handoff=t; cues.append(11); doors=2
        if self.handoff is None:
            self.time+=dt
            if self.roll<0:
                if not self.cloaked:
                    if self.hit or self.time-self.end>10*ONE:
                        self.hit=False; self.start=self.time; self.end=self.start+7*ONE
                        self.cloaked=True
                else:
                    third=7*ONE//3
                    if self.time-self.start>third and self.end-self.time>third and self.time-self.teleport>8*ONE:
                        self.rng,draw=step_rng(self.rng)
                        order=room_order(self.name)
                        self.room=order[draw*len(order)//32768]; jump=self.room
                        self.teleport=self.time
                    elif self.hit:
                        self.hit=False; self.teleport-=2*ONE
                    if self.time>self.end: self.cloaked=False
            if self.super:
                elapsed=self.time-self.gate_last
                self.signal=2 if elapsed>I//2 else 1
                if elapsed>I:
                    attempt=1
                    # All native attempts in these controlled scenarios
                    # succeed (below helper cap and admitted position).
                    self.gate_rng,origin=gate_arrival(self.gate_rng,self.name)
                    self.gate_last=self.time
                    created=6+len(self.births)
                    self.births.append((t,origin))
            if self.live and t in LIVE_SHOTS:
                shots=1; self.teleport-=4*ONE
        if w is not None:
            if self.signal==1: w[0]=True; w[1]=0
            elif self.signal==2: w[0]=False
            w[3]=w[1]+2
        # Pilot projectile contact is the measured external input.
        damaged=t in self.damage_ticks
        if damaged:
            self.hit=True
            self.shields-=(20 if self.live else 250)*ONE
            if self.shields<0: self.roll=0; self.kill_tick=t
        if self.handoff is not None:
            age=now-time_at(self.handoff-1)
            self.exploding=age>=ONE//4; self.visible=age<ONE//2
            c=self.countdown; old=c[1]
            c[0]=True; c[1]+=dt; c[2]=30-c[1]//ONE
            c[4],_=step_rng(c[4]); c[4],_=step_rng(c[4])
            if int(old/ONE)!=c[1]//ONE and c[2]==29: c[5]=114
        self.last_core=[self.time,self.start,self.end,self.teleport,self.rng,self.hit,self.cloaked,
                        self.roll,self.roll_rng,self.gate_last,self.gate_rng,self.signal,
                        self.shields,self.room,self.visible,self.exploding]
        self.last_events=[jump,shots,flashes,attempt,created,doors]
        self.last_cue=cues
        return damaged

    def verify_step(self,row):
        damaged=self.step(row["step"])
        require(row["damaged"]==damaged,"measured contact schedule")
        require(typed_equal(row["core"][:16],self.last_core),
                f"{self.name}/{self.tick}: cycle/roll/physical state")
        require(integer(row["core"][16],-9*ONE,4*ONE),"observed fire timer")
        require(typed_equal(row["events"],self.last_events) and row["cue"]==self.last_cue,
                f"{self.name}/{self.tick}: events")

    def snapshot(self,s):
        t=s["tick"]
        require(t==self.tick and s["time"]==time_at(t) and s["remainder"]==20*t and
                s["slot"]==(3 if self.live else 2) and s["kind"]==(2 if self.super else 1),"fixture clock/slot")
        require(typed_equal(s["core"][:16],self.last_core) and s["target_cloaked"]==self.cloaked,
                "snapshot boss phase")
        require(s["rooms"]==room_order(self.name) and s["gate_rooms"]==(room_order(self.name) if self.super else []),
                "ordered room baseline")
        require(typed_equal(s["countdown"],self.countdown) and typed_equal(s["warning"],self.warning),
                f"{self.name}/{t}: countdown/warning")
        require(s["kills"]==s["total_kills"]==int(self.kill_tick is not None) and
                s["score"]==(5000 if self.kill_tick is not None else 0),"once-only credit")
        if self.kill_tick is None: expected_deaths=[]
        else:
            age=0 if self.handoff is None else time_at(t)-time_at(self.handoff-1)
            expected_deaths=[[s["slot"],age if self.visible else None,[self.roll,self.roll_rng]]]
        require(typed_equal(s["deaths"],expected_deaths),"death ledger")
        require(len(s["generated"])==len(self.births),"helper identity count")
        for i,(g,(birth,(typ,room,point))) in enumerate(zip(s["generated"],self.births)):
            require(g[:4]==[6+i,typ,room,point] and g[5] is True and
                    typed_equal(g[8],gate_morph(birth,t)),"gate origin or point phase")
        # A tiny flash ages in the same tick it is spawned. Its slot and
        # birth position are separately observed, not inferred from boss pose.
        expected=[(time_at(t)-time_at(f-1),size) for f,size in self.flashes
                  if time_at(t)-time_at(f-1)<2*ONE]
        actual=[(e[1],e[3]) for e in s["effects"] if e[6]==s["slot"]]
        require(actual==expected,f"{self.name}/{t}: attached flash ages/sizes")
        require(all(vector(e[5]) for e in s["effects"]) and vector(s["position"]) and
                vector(s["velocity"]) and vector(s["spin"]),"bounded observed poses")


def encode(name,phase,s):
    # The native checkpoint encodes start and reconstructs end. Preserve
    # the observed effective cloak as a distinct semantic field here.
    # Audit projections are not load-admissible candidates.
    core=s["core"]
    return {"format":FORMAT,"revision":1,"profile":sha(canonical(recipe(name))),"lane":name,"phase":phase,
            "clock":[s["tick"],s["time"],s["remainder"]],
            "boss":{"time":core[0],"start":core[1],"last_teleport":core[3],"random":core[4],
                    "hit":core[5],"effective_cloak":core[6],"roll":[core[7],core[8]],
                    "gate":core[9:12],"shields":core[12],"room":core[13],"visible":core[14],
                    "exploding":core[15],"fire_timer":core[16]},
            "state":{k:v for k,v in s.items() if k not in
                     {"tick","time","remainder","slot","kind","core","rooms","gate_rooms","generated"}},
            "generated":[g[1:] for g in s["generated"]]}


def decode(raw,name,phase,expected):
    require(len(raw)<=262144,"fragment size")
    d=json.loads(raw,object_pairs_hook=unique)
    require(raw==canonical(d) and set(d)==set(encode(name,phase,expected)) and d["format"]==FORMAT and
            type(d["revision"]) is int and d["revision"]==1 and d["profile"]==sha(canonical(recipe(name))) and
            d["lane"]==name and d["phase"]==phase,"canonical fixture identity")
    b=d["boss"]
    s={"tick":d["clock"][0],"time":d["clock"][1],"remainder":d["clock"][2],
       "slot":3 if LANES[name][1] else 2,"kind":2 if LANES[name][2] else 1,"rooms":room_order(name),
       "gate_rooms":room_order(name) if LANES[name][2] else [],
       "core":[b["time"],b["start"],b["start"]+7*ONE if b["start"] else 0,b["last_teleport"],b["random"],
               b["hit"],b["effective_cloak"],*b["roll"],*b["gate"],b["shields"],b["room"],b["visible"],
               b["exploding"],b["fire_timer"]],
       **d["state"],"generated":[[6+i,*g] for i,g in enumerate(d["generated"])]}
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
            receipt["adapter_sha256"]==sha((HERE/"d1_boss_cycle_capture.cpp").read_bytes()) and
            receipt["observations_sha256"]==sha(raw) and all(pin["files"].get(k)==v for k,v in deps.items()) and
            all(k in deps for k in ("src/core/d1_robot_boss.cpp","src/core/d1_death_effects.cpp",
                                   "src/core/robot_checkpoint.cpp","src/core/flight_checkpoint.cpp")),"source binding")
    rows=list(map(json.loads,raw.splitlines()))
    require(rows[-1]=={"status":"PASS"} and all("status" not in r for r in rows[:-1]),"footer")
    a.output.mkdir()
    models={n:Model(n) for n in LANES}; pending=Model("early_roll"); audit=models["cloaked_roll"]
    negatives=count=0; rejects=set(); pending_cues=[]; mismatch=[]; audit_before=[]; seen=set()
    for row in rows[:-1]:
        if "reject" in row:
            require(row["reject"] not in rejects,"duplicate native rejection")
            rejects.add(row["reject"]); continue
        if "pending" in row: pending_cues.append(row["pending"]); continue
        if "audit" in row:
            s,v=row["source"],row["restored"]; t=s["tick"]
            while audit.tick<t: audit.step(audit.tick+1)
            audit.snapshot(s)
            if row["audit"]=="before":
                require(typed_equal(s,v),"pre-deadline audit control")
                audit_before.append(t)
            else:
                require(s["core"][6] is True and s["target_cloaked"] is True and
                        v["core"][6] is False and v["target_cloaked"] is False,"cloak discrepancy")
                changed=deepcopy(s); changed["core"][6]=False; changed["target_cloaked"]=False
                require(typed_equal(changed,v),"only measured cloak fields diverge")
                mismatch.append(t)
            # Do not publish a mismatching restored candidate as an
            # admitted fragment; retain both observations in a quarantine.
            (a.output/f"audit-{t}.json").write_bytes(canonical(row))
            continue
        if "step" in row:
            models[row["lane"]].verify_step(row); continue
        name=row["lane"]; phase=row["phase"]; s=row["state"]
        m=models[name] if phase=="cut" else pending
        while m.tick<s["tick"]: m.step(m.tick+1)
        m.snapshot(s)
        key=(name,s["tick"],phase); require(key not in seen,"duplicate cut"); seen.add(key)
        d=encode(name,phase,s); data=canonical(d)
        path=a.output/f"{name}-{s['tick']}-{phase}.json"; path.write_bytes(data)
        require(typed_equal(decode(path.read_bytes(),name,phase,s),s),"persisted fragment")
        count+=1
        controls=[lambda x:x.update(profile="0"*64),lambda x:x["boss"].__setitem__("time",x["boss"]["time"]+1),
                  lambda x:x["boss"].__setitem__("effective_cloak",not x["boss"]["effective_cloak"]),
                  lambda x:x["boss"]["roll"].__setitem__(1,x["boss"]["roll"][1]^1)]
        if d["generated"]: controls.append(lambda x:x["generated"].pop())
        if s["deaths"]: controls.append(lambda x:x["state"]["deaths"].clear())
        if s["countdown"]: controls.append(lambda x:x["state"]["countdown"].__setitem__(1,999))
        for mutate in controls:
            bad=deepcopy(d);mutate(bad)
            try: decode(canonical(bad),name,phase,s)
            except (ValueError,TypeError,KeyError,IndexError): negatives+=1
            else: raise ValueError(f"admitted malformed {name}/{phase}")
    require(rejects==REJECTS and pending_cues==[[212,185,0],[373,11,0]] and
            audit_before==[101,433] and mismatch==[434,435,462,491] and
            all(m.tick==m.end_tick for n,m in models.items() if n!="cloaked_roll"),"complete controls and audit")
    require(models["terminal"].handoff==543 and models["terminal"].gate_last==time_at(362) and
            len(models["terminal"].births)==2 and time_at(543)-time_at(362)>I,"terminal due-but-skipped gate")
    report={"status":"PASS","fragments":count,"source_dependencies":len(deps),"native_rejections":len(rejects),
            "independent_rejections":negatives,"audit_before":audit_before,"audit_mismatch":mismatch,
            "paired_ticks":sum(v.end_tick for n,v in models.items() if n!="cloaked_roll"),
            "flashes":{n:len(v.flashes) for n,v in models.items()},"observations_sha256":sha(raw)}
    (a.output/"summary.json").write_bytes(canonical(report))
    print(json.dumps(report,sort_keys=True))


if __name__=="__main__":
    main()
