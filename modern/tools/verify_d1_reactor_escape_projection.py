#!/usr/bin/env python3
"""Independent countdown, wreck and door transition witness; restricted delta reader."""
import argparse
from copy import deepcopy
import json
from pathlib import Path
from verify_d1_generated_robot_projection import (
    ONE, canonical, unique, require, sha, integer, vector, step_rng, time_at, typed_equal,
)

HERE=Path(__file__).resolve().parent
FORMAT="d1-reactor-escape-research"
# difficulty, ghost boss source, wreck, secret exit, entry lives
LANES={**{f"d{i}":(i,False,True,False,3) for i in range(5)},
       "last_life":(4,False,False,False,1),"boss":(4,True,False,False,3),
       "secret":(4,False,False,True,3)}
REJECTS={"fractional_timer","before_minus_one","future_timer","wrong_room","reordered_links",
         "impossible_siren","impossible_voice","intact_with_timer","missing_clock","wrong_wreck"}


def recipe(name):
    difficulty,boss,wreck,secret,lives=LANES[name]
    return {"scenario":name,"difficulty":difficulty,"boss":boss,"wreck":wreck,"secret":secret,
            "lives":lives,"reactor_room":0,"links":[[2,5],[0,4]],"rooms":3,
            "reactor_position":[0,0,14*ONE],"reactor_radius":3*ONE,"strength":250*ONE,
            "mounts":0,"door_durations":[ONE,2*ONE],"door_frames":[6,8],
            "source_pin":sha((HERE/"d1_stock_owner_source_pin.json").read_bytes()),
            "adapter":sha((HERE/"d1_reactor_escape_capture.cpp").read_bytes())}


def trunc(n,d):
    return n//d if n>=0 else -((-n)//d)


class Clock:
    def __init__(self,difficulty):
        self.limit=(50-5*difficulty)*ONE
        self.timer=-1; self.seconds=0; self.white=0; self.size=0; self.random=1
        self.voice=0; self.sirens=0; self.detonated=False; self.started=False

    def advance(self,dt):
        before=self.audio()
        self.started=True
        self.random,_=step_rng(self.random); self.random,_=step_rng(self.random)
        last=self.timer; self.timer+=dt
        self.seconds=self.limit//ONE-trunc(self.timer,ONE)
        warning=self.limit-12*ONE-3*ONE//4
        if last<warning<=self.timer: self.voice=113
        if trunc(last,ONE)!=trunc(self.timer,ONE):
            if 0<=self.seconds<10: self.voice=100+self.seconds
            if self.seconds==self.limit//ONE-1: self.voice=114
        self.size=0
        if self.timer<self.limit:
            spacing=65*ONE//100
            if self.timer>5*ONE and trunc(last,spacing)!=trunc(self.timer,spacing):
                self.sirens+=1;self.size=trunc(self.timer,spacing)*10
        else:
            self.detonated=True; self.white=trunc((self.timer-self.limit)*16,ONE)
        cues=[]
        if self.voice and self.voice!=before[0]: cues.append([self.voice,3*ONE,-1])
        if self.sirens>before[1]: cues.append([32,3*ONE,-2])
        if self.detonated and not before[2]: cues.append([33,ONE,-2])
        return cues

    def audio(self):
        return [self.voice,self.sirens,self.detonated]

    def values(self):
        return [self.started,self.timer,self.seconds,self.white,self.size,self.random,self.audio()]


def derive_clock(name,tick,timer):
    require(integer(timer,-1,55*ONE),"timer range")
    c=Clock(LANES[name][0])
    count=((timer+1)*60+ONE//2)//ONE
    require(count<=tick,"clock predates flight")
    for t in range(tick-count+1,tick+1):
        c.advance(time_at(t)-time_at(t-1))
    require(c.timer==timer and c.white<=64,"exact nonterminal clock")
    return c.values()


class Model:
    def __init__(self,name):
        self.name=name
        self.difficulty,self.boss,self.wreck,self.secret,self.lives=LANES[name]
        self.clock=Clock(self.difficulty)
        self.tick=0; self.birth=None; self.detonation=None; self.finish=None
        self.wreck_rng=1; self.shields=250*ONE; self.hit=False
        self.score=self.kills=0; self.energy=self.pilot_shields=100*ONE
        self.exit=self.death=0; self.dead=self.endlevel=False
        self.door=[[0,0,0,-1,0,8,8],[0,0,0,-1,0,8,8]]
        self.active=[]; self.wreck_flashes=[]; self.siren_flashes=[]
        self.previous_audio=self.clock.audio()
        self.core=None

    def step(self,t):
        require(t==self.tick+1,"step sequence")
        self.tick=t; now=time_at(t); dt=now-time_at(t-1)
        hits=flashes=rumble=opened=0; countdown_cues=[]; body_cues=[]
        at=0
        while at<len(self.active):
            i=self.active[at]; door=self.door[i]; frames=(6,8)[i]; duration=(ONE,2*ONE)[i]
            door[2]+=dt; frame=door[2]//(duration//frames)
            if frame<frames: door[3]=frame
            if frame>frames//2: door[5]=door[6]=10
            if frame>=frames-1:
                door[3]=frames-1; self.active.pop(at)
            # Original loop skips a shifted entry after erase.
            at+=1
        if self.wreck and self.shields<0 and self.clock.seconds>0:
            self.wreck_rng,draw=step_rng(self.wreck_rng)
            if draw<dt*4:
                for _ in range(3): self.wreck_rng,_=step_rng(self.wreck_rng)
                self.wreck_rng,size=step_rng(self.wreck_rng)
                self.wreck_rng,sound=step_rng(self.wreck_rng)
                self.wreck_flashes.append((t,3*(ONE+4*size)))
                flashes=1; rumble=int(sound<8192)
                if rumble: body_cues.append(31)
        if t==1 or (not self.boss and t==31):
            self.energy-=ONE*(2 if self.difficulty>=2 else 1) if self.difficulty!=1 else 3*ONE//2
        if not self.boss and t in (12,42):
            hits=2 if t==12 or self.wreck else 1; self.hit=True; self.shields-=250*ONE if t==12 else 125*ONE
            body_cues.append(30)
            if t==42: self.score=5000; body_cues.append(31)
        if self.boss and t==12: self.kills=1;self.score=5000
        if self.boss and t==212: body_cues.append(185)
        if self.boss and t==373: body_cues.append(11)
        if t==(373 if self.boss else 42):
            self.birth=t; opened=2; self.active=[1,0]
            self.door=[[1,1,0,-1,0,8,8],[1,1,0,-1,1,8,8]]
        self.previous_audio=self.clock.audio()
        if self.birth:
            first=not self.clock.detonated
            countdown_cues=self.clock.advance(dt)
            if self.clock.size: self.siren_flashes.append((t,self.clock.size))
            if first and self.clock.detonated: self.detonation=t
            if self.clock.white>64:
                self.finish=t; self.lives-=1
                if self.lives:
                    self.exit=3; self.energy=self.pilot_shields=0; self.endlevel=True
                else:
                    self.exit=4; self.death=3; self.dead=True
        self.core=self.clock.values()+[self.exit,self.death,self.score,self.kills,self.lives,self.energy,
                     self.pilot_shields,self.dead,False,self.endlevel,0,None if self.boss else
                     [self.shields,self.wreck_rng,self.shields>=0 or self.wreck,self.hit]]
        return [hits,flashes,rumble,opened],countdown_cues,body_cues

    def verify_step(self,row):
        events,clock_cues,body=self.step(row["step"])
        require(typed_equal(self.core,row["core"]),f"{self.name}/{self.tick}: owners")
        require(events==row["events"],f"{self.name}/{self.tick}: events")
        cues=row["cues"]
        require(typed_equal(cues[:len(clock_cues)],clock_cues) and
                [c[0] for c in cues[len(clock_cues):]]==body and
                all(integer(c[1],0,4*ONE) and integer(c[2],0,4*ONE) for c in cues[len(clock_cues):]),
                f"{self.name}/{self.tick}: cue order and count")

    def snapshot(self,s,terminal=False):
        t=s["tick"]
        require(t==self.tick and s["time"]==time_at(t) and typed_equal(s["core"],self.core),"snapshot clock/owners")
        require(s["doors"]==self.door and s["active"]==len(self.active),"door elapsed/phase/permission")
        require(s["trigger"]==[16+(256 if self.secret else 8),ONE-time_at(min(t,61))],"trigger clock")
        # Only the wreck geometry is bounded sufficiently to predict every
        # draw and size; precise birth position is retained as a witness.
        expected=[(time_at(t)-time_at(b-1),size) for b,size in self.wreck_flashes
                  if time_at(t)-time_at(b-1)<2*ONE]
        actual=[(e[1],e[2]) for e in s["effects"] if e[5]==-2]
        require(actual==expected,f"{self.name}/{t}: attached wreck flashes")
        for b,size in self.siren_flashes:
            age=time_at(t)-time_at(b)
            if age<2*ONE:
                require(any(e[1]==age and e[2]==size and e[3]==0 and e[5]==-1 and e[6]==[0,0,0]
                            for e in s["effects"]),f"{self.name}/{t}: siren flash")
        require(all(vector(e[6]) for e in s["effects"]) and vector(s["ship"][1]) and vector(s["ship"][2]) and
                vector(s["ship"][4]) and all(vector(v) for v in s["ship"][3]),"typed measured poses")
        if not terminal:
            require(s["door_order"]==self.active and s["remainder"]==20*t and
                    s["delivered"]==self.clock.audio(),"post-delivery cut")
            if not self.boss:
                require(s["reactor_pending"][:4]==[0,False,False,False],"reactor cue drained")


def encode(name,phase,s):
    core=s["core"]; b=core[18]; _,_,wreck,_,_=LANES[name]
    reactor=None
    if b is not None:
        reactor={"shields":b[0],"hit":b[3]}
        if wreck and b[0]<0: reactor["wreck_rng"]=b[1]
        else: require(b[1]==1,"impossible pre-wreck random")
    return {"format":FORMAT,"revision":1,"profile":sha(canonical(recipe(name))),"lane":name,"phase":phase,
            "tick":s["tick"],"remainder":s["remainder"],"timer":core[1],"pilot_and_outcome":core[7:18],
            "reactor":reactor,"state":{k:v for k,v in s.items() if k not in {"tick","time","remainder","core"}}}


def decode(raw,name,phase,expected):
    require(len(raw)<=262144,"fragment size")
    d=json.loads(raw,object_pairs_hook=unique)
    require(raw==canonical(d) and set(d)==set(encode(name,phase,expected)) and d["format"]==FORMAT and
            type(d["revision"]) is int and d["revision"]==1 and d["profile"]==sha(canonical(recipe(name))) and
            d["lane"]==name and d["phase"]==phase,"canonical profile")
    tick=d["tick"]; require(integer(tick,1,4000),"bounded fixture clock")
    clock=derive_clock(name,tick,d["timer"])
    _,boss,wreck,_,_=LANES[name]
    b=d["reactor"]
    require((b is None)==boss,"reactor identity")
    reactor=None
    if b is not None:
        shield=b["shields"]; hit=b["hit"]
        keys={"shields","hit"}
        if wreck and shield<0:
            keys.add("wreck_rng"); rng=b["wreck_rng"]
        else: rng=1
        require(set(b)==keys and integer(rng,0,2**32-1),"wreck RNG admission")
        reactor=[shield,rng,shield>=0 or wreck,hit]
    s={"tick":tick,"time":time_at(tick),"remainder":d["remainder"],
       "core":clock+d["pilot_and_outcome"]+[reactor],**d["state"]}
    require(typed_equal(s,expected) and canonical(encode(name,phase,s))==raw,"observation binding")
    return s


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--native",type=Path,required=True);p.add_argument("--output",type=Path,required=True)
    a=p.parse_args()
    raw=(a.native/"observations.jsonl").read_bytes()
    receipt=json.loads((a.native/"native-run.json").read_text())
    pin=json.loads((HERE/"d1_stock_owner_source_pin.json").read_text());deps=receipt["source_blobs"]
    require(receipt["status"]=="PASS" and receipt["win64_commit"]==pin["win64_commit"] and
            receipt["adapter_sha256"]==sha((HERE/"d1_reactor_escape_capture.cpp").read_bytes()) and
            receipt["observations_sha256"]==sha(raw) and all(pin["files"].get(k)==v for k,v in deps.items()) and
            all(k in deps for k in ("src/core/reactor_checkpoint.cpp","src/core/d1_triggers.cpp",
                                   "src/core/d1_reactor.cpp","src/core/flight_checkpoint.cpp")),"source binding")
    rows=list(map(json.loads,raw.splitlines()))
    require(rows[-1]=={"status":"PASS"} and all("status" not in r for r in rows[:-1]),"footer")
    a.output.mkdir()
    models={n:Model(n) for n in LANES}; cuts={}; terminal={}; rejects=set(); pending=[]; escapes=[]; audit=[]
    fragments=negatives=0
    def persist(name,phase,s):
        nonlocal fragments,negatives
        d=encode(name,phase,s);data=canonical(d)
        path=a.output/f"{name}-{s['tick']}-{phase}.json"; require(not path.exists(),"duplicate fragment")
        path.write_bytes(data); require(typed_equal(decode(path.read_bytes(),name,phase,s),s),"persisted fragment")
        fragments+=1
        controls=[lambda x:x.update(profile="0"*64),lambda x:x.update(timer=x["timer"]+1),
                  lambda x:x["state"]["delivered"].__setitem__(1,x["state"]["delivered"][1]+1),
                  lambda x:x["pilot_and_outcome"].__setitem__(2,999999),
                  lambda x:x["state"]["door_order"].append(42)]
        if d["reactor"] is not None: controls.append(lambda x:x["reactor"].update(wreck_rng=2))
        if s["effects"]: controls.append(lambda x:x["state"]["effects"].pop())
        for mutate in controls:
            bad=deepcopy(d);mutate(bad)
            try: decode(canonical(bad),name,phase,s)
            except (ValueError,TypeError,KeyError,IndexError): negatives+=1
            else: raise ValueError(f"admitted malformed {name}/{phase}/{s['tick']}")
    for r in rows[:-1]:
        if "step" in r:
            models[r["lane"]].verify_step(r);continue
        if "reject" in r:
            require(r["reject"] not in rejects,"duplicate native rejection");rejects.add(r["reject"]);continue
        if "terminal" in r:
            name=r["terminal"];m=models[name];m.snapshot(r["state"],terminal=True)
            require((r["birth"],r["detonation"],r["finish"],r["flashes"])==
                    (m.birth,m.detonation,m.finish,len(m.wreck_flashes)),"terminal timing/flashes")
            terminal[name]=[m.birth,m.detonation,m.finish,len(m.wreck_flashes)]
            (a.output/f"{name}-terminal.json").write_bytes(canonical(r));continue
        if "escape" in r:
            name=r["lane"];s=r["before"];v=r["after"];phase=r["escape"]
            expected=cuts[(name,s["tick"])]
            # The boundary experiment deliberately replaces only the ship
            # pose; two fresh runtimes then perform real trigger crossings.
            changed=deepcopy(expected);changed["ship"]=s["ship"]
            require(typed_equal(s,changed) and s["ship"][1]==[0,0,20*ONE-ONE//64] and
                    s["ship"][2]==[0,0,24*ONE],"controlled boundary pose")
            require(v["tick"]==s["tick"]+1 and v["ship"][0]==1 and v["core"][7]==(2 if name=="secret" else 1)
                    and v["core"][1:7]==s["core"][1:7] and v["core"][16] is True and
                    v["core"][0]==(name!="secret") and v["core"][9:14]==s["core"][9:14],"crossing precedence")
            if phase=="last-live":
                limit=(50-5*LANES[name][0])*ONE
                require(s["core"][3]==64 and (s["core"][1]+time_at(v["tick"])-time_at(s["tick"])-limit)*16//ONE>64,
                        "same-tick fatal whiteout")
            else: require(phase=="detonated" and s["core"][6][2] and s["core"][3]==0,"detonation window")
            escapes.append((name,phase));(a.output/f"{name}-{phase}-escape.json").write_bytes(canonical(r));continue
        if "pending" in r:
            s,v=r["before"],r["after"];stage=r["pending"];name="d4"
            require(typed_equal(v,cuts[(name,v["tick"])]),"pending post-drain matches positive cut")
            normalized=deepcopy(s); normalized["delivered"]=v["delivered"]; normalized["reactor_pending"]=v["reactor_pending"]
            require(typed_equal(v,normalized),"only delivery owners changed")
            if stage=="destruction":
                require(s["reactor_pending"][1:3]==[True,True] and not any(v["reactor_pending"][:4]),"pending damage cues")
            elif stage=="siren": require(s["delivered"][1]+1==v["delivered"][1],"pending siren")
            elif stage=="warning": require(v["delivered"][0]==113 and s["delivered"][0]!=113,"pending warning")
            elif stage=="detonation": require(v["delivered"]==[100,39,True] and s["delivered"][2] is False,"pending detonation")
            else: raise ValueError("unexpected cue")
            pending.append(stage);persist(name,"before-"+stage,s);continue
        if "audit" in r:
            s,v=r["source"],r["restored"];kind=r["audit"]
            if kind in ("pristine-wreck-rng","absent-wreck-rng"):
                altered=deepcopy(s);altered["core"][18][1]=2
                require(typed_equal(v,altered) and s["core"][18][1]==1,"impossible seed only")
                require((s["core"][18][0]>=0)==(kind=="pristine-wreck-rng"),"audit phase")
            elif kind=="first-wreck-event-divergence":
                require(r["tick"]==43 and r["events"]==[0,1,0,0] and s["core"][:18]==v["core"][:18] and
                        [s["core"][18][1],v["core"][18][1]]==[1103527590,1775750268],"first wreck divergence")
                require(not any(e[5]==-2 for e in s["effects"]) and sum(e[5]==-2 for e in v["effects"])==1,"wreck impact")
            else: raise ValueError("unexpected audit")
            audit.append(kind);(a.output/f"audit-{kind}.json").write_bytes(canonical(r));continue
        name,phase,s=r["lane"],r["phase"],r["state"]
        if phase=="pending":
            require(typed_equal(s,cuts[(name,s["tick"])]),"pending post-drain cut")
            require(r["cues"],"pending cue absent")
            continue
        require(phase=="cut" and not r["cues"],"drained ordinary cut")
        models[name].snapshot(s);cuts[(name,s["tick"])]=s;persist(name,phase,s)
    require(set(terminal)==set(LANES) and rejects==REJECTS and
            pending==["destruction","siren","warning","detonation"] and
            sorted(escapes)==[("d4","detonated"),("d4","last-live"),("secret","detonated"),("secret","last-live")] and
            audit==["pristine-wreck-rng","first-wreck-event-divergence","absent-wreck-rng"],"complete experiment")
    report={"status":"PASS","fragments":fragments,"paired_ticks":sum(m.tick for m in models.values()),
            "terminal":terminal,"escape_probes":len(escapes),"pending_probes":len(pending),"audit":audit,
            "native_rejections":len(rejects),"independent_rejections":negatives,
            "source_dependencies":len(deps),"observations_sha256":sha(raw)}
    (a.output/"summary.json").write_bytes(canonical(report));print(json.dumps(report,sort_keys=True))


if __name__=="__main__":
    main()
