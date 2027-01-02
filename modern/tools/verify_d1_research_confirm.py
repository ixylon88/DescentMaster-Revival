#!/usr/bin/env python3
"""Separate closed confirmation: synthetic comparison, fresh private streams and native bindings."""
import argparse
import collections
import io
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import zipfile

from verify_d1_research_reopen import (
    build, wire, layout, NAMES, IDS, EDITS, BEFORE, GAP, COMPLETE, FOREIGN,
    INCONSISTENT, OBSERVED, SEMANTICS, state, setup, contents, call,
    fp, run, sha, EVIDENCE_SHA, oracle, ENERGY, SHIELDS, MAX, request,
    archive, canon, manifest, independent_diff, need,
)

ARGUMENT, UNSUPPORTED, OBSERVATION_HELD, STATE_HELD, DIFFERENT, MEMORY, OFFERED, CONFIRMED = range(8)


def exchange(exe,args,first,change,answer,expected):
    """The child closes its first observation before emitting the handshake.
    Mutations belong exclusively to the fixture driver, never production C."""
    with subprocess.Popen([exe,*map(str,args)],stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True) as p:
        try:
            actual=[int(x) for x in p.stdout.readline().split()]
            need(actual==first,f"first observation {actual}, expected {first}")
            change()
            out,err=p.communicate(answer,timeout=60)
            need(p.returncode==0 and not err,f"confirmation probe {p.returncode}: {err}")
            value=[int(x) for x in out.split()]
            need(value[:len(expected)]==expected,f"second observation {value}, expected {expected}")
        finally:
            if p.poll() is None: p.kill(); p.communicate()


def pair(exe,d,mode,original,basis,edits,history,ids,first,expected,
         mutation=lambda:None,second_ids=None,selected=None,variation=0):
    before=contents(d)
    after=[]
    def change():
        need(contents(d)==before,"offer modified data")
        mutation()
        after.append(contents(d))
    args=[mode,d,int(history is not None),len(edits),*ids,*fp(original),*fp(basis),
          *fp(history or b""),*(x for e in edits for x in e)]
    selected=first[1] if selected is None else selected
    answer=" ".join(map(str,(selected,variation,*(ids if second_ids is None else second_ids))))+"\n"
    exchange(exe,args,first,change,answer,expected)
    need(contents(d)==after[0],"confirmation modified data")


def replace(d,name):
    p=d/name
    p.rename(d/"retained-file")
    p.write_bytes((d/"retained-file").read_bytes())


def public(exe,work):
    c=collections.Counter()
    need(run(exe,"model")==["6","4683"],"synthetic full comparison matrix")
    c.update({"synthetic_equal":6,"synthetic_difference":4683})
    for restore in (False,True):
        d=work/f"public-{restore}"
        original,basis,stage=b"synthetic original",b"synthetic basis",b"synthetic stage"
        history=stage if restore else None
        e=() if restore else EDITS
        setup(d,original,basis,stage,history)
        (d/NAMES[4]).write_bytes(wire(d,original,basis,stage,e,history,os.name=="nt"))
        first=[OBSERVATION_HELD,0,SEMANTICS] if os.name=="nt" else [UNSUPPORTED,0,1]
        pair(exe,d,"native-pair",original,basis,e,history,IDS,first,[ARGUMENT,0,0])
        c["native_semantic_hold" if os.name=="nt" else "native_unsupported"]+=1
    if os.name=="nt":
        def unchanged(d): pass
        def timestamp(d):
            p=d/NAMES[4]; s=p.stat()
            os.utime(p,ns=(s.st_atime_ns,s.st_mtime_ns+10_000_000_000))
        def ancestor(d):
            old=d.with_name(d.name+"-held")
            d.rename(old)
            shutil.copytree(old,d)
        for label,mutation,expected in (
            ("same",unchanged,[1,1,1]),
            ("unrelated",lambda d:(d/"other.txt").write_bytes(b"other"),[1,1,1]),
            ("receipt-id",lambda d:replace(d,NAMES[4]),[1,0,1]),
            ("receipt-time",timestamp,[1,0,1]),
            ("presence",lambda d:(d/NAMES[1]).write_bytes(b"foreign"),[1,0,1]),
            ("absence",lambda d:(d/NAMES[2]).unlink(),[1,0,1]),
            ("ancestor",ancestor,[1,0,0]),
        ):
            d=work/f"binding-{label}"
            setup(d,b"original",b"basis",b"stage")
            (d/NAMES[4]).write_bytes(b"synthetic receipt")
            exchange(exe,["binding-pair",d],[1],lambda:mutation(d),"1\n",expected)
            c["native_binding_"+label]+=1
    return c


def retained(exe,work,evidence):
    raw=evidence.read_bytes(); need(sha(raw)==EVIDENCE_SHA,"wrong retained exchange")
    c=collections.Counter()
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        for profile in "AP":
            basis=z.read(f"neutral/{profile}/basis.tsv")
            anchors=oracle.fields.itinerary(profile)[0]
            base_path=work/f"confirm-{profile}.tsv"; base_path.write_bytes(basis)
            base=oracle.read_basis(base_path,profile)
            original=z.read(f"neutral/{profile}/archives/{anchors[0]}.d1research.zip")
            history=z.read(f"neutral/{profile}/archives/{anchors[1]}.d1research.zip")
            phase,rows=oracle.decode_bytes(original,base,profile)
            edits=(request(rows,ENERGY,0 if rows[ENERGY][1] else MAX),
                   request(rows,SHIELDS,0 if rows[SHIELDS][1] else MAX))
            target=dict(rows)
            for k,typ,old,new in edits: target[k]=(typ,int(new))
            delta=canon(independent_diff(base[0],target))
            candidate=archive(canon(manifest(profile,basis,delta,phase)),delta)
            for restore in (False,True):
                stage=history if restore else candidate
                hist=history if restore else None
                e=() if restore else edits
                for mode in ("model-pair","native-pair") if os.name=="nt" else ("model-pair",):
                    prefix=f"private_{mode}_{'restore' if restore else 'save'}"
                    def prepare(label,triple):
                        d=work/f"{profile}-{restore}-{mode}-{label}"
                        setup(d,original,basis,stage,hist)
                        w=wire(d,original,basis,stage,e,hist,mode=="native-pair")
                        if mode=="native-pair":
                            need(call(exe,d,"record",original,basis,e,hist)==[8,9,1,1,1,1],"native record")
                            need((d/NAMES[4]).read_bytes()==w,"native independent receipt")
                        else: (d/NAMES[4]).write_bytes(w)
                        return d,layout(d,triple)
                    for triple in (BEFORE,GAP,COMPLETE,FOREIGN,INCONSISTENT):
                        d,ids=prepare("".join(map(str,triple)),triple)
                        st=state(*triple)
                        ok=triple in (BEFORE,GAP,COMPLETE)
                        pair(exe,d,mode,original,basis,e,hist,ids,[OFFERED if ok else STATE_HELD,st,OBSERVED],
                             [CONFIRMED,st,OBSERVED] if ok else [ARGUMENT])
                        c[prefix+("_confirmed" if ok else "_state_held")]+=1
                    for label in ("receipt-id","layout","leaf","request","selection","bytes","unrelated") + (
                            ("cancel","null-report") if mode=="native-pair" else ()):
                        d,ids=prepare(label,BEFORE)
                        args={}
                        expected=[DIFFERENT,2,OBSERVED]
                        if label=="receipt-id":
                            args["mutation"]=lambda:replace(d,NAMES[4])
                            args["second_ids"]=(*ids[:4],8,ids[5])
                        elif label=="layout":
                            args["mutation"]=lambda:(d/NAMES[0]).rename(d/NAMES[1])
                            args["second_ids"]=(0,2,*ids[2:])
                            expected=[DIFFERENT,3,OBSERVED]
                        elif label=="leaf":
                            args.update(mutation=lambda:(d/NAMES[4]).rename(d/"other.d1rx"),variation=2)
                        elif label=="request":
                            args["variation"]=1; expected=[OBSERVATION_HELD]
                        elif label=="selection":
                            args["selected"]=3; expected=[STATE_HELD]
                        elif label=="bytes":
                            args["mutation"]=lambda:(d/NAMES[4]).write_bytes(b"broken")
                            expected=[OBSERVATION_HELD]
                        elif label=="unrelated":
                            args["mutation"]=lambda:(d/"other.txt").write_bytes(b"unrelated")
                            expected=[CONFIRMED,2,OBSERVED]
                        elif label=="cancel":
                            args["variation"]=3; expected=[ARGUMENT]
                        elif label=="null-report":
                            args["variation"]=4; expected=[ARGUMENT]
                        pair(exe,d,mode,original,basis,e,hist,ids,[OFFERED,2,OBSERVED],expected,**args)
                        c[prefix+"_"+label]+=1
    need(evidence.read_bytes()==raw,"retained input changed")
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
