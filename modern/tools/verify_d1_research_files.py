#!/usr/bin/env python3
"""Native research staging gate: public synthetic path tests; optional local A/P run."""
import argparse
import collections
import io
import json
import os
from pathlib import Path
import subprocess
import stat
import tempfile
import zipfile

from verify_d1_research_envelope import ROOT, EVIDENCE_SHA, archive, canon, manifest, need, sha
from verify_d1_research_public import CORE
from verify_d1_research_edit import ENERGY, SHIELDS, MAX, request
from verify_d1_research_encode import independent_diff
import read_d1_research_save as oracle

# Same established read-scope link dependencies as D1_READ_SCOPE.md.
DGSS = ("d1_structure", "d1_ai", "d1_object", "d1_pig", "d1_resources", "level",
        "d1_geometry", "d1_vertices", "d1_normal", "d1_side", "d1_point",
        "d1_position_policy", "d1_edit_integrity", "d1_validation", "d1_effect_timing",
        "mission", "d1_installation")
SRC = ([f"modern/core/dms_{name}.c" for name in DGSS] +
       [f"modern/core/dms_research_{name}.c" for name in CORE] +
       ["modern/platform/dms_read_scope.c", "modern/platform/dms_research_prepare.c",
        "modern/tests/research_files_probe.c"])
PAYLOAD = b"independent artificial stage\n"


def build(work, cc, sanitize):
    exe = work / ("files-probe.exe" if os.name == "nt" else "files-probe")
    if os.name == "nt":
        need(not sanitize, "this sanitizer lane is Linux-only")
        sources = SRC + ["modern/platform/dms_directory_chain_win32.c",
                         "modern/platform/dms_directory_prefixes.c"]
        cmd = [cc, "/nologo", "/W4", "/WX", "/TC", "/MT", "/D_CRT_SECURE_NO_WARNINGS",
               *[str(ROOT/p) for p in sources], f"/Fe:{exe}"]
    else:
        cmd = [cc, "-std=c89", "-pedantic-errors", "-Wall", "-Wextra", "-Werror", "-O0"]
        if sanitize:
            cmd += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                    "-fno-omit-frame-pointer", "-fno-pie", "-no-pie"]
        cmd += [*[str(ROOT/p) for p in SRC], "-o", str(exe)]
    subprocess.run(cmd, cwd=work, check=True)
    return exe


def run(exe, mode, directory, source="input.zip", basis="basis.tsv", stage="new.tmp", extra=()):
    p = subprocess.run([str(exe), mode, str(directory), source, basis, stage, *extra],
                       capture_output=True, timeout=30)
    need(p.returncode == 0 and not p.stderr, f"probe failed: {p}")
    return tuple(map(int,p.stdout.split()))


def public(exe, work):
    counts = collections.Counter()
    def setup(label):
        d=work/label
        d.mkdir(mode=0o700)
        a,b=d/"input.zip",d/"basis.tsv"
        a.write_bytes(b"not a save"); b.write_bytes(b"not a registered basis")
        return d,a,b
    def trial(label, expected, *, source="input.zip", basis="basis.tsv", stage="new.tmp",
              mode="create", before=None, after=None):
        d,a,b=setup(label)
        if before: before(d,a,b)
        original_a=a.read_bytes() if a.is_file() else None
        original_b=b.read_bytes() if b.is_file() else None
        result=run(exe,"files",d,source,basis,stage,(mode,))
        need((result[0],result[2],result[3])==expected, f"{label}: {result}")
        if expected[0]:
            need(result[1]==1 and result[4]==1 and (d/stage).read_bytes()==PAYLOAD,label)
            if os.name!="nt": need(stat.S_IMODE((d/stage).stat().st_mode)==0o600,"stage mode")
        if mode not in ("source-change","directory-move"):
            if original_a is not None: need(a.read_bytes()==original_a,label)
            if original_b is not None: need(b.read_bytes()==original_b,label)
        if after: after(d,a,b,result)
        counts["public_file_cases"]+=1
    trial("success",(1,1,1))
    trial("existing",(0,0,0),before=lambda d,a,b:(d/"new.tmp").write_bytes(b"keep"),
          after=lambda d,a,b,r:need((d/"new.tmp").read_bytes()==b"keep","clobber"))
    trial("same",(0,0,0),basis="input.zip")
    trial("casefold",(0,0,0),basis="INPUT.ZIP")
    trial("not-tmp",(0,0,0),stage="new.sav")
    trial("traversal",(0,0,0),stage="../escape.tmp")
    trial("absolute",(0,0,0),stage="/escape.tmp")
    trial("ads",(0,0,0),stage="input.zip:bad.tmp")
    trial("device",(0,0,0),stage="NUL.tmp")
    trial("trailing",(0,0,0),stage="new.tmp.")
    trial("missing",(0,0,0),before=lambda d,a,b:b.unlink())
    trial("dir-source",(0,0,0),before=lambda d,a,b:(a.unlink(),a.mkdir()))
    trial("hardlink-basis",(0,0,0),before=lambda d,a,b:(b.unlink(),os.link(a,b)))
    trial("hardlink-stage",(0,0,0),before=lambda d,a,b:os.link(a,d/"new.tmp"),
          after=lambda d,a,b,r:need((d/"new.tmp").read_bytes()==a.read_bytes(),"alias changed"))
    trial("hardlink-other",(0,0,0),
          before=lambda d,a,b:((d/"unrelated").write_bytes(b"keep other"),os.link(d/"unrelated",d/"new.tmp")),
          after=lambda d,a,b,r:need((d/"unrelated").read_bytes()==(d/"new.tmp").read_bytes()==b"keep other","foreign alias changed"))
    if os.name=="nt":
        trial("share-denial",(1,1,1),mode="sharing",
              after=lambda d,a,b,r:need(r[5]==1,"sharing not denied"))
    else:
        trial("symlink-source",(0,0,0),before=lambda d,a,b:(a.unlink(),a.symlink_to(b)))
        trial("symlink-other",(0,0,0),before=lambda d,a,b:((d/"unrelated").write_bytes(b"keep"),(d/"new.tmp").symlink_to(d/"unrelated")),
              after=lambda d,a,b,r:need((d/"new.tmp").is_symlink() and (d/"unrelated").read_bytes()==b"keep","symlink followed"))
        trial("dangling-stage",(0,0,0),before=lambda d,a,b:(d/"new.tmp").symlink_to(d/"absent"),
              after=lambda d,a,b,r:need((d/"new.tmp").is_symlink() and not (d/"absent").exists(),"link followed"))
        trial("source-change",(0,0,0),mode="source-change",
              after=lambda d,a,b,r:need(not (d/"new.tmp").exists(),"changed source created stage"))
        trial("fifo-source",(0,0,0),before=lambda d,a,b:(a.unlink(),os.mkfifo(a)))
        trial("stage-link",(0,1,0),mode="stage-link")
        trial("stage-move",(0,1,1),mode="stage-move",
              after=lambda d,a,b,r:need((d/"new.tmp").read_bytes()==b"substitute","replacement changed"))
        trial("directory-move",(0,0,0),mode="directory-move",
              after=lambda d,a,b,r:need(not (d/"new.tmp").exists() and
                  not (d.with_name(d.name+"-moved")/"new.tmp").exists(),"unexpected creation"))
        trial("nonprivate",(0,0,0),before=lambda d,a,b:d.chmod(0o755))
        d,a,b=setup("real-dir")
        alias=work/"dir-link"; alias.symlink_to(d,target_is_directory=True)
        need(run(exe,"files",alias,extra=("create",))[0:4]==(0,0,0,0),"symlink directory")
        counts["public_file_cases"]+=1
    d,a,b=setup("invalid-source")
    r=run(exe,"prepare",d,extra=(ENERGY,"i32","0","1"))
    need(r[0]==2 and r[3:6]==(0,0,1) and not (d/"new.tmp").exists(),f"invalid source {r}")
    counts["public_prepare_refusals"]+=1
    return counts


def retained(exe, work, evidence):
    raw=evidence.read_bytes()
    need(sha(raw)==EVIDENCE_SHA,"wrong retained exchange")
    counts=collections.Counter()
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        for profile in "AP":
            basis=z.read(f"neutral/{profile}/basis.tsv")
            d=work/f"profile-{profile}";d.mkdir(mode=0o700)
            a,b,stage=d/"input.zip",d/"basis.tsv",d/"new.tmp"
            b.write_bytes(basis)
            base=oracle.read_basis(b,profile)
            for anchor in oracle.fields.itinerary(profile)[0]:
                data=z.read(f"neutral/{profile}/archives/{anchor}.d1research.zip")
                a.write_bytes(data)
                phase,rows=oracle.decode_bytes(data,base,profile)
                edits=(request(rows,ENERGY,0 if rows[ENERGY][1] else MAX),
                       request(rows,SHIELDS,0 if rows[SHIELDS][1] else MAX))
                target=dict(rows)
                for k,typ,old,new in edits: target[k]=(typ,int(new))
                delta=canon(independent_diff(base[0],target))
                expected=archive(canon(manifest(profile,basis,delta,phase)),delta)
                r=run(exe,"prepare",d,extra=tuple(x for edit in edits for x in edit))
                need(r[0:6]==(8,1,1,1,1,1) and r[7]==r[9]==r[10]==1 and
                     r[11]==1 and r[12]==len(target) and r[13]==1,f"positive {profile}/{anchor}: {r}")
                need(stage.read_bytes()==expected and a.read_bytes()==data and b.read_bytes()==basis,
                     "exact staging or source preservation")
                counts["private_exact_stages"]+=1
                counts["private_matched_rows"]+=len(target)
                r=run(exe,"prepare",d,extra=tuple(x for edit in edits for x in edit))
                need(r[0]==4 and r[3]==0 and stage.read_bytes()==expected,"existing stage clobbered")
                counts["private_existing_refusals"]+=1
                stage.unlink()
                bad=list(edits[0]);bad[2]=str(int(bad[2])+1)
                r=run(exe,"prepare",d,extra=tuple(bad))
                need(r[0]==3 and r[3]==0 and not stage.exists(),"invalid plan wrote")
                counts["private_stale_plan_refusals"]+=1
    need(counts["private_exact_stages"]==counts["private_existing_refusals"]==
         counts["private_stale_plan_refusals"]==83,"registered coverage changed")
    need(sha(evidence.read_bytes())==EVIDENCE_SHA,"evidence changed")
    return counts


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc",default="cl" if os.name=="nt" else "cc")
    parser.add_argument("--sanitize",action="store_true")
    parser.add_argument("--evidence",type=Path)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        work=Path(tmp).resolve()
        exe=build(work,args.cc,args.sanitize)
        counts=public(exe,work)
        need(dict(counts)=={"public_file_cases":16 if os.name=="nt" else 25,
                           "public_prepare_refusals":1},"public coverage changed")
        if args.evidence: counts.update(retained(exe,work,args.evidence))
        print(json.dumps({"sanitizers":args.sanitize,"counts":dict(counts)},indent=2))


if __name__=="__main__":
    main()
