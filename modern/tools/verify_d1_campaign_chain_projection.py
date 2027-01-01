#!/usr/bin/env python3
"""Independent signed-route / cumulative settlement witness; observation-bound live delta reader."""
import argparse
from copy import deepcopy
import json
from pathlib import Path
from verify_d1_generated_robot_projection import ONE, canonical, unique, require, sha, time_at, step_rng
from verify_d1_reactor_escape_projection import Clock, trunc
from verify_d1_campaign_settlement_projection import wrap, same

HERE=Path(__file__).resolve().parent
# signed slot, outcome (0 last open mine, 1 normal, 2 secret, 3 failed), boarded count
ROUTES={"s1":[(10,2,1),(-1,1,2),(11,1,1),(12,0,1)],
        "skip_s1":[(10,1,1),(11,1,1),(12,0,1)],
        "s2_failed":[(21,2,2),(-2,3,1),(22,1,2),(23,0,1)],
        "s3_final":[(24,2,1),(-3,1,2),(25,1,1),(26,1,2),(27,1,2)],
        "direct_s2":[(-2,1,1),(22,1,1),(23,0,2)]}
SOURCES=(10,21,24)
CUTS=(1,3,12,42,43,60,99)


def route(slot,outcome):
    if outcome==2:return -1-SOURCES.index(slot)
    if outcome in (1,3):return SOURCES[-slot-1]+1 if slot<0 else slot+1 if slot<27 else None
    return None


def level_name(slot):
    return f"levels{-slot}.rdl" if slot<0 else f"level{slot:02d}.rdl"


def seed(name):
    if name=="direct_s2":return [0,3,100*ONE,100*ONE,0,0,0,False,False,False,1,1,3,0],[0]*6
    n=ROUTES[name][0][0]
    return [12500,3,130*ONE,115*ONE,6,0,5,False,False,False,1,1,4,0],[n-3,n-1,10,5,3,179]


def award(p,points):
    old=p[0];p[0]=wrap(old+points);p[1]=(p[1]+trunc(p[0],50000)-trunc(old,50000))%256


class PaletteModel:
    """Independent fixed-step fade/shot RNG arithmetic; no projectile collision integration."""
    def __init__(self,score,count,birth):
        self.score=score;self.count=count;self.birth=birth
        self.combat=[0,0,0];self.mixed=None;self.pickup=1;self.weapon=1;self.pursuit=1;self.offset=0

    @staticmethod
    def tint(color,delta):return [max(-30,min(30,a+b)) for a,b in zip(color,delta)]

    @staticmethod
    def fade(color,dt,seed):
        seed,draw=step_rng(seed);step=int(draw<8*dt)
        return [max(0,c-step) for c in color],seed # these fixtures use nonnegative tint only

    def points(self,n):
        old=self.score;self.score+=n
        if self.score//50000>old//50000:
            self.combat=self.tint(self.combat,[20]*3)
            if self.mixed is not None:self.mixed=self.tint(self.mixed,[20]*3)

    def advance(self,t):
        dt=time_at(t)-time_at(t-1)
        if self.mixed is not None:
            if self.mixed==self.combat:self.mixed=None
            else:self.mixed,self.pickup=self.fade(self.mixed,dt,self.pickup)
        if t==1:
            for _ in range(self.count):
                self.points(1000)
                if self.mixed is None:self.mixed=self.combat.copy()
                self.mixed=self.tint(self.mixed,[0,0,25])
        if any(self.combat):self.combat,self.weapon=self.fade(self.combat,dt,self.weapon)
        if t==self.birth:self.points(5000)
        if t in (1,31):
            self.pursuit,_=step_rng(self.pursuit);self.weapon,draw=step_rng(self.weapon)
            self.offset=2*ONE*(draw%10)//10

    def verify(self,r,state,t):
        same({k:v for k,v in r.items() if k!="bolts"},
             {"weapon_random":self.weapon,"pursuit_random":self.pursuit,"offset":self.offset,"combat":self.combat,
              "mixed":self.mixed,"pickup_random":self.pickup,"pending_fusion":False},"independent palette and weapon RNG")
        if t in (1,31):
            bolts=r["bolts"];same(len(bolts),2,"dual salvo")
            z=state["ship"][1][2]+2*ONE+self.offset
            same([b[3] for b in bolts],[[-ONE,0,z],[ONE,0,z]],"actual projectile spawn offset")


class Leg:
    def __init__(self,name,index,entry,prior):
        self.name=name;self.index=index;self.slot,self.outcome,self.count=ROUTES[name][index]
        self.e=entry;self.prior=prior;self.clock=Clock(4);self.t=0;self.cuts=[];self.rejects=[];self.alias=False
        self.finish=220 if self.outcome==3 else 99 if self.outcome==0 else 100
        self.last_state=None;self.boundary=None;self.ack=None;self.result=None
        self.birth=43 if name=="direct_s2" and self.slot==23 else 42
        self.palette=PaletteModel(entry[0],self.count,self.birth)

    def player(self,t,terminal=False):
        p=self.e.copy()
        if t>=1:award(p,1000*self.count);p[2]-=2*ONE;p[5]=self.count
        if t>=31:p[2]-=2*ONE
        if t>=self.birth:award(p,5000)
        if self.outcome==3 and t>=100:p[3]=-1;p[7]=True;p[8]=t>=220
        if terminal:
            if self.outcome==3:
                p[1]-=1;p[2]=p[3]=p[5]=0;p[7]=p[8]=False;p[12]=3
            p[9]=True
        return p

    def values(self):
        c=self.clock;return [c.started,c.timer,c.seconds,c.white,c.random]

    def validate(self,s,t,terminal=False):
        label=f"{self.name}/{self.slot}/{t}"
        same(s["tick"],t,label+" tick");same(s["time"],time_at(t),label+" time")
        same(s["entry"],self.e,label+" entry");same(s["prior"],self.prior,label+" prior")
        same(s["player"],self.player(t,terminal),label+" pilot")
        same(s["exit"],self.outcome if terminal else 0,label+" exit")
        c=self.values()
        if terminal and self.outcome==2:c[0]=False
        same(s["clock"],c,label+" countdown")
        same(s["reactor"],(250 if t<12 else 0 if t<self.birth else -125)*ONE,label+" reactor")
        same(s["items"][:3],[t==0,t==0 or self.count==1,None if t==0 or (terminal and self.outcome==3) else time_at(1)],label+" hostages")
        if self.outcome==3 and t>=100 and not terminal:
            same(s["death"][:2],[1 if t<220 else 2,time_at(t)-time_at(99)],label+" death")
        else:same(s["death"],[0]*5,label+" inactive death")
        if "remainder" in s:same(s["remainder"],20*t,label+" remainder")

    def step(self,t,s):
        require(t==self.t+1 and t<=self.finish,"ordered ticks");self.t=t
        terminal=t==self.finish and self.outcome in (1,2)
        if t>=self.birth and not terminal:self.clock.advance(time_at(t)-time_at(t-1))
        if t<=99:self.palette.advance(t)
        self.validate(s,t,terminal);self.last_state=s

    def settle(self,r):
        require(self.t==self.finish and self.outcome!=0,"result before termination")
        same(r["result"],self.name,"result chain");same(r["before"],self.ack if self.outcome==3 else self.last_state,"terminal observation")
        p=self.player(self.finish,True);skill=trunc(trunc(wrap(wrap(p[0]-self.e[0])*3),2),100)*100
        full=p[5]==2;ship=self.slot==27 and p[1]>0
        parts=[p[3]//ONE*50,p[2]//ONE*25,p[5]*2500,skill,p[5]*5000 if full else 0,p[1]*10000 if ship else 0]
        total=wrap(sum(parts));bonus=parts+[total,wrap(p[0]+total),full,ship,ship]
        same(r["bonus"],bonus,"bonus");award(p,total);same(r["settled"],p,"settled pilot")
        same(r["awards"],1,"one bonus");same(r["ending"],int(self.slot==27),"ending once")
        same(r["confirmations"],2 if self.outcome in (2,3) else 1,"result confirmation")
        escape=439 if self.outcome==1 else 0;same(r["escape_ticks"],escape,"measured geometric escape clock")
        old=self.prior;progress=[old[0] or self.slot,self.slot,old[2],old[3]+2,old[4]+(self.count if self.outcome!=3 else 0),old[5]+self.finish+escape]
        same(r["progress"],progress,"completed ledger")
        ratio=lambda n,d:100*n//d if d else 0
        same(r["high"],[p[0],progress[0],progress[1],4,ratio(p[6],progress[2]),ratio(progress[4],progress[3]),progress[5]//60],"high score")
        next_slot=route(self.slot,self.outcome)
        if next_slot is None:same(r["next"],None,"terminal final");self.result=r;return None,progress
        p[2]=max(p[2],100*ONE);p[3]=max(p[3],100*ONE);p[4]=p[5]=0;p[7:10]=[False]*3;p[12]=max(p[12],3)
        same(r["next"],{"slot":next_slot,"pilot":p},"actual signed successor")
        self.result=r;return p,progress

    def complete(self):
        same(self.cuts,list(CUTS),"all repeated cuts")
        expected=["wrong_slot","wrong_predecessor"]+(["missing_history","reversed_history"] if self.prior[0] else ["phantom_entry_score"])
        same(self.rejects,expected,"all native invalid candidates")
        require(self.t==self.finish and (self.result is not None)==(self.outcome!=0),"complete leg")
        require((self.boundary is not None)==(self.outcome in (1,2)) and (self.ack is not None)==(self.outcome==3),"phase witness")
        alias_expected=self.prior[1] in (-1,-2,-3,10) and route(self.prior[1],1)==self.slot
        require(self.alias==alias_expected,"route alias probe")


def profile(name,index):
    return sha(canonical({"fixture":name,"leg":index,"route":ROUTES[name],"pin":sha((HERE/"d1_stock_owner_source_pin.json").read_bytes()),
                          "adapter":sha((HERE/"d1_campaign_settlement_capture.cpp").read_bytes())}))


def encode(m,s):
    require(s["exit"]==0 and s["death"]==[0]*5 and not any(s["player"][7:10]),"live admission")
    return {"format":"d1-campaign-chain-research","version":1,"profile":profile(m.name,m.index),"slot":m.slot,"tick":s["tick"],
            "entry":s["entry"],"prior":s["prior"],"pilot":s["player"],
            "owners":{k:v for k,v in s.items() if k not in ("entry","prior","player","tick","time","exit","death")}}


def decode(raw,m,expected):
    d=json.loads(raw,object_pairs_hook=unique)
    require(raw==canonical(d) and set(d)=={"format","version","profile","slot","tick","entry","prior","pilot","owners"},"canonical envelope")
    same([d["format"],d["version"],d["profile"],d["slot"]],["d1-campaign-chain-research",1,profile(m.name,m.index),m.slot],"format and signed recipe")
    t=d["tick"];require(type(t) is int and t in CUTS,"live cut tick")
    s={"tick":t,"time":time_at(t),"entry":d["entry"],"prior":d["prior"],"player":d["pilot"],"exit":0,"death":[0]*5}
    require(set(d["owners"])==set(expected)-set(s),"owner fields");s.update(d["owners"])
    same(s,expected,"observation-bound owner validation");return s


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--native",type=Path,required=True);p.add_argument("--output",type=Path,required=True);a=p.parse_args()
    raw=(a.native/"observations.jsonl").read_bytes();receipt=json.loads((a.native/"native-run.json").read_text());pin=json.loads((HERE/"d1_stock_owner_source_pin.json").read_text());deps=receipt["source_blobs"]
    require(receipt["status"]=="PASS" and receipt["win64_commit"]==pin["win64_commit"] and receipt["observations_sha256"]==sha(raw) and
            receipt["adapter_sha256"]==sha((HERE/"d1_campaign_settlement_capture.cpp").read_bytes()) and all(pin["files"].get(k)==v for k,v in deps.items()) and
            all(k in deps for k in ("src/scene/level_results.cpp","src/scene/high_scores.cpp","src/scene/campaign_checkpoint.cpp","src/core/d1_progression.cpp","src/core/d1_bonus.cpp")),"source binding")
    rows=[json.loads(line,object_pairs_hook=unique) for line in raw.splitlines()];same(rows[-1],{"status":"PASS"},"footer");a.output.mkdir()
    m=None;legs={};completed={};fragments={};negatives=aliases=refused_aliases=results=steps=rejections=0
    probes={"ordinary":PaletteModel(47000,2,42),"extra":PaletteModel(49800,2,43)};probe_rows={n:[] for n in probes};probe_cuts=0
    def reject(raw,model,expected):
        nonlocal negatives
        try:decode(raw,model,expected)
        except (ValueError,TypeError,KeyError,IndexError):negatives+=1
        else:raise ValueError("bad fragment admitted")
    def persist(model,s):
        d=encode(model,s);key=(model.name,model.slot,s["tick"]);path=a.output/f"{model.name}-{model.index}-{model.slot}-cut-{s['tick']}.json"
        path.write_bytes(canonical(d));same(decode(path.read_bytes(),model,s),s,"persisted roundtrip");fragments[key]=(model,s,d)
        for mutate in (lambda x:x.update(profile="0"*64),lambda x:x.update(slot=-x["slot"]),lambda x:x["prior"].__setitem__(5,x["prior"][5]+1),
                       lambda x:x["prior"].__setitem__(1,99),lambda x:x["entry"].__setitem__(0,x["entry"][0]+1),lambda x:x["pilot"].__setitem__(1,x["pilot"][1]+1),
                       lambda x:x["pilot"].__setitem__(5,99),lambda x:x["owners"]["clock"].__setitem__(1,999),lambda x:x.pop("prior"),
                       lambda x:x["owners"]["continuation"].update(weapon_random=0),lambda x:x["owners"]["continuation"].update(combat=[0,0,99])):
            b=deepcopy(d);mutate(b);reject(canonical(b),model,s)
    for r in rows[:-1]:
        if "chain" in r:
            if m:m.complete()
            name,index,slot=r["chain"],r["leg"],r["slot"]
            if index==0:
                require(name not in legs,"duplicate chain");e,prior=seed(name);legs[name]=[]
            else:
                require(m.name==name and m.index+1==index and m.result is not None,"missing predecessor");e,prior=completed[name];require(e is not None,"end already reached")
            m=Leg(name,index,e,prior);legs[name].append(m);same(slot,m.slot,"signed leg order");same(r["name"],level_name(slot),"archive member name")
            m.validate(r["start"],0)
        elif "chain_step" in r:m.step(r["chain_step"],r["state"]);steps+=1
        elif "chain_cut" in r:
            s=r["chain_cut"];m.validate(s,m.t);m.cuts.append(m.t);m.palette.verify(r["continuation"],s,m.t)
            persist(m,dict(s,continuation=r["continuation"]))
        elif "chain_reject" in r:m.rejects.append(r["chain_reject"]);rejections+=1
        elif "chain_boundary" in r:
            s=r["chain_boundary"];m.validate(s,99);base=deepcopy(fragments[m.name,m.slot,99][1]);base.pop("continuation");base["ship"]=s["ship"];same(s,base,"only controlled pose changes")
            same(s["ship"][:3],[0,[0,0,20*ONE-ONE//64],[0,0,24*ONE]],"controlled portal boundary");m.boundary=s
        elif "chain_ack" in r:
            s=r["chain_ack"];m.validate(s,220,True);m.ack=s
        elif "result" in r:
            if m.outcome in (1,2):same(r["before"]["ship"][0],1,"actual portal crossed")
            completed[m.name]=m.settle(r);results+=1;(a.output/f"{m.name}-{m.index}-result.json").write_bytes(canonical(r))
        elif "alias" in r:
            require(not m.alias and m.t==1,"one alias at first cut");m.alias=True
            before=r["before"];ref=fragments[m.name,m.slot,1][1];same(before,{k:v for k,v in ref.items() if k!="continuation"},"alias baseline")
            last=m.prior[1];alternate=SOURCES[-last-1] if last<0 else -1
            require(route(alternate,1)==m.slot,"alternate predecessor reaches same slot")
            if r["alias"]:
                require(m.prior[0]>0,"alias starts before predecessor");changed=deepcopy(before);changed["prior"][1]=alternate
                same(r["after"],changed,"only possible predecessor changes");aliases+=1
                d=encode(m,ref);d["prior"]=changed["prior"];reject(canonical(d),m,ref)
            else:
                same(m.prior[0],last,"direct secret first remains signed");same(r["altered_last"],alternate,"rejected reversed predecessor");refused_aliases+=1
            (a.output/f"{m.name}-{m.index}-alias.json").write_bytes(canonical(r))
        elif "palette_probe" in r:
            n=r["palette_probe"];t=r["step"];require(t==len(probe_rows[n])+1,"probe tick order")
            p=probes[n];s=r["state"];p.advance(t);p.verify(r["continuation"],s,t)
            same(s["player"][0],p.score,"probe score");same(s["player"][1],3+p.score//50000,"probe extra life")
            same(s["reactor"],(250 if t<12 else 0 if t<p.birth else -125)*ONE,"probe reactor birth")
            same(s["entry"][0],47000 if n=="ordinary" else 49800,"sole initial control differs")
            same(r["cut"],t in (1,12,30,31,42,43,60),"probe restore schedule");probe_cuts+=int(r["cut"])
            probe_rows[n].append(r)
        else:raise ValueError("unknown record")
    m.complete();same(list(legs),list(ROUTES),"all chains")
    for name in ROUTES:same(len(legs[name]),len(ROUTES[name]),"all planned legs")
    # Same signed level and exact same placement recipe, but different entry and ledger.
    left,ls,ld=fragments["s1",11,1];right,rs,rd=fragments["skip_s1",11,1]
    require(ls["entry"]!=rs["entry"] and ls["prior"]!=rs["prior"],"distinct histories converge")
    for src,dst,expected,dest in ((ld,right,rs,rd),(rd,left,ls,ld)):
        reject(canonical(src),dst,expected)
        forged=deepcopy(src);forged["profile"]=dest["profile"];reject(canonical(forged),dst,expected)
    same([steps,len(fragments),rejections,results,aliases,refused_aliases],[2016,133,75,15,4,1],"complete experiment counts")
    # Publish the measured live final cuts; final completed campaign uses result instead.
    summary={name:{"slots":[x.slot for x in models],"end":models[-1].result or fragments[name,models[-1].slot,99][1]} for name,models in legs.items()}
    for name,p in probe_rows.items():
        same(len(p),60,"palette lane complete");(a.output/f"palette-{name}.json").write_bytes(canonical(p))
    ordinary,extra=probe_rows["ordinary"][0]["state"],probe_rows["extra"][0]["state"]
    before_a,before_b=ordinary["entry"].copy(),extra["entry"].copy();before_a[0]=before_b[0]
    same(before_a,before_b,"only score differs at entry");same(ordinary["prior"],extra["prior"],"same prior ledger")
    same(probe_cuts,14,"palette paired cuts")
    report={"status":"PASS","chains":len(legs),"mine_visits":sum(map(len,legs.values())),"paired_steps":steps,"fragments":len(fragments),"native_rejections":rejections,
            "result_transactions":results,"alias_accepts":aliases,"alias_refusals":refused_aliases,"independent_rejections":negatives,
            "palette_steps":sum(map(len,probe_rows.values())),"palette_cuts":probe_cuts,
            "source_dependencies":len(deps),"observations_sha256":sha(raw)}
    (a.output/"chain-outcomes.json").write_bytes(canonical(summary));(a.output/"summary.json").write_bytes(canonical(report));print(json.dumps(report,sort_keys=True))


if __name__=="__main__":main()
