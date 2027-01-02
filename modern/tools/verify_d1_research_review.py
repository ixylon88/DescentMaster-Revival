#!/usr/bin/env python3
"""Fresh held-stream review: artificial public cases and optional authorized reference."""
import argparse
import collections
import hashlib
import io
import json
import os
from pathlib import Path
import subprocess
import tempfile
import zipfile

from verify_d1_research_files import SRC, ROOT, need
from verify_d1_research_envelope import archive, canon, manifest, EVIDENCE_SHA, sha
from verify_d1_research_edit import ENERGY, SHIELDS, MAX, request
from verify_d1_research_encode import independent_diff
import read_d1_research_save as oracle

REVIEW = 9
ORIGINAL = 3
BINDING = 1
FINGERPRINT = 2
INTENT = 4
STAGE = 5
RESTORE = 6
MISMATCH = 7


def build(work, cc, sanitize):
    exe=work/("review.exe" if os.name=="nt" else "review")
    src=[p for p in SRC if not p.endswith("research_files_probe.c")]
    src+=["modern/core/dms_research_review.c","modern/platform/dms_research_review_files.c",
          "modern/tests/research_review_probe.c"]
    if os.name=="nt":
        need(not sanitize,"Windows sanitizer lane unsupported")
        src+=["modern/platform/dms_directory_chain_win32.c","modern/platform/dms_directory_prefixes.c"]
        cmd=[cc,"/nologo","/W4","/WX","/TC","/MT","/D_CRT_SECURE_NO_WARNINGS",
             *[str(ROOT/p) for p in src],f"/Fe:{exe}"]
    else:
        cmd=[cc,"-std=c89","-pedantic-errors","-Wall","-Wextra","-Werror","-O0"]
        if sanitize: cmd+=["-fsanitize=address,undefined","-fno-sanitize-recover=all",
                           "-fno-omit-frame-pointer","-fno-pie","-no-pie"]
        cmd += [*[str(ROOT/p) for p in src],"-o",str(exe)]
    subprocess.run(cmd,cwd=work,check=True)
    return exe


def run(exe,*args):
    p=subprocess.run([exe,*map(str,args)],capture_output=True,timeout=60)
    need(p.returncode==0 and not p.stderr,f"probe failure: {p.returncode} {p.stderr!r}")
    return p.stdout.decode("ascii").split()


def fp(data):
    return [str(len(data)),hashlib.sha256(data).hexdigest()]


def review(exe,d,original,basis,stage,edits=(),restore=None,expected=None,names=None):
    names=names or ("input.zip","basis.tsv","new.tmp","history.zip" if restore is not None else "-")
    if expected is None: expected=(original,basis,restore if restore is not None else b"")
    expected_words=[word for data in expected for word in fp(data)]
    return run(exe,"review",d,*names,2 if restore is not None else 1,len(edits),
               *expected_words,*(x for edit in edits for x in edit))


def setup(d,original,basis,stage,restore=None):
    d.mkdir(mode=0o700)
    for name,data in (("input.zip",original),("basis.tsv",basis),("new.tmp",stage),("history.zip",restore)):
        if data is not None: (d/name).write_bytes(data)


def public(exe,work):
    c=collections.Counter()
    for n in (0,1,55,56,63,64,65,511,512,513,262143,262144,262145,524287,524288,524289):
        data=(bytes(range(256))*((n+255)//256))[:n]
        path=work/"hash.bin"; path.write_bytes(data)
        for basis in (0,1):
            actual=run(exe,"hash",path,basis)
            limit=262144 if basis else 524288
            need(actual==(["1",*fp(data)] if n<=limit else ["0"]),f"fingerprint {n}/{basis}")
            c["fingerprints"]+=1
    original=b"not a save"; basis=b"not a registered basis"; stage=b"synthetic stage"; hist=b"synthetic history"
    edit=((ENERGY,"i32","0","1"),)
    def trial(label,status,*,expected=None,names=None,mutate=None,restore=None,edits=edit):
        d=work/label;setup(d,original,basis,stage,restore)
        if mutate: mutate(d)
        before={p.name:(p.read_bytes() if p.is_file() and not p.is_symlink() else None) for p in d.iterdir()}
        actual=review(exe,d,original,basis,stage,edits,restore,expected,names)
        need(int(actual[0])==status,f"{label}: {actual}")
        after={p.name:(p.read_bytes() if p.is_file() and not p.is_symlink() else None) for p in d.iterdir()}
        need(before==after,f"{label}: files changed")
        c["refusals"]+=1
    trial("bad-original",ORIGINAL)
    trial("restore-bad-original",ORIGINAL,restore=hist,edits=())
    trial("stale-source",FINGERPRINT,expected=(b"earlier",basis,b""))
    trial("stale-basis",FINGERPRINT,expected=(original,b"earlier",b""))
    trial("stale-restore",FINGERPRINT,restore=hist,edits=(),expected=(original,basis,b"other"))
    trial("missing-stage",BINDING,mutate=lambda d:(d/"new.tmp").unlink())
    trial("missing-history",BINDING,restore=hist,edits=(),mutate=lambda d:(d/"history.zip").unlink())
    trial("alias",BINDING,names=("input.zip","basis.tsv","new.tmp","INPUT.ZIP"),restore=hist,edits=())
    trial("casefold",BINDING,names=("input.zip","INPUT.ZIP","new.tmp","-"))
    trial("not-tmp",BINDING,names=("input.zip","basis.tsv","input.sav","-"))
    trial("traversal",BINDING,names=("input.zip","basis.tsv","../new.tmp","-"))
    trial("device",BINDING,names=("input.zip","basis.tsv","COM0.tmp","-"))
    trial("hardlink-stage",BINDING,mutate=lambda d:((d/"new.tmp").unlink(),os.link(d/"input.zip",d/"new.tmp")))
    trial("hardlink-restore",BINDING,restore=hist,edits=(),
          mutate=lambda d:((d/"history.zip").unlink(),os.link(d/"new.tmp",d/"history.zip")))
    if os.name!="nt":
        trial("symlink-stage",BINDING,mutate=lambda d:((d/"new.tmp").unlink(),(d/"new.tmp").symlink_to("input.zip")))
        trial("nonprivate",BINDING,mutate=lambda d:d.chmod(0o755))
    d=work/"binding-check";setup(d,original,basis,stage,hist)
    need(run(exe,"bindings",d,"input.zip","basis.tsv","new.tmp","history.zip")==
         (["1","1","1"] if os.name=="nt" else ["1","1","0"]),"held binding guard")
    c["binding_guard"]+=1
    return c


def retained(exe,work,evidence):
    # Existing public reference reader/authority; no fixture exports or
    # embedded input bytes, digests or profile-specific expected counts here.
    raw=evidence.read_bytes()
    need(sha(raw)==EVIDENCE_SHA,"wrong retained exchange")
    c=collections.Counter()
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        for profile in "AP":
            basis=z.read(f"neutral/{profile}/basis.tsv")
            d=work/f"reference-{profile}"
            anchors=oracle.fields.itinerary(profile)[0]
            original=z.read(f"neutral/{profile}/archives/{anchors[0]}.d1research.zip")
            setup(d,original,basis,original,original)
            base=oracle.read_basis(d/"basis.tsv",profile)
            for index,anchor in enumerate(anchors):
                original=z.read(f"neutral/{profile}/archives/{anchor}.d1research.zip")
                history=z.read(f"neutral/{profile}/archives/{anchors[(index+1)%len(anchors)]}.d1research.zip")
                phase,rows=oracle.decode_bytes(original,base,profile)
                hp,hr=oracle.decode_bytes(history,base,profile)
                edits=(request(rows,ENERGY,0 if rows[ENERGY][1] else MAX),
                       request(rows,SHIELDS,0 if rows[SHIELDS][1] else MAX))
                target=dict(rows)
                for k,typ,old,new in edits: target[k]=(typ,int(new))
                def encode(values):
                    delta=canon(independent_diff(base[0],values))
                    return archive(canon(manifest(profile,basis,delta,phase)),delta)
                candidate=encode(target)
                def check(stage,expected_status,*,restore=None,edits=edits,expected=None,matched=None,actual_original=None):
                    source=original if actual_original is None else actual_original
                    for name,data in (("input.zip",source),("new.tmp",stage),("history.zip",restore)):
                        if data is not None: (d/name).write_bytes(data)
                    a=review(exe,d,source,basis,stage,edits,restore,expected)
                    need(int(a[0])==expected_status,f"{profile}/{anchor}: {a} expected {expected_status}")
                    if expected_status==REVIEW:
                        want=[str(REVIEW),"1",str(4 if restore is not None else 3),str(matched),
                              *fp(source),*fp(basis),*fp(stage)]
                        if restore is not None: want+=fp(restore)
                        need(a==want,"independent full stream fingerprints/rows")
                    need((d/"input.zip").read_bytes()==source and (d/"basis.tsv").read_bytes()==basis and
                         (d/"new.tmp").read_bytes()==stage and
                         (restore is None or (d/"history.zip").read_bytes()==restore),"review modified file")
                check(candidate,REVIEW,matched=len(target)); c["save"]+=1
                check(history,REVIEW,restore=history,edits=(),matched=len(hr)); c["restore"]+=1
                if index in (0,len(anchors)-1):
                    stale=list(edits[0]); stale[2]=str(int(stale[2])+1)
                    check(candidate,INTENT,edits=(tuple(stale),)); c["intent_refusal"]+=1
                    check(candidate,MISMATCH,edits=(edits[0],)); c["unrequested_change"]+=1
                    check(original,MISMATCH); c["unmodified_stage"]+=1
                    check(candidate+b"X",STAGE); c["invalid_stage"]+=1
                    check(candidate,MISMATCH,restore=history,edits=()); c["restore_wrong_copy"]+=1
                    check(history,RESTORE,restore=history+b"X",edits=()); c["invalid_restore"]+=1
                    check(candidate,FINGERPRINT,expected=(history,basis,b"")); c["stale_original"]+=1
                    check(candidate,ORIGINAL,actual_original=original+b"X"); c["invalid_original"]+=1
                    # A second valid anchor is not the same Save operation.
                    need(hp!=phase,"distinct test anchor")
                    check(history,MISMATCH); c["different_anchor"]+=1
    need(evidence.read_bytes()==raw,"reference input changed")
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
        print(json.dumps({"sanitizers":args.sanitize,"counts":dict(counts)},indent=2))


if __name__=="__main__":
    main()
