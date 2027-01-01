#!/usr/bin/env python3
"""Bounded campaign arithmetic model and observation-bound live delta reader."""
import argparse
from copy import deepcopy
import json
from pathlib import Path
from verify_d1_generated_robot_projection import ONE, canonical, unique, require, sha, time_at, typed_equal
from verify_d1_reactor_escape_projection import Clock, trunc

HERE=Path(__file__).resolve().parent
# level, entry lives, pickup count, lethal tick, terminal tick, exit
LANES={"normal":(10,3,2,0,100,1),"secret":(10,3,1,0,100,2),
       "failed":(10,3,1,100,220,3),"whiteout_death":(10,3,2,2080,2085,3),
       "gameover":(10,1,1,100,220,4),"final":(27,3,2,0,100,1),
       "dead_secret":(10,3,1,100,100,2)}
REJECTS={"wrong_route","prior_rescues","lost_entry_score","phantom_hostage","rescue_after_tick","missing_prior"}


def same(a,b,why):
    require(typed_equal(a,b),why)


def entry(name):
    level,lives,*_=LANES[name]
    return [12500,lives,130*ONE,115*ONE,6,0,5,False,False,False,1,1,4,0],[level-3,level-1,10,5,3,179]


def player_at(name,t,terminal=False):
    _,lives,count,lethal,finish,exit=LANES[name]
    p,_=entry(name)
    p[0]+=1000*count+5000*(t>=42);p[2]-=2*ONE*((t>=1)+(t>=31));p[5]=count
    if lethal and t>=lethal:p[3]=-1;p[7]=True
    if lethal and t>=lethal+120:p[8]=True
    if terminal:
        require(t==finish,"terminal tick")
        if exit==3:
            p[1]-=1;p[2]=p[3]=p[5]=0;p[7]=p[8]=False;p[9]=True;p[12]=3
        elif exit==4:
            p[1]-=1;p[5]=0
        else:p[9]=True
    return p


def clock_at(t):
    clock=Clock(4)
    for k in range(42,t+1):clock.advance(time_at(k)-time_at(k-1))
    return [clock.started,clock.timer,clock.seconds,clock.white,clock.random]


def live(name,s,clock,terminal=False):
    t=s["tick"];_,_,count,lethal,finish,exit=LANES[name]
    e,prior=entry(name)
    same(s["entry"],e,"entry");same(s["prior"],prior,"completed prior ledger")
    same(s["player"],player_at(name,t,terminal),f"{name} pilot at {t}")
    same(s["time"],time_at(t),"fixed step")
    same(s["exit"],exit if terminal else 0,"exit")
    same(s["clock"],clock,"clock")
    same(s["reactor"],(250 if t<12 else 0 if t<42 else -125)*ONE,"reactor damage")
    same(s["items"][:3],[False,count==1,None if terminal and exit in (3,4) else time_at(1)],"rescue identity/time")
    if lethal and t>=lethal and not terminal:
        same(s["death"][:2],[1 if t<lethal+120 else 2,time_at(t)-time_at(lethal-1)],"death stage/time")
    elif not terminal or exit==3:same(s["death"],[0,0,0,0,0],"inactive death")
    if "remainder" in s:same(s["remainder"],20*t,"nanosecond carry")


def wrap(x):return (x+2**31)%2**32-2**31


def settlement(name,row):
    level,lives,count,lethal,finish,outcome=LANES[name];s=row["before"];p=player_at(name,finish,True)
    e,prior=entry(name);same(s["player"],p,"terminal pilot")
    if outcome==4:bonus=[0]*8+[False]*3
    else:
        skill=trunc(wrap(wrap(p[0]-e[0])*3),2);skill=trunc(skill,100)*100
        full=p[5]==2;ship=level==27 and p[1]!=0
        components=[p[3]//ONE*50,p[2]//ONE*25,p[5]*2500,skill,p[5]*5000 if full else 0,p[1]*10000 if ship else 0]
        total=wrap(sum(components));bonus=components+[total,wrap(p[0]+total),full,ship,ship]
        p[1]+=trunc(bonus[7],50000)-trunc(p[0],50000);p[0]=bonus[7]
    same(row["bonus"],bonus,"independent bonus")
    same(row["settled"],p,"exactly once award")
    same(row["awards"],int(outcome!=4),"award count")
    same(row["confirmations"],2 if outcome in (2,3) else 1,"page confirmations")
    same(row["ending"],int(level==27),"ending")
    # The isolated geometry determines escape duration (measured), not menu time.
    escape=row["escape_ticks"];require(escape==439 if outcome==1 else escape==0,"escape duration boundary")
    progress=[prior[0],level,prior[2],prior[3]+2,prior[4]+(count if outcome in (1,2) else 0),prior[5]+finish+escape]
    same(row["progress"],progress,"prior ledger settlement")
    same(row["high"],[p[0],prior[0],level,4,50,100*progress[4]//progress[3],progress[5]//60],"high score")
    if level==27 or outcome==4:same(row["next"],None,"no successor");return None
    n=row["next"];slot=-1 if outcome==2 else 11
    p[2]=max(p[2],100*ONE);p[3]=max(p[3],100*ONE);p[4]=p[5]=0;p[7:10]=[False]*3
    same(n["slot"],slot,"signed route");same(n["pilot"],p,"next entry resources")
    f=n["first_cut"];same(f["entry"],p,"next entry baseline");same(f["prior"],progress,"next completed ledger")
    p=p.copy();p[0]+=1000;p[5]=1
    same(f["player"],p,"first new mine pickup");same(f["items"],[False,True,time_at(1),2],"new mine objects")
    same([f["tick"],f["time"],f["remainder"],f["exit"],f["clock"],f["death"],f["reactor"]],
         [1,time_at(1),20,0,[False,-1,0,0,1],[0]*5,250*ONE],"new mine clock reset")
    return f


def profile(name,phase):
    return sha(canonical({"fixture":name,"phase":phase,"recipe":LANES[name],"pin":sha((HERE/"d1_stock_owner_source_pin.json").read_bytes()),
                          "adapter":sha((HERE/"d1_campaign_settlement_capture.cpp").read_bytes())}))


def encode(name,phase,s):
    require(s["exit"]==0 and s["death"][0]==0 and not any(s["player"][7:10]),"live admission")
    # Entry and prior ledger have independent authority; do not merge them with current player.
    return {"format":"d1-campaign-settlement-research","version":1,"profile":profile(name,phase),
            "tick":s["tick"],"entry":s["entry"],"prior":s["prior"],"pilot":s["player"],
            "owners":{k:v for k,v in s.items() if k not in ("entry","prior","player","tick","time","exit","death")}}


def decode(raw,name,phase,expected):
    d=json.loads(raw,object_pairs_hook=unique)
    require(raw==canonical(d) and set(d)=={"format","version","profile","tick","entry","prior","pilot","owners"},"canonical envelope")
    same(d["format"],"d1-campaign-settlement-research","format");same(d["version"],1,"version");same(d["profile"],profile(name,phase),"recipe")
    t=d["tick"];require(type(t) is int and t>=1,"tick")
    s={"tick":t,"time":time_at(t),"entry":d["entry"],"prior":d["prior"],"player":d["pilot"],"exit":0,"death":[0]*5}
    require(set(d["owners"])==set(expected)-set(s),"owner fields");s.update(d["owners"])
    same(s,expected,"observation-bound owner validation")
    return s


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--native",type=Path,required=True);p.add_argument("--output",type=Path,required=True);a=p.parse_args()
    raw=(a.native/"observations.jsonl").read_bytes();receipt=json.loads((a.native/"native-run.json").read_text());pin=json.loads((HERE/"d1_stock_owner_source_pin.json").read_text());deps=receipt["source_blobs"]
    require(receipt["status"]=="PASS" and receipt["win64_commit"]==pin["win64_commit"] and receipt["observations_sha256"]==sha(raw) and
            receipt["adapter_sha256"]==sha((HERE/"d1_campaign_settlement_capture.cpp").read_bytes()) and all(pin["files"].get(k)==v for k,v in deps.items()) and
            all(k in deps for k in ("src/scene/level_results.cpp","src/scene/high_scores.cpp","src/core/d1_bonus.cpp","src/core/d1_death.cpp","src/scene/campaign_checkpoint.cpp")),"source binding")
    rows=list(map(json.loads,raw.splitlines()));same(rows[-1],{"status":"PASS"},"footer");a.output.mkdir()
    steps={};cuts={};boundaries={};audit_bound={};audits={};results={};rejects=set();refused=[];acks={};lethals={};fragments=negatives=0
    clocks={n:Clock(4) for n in LANES};last={n:0 for n in LANES}
    def persist(name,phase,s):
        nonlocal fragments,negatives
        d=encode(name,phase,s);path=a.output/f"{name}-{phase}-{s['tick']}.json";path.write_bytes(canonical(d));same(decode(path.read_bytes(),name,phase,s),s,"roundtrip");fragments+=1
        for mutate in (lambda x:x.update(profile="0"*64),lambda x:x["prior"].__setitem__(5,x["prior"][5]+1),
                       lambda x:x["entry"].__setitem__(0,0),lambda x:x["pilot"].__setitem__(0,0),
                       lambda x:x["pilot"].__setitem__(5,99),lambda x:x["owners"]["clock"].__setitem__(1,999),lambda x:x.pop("prior")):
            b=deepcopy(d);mutate(b)
            try:decode(canonical(b),name,phase,s)
            except (ValueError,TypeError,KeyError,IndexError):negatives+=1
            else:raise ValueError("invalid fragment admitted")
    for r in rows[:-1]:
        if "step" in r:
            n,t,s=r["lane"],r["step"],r["state"];require(t==last[n]+1,"tick sequence");last[n]=t;c=clocks[n]
            if t>=42:c.advance(time_at(t)-time_at(t-1))
            terminal=n=="whiteout_death" and t==2085
            live(n,s,[c.started,c.timer,c.seconds,c.white,c.random],terminal);steps[n,t]=s
        elif "cut" in r:
            n,s=r["lane"],r["cut"];t=s["tick"];live(n,s,clock_at(t));cuts[n,t]=s;persist(n,"live",s)
        elif "boundary" in r:
            n,s=r["lane"],r["boundary"];base=deepcopy(cuts[n,99]);base["ship"]=s["ship"];same(s,base,"only controlled pose changes");boundaries[n]=s
        elif "lethal" in r:lethals[r["lane"]]=r["lethal"]
        elif "ack" in r:
            n,s=r["lane"],r["ack"];live(n,s,clock_at(220),True);acks[n]=s
        elif "reject" in r:require(r["reject"] not in rejects,"duplicate rejection");rejects.add(r["reject"])
        elif "refused" in r:refused.append((r["lane"],r["refused"],r["tick"]))
        elif "audit_boundary" in r:audit_bound[r["audit_boundary"]]=r["state"]
        elif "audit" in r:audits[r["audit"]]=r["after"];(a.output/f"audit-{r['audit']}.json").write_bytes(canonical(r))
        elif "result" in r:
            n=r["result"];s=r["before"];e=LANES[n][-1];t=LANES[n][-2]
            if n in ("normal","secret","final","dead_secret"):
                c=clock_at(t-1);c[0]=(e!=2);live(n,s,c,True);same(s["ship"][0],1,"actual crossing")
            else:same(s,acks[n] if n in acks else steps[n,t],"terminal boundary")
            successor=settlement(n,r);results[n]=r
            (a.output/f"{n}-result.json").write_bytes(canonical(r))
            if successor is not None and n!="dead_secret":persist(n,"successor",successor)
        else:raise ValueError("unknown observation")
    same(set(results)==set(LANES),True,"all results");same(rejects==REJECTS,True,"rejections")
    same(lethals,{"failed":100,"whiteout_death":2080,"gameover":100},"lethal inputs")
    same(refused,[("normal","terminal",100),("secret","terminal",100),
                  ("failed","tumbling",100),("failed","exploded",220),("failed","terminal",220),
                  ("whiteout_death","tumbling",2080),("whiteout_death","terminal",2085),
                  ("gameover","tumbling",100),("gameover","exploded",220),("gameover","terminal",220),
                  ("final","terminal",100)],"native refusal boundaries")
    require(len(cuts)==38 and len(steps)==2822 and set(boundaries)=={"normal","secret","final"},"complete lanes")
    same(audit_bound["dead_normal"],audit_bound["dead_secret"],"paired identical dying inputs")
    for s in list(boundaries.values())+list(audit_bound.values()):same(s["ship"][:3],[0,[0,0,20*ONE-ONE//64],[0,0,24*ONE]],"controlled position and velocity")
    normal,secret=audits["dead_normal"],audits["dead_secret"];same(normal["ship"][:3],secret["ship"][:3],"matched crossing")
    same(normal["player"],player_at("dead_secret",100),"normal blocks death crossing");same(normal["exit"],0,"blocked exit")
    same(normal["clock"],clock_at(100),"blocked exit clock");same(normal["death"][:2],[1,time_at(100)-time_at(99)],"tumbling")
    same(secret,results["dead_secret"]["before"],"audit settlement boundary");same(secret["death"][:2],normal["death"][:2],"matched death stage")
    (a.output/"audit-boundaries.json").write_bytes(canonical(audit_bound))
    report={"status":"PASS","observed_steps":len(steps),"live_cuts":len(cuts),"fragments":fragments,"native_rejections":len(rejects),"native_refusals":len(refused),"independent_rejections":negatives,"ordinary_results":len(results)-1,"audit_results":1,"source_dependencies":len(deps),"observations_sha256":sha(raw)}
    (a.output/"summary.json").write_bytes(canonical(report));print(json.dumps(report,sort_keys=True))


if __name__=="__main__":main()
