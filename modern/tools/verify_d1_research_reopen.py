#!/usr/bin/env python3
"""Closed D1RX recovery examination: portable oracle, native scope, optional private reference."""
import argparse
import collections
import io
import itertools
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile

from verify_d1_research_files import SRC, ROOT, need
from verify_d1_research_receipt import u32, leaf, seal, state
from verify_d1_research_review import run, fp
from verify_d1_research_record import setup, contents
from verify_d1_research_envelope import archive, canon, manifest, EVIDENCE_SHA, sha
from verify_d1_research_edit import ENERGY, SHIELDS, MAX, request
from verify_d1_research_encode import independent_diff
import read_d1_research_save as oracle

NAMES=("slot.zip","slot.bak","next.tmp","basis.tsv","record.d1rx","history.zip")
# Synthetic IDs are intentionally assigned by the independent fixture, not
# substituted for real native evidence.
IDS=(2,0,3,4,6,5)
EDITS=((ENERGY,"i32","-2147483648","6553600"),(SHIELDS,"i32","2147483647","0"))
BEFORE=(1,0,2); GAP=(0,1,2); COMPLETE=(2,1,0); FOREIGN=(3,1,2)
INCONSISTENT=(2,0,1)
ARGUMENT,UNSUPPORTED,BINDING,RECEIPT,AUTHORITY,ROUTE,SEMANTICS,CHANGED,OBSERVED=range(9)


def build(work,cc,sanitize,checkpoints=False,successor=False):
    name="successor" if successor else "reopen"
    exe=work/(name+".exe" if os.name=="nt" else name)
    src=[p for p in SRC if not p.endswith("research_files_probe.c")]
    src+=["modern/core/dms_research_review.c",f"modern/tests/research_{name}_probe.c"]
    src+=["modern/platform/dms_"+x+".c" for x in
          ("activation_receipt","activation_sequence","research_receipt","research_receipt_bind",
           "research_receipt_files","research_reopen","research_confirm","research_forward","research_archive","research_successor","research_generation")]
    if os.name=="nt":
        need(not sanitize,"Windows sanitizer lane unsupported")
        src+=["modern/platform/dms_"+x+".c" for x in
              ("directory_chain_win32","directory_prefixes","fingerprint_win32","research_record_win32","rename_win32")]
        cmd=[cc,"/nologo","/W4","/WX","/TC","/MT","/D_CRT_SECURE_NO_WARNINGS",
             *[str(ROOT/p) for p in src],f"/Fe:{exe}","/link","bcrypt.lib"]
    else:
        cmd=[cc,"-std=c89","-pedantic-errors","-Wall","-Wextra","-Werror","-O0"]
        if sanitize: cmd+=["-fsanitize=address,undefined","-fno-sanitize-recover=all",
                           "-fno-omit-frame-pointer","-fno-pie","-no-pie"]
        cmd += [*[str(ROOT/p) for p in src],"-o",str(exe)]
    if checkpoints:
        cmd.insert(1,"/DDMS_RESEARCH_TEST_CHECKPOINTS" if os.name=="nt" else "-DDMS_RESEARCH_TEST_CHECKPOINTS")
    subprocess.run(cmd,cwd=work,check=True)
    return exe


def real_id(path):
    # Independent Win32 metadata oracle for synthetic native tests, only
    # called on Windows. Do not retain native handles across operations.
    import ctypes as c
    from ctypes import wintypes as w
    class Info(c.Structure):
        _fields_=[("attributes",w.DWORD),("created",w.FILETIME),("access",w.FILETIME),
                  ("written",w.FILETIME),("volume",w.DWORD),("size_high",w.DWORD),
                  ("size_low",w.DWORD),("links",w.DWORD),("high",w.DWORD),("low",w.DWORD)]
    k=c.WinDLL("kernel32",use_last_error=True)
    k.CreateFileW.argtypes=[w.LPCWSTR,w.DWORD,w.DWORD,w.LPVOID,w.DWORD,w.DWORD,w.HANDLE]
    k.CreateFileW.restype=w.HANDLE
    k.GetFileInformationByHandle.argtypes=[w.HANDLE,c.POINTER(Info)]
    k.GetFileInformationByHandle.restype=w.BOOL
    k.CloseHandle.argtypes=[w.HANDLE]; k.CloseHandle.restype=w.BOOL
    h=k.CreateFileW(str(path),0x80,7,None,3,0x02200000,None)
    need(h!=c.c_void_p(-1).value and h is not None,"native oracle open")
    i=Info()
    try: need(k.GetFileInformationByHandle(h,c.byref(i)),"native oracle metadata")
    finally: need(k.CloseHandle(h),"native oracle close")
    return (i.volume,i.high,i.low)


def wire(d,original,basis,stage,edits,history=None,native=False,names=NAMES,ids=(2,3,4,5)):
    def ident(name,index): return real_id(d/name) if native else (9,0,index)
    directory=real_id(d) if native else (9,0,1)
    def obj(name,index,data):
        return u32(*ident(name,index),0,len(data))+bytes.fromhex(sha(data))
    pair=seal(b"DMSR"+bytes((1,2 if history is not None else 1,0,0))+
              leaf(names[0])+leaf(names[1])+leaf(names[2])+u32(*directory)+
              obj(names[0],ids[0],original)+obj(names[2],ids[1],stage))
    basis_wire=leaf(names[3])+obj(names[3],ids[2],basis)
    hist=leaf(names[5])+obj(names[5],ids[3],history) if history is not None else bytes(116)
    words=[0]*5
    for key,typ,old,new in edits:
        i=0 if key==ENERGY else 1
        need(typ=="i32","test type")
        words[0]|=1<<i
        words[2*i+1]=int(old)&0xffffffff
        words[2*i+2]=int(new)
    return seal(b"D1RX\x01\0\0\0"+pair+basis_wire+hist+u32(*words))


def call(exe,d,mode,original,basis,edits,history=None,ids=IDS):
    return [int(x) for x in run(exe,mode,d,int(history is not None),len(edits),*ids,
            *fp(original),*fp(basis),*fp(history or b""),*(x for e in edits for x in e))]


def layout(d,triple,foreign=b"foreign"):
    # Fixture construction only; production recovery never moves anything.
    (d/NAMES[0]).rename(d/"fixture-old")
    (d/NAMES[2]).rename(d/"fixture-stage")
    mapped=[]
    for i,role in enumerate(triple):
        mapped.append({0:0,1:2,2:3,3:7}[role])
        if role==1: (d/"fixture-old").rename(d/NAMES[i])
        elif role==2: (d/"fixture-stage").rename(d/NAMES[i])
        elif role==3: (d/NAMES[i]).write_bytes(foreign)
    for name in ("fixture-old","fixture-stage"):
        if (d/name).exists(): (d/name).unlink()
    return tuple(mapped)+(4,6,5 if (d/NAMES[5]).exists() else 0)


def checked(exe,d,mode,original,basis,edits,history,ids,*,status,obs=None,review=None,expected_state=0):
    before=contents(d)
    value=call(exe,d,mode,original,basis,edits,history,ids)
    need(value[0]==status and value[1]==expected_state,f"{d.name}: {value} expected {status}/{expected_state}")
    if obs is not None: need(value[3:6]==list(obs),f"{d.name}: observations {value}")
    if review is not None: need(value[2]==review,f"{d.name}: review {value}")
    if status==OBSERVED: need(value[8]>0,"missing matched rows")
    else: need(value[8]==0,"refusal published rows")
    need(contents(d)==before,f"{d.name}: observation modified files")
    return value


def public(exe,work):
    c=collections.Counter()
    rows=run(exe,"route")
    expected=[]
    for triple in itertools.product(range(5),repeat=3):
        ok=triple.count(1)==triple.count(2)==1 and 4 not in triple
        expected.extend(map(str,(int(ok),triple.index(1) if ok else -1,triple.index(2) if ok else -1,
                                 state(*triple) if ok else 0)))
        c["route_matrix"]+=1
    need(rows==expected,"independent exhaustive role selection")
    original,basis,stage=b"synthetic original",b"synthetic basis",b"synthetic stage"
    for mode in ("streams","native"):
        is_native=mode=="native" and os.name=="nt"
        for restore in (False,True):
            history=stage if restore else None
            edits=() if restore else EDITS
            def prepare(label,triple=BEFORE,foreign=b"foreign"):
                d=work/f"{mode}-{restore}-{label}"
                setup(d,original,basis,stage,history)
                (d/NAMES[4]).write_bytes(wire(d,original,basis,stage,edits,history,is_native))
                return d,layout(d,triple,foreign)
            if mode=="native" and os.name!="nt":
                d,ids=prepare("unsupported")
                checked(exe,d,mode,original,basis,edits,history,ids,status=UNSUPPORTED)
                c["unsupported"]+=1
                continue
            prefix="native" if is_native else "portable"
            for triple in (BEFORE,GAP,COMPLETE,FOREIGN,INCONSISTENT):
                d,ids=prepare("layout-"+"".join(map(str,triple)),triple,b"")
                checked(exe,d,mode,original,basis,edits,history,ids,status=SEMANTICS,obs=triple,review=3)
                c[prefix+"_semantic_refusal"]+=1
            def trial(label,status,mutation,obs=None,expected=original):
                d,ids=prepare(label)
                ids=mutation(d,ids)
                checked(exe,d,mode,expected,basis,edits,history,ids,status=status,obs=obs)
                c[prefix+"_refusal"]+=1
            def alter(d,ids,name,data):
                (d/name).write_bytes(data); return ids
            def truncate(d,ids):
                (d/NAMES[4]).write_bytes((d/NAMES[4]).read_bytes()[:-1]); return ids
            def extend(d,ids):
                (d/NAMES[4]).write_bytes((d/NAMES[4]).read_bytes()+b"X"); return ids
            def change_names(d,ids):
                w=bytearray((d/NAMES[4]).read_bytes())
                w[16:80]=leaf("other.zip")
                w[324:328]=seal(bytes(w[8:324]))[-4:]
                (d/NAMES[4]).write_bytes(seal(bytes(w[:580]))); return ids
            def remove(d,ids,i):
                (d/NAMES[i]).unlink()
                return tuple(0 if k==i else x for k,x in enumerate(ids))
            trial("truncated-receipt",RECEIPT,truncate)
            trial("trailing-receipt",RECEIPT,extend)
            trial("crc",RECEIPT,lambda d,ids:alter(d,ids,NAMES[4],b"X"*584))
            trial("resealed-leaf",AUTHORITY,change_names)
            trial("changed-original",ROUTE,lambda d,ids:alter(d,ids,NAMES[0],b"changed"),(4,0,2))
            trial("changed-stage",ROUTE,lambda d,ids:alter(d,ids,NAMES[2],b"changed"),(1,0,4))
            trial("changed-basis",AUTHORITY,lambda d,ids:alter(d,ids,NAMES[3],b"changed"))
            trial("missing-stage",ROUTE,lambda d,ids:remove(d,ids,2),(1,0,0))
            trial("missing-receipt",BINDING,lambda d,ids:remove(d,ids,4))
            trial("stale-expectation",SEMANTICS,lambda d,ids:ids,expected=b"earlier")
            if restore: trial("changed-history",AUTHORITY,lambda d,ids:alter(d,ids,NAMES[5],b"changed"))
            if not is_native:
                trial("synthetic-alias",BINDING,lambda d,ids:(2,0,2,*ids[3:]))
                trial("same-content-different-id",ROUTE,lambda d,ids:(7,*ids[1:]),(3,0,2))
            else:
                def hardlink(d,ids):
                    os.link(d/NAMES[0],d/NAMES[1])
                    return ids
                trial("hardlink",BINDING,hardlink)
                # Same bytes at a genuinely different native file ID:
                # keep the original file alive so the index cannot be reused.
                def replacement(d,ids):
                    (d/NAMES[0]).rename(d/"kept-original")
                    (d/NAMES[0]).write_bytes(original)
                    return ids
                trial("replacement",ROUTE,replacement,(3,0,2))
    return c


def retained(exe,work,evidence):
    raw=evidence.read_bytes(); need(sha(raw)==EVIDENCE_SHA,"wrong retained exchange")
    c=collections.Counter()
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        for profile in "AP":
            basis=z.read(f"neutral/{profile}/basis.tsv")
            anchors=oracle.fields.itinerary(profile)[0]
            base_path=work/f"ref-basis-{profile}.tsv"; base_path.write_bytes(basis)
            base=oracle.read_basis(base_path,profile)
            for index in (0,len(anchors)-1):
                original=z.read(f"neutral/{profile}/archives/{anchors[index]}.d1research.zip")
                history=z.read(f"neutral/{profile}/archives/{anchors[(index+1)%len(anchors)]}.d1research.zip")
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
                    for mode in ("streams","native") if os.name=="nt" else ("streams",):
                        for triple in (BEFORE,GAP,COMPLETE,FOREIGN,INCONSISTENT):
                            d=work/(f"retained-{profile}-{index}-{restore}-{mode}-"+"".join(map(str,triple)))
                            setup(d,original,basis,stage,hist)
                            expected_wire=wire(d,original,basis,stage,e,hist,mode=="native")
                            if mode=="native":
                                need(call(exe,d,"record",original,basis,e,hist)==[8,9,1,1,1,1],"native production record")
                                need((d/NAMES[4]).read_bytes()==expected_wire,"native independent receipt bytes")
                            else: (d/NAMES[4]).write_bytes(expected_wire)
                            ids=layout(d,triple)
                            v=checked(exe,d,mode,original,basis,e,hist,ids,status=OBSERVED,
                                      obs=triple,review=9,expected_state=state(*triple))
                            need(v[6:8]==[triple.index(1),triple.index(2)],"role mapping")
                            c["private_"+mode+"_restore" if restore else "private_"+mode+"_save"]+=1
                            if triple==BEFORE:
                                # Reseal contradictory but structurally valid Save intent.
                                # Restore instead supplies an independently stale history request.
                                if not restore:
                                    w=bytearray((d/NAMES[4]).read_bytes())
                                    old=struct.unpack_from("<I",w,564)[0]
                                    new=struct.unpack_from("<I",w,568)[0]
                                    replacement=1 if old!=1 and new!=1 else 2
                                    w[568:572]=u32(replacement)
                                    (d/NAMES[4]).write_bytes(seal(bytes(w[:580])))
                                    checked(exe,d,mode,original,basis,e,hist,ids,status=AUTHORITY,review=9)
                                else:
                                    checked(exe,d,mode,original,basis,e,b"stale",ids,status=SEMANTICS,review=2)
                                c["private_"+mode+"_authority_refusal"]+=1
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
