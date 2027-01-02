#!/usr/bin/env python3
"""D1RX terminal receipt retirement: portable fixtures, native namespace, private references."""
import argparse
import collections
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from verify_d1_research_restart import (
    build, reference_cases, snapshot, named_move_snapshot, fixture_worker_move, kill_at,
    read_line, send, ids_for, NAMES, EDITS, BEFORE, GAP, COMPLETE, call, fp, need,
    setup, wire, layout, OBSERVED,
)
from verify_d1_research_confirm import exchange, replace, run

ACTIVE, ARCHIVE=NAMES[4],"record.archived.d1rx"
ARGUMENT,UNSUPPORTED,BINDING,OBS_HELD,STATE_HELD,DIFFERENT,MEMORY,RECOVERY,ACTIVE_DONE,ARCHIVED_DONE,OFFERED,MOVED=range(12)


def worker_cmd(d,point):
    return [sys.executable,Path(__file__).resolve(),"--fixture-worker",d,point]


def move_fixture(d):
    subprocess.run([str(x) for x in worker_cmd(d,0)],check=True,timeout=60)


def examine(exe,d,original,basis,edits,hist,native=True,expected=None,ids=None):
    before=snapshot(d)
    value=call(exe,d,"archive-native" if native else "archive-model",
               original,basis,edits,hist,ids or ids_for(4,hist))
    if expected is not None: need(value[0]==expected,f"{d.name}: {value} expected {expected}")
    need(snapshot(d)==before,"read-only archive examination changed files")
    return value


def prepare(exe,d,original,basis,stage,hist,edits,native,triple=COMPLETE,real_record=False):
    setup(d,original,basis,stage,hist)
    w=wire(d,original,basis,stage,edits,hist,native)
    if real_record:
        need(call(exe,d,"record",original,basis,edits,hist)==[8,9,1,1,1,1],"native record")
        need((d/ACTIVE).read_bytes()==w,"native independent receipt bytes")
    else: (d/ACTIVE).write_bytes(w)
    return layout(d,triple)


def args_for(exe,d,native,original,basis,edits,hist,ids,mode=None):
    return [mode or ("archive-native-pair" if native else "archive-model-pair"),d,
            int(hist is not None),len(edits),*ids,*fp(original),*fp(basis),
            *fp(hist or b""),*(x for e in edits for x in e)]


def pair(exe,d,original,basis,edits,hist,native,first,expected,mutation=lambda:None,
         variation=0,move=False,ids=None):
    before=snapshot(d); changed=[]
    def change():
        need(snapshot(d)==before,"offer modified files")
        mutation()
        after=snapshot(d)
        if move: after=named_move_snapshot(after,ACTIVE,ARCHIVE)
        changed.append(after)
    args=args_for(exe,d,native,original,basis,edits,hist,ids or ids_for(4,hist))
    exchange(exe,args,first,change,str(variation)+"\n",expected)
    need(snapshot(d)==changed[0],"unexpected archive mutation")


def finish(exe,d,original,basis,edits,hist,native):
    first=examine(exe,d,original,basis,edits,hist,native,ACTIVE_DONE)
    need(first[1:5]==[4,OBSERVED,0,0] and first[5]>0,"terminal semantic evidence")
    old=snapshot(d); matched=first[5]
    if native:
        first[0]=OFFERED
        pair(exe,d,original,basis,edits,hist,native,first,[MOVED,4,OBSERVED,1,1,matched],move=True)
    else:
        pair(exe,d,original,basis,edits,hist,native,first,[MOVED,4,OBSERVED,0,0,matched],
             mutation=lambda:move_fixture(d))
    need(snapshot(d)==named_move_snapshot(old,ACTIVE,ARCHIVE),"only receipt identity may move")
    final=examine(exe,d,original,basis,edits,hist,native,ARCHIVED_DONE)
    need(final==[ARCHIVED_DONE,4,OBSERVED,0,0,matched],"fresh archived terminal evidence")
    pair(exe,d,original,basis,edits,hist,native,final,[ARGUMENT,0,0,0,0,0])


def namespace_handshake(p,point,d,collision=False):
    need(read_line(p)=="1","native archive handoff")
    if collision: (d/ARCHIVE).write_bytes(b"late foreign target")
    send(p,"1")
    if point>=4:
        need(read_line(p)=="1","native archive move failed")
        send(p,"1")


def public(exe,work):
    c=collections.Counter()
    c["pure_matrix"]=int(run(exe,"archive-matrix")[0])
    need(c["pure_matrix"]==41,"unexpected pure matrix cardinality")
    native=os.name=="nt"
    original,basis,stage=b"synthetic original",b"synthetic basis",b"synthetic stage"
    for restore in (False,True):
        hist=stage if restore else None; edits=() if restore else EDITS
        for mode in ("active","archive","both","neither","bad-active"):
            d=work/f"public-{restore}-{mode}"
            prepare(exe,d,original,basis,stage,hist,edits,native)
            if mode=="archive": (d/ACTIVE).rename(d/ARCHIVE)
            if mode=="both": (d/ARCHIVE).write_bytes((d/ACTIVE).read_bytes())
            if mode=="neither": (d/ACTIVE).unlink()
            if mode=="bad-active":
                (d/ACTIVE).rename(d/ARCHIVE)
                (d/ACTIVE).write_bytes(b"corrupt")
            expected=OBS_HELD if mode in ("active","archive") else BINDING
            v=examine(exe,d,original,basis,edits,hist,native,expected)
            need(v[5]==0,"synthetic fixture obtained semantic evidence")
            pair(exe,d,original,basis,edits,hist,native,v,[ARGUMENT,0,0,0,0,0])
            c["public_semantic_or_namespace_refusals"]+=1
            before=snapshot(d)
            need(call(exe,d,"record-archived",original,basis,edits,hist)==[0,0,0,0,0,0],
                 "archived suffix allowed recording")
            need(call(exe,d,"recovery-archived",original,basis,edits,hist)==[0],
                 "archived suffix allowed active recovery offer")
            need(snapshot(d)==before,"archived suffix refusal changed bytes")
            c["reserved_suffix_refusals"]+=2
            if not native:
                examine(exe,d,original,basis,edits,hist,True,UNSUPPORTED)
                c["native_unsupported"]+=1
    # True Windows handle-bound receipt moves without fabricating a
    # semantic offer, and external kills before / after the native call.
    if native:
        for point in range(2,6):
            d=work/f"native-kill-{point}"
            prepare(exe,d,original,basis,stage,None,EDITS,True)
            before=snapshot(d)
            kill_at([exe,"native-crash-step",d,4,point],point,
                    lambda p:namespace_handshake(p,point,d))
            need(snapshot(d)==(named_move_snapshot(before,ACTIVE,ARCHIVE) if point>=3 else before),
                 "native archive interruption layout")
            examine(exe,d,original,basis,EDITS,None,True,OBS_HELD)
            c["native_namespace_kills"]+=1
        for collision in (True,False):
            d=work/f"native-abnormal-{collision}"
            prepare(exe,d,original,basis,stage,None,EDITS,True)
            before=snapshot(d)
            def reoccupy():
                if not collision: (d/ACTIVE).write_bytes(b"late foreign source")
            kill_at([exe,"native-crash-step",d,4,3],3,
                    lambda p:namespace_handshake(p,3,d,collision),reoccupy)
            after=snapshot(d)
            need(after.pop(ARCHIVE if collision else ACTIVE)[1]==(b"late foreign target" if collision else b"late foreign source"),
                 "foreign bytes changed")
            need(after==(before if collision else named_move_snapshot(before,ACTIVE,ARCHIVE)),
                 "native abnormal archive lost dependency")
            examine(exe,d,original,basis,EDITS,None,True,BINDING)
            c["native_namespace_abnormal_kills"]+=1
    return c


def retained(exe,work,evidence):
    c=collections.Counter(); native=os.name=="nt"
    for profile,restore,original,basis,stage,hist,edits in reference_cases(work,evidence):
        label=f"private-{profile}-{restore}"
        def new(name,triple=COMPLETE):
            d=work/f"{label}-{name}"
            ids=prepare(exe,d,original,basis,stage,hist,edits,native,triple,real_record=native)
            return d,ids
        d,_=new("normal")
        finish(exe,d,original,basis,edits,hist,native); c["private_completed"]+=1
        for st,triple in ((2,BEFORE),(3,GAP)):
            for retired in (False,True):
                d,ids=new(f"incomplete-{st}-{retired}",triple)
                if retired: (d/ACTIVE).rename(d/ARCHIVE)
                v=examine(exe,d,original,basis,edits,hist,native,STATE_HELD,ids)
                pair(exe,d,original,basis,edits,hist,native,v,[ARGUMENT,0,0,0,0,0],ids=ids)
                c["private_incomplete_holds"]+=1
                if retired:
                    need(call(exe,d,"recovery-archived",original,basis,edits,hist,ids)==[0],
                         "nonterminal archived receipt allowed active recovery")
                    c["private_reserved_suffix_refusals"]+=1
        for variant in ("both","neither","corrupt-active","corrupt-archive","changed-backup","stale-request","changed-basis"):
            d,ids=new(variant)
            if variant=="both":
                (d/ACTIVE).rename(d/ARCHIVE); (d/ACTIVE).write_bytes(b"corrupt")
            if variant=="neither": (d/ACTIVE).unlink()
            if variant=="corrupt-active": (d/ACTIVE).write_bytes(b"corrupt")
            if variant=="corrupt-archive":
                (d/ACTIVE).rename(d/ARCHIVE); (d/ARCHIVE).write_bytes(b"corrupt")
            if variant=="changed-backup":
                (d/ACTIVE).rename(d/ARCHIVE); (d/NAMES[1]).write_bytes(b"changed")
            if variant=="changed-basis":
                (d/ACTIVE).rename(d/ARCHIVE); (d/NAMES[3]).write_bytes(b"changed")
            changed_original=b"earlier request" if variant=="stale-request" else original
            expected=BINDING if variant in ("both","neither") else OBS_HELD
            v=examine(exe,d,changed_original,basis,edits,hist,native,expected,ids)
            pair(exe,d,changed_original,basis,edits,hist,native,v,[ARGUMENT,0,0,0,0,0],ids=ids)
            c["private_independent_refusals"]+=1
        if native:
            # Closed offer followed by independent re-acquisition. A
            # changed exact name, bytes, identity or request must refuse.
            for variant in ("destination","changed-receipt","replacement","stale-request","changed-name","cancel","null-report"):
                d,ids=new("offer-"+variant)
                first=examine(exe,d,original,basis,edits,hist,True,ACTIVE_DONE,ids)
                first[0]=OFFERED
                mutation=lambda:None; variation=0; expected=DIFFERENT
                if variant=="destination":
                    mutation=lambda:(d/ARCHIVE).write_bytes(b"foreign"); expected=BINDING
                elif variant=="changed-receipt":
                    mutation=lambda:(d/ACTIVE).write_bytes(b"bad"); expected=OBS_HELD
                elif variant=="replacement": mutation=lambda:replace(d,ACTIVE)
                elif variant=="stale-request": variation=2; expected=OBS_HELD
                elif variant=="changed-name": variation=1
                elif variant=="cancel": variation=3; expected=ARGUMENT
                elif variant=="null-report": variation=4; expected=ARGUMENT
                pair(exe,d,original,basis,edits,hist,True,first,[expected],mutation,variation,ids=ids)
                c["private_native_offer_refusals"]+=1
        for point in range(1,6):
            d,ids=new(f"kill-{point}")
            before=snapshot(d)
            first=examine(exe,d,original,basis,edits,hist,native,ACTIVE_DONE,ids)
            if native:
                first[0]=OFFERED
                args=args_for(exe,d,True,original,basis,edits,hist,ids,"native-crash-archive")
                cmd=[exe,args[0],point,*args[1:]]
                def handshake(p):
                    need([int(x) for x in read_line(p).split()]==first,"native archive offer")
                    if point!=1: send(p,"0")
                kill_at(cmd,point,handshake)
            else: kill_at(worker_cmd(d,point),point)
            need(snapshot(d)==(named_move_snapshot(before,ACTIVE,ARCHIVE) if point>=3 else before),
                 "interrupted private archive layout")
            expected=ARCHIVED_DONE if point>=3 else ACTIVE_DONE
            v=examine(exe,d,original,basis,edits,hist,native,expected,ids)
            need(v[1:5]==[4,OBSERVED,0,0] and v[5]>0,"independent terminal reconstruction")
            if expected==ACTIVE_DONE:
                finish(exe,d,original,basis,edits,hist,native)
                c["private_fresh_continuations"]+=1
            else:
                pair(exe,d,original,basis,edits,hist,native,v,[ARGUMENT,0,0,0,0,0])
            c["private_external_kills"]+=1
    return c


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc",default="cl" if os.name=="nt" else "gcc")
    parser.add_argument("--sanitize",action="store_true")
    parser.add_argument("--evidence",type=Path)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        work=Path(tmp).resolve()
        exe=build(work,args.cc,args.sanitize,checkpoints=True)
        counts=public(exe,work)
        if args.evidence: counts.update(retained(exe,work,args.evidence))
        print(dict(counts))


if __name__=="__main__":
    if len(sys.argv)==4 and sys.argv[1]=="--fixture-worker":
        need(os.name!="nt","POSIX fixture worker only")
        fixture_worker_move(Path(sys.argv[2]),ACTIVE,ARCHIVE,int(sys.argv[3]))
    else: main()
