#!/usr/bin/env python3
"""Read-only, two-generation D1RX handover; no new receipt is created."""
import argparse
import collections
import os
from pathlib import Path
import tempfile

from verify_d1_research_archive import prepare, ACTIVE, ARCHIVE
from verify_d1_research_restart import snapshot, NAMES, BEFORE, GAP, COMPLETE, fp, need
from verify_d1_research_reopen import build, wire, EDITS, OBSERVED
from verify_d1_research_confirm import reference_cases, replace, run
from verify_d1_research_edit import ENERGY, SHIELDS, MAX, request
from verify_d1_research_encode import independent_diff
from verify_d1_research_envelope import archive, canon, manifest
import read_d1_research_save as oracle

NEXT=(NAMES[0],"generation2.bak","generation2.tmp",NAMES[3],"generation2.d1rx","generation2-history.zip")
ARGUMENT,UNSUPPORTED,BINDING,PREDECESSOR,STATE,NEXT_HELD,CHANGED,REVIEWED=range(8)


def request_args(original,basis,edits,history):
    return [len(edits),*fp(original),*fp(basis),*fp(history or b""),*(x for e in edits for x in e)]


def inspect(exe,d,native,old,basis,edits,hist,current,new_edits,new_hist,ids,expected,alias=0):
    before=snapshot(d)
    args=[d,*request_args(old,basis,edits,hist),*request_args(current,basis,new_edits,new_hist),*ids,alias]
    raw=run(exe,"native" if native else "model",*args)
    need(len(raw)==6,f"unexpected successor output {raw[:5]}")
    values=[int(x) for x in raw[:5]]; received=bytes.fromhex(raw[5])
    need(values[0]==expected,f"{d.name}: got {values}, expected {expected}")
    need(len(received)==584,"prospective wire size")
    if expected!=REVIEWED: need(values[4]==0 and received==bytes(584),"refused successor exposed prospective result")
    need(snapshot(d)==before,"read-only handover changed identity or bytes")
    return values,received


def setup_case(reopen,d,old,basis,current,hist,edits,next_stage,next_hist,native,triple=COMPLETE,real_record=False):
    ids=prepare(reopen,d,old,basis,current,hist,edits,native,triple,real_record=real_record)
    (d/ACTIVE).rename(d/ARCHIVE)
    (d/NEXT[2]).write_bytes(next_stage)
    if next_hist is not None: (d/NEXT[5]).write_bytes(next_hist)
    return ids


def public(exe,reopen,work):
    c=collections.Counter()
    need(run(exe,"names")==["54"],"namespace rule matrix")
    c["namespace_rules"]=54
    native=os.name=="nt"
    old,basis,current,stage=b"synthetic original",b"synthetic basis",b"synthetic current",b"synthetic next"
    for pr in (False,True):
        for nr in (False,True):
            hist=current if pr else None; n_hist=stage if nr else None
            edits=() if pr else EDITS; n_edits=() if nr else EDITS
            for label in ("normal","old-active","new-backup","new-active","missing-stage"):
                d=work/f"public-{pr}-{nr}-{label}"
                ids=setup_case(reopen,d,old,basis,current,hist,edits,stage,n_hist,native)
                if label=="old-active": (d/ACTIVE).write_bytes(b"foreign")
                if label=="new-backup": (d/NEXT[1]).write_bytes(b"foreign")
                if label=="new-active": (d/NEXT[4]).write_bytes(b"foreign")
                if label=="missing-stage": (d/NEXT[2]).unlink()
                inspect(exe,d,native,old,basis,edits,hist,current,n_edits,n_hist,ids,
                        PREDECESSOR if label=="normal" else BINDING)
                c["public_refusals"]+=1
                if not native and label=="normal":
                    inspect(exe,d,True,old,basis,edits,hist,current,n_edits,n_hist,ids,UNSUPPORTED)
                    c["native_unsupported"]+=1
    return c


def retained(exe,reopen,work,evidence):
    c=collections.Counter(); native=os.name=="nt"
    for profile,pr,old,basis,current,hist,edits in reference_cases(work,evidence):
        base=oracle.read_basis(work/f"confirm-{profile}.tsv",profile)
        phase,rows=oracle.decode_bytes(current,base,profile)
        changes=(request(rows,ENERGY,0 if rows[ENERGY][1] else MAX),
                 request(rows,SHIELDS,0 if rows[SHIELDS][1] else MAX))
        target=dict(rows)
        for k,typ,old_value,new in changes: target[k]=(typ,int(new))
        delta=canon(independent_diff(base[0],target))
        candidate=archive(canon(manifest(profile,basis,delta,phase)),delta)
        for nr in (False,True):
            # For Restore use an independently supplied copy, not the
            # old backup object even when the bytes are the same.
            n_hist=old if nr else None; n_stage=old if nr else candidate
            n_edits=() if nr else changes
            label=f"private-{profile}-{pr}-{nr}"
            def new(case,triple=COMPLETE):
                d=work/f"{label}-{case}"
                ids=setup_case(reopen,d,old,basis,current,hist,edits,n_stage,n_hist,native,triple,
                               real_record=native)
                return d,ids
            d,ids=new("positive")
            v,received=inspect(exe,d,native,old,basis,edits,hist,current,n_edits,n_hist,ids,REVIEWED)
            need(v[1:4]==[4,OBSERVED,9] and v[4]>0,"missing independent handover evidence")
            expected=wire(d,current,basis,n_stage,n_edits,n_hist,native,NEXT,(3,7,4,8))
            need(received==expected,"prospective receipt differs from independent wire oracle")
            need(not (d/NEXT[4]).exists() and not (d/NEXT[1]).exists(),"prospective wire was persisted")
            c["private_exact_successors"]+=1
            c["private_save_to_restore" if not pr and nr else "private_restore_to_save" if pr and not nr else
              "private_restore_to_restore" if pr else "private_save_to_save"]+=1
            cases=("old-active","new-backup","new-active","missing-stage","missing-archive",
                   "changed-old-backup","changed-archive","same-bytes-new-slot","stale-next-request",
                   "corrupt-next-stage","prior-gap","stage-alias")+(("changed-old-history",) if pr else ())+(("restore-alias","changed-next-history") if nr else ())
            for variant in cases:
                d,ids=new(variant,GAP if variant=="prior-gap" else COMPLETE)
                expected_status=BINDING; alias=0; next_original=current
                if variant=="old-active": (d/ACTIVE).write_bytes(b"foreign")
                elif variant=="new-backup": (d/NEXT[1]).write_bytes(b"foreign")
                elif variant=="new-active": (d/NEXT[4]).write_bytes(b"foreign")
                elif variant=="missing-stage": (d/NEXT[2]).unlink()
                elif variant=="missing-archive":
                    (d/ARCHIVE).unlink(); expected_status=PREDECESSOR
                elif variant=="changed-old-backup":
                    (d/NAMES[1]).write_bytes(b"changed"); expected_status=PREDECESSOR
                elif variant=="changed-archive":
                    (d/ARCHIVE).write_bytes(b"corrupt"); expected_status=PREDECESSOR
                elif variant=="same-bytes-new-slot":
                    replace(d,NAMES[0]); ids=(9,*ids[1:]); expected_status=PREDECESSOR
                elif variant=="stale-next-request":
                    next_original=old; expected_status=NEXT_HELD
                elif variant=="corrupt-next-stage":
                    (d/NEXT[2]).write_bytes(b"corrupt"); expected_status=NEXT_HELD
                elif variant=="prior-gap": expected_status=STATE
                elif variant=="changed-old-history":
                    (d/NAMES[5]).write_bytes(b"changed"); expected_status=PREDECESSOR
                elif variant=="changed-next-history":
                    (d/NEXT[5]).write_bytes(b"changed"); expected_status=NEXT_HELD
                elif variant=="stage-alias":
                    (d/NEXT[2]).unlink(); os.link(d/NAMES[1],d/NEXT[2]); alias=1
                elif variant=="restore-alias":
                    (d/NEXT[5]).unlink(); os.link(d/NEXT[2],d/NEXT[5]); alias=2
                inspect(exe,d,native,old,basis,edits,hist,next_original,n_edits,n_hist,ids,expected_status,alias)
                c["private_refusals"]+=1
    return c


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc",default="cl" if os.name=="nt" else "gcc")
    parser.add_argument("--sanitize",action="store_true")
    parser.add_argument("--evidence",type=Path)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        work=Path(tmp).resolve()
        exe=build(work,args.cc,args.sanitize,successor=True)
        reopen=build(work,args.cc,args.sanitize) if os.name=="nt" and args.evidence else exe
        counts=public(exe,reopen,work)
        if args.evidence: counts.update(retained(exe,reopen,work,args.evidence))
        print(dict(counts))


if __name__=="__main__":
    main()
