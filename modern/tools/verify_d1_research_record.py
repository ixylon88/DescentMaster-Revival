#!/usr/bin/env python3
"""Independent D1RX binding oracle; native Windows writer and optional private review."""
import argparse
import collections
import io
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile
import zlib

from verify_d1_research_files import SRC, ROOT, need
from verify_d1_research_receipt import u32, leaf, seal
from verify_d1_research_review import run, fp
from verify_d1_research_envelope import archive, canon, manifest, EVIDENCE_SHA, sha
from verify_d1_research_edit import ENERGY, SHIELDS, MAX, request
from verify_d1_research_encode import independent_diff
import read_d1_research_save as oracle


def build(work, cc, sanitize):
    exe=work/("record.exe" if os.name=="nt" else "record")
    src=[p for p in SRC if not p.endswith("research_files_probe.c")]
    src+=["modern/core/dms_research_review.c", "modern/tests/research_record_probe.c"]
    src+=["modern/platform/dms_"+x+".c" for x in
          ("activation_receipt","activation_sequence","research_receipt","research_receipt_bind",
           "research_receipt_files")]
    if os.name=="nt":
        need(not sanitize,"Windows sanitizer lane unsupported")
        src+=["modern/platform/dms_"+x+".c" for x in
              ("directory_chain_win32","directory_prefixes","fingerprint_win32","research_record_win32")]
        cmd=[cc,"/nologo","/W4","/WX","/TC","/MT","/D_CRT_SECURE_NO_WARNINGS",
             *[str(ROOT/p) for p in src],f"/Fe:{exe}","/link","bcrypt.lib"]
    else:
        cmd=[cc,"-std=c89","-pedantic-errors","-Wall","-Wextra","-Werror","-O0"]
        if sanitize: cmd+=["-fsanitize=address,undefined","-fno-sanitize-recover=all",
                           "-fno-omit-frame-pointer","-fno-pie","-no-pie"]
        cmd += [*[str(ROOT/p) for p in src],"-o",str(exe)]
    subprocess.run(cmd,cwd=work,check=True)
    return exe


def model_wire(restore=False,one=False):
    def obj(index,size,hexchar):
        return u32(9,0,index,0,size)+bytes.fromhex(hexchar*64)
    pair=seal(b"DMSR"+bytes((1,2 if restore else 1,0,0))+
              leaf("slot.zip")+leaf("slot.bak")+leaf("next.tmp")+u32(9,0,1)+
              obj(2,11,"a")+obj(3,13,"c"))
    basis=leaf("basis.tsv")+obj(4,12,"b")
    hist=leaf("history.zip")+obj(5,13,"c") if restore else bytes(116)
    intent=u32(0,0,0,0,0) if restore else u32(1 if one else 3,0x80000000,6553600,
                                              0 if one else 0x7fffffff,0)
    return seal(b"D1RX\x01\0\0\0"+pair+basis+hist+intent)


def record(exe,d,original,basis,edits,history=None):
    return run(exe,"record",d,int(history is not None),len(edits),
               *fp(original),*fp(basis),*fp(history or b""),*(x for e in edits for x in e))


def setup(d,original,basis,stage,history=None):
    d.mkdir(mode=0o700)
    for name,data in (("slot.zip",original),("basis.tsv",basis),("next.tmp",stage),("history.zip",history)):
        if data is not None: (d/name).write_bytes(data)


def contents(d):
    return {p.name:p.read_bytes() for p in d.iterdir() if p.is_file()}


def verify_wire(raw,original,basis,stage,edits,history=None):
    need(len(raw)==584 and raw[:8]==b"D1RX\x01\0\0\0","receipt header")
    need(raw[8:16]==b"DMSR"+bytes((1,2 if history is not None else 1,0,0)),"pair header")
    need(raw[324:328]==u32(zlib.crc32(raw[8:324])) and
         raw[580:]==u32(zlib.crc32(raw[:580])),"two CRCs")
    ids=[struct.unpack_from("<III",raw,208)]
    for name,offset in (("slot.zip",16),("slot.bak",80),("next.tmp",144),("basis.tsv",328)):
        need(raw[offset:offset+64]==leaf(name),"leaf")
    for offset,data in ((220,original),(272,stage),(392,basis),(508,history)):
        if data is None: need(raw[offset:offset+52]==bytes(52),"empty restore"); continue
        ids.append(struct.unpack_from("<III",raw,offset))
        need(raw[offset+12:offset+20]==u32(0,len(data)) and
             raw[offset+20:offset+52]==bytes.fromhex(sha(data)),"independent content fingerprint")
    need(all(i[0]==ids[0][0] and (i[1] or i[2]) for i in ids) and len(ids)==len(set(ids)),
         "native identities distinct and on same volume")
    need(raw[444:508]==(leaf("history.zip") if history is not None else bytes(64)),"restore name")
    words=[0]*5
    for key,typ,old,new in edits:
        i=0 if key==ENERGY else 1
        need(typ=="i32","type")
        words[0]|=1<<i
        words[1+2*i]=int(old)&0xffffffff
        words[2+2*i]=int(new)
    need(raw[560:580]==u32(*words),"independent intent")


def public(exe,work):
    c=collections.Counter()
    for test in ("save","reverse","one","restore"):
        need(run(exe,"model",test)==[model_wire(test=="restore",test=="one").hex()],test)
        c["model_positive"]+=1
    for test in ("duplicate","key","type","too-large","negative-new","negative-overflow",
                 "positive-overflow","leading-zero","negative-zero","noop","stale","stale-basis",
                 "hex","extent","high","zero","alias-id","alias-dir","volume","stage-nochange",
                 "receipt-alias","backup-alias","device","traversal","suffix","backup-suffix",
                 "restore-stale","restore-wrong","restore-alias","restore-intent","restore-name",
                 "restore-missing","empty-intent","not-reviewed","save-history"):
        need(run(exe,"model",test)==["REFUSED"],test)
        c["model_refusal"]+=1
    original,basis,stage=b"synthetic original",b"synthetic basis",b"synthetic stage"
    edits=((ENERGY,"i32","-2147483648","6553600"),(SHIELDS,"i32","2147483647","0"))
    for restore in (False,True):
        history=stage if restore else None
        e=() if restore else edits
        d=work/f"public-{restore}"; setup(d,original,basis,stage,history)
        before=contents(d)
        want=["3","3","0","0","0","0"] if os.name=="nt" else ["1","0","0","0","0","0"]
        need(record(exe,d,original,basis,e,history)==want,"invalid native candidate refused")
        need(contents(d)==before,"refusal modified files")
        c["native_semantic_refusal" if os.name=="nt" else "unsupported"]+=1
        if os.name!="nt": continue
        need(run(exe,"writer",d,int(restore))==["8","0","1","1","1","1"],"native synthetic writer")
        raw=(d/"record.d1rx").read_bytes()
        verify_wire(raw,original,basis,stage,e,history)
        need(contents(d)==dict(before,**{"record.d1rx":raw}),"writer modified payload")
        c["native_writer"]+=1
        need(run(exe,"writer",d,int(restore))[2:]==["0","0","0","0"],"receipt collision")
        need((d/"record.d1rx").read_bytes()==raw,"receipt overwritten")
        c["native_collision"]+=1
    if os.name=="nt":
        for label in ("backup","receipt-directory","hardlink","missing"):
            d=work/label; setup(d,original,basis,stage)
            if label=="backup": (d/"slot.bak").write_bytes(b"occupied")
            elif label=="receipt-directory": (d/"record.d1rx").mkdir()
            elif label=="hardlink": (d/"next.tmp").unlink(); os.link(d/"slot.zip",d/"next.tmp")
            else: (d/"next.tmp").unlink()
            before=contents(d)
            need(run(exe,"writer",d,0)[2:]==["0","0","0","0"],label)
            need(contents(d)==before,"collision modified payload")
            c["native_collision"]+=1
    return c


def retained(exe,work,evidence):
    need(os.name=="nt","registered record test requires actual Win32 identities")
    raw=evidence.read_bytes()
    need(sha(raw)==EVIDENCE_SHA,"wrong retained exchange")
    c=collections.Counter()
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        for profile in "AP":
            basis=z.read(f"neutral/{profile}/basis.tsv")
            anchors=oracle.fields.itinerary(profile)[0]
            base_path=work/f"basis-{profile}.tsv"; base_path.write_bytes(basis)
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
                    d=work/f"private-{profile}-{index}-{restore}"
                    setup(d,original,basis,stage,hist)
                    before=contents(d)
                    need(record(exe,d,original,basis,e,hist)==["8","9","1","1","1","1"],"native reference record")
                    receipt=(d/"record.d1rx").read_bytes()
                    verify_wire(receipt,original,basis,stage,e,hist)
                    need(contents(d)==dict(before,**{"record.d1rx":receipt}),"native reference changed payload")
                    c["private_restore" if restore else "private_save"]+=1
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
