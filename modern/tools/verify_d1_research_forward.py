#!/usr/bin/env python3
"""One-step forward rotation: portable prediction and actual native scope experiments."""
import argparse
import collections
import os
from pathlib import Path
import subprocess
import tempfile

from verify_d1_research_confirm import (
    reference_cases, exchange, replace, build, wire, layout, NAMES, IDS,
    EDITS, BEFORE, GAP, COMPLETE, FOREIGN, INCONSISTENT, OBSERVED, SEMANTICS,
    state, setup, contents, call, fp, run, need, OFFERED, STATE_HELD,
)
from verify_d1_research_reopen import real_id

ARGUMENT, UNSUPPORTED, HELD_STATE, HELD_OBSERVATION, DIFFERENT, MEMORY, RECOVERY, MOVED = range(8)


def trial(exe,d,mode,original,basis,edits,history,ids,first,expected,
          mutation=lambda:None,second_ids=None,selected=None,variation=0,
          native_move=None):
    before=contents(d)
    checked=[]
    def change():
        need(contents(d)==before,"offer changed files")
        mutation()
        after=contents(d)
        if native_move:
            src,dst=native_move
            need(NAMES[dst] not in after,"fixture destination already present")
            after[NAMES[dst]]=after.pop(NAMES[src])
        checked.append(after)
    args=[mode,d,int(history is not None),len(edits),*ids,*fp(original),*fp(basis),
          *fp(history or b""),*(x for e in edits for x in e)]
    answer=" ".join(map(str,(first[1] if selected is None else selected,variation,
                             *(ids if second_ids is None else second_ids))))+"\n"
    if native_move:
        src,dst=native_move
        identity=real_id(d/NAMES[src])
        others={name:real_id(d/name) for name in before if name!=NAMES[src]}
    exchange(exe,args,first,change,answer,expected)
    need(contents(d)==checked[0],"unexpected mutation/disposition")
    if native_move:
        need(real_id(d/NAMES[dst])==identity and not (d/NAMES[src]).exists(),"moved native identity")
        need(all(real_id(d/name)==value for name,value in others.items()),"other identity changed")


def native_step(exe,d,st,case):
    src,dst=(0,1) if st==2 else (2,0)
    identity=real_id(d/NAMES[src]); before=contents(d)
    live={n:real_id(d/n) for n in before}
    with subprocess.Popen([exe,"native-step",d,str(st)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE,text=True) as p:
        try:
            need(p.stdout.readline().strip()=="1","native scope handoff")
            if case=="collision": (d/NAMES[dst]).write_bytes(b"late foreign target")
            p.stdin.write("1\n"); p.stdin.flush()
            moved=int(p.stdout.readline())
            need(moved==int(case!="collision"),"unexpected native rename result")
            if case=="reoccupied": (d/NAMES[src]).write_bytes(b"late foreign source")
            out,err=p.communicate("1\n",timeout=60)
            need(p.returncode==0 and not err,"native scope probe failed")
            checked,error=map(int,out.split())
            need(checked==int(case=="normal") and bool(error)==(case=="collision"),"late binding result")
        finally:
            if p.poll() is None: p.kill(); p.communicate()
    if moved:
        before[NAMES[dst]]=before.pop(NAMES[src])
        need(real_id(d/NAMES[dst])==identity,"moved file ID")
        if case=="reoccupied": before[NAMES[src]]=b"late foreign source"
    else:
        before[NAMES[dst]]=b"late foreign target"
        need(real_id(d/NAMES[src])==identity,"source replaced on collision")
    need(contents(d)==before,"no-clobber/preservation")
    need(all(real_id(d/n)==value for n,value in live.items() if n!=NAMES[src]),"dependency identity changed")


def public(exe,work):
    c=collections.Counter()
    expected=[]
    for st in range(-1,8):
        expected.extend(map(str,{2:(1,0,1,3),3:(1,2,0,4)}.get(st,(0,-1,-1,0))))
    need(run(exe,"forward-route")==expected,"only two forward routes")
    c["route_cases"]=9
    for restore in (False,True):
        d=work/f"public-{restore}"
        original,basis,stage=b"synthetic original",b"synthetic basis",b"synthetic stage"
        hist=stage if restore else None
        edits=() if restore else EDITS
        setup(d,original,basis,stage,hist)
        (d/NAMES[4]).write_bytes(wire(d,original,basis,stage,edits,hist,os.name=="nt"))
        first=[2,0,SEMANTICS] if os.name=="nt" else [1,0,1]
        trial(exe,d,"native-forward",original,basis,edits,hist,IDS,first,[ARGUMENT,0,0,0,0])
        c["native_semantic_hold" if os.name=="nt" else "native_unsupported_offer"]+=1
    if os.name=="nt":
        for st,triple in ((2,BEFORE),(3,GAP)):
            for case in ("normal","collision","reoccupied"):
                d=work/f"native-{st}-{case}"
                setup(d,b"original",b"basis",b"stage")
                (d/NAMES[4]).write_bytes(b"synthetic receipt")
                layout(d,triple)
                native_step(exe,d,st,case)
                c["native_scope_"+case]+=1
    return c


def retained(exe,work,evidence):
    c=collections.Counter()
    for profile,restore,original,basis,stage,hist,edits in reference_cases(work,evidence):
        for mode in ("model-forward","native-forward") if os.name=="nt" else ("model-forward",):
            is_native=mode=="native-forward"
            prefix=f"private_{mode}_{'restore' if restore else 'save'}"
            def prepare(label,triple):
                d=work/f"{profile}-{restore}-{mode}-{label}"
                setup(d,original,basis,stage,hist)
                w=wire(d,original,basis,stage,edits,hist,is_native)
                if is_native:
                    need(call(exe,d,"record",original,basis,edits,hist)==[8,9,1,1,1,1],"native record")
                    need((d/NAMES[4]).read_bytes()==w,"native independent receipt")
                else: (d/NAMES[4]).write_bytes(w)
                return d,layout(d,triple)
            for triple in (BEFORE,GAP,COMPLETE,FOREIGN,INCONSISTENT):
                d,ids=prepare("".join(map(str,triple)),triple)
                st=state(*triple)
                first=[OFFERED if st in (2,3,4) else STATE_HELD,st,OBSERVED]
                args={}
                if st in (2,3):
                    src,dst=(0,1) if st==2 else (2,0)
                    new=list(ids); new[dst]=new[src]; new[src]=0
                    if is_native:
                        args["native_move"]=(src,dst)
                        expected=[MOVED,st,st+1,1,1]
                    else:
                        args.update(mutation=lambda:(d/NAMES[src]).rename(d/NAMES[dst]),second_ids=new)
                        expected=[MOVED,st+1]
                    c[prefix+"_step"]+=1
                else:
                    expected=[HELD_STATE if st==4 else ARGUMENT]
                    c[prefix+"_terminal_or_foreign"]+=1
                trial(exe,d,mode,original,basis,edits,hist,ids,first,expected,**args)
            # Verify each rejection without relying on filename meanings.
            for label in ("selection","receipt-replacement","no-transition","changed-receipt") + (
                    ("cancel","null-report","destination-occupied","stale-request") if is_native else ()):
                d,ids=prepare(label,BEFORE)
                args={}; expected=[DIFFERENT]
                if label=="selection":
                    args["selected"]=3; expected=[HELD_STATE]
                elif label=="receipt-replacement":
                    if is_native: args["mutation"]=lambda:replace(d,NAMES[4])
                    else:
                        def mutation():
                            (d/NAMES[0]).rename(d/NAMES[1])
                            replace(d,NAMES[4])
                        args.update(mutation=mutation,second_ids=(0,2,3,4,8,ids[5]))
                elif label=="no-transition":
                    if is_native:
                        args["mutation"]=lambda:(d/NAMES[0]).rename(d/NAMES[1])
                        expected=[HELD_OBSERVATION]
                elif label=="changed-receipt":
                    args["mutation"]=lambda:(d/NAMES[4]).write_bytes(b"corrupt")
                    expected=[HELD_OBSERVATION]
                elif label=="cancel":
                    args["variation"]=3; expected=[ARGUMENT]
                elif label=="null-report":
                    args["variation"]=4; expected=[ARGUMENT]
                elif label=="destination-occupied":
                    args["mutation"]=lambda:(d/NAMES[1]).write_bytes(b"foreign")
                elif label=="stale-request":
                    args["variation"]=1; expected=[HELD_OBSERVATION]
                trial(exe,d,mode,original,basis,edits,hist,ids,[OFFERED,2,OBSERVED],expected,**args)
                c[prefix+"_"+label]+=1
    return c


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc",default="cl" if os.name=="nt" else "gcc")
    parser.add_argument("--sanitize",action="store_true")
    parser.add_argument("--evidence",type=Path)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        work=Path(tmp).resolve()
        exe=build(work,args.cc,args.sanitize)
        counts=public(exe,work)
        if args.evidence: counts.update(retained(exe,work,args.evidence))
        print(dict(counts))


if __name__=="__main__":
    main()
