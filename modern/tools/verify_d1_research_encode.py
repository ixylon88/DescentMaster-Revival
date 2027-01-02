#!/usr/bin/env python3
"""Independent canonical C89 delta generation and complete readback."""
import argparse
import collections
import io
import json
import os
from pathlib import Path
import subprocess
import tempfile
import zipfile

import read_d1_research_save as oracle
from verify_d1_research_envelope import EVIDENCE_SHA, ROOT, archive, canon, manifest, need, sha
from verify_d1_research_candidate import field_rows, retained_series, PROBE as READ_PROBE
from verify_d1_research_delta import verify_basis_shape
from verify_d1_research_edit import CORE, SOURCES as EDIT_SOURCES, ENERGY, SHIELDS, MAX, request

ENCODER = "modern/core/dms_research_encode.c"
PROBE = "modern/tools/d1_research_encode_probe.c"
SOURCES = list(dict.fromkeys([*EDIT_SOURCES, ENCODER, "modern/core/dms_research_encode.h",
                              PROBE, "modern/tools/verify_d1_research_encode.py"]))


def independent_diff(base, target):
    """Absolute map comparison, no dependency on C selections or input delta."""
    initial = oracle.authority(base)
    scalars, owners = {}, {}
    for key, value in target.items():
        if oracle.collection(key) is None:
            need(key in initial and initial[key][0] == value[0], "scalar membership/type")
            if oracle.required(key) or value != initial[key]:
                scalars[key] = list(value)
    for owner in oracle.COLLECTIONS:
        old = {k[len(owner)+1:]: v for k,v in initial.items() if k.startswith(owner+".")}
        new = {k[len(owner)+1:]: v for k,v in target.items() if k.startswith(owner+".")}
        if old != new:
            owners[owner] = {k:list(v) for k,v in new.items()}
    return {"replace":owners, "set":scalars}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence",required=True,type=Path)
    parser.add_argument("--cc",default="cc")
    parser.add_argument("--sanitize",action="store_true")
    parser.add_argument("--report",type=Path)
    args = parser.parse_args()
    if args.report:
        need(args.report.resolve()!=args.evidence.resolve() and
             not (args.report.exists() and args.report.samefile(args.evidence)), "report alias")
    raw=args.evidence.read_bytes()
    need(sha(raw)==EVIDENCE_SHA,"wrong retained exchange")
    counts, statuses, metrics = collections.Counter(), collections.Counter(), collections.Counter()
    results, sizes = [], []
    with zipfile.ZipFile(io.BytesIO(raw)) as z,tempfile.TemporaryDirectory() as work:
        tmp=Path(work)
        sums={}
        for line in z.read("SHA256SUMS.txt").decode("ascii").splitlines():
            digest,name=line.split("  ",1)
            need(name not in sums and sha(z.read(name))==digest,f"source hash: {name}")
            sums[name]=digest
        need(len(z.namelist())==len(set(z.namelist())) and
             set(z.namelist())==set(sums)|{"SHA256SUMS.txt"},"inventory")
        flags=[args.cc,"-std=c89","-pedantic-errors","-Wall","-Wextra","-Werror","-O2"]
        if args.sanitize:
            flags+=["-fsanitize=address,undefined","-fno-omit-frame-pointer","-fno-pie","-no-pie"]
        exe,reader=tmp/"encoder",tmp/"reader"
        subprocess.run(flags+[str(ROOT/f) for f in (*CORE,ENCODER,PROBE)]+["-o",str(exe)],check=True)
        subprocess.run(flags+[str(ROOT/f) for f in (*CORE[:3],READ_PROBE)]+["-o",str(reader)],check=True)
        a,b,va,vb,output=(tmp/s for s in ("input.zip","basis.tsv","verify.zip","verify.tsv","output.zip"))

        def invoke(label,data,basis,edits,category,verify=None,limit="-",refuse=None):
            verified=verify or (data,basis)
            files={a:data,b:basis,va:verified[0],vb:verified[1]}
            for path,content in files.items():
                path.write_bytes(content)
            p=subprocess.run([str(exe),str(a),str(b),str(va),str(vb),str(limit),
                              *(s for edit in edits for s in edit)],capture_output=True,timeout=20)
            need(not p.stderr,f"{label}: {p.stderr!r}")
            need(all(path.read_bytes()==content for path,content in files.items()),"input mutation")
            lines=p.stdout.splitlines(keepends=True)
            need(bool(lines),f"{label}: empty {p.returncode}")
            head=lines[0].decode("ascii").split()
            record={"case":label,"category":category,"status":head[0],
                    "archive_sha256":sha(data),"basis_sha256":sha(basis)}
            counts[category]+=1; statuses[head[0]]+=1; results.append(record)
            if refuse:
                need(p.returncode==1 and head[0]==refuse and len(head)==2 and len(lines)==1,
                     f"{label}: {p.returncode} {p.stdout[:200]!r}")
            else:
                need(p.returncode==0 and len(head)==7,f"{label}: {p.returncode} {p.stdout[:200]!r}")
            return lines,head,record

        def positive(label,data,basis,base,profile,phase,source,edits,category,
                     verify=None,limit="-",expected="DELTA_ONLY"):
            target=dict(source)
            for k,t,old,new in edits:
                need(k in (ENERGY,SHIELDS) and (t,int(old))==source[k] and old!=new and
                     0<=int(new)<=MAX,"invalid expected edit")
                target[k]=(t,int(new))
            need({k for k in target if target[k]!=source[k]}=={e[0] for e in edits},"edit scope")
            oracle.semantic(base[0],target,profile,phase)
            diff=independent_diff(base[0],target)
            expected_json=canon(diff)
            lines,head,r=invoke(label,data,basis,edits,category,verify,limit)
            need(head[0]==expected,f"{label}: {head}")
            prefix,calls,size,ns,no,nl=map(int,head[1:])
            if expected=="SINK":
                need(prefix==int(limit) and calls>0,"sink stopped at unexpected prefix")
            else:
                need(prefix==calls==0,"premature callback")
            need(size==len(expected_json) and ns==len(diff["set"]) and no==len(diff["replace"]) and
                 nl==sum(len(v) for v in diff["replace"].values()),"encoder counts")
            delta=lines[1].removesuffix(b"\n")
            need(delta==expected_json,f"{label}: exact canonical JSON mismatch")
            src=field_rows(source); dest=field_rows(target)
            need(b"".join(lines[2:])==b"SOURCE\n"+src+b"END\nPLAN\n"+dest+b"END\n",
                 f"{label}: source or retained plan mutated")
            old_delta=json.loads(oracle.unzip(data)[1])
            need(diff["replace"]==old_delta["replace"],"resource edit changed ordered owner")
            need({k for k in diff["set"].keys()|old_delta["set"].keys()
                  if diff["set"].get(k)!=old_delta["set"].get(k)}=={e[0] for e in edits},
                 "unrelated scalar changed")
            wrapped=archive(canon(manifest(profile,basis,delta,phase)),delta)
            actual_phase,actual=oracle.decode_bytes(wrapped,base,profile)
            need(actual_phase==phase and actual==target,"Python complete readback")
            output.write_bytes(wrapped)
            p=subprocess.run([str(reader),str(output),str(b)],capture_output=True,timeout=20)
            need(not p.stderr and p.returncode==0,"C89 complete readback refusal")
            read=p.stdout.splitlines(keepends=True)
            header=read[0].decode("ascii").split()
            need(header[:4]==["CANDIDATE_ONLY",profile,phase,str(len(target))] and
                 b"".join(read[1:])==dest+b"END\n","C89 complete readback")
            need(output.read_bytes()==wrapped and b.read_bytes()==basis,"readback mutation")
            metrics["source_rows"]+=len(source)
            metrics["plan_rows"]+=len(target)
            metrics["python_readback_rows"]+=len(target)
            metrics["c89_readback_rows"]+=len(target)
            metrics["scalar_emissions"]+=ns; metrics["owner_emissions"]+=no
            metrics["owner_leaf_emissions"]+=nl
            for key,_,_,_ in edits:
                kind=("removed" if key not in diff["set"] else
                      "inserted" if key not in old_delta["set"] else "replaced")
                metrics["edit_"+kind]+=1
            r.update({"delta_bytes":size,"delta_sha256":sha(delta),"output_sha256":sha(wrapped),
                      "source_rows_sha256":sha(src),"readback_rows_sha256":sha(dest),
                      "rows":len(target),"scalars":ns,"owners":no,"owner_leaves":nl,
                      "rejected_prefix_bytes":prefix,"rejected_sink_calls":calls})
            sizes.append(size)
            return wrapped,target,delta

        for profile in "AP":
            basis=z.read(f"neutral/{profile}/basis.tsv"); verify_basis_shape(basis,profile)
            b.write_bytes(basis); base=oracle.read_basis(b,profile)
            retained=z.read(f"neutral/{profile}/authority.tsv")
            for name in (f"win-final/decoded-{profile}.tsv",f"python-final/authority-{profile}.tsv",
                         f"native-external/authority-{profile}.tsv"):
                need(z.read(name)==retained,"retained authority source differs")
            snapshots=retained_series(retained,profile)
            need(list(snapshots)==oracle.fields.itinerary(profile)[0],"retained itinerary")
            for anchor,body in snapshots.items():
                name=anchor+".d1research.zip"
                py=z.read(f"neutral/{profile}/archives/{name}")
                cpp=z.read(f"win-final/disk-{profile}/{name}")
                need(py==cpp,"writer bytes differ")
                phase,rows=oracle.decode_bytes(py,base,profile)
                need(phase==anchor and field_rows(rows)==body,"original authority mismatch")
                e=base[0][ENERGY][1]
                e=e if rows[ENERGY][1]!=e else 0
                sh=0 if rows[SHIELDS][1] else MAX
                edits=(request(rows,SHIELDS,sh),request(rows,ENERGY,e))
                for writer,data in (("python",py),("cpp",cpp)):
                    label=f"{writer}/{profile}/{anchor}"
                    ordered=edits if writer=="python" else tuple(reversed(edits))
                    wrapped,target,delta=positive(label,data,basis,base,profile,phase,rows,ordered,"retained")
                    # Different request order generates identical canonical bytes.
                    if writer=="cpp":
                        need(expected_delta==delta,"writer/request-order independence")
                    else:
                        expected_delta=delta
                    inverse=tuple(request(target,k,rows[k][1]) for k,_,_,_ in reversed(edits))
                    restored,restored_rows,_=positive(label+"/inverse",wrapped,basis,base,profile,
                                                         phase,target,inverse,"inverse")
                    need(restored==data and restored_rows==rows,"exact inverse archive not original")
                    metrics["exact_inverse_archives"]+=1

            for cpp in (False,True):
                folder=f"win-final/cases-{profile}" if cpp else f"neutral/{profile}"
                for case in json.loads(z.read(folder+"/cases.json")):
                    name=folder+("/" if cpp else "/cases/")+case["file"]
                    data=z.read(name)
                    need(sha(data)==case["file_sha256"],"inherited archive hash")
                    if not case["accept"]:
                        invoke(name,data,basis,((ENERGY,"i32","0","1"),),"invalid_source",
                               refuse="REFUSE_SOURCE")
                    else:
                        phase,rows=oracle.decode_bytes(data,base,profile)
                        need(field_rows(rows)!=snapshots[phase],"legal control not different")
                        edits=(request(rows,ENERGY,0 if rows[ENERGY][1] else MAX),)
                        positive(name,data,basis,base,profile,phase,rows,edits,"legal")

            original=z.read(f"neutral/{profile}/archives/first.d1research.zip")
            phase,rows=oracle.decode_bytes(original,base,profile)
            good=(request(rows,ENERGY,MAX if rows[ENERGY][1]!=MAX else 0),
                  request(rows,SHIELDS,0 if rows[SHIELDS][1] else MAX))
            wrapped,target,delta=positive(profile+"/api",original,basis,base,profile,phase,rows,
                                           good,"api",limit="api")
            other=z.read(f"neutral/{profile}/archives/buffered.d1research.zip")
            wrong_basis=z.read(f"neutral/{'P' if profile=='A' else 'A'}/basis.tsv")
            for label,verify in (("other-phase",(other,basis)),("other-delta",(wrapped,basis)),
                                 ("wrong-basis",(original,wrong_basis)),
                                 ("damaged-basis",(original,basis[:-1]+b"X")),
                                 ("truncated-source",(original[:-1],basis)),
                                 ("damaged-source",(original[:100]+bytes([original[100]^1])+original[101:],basis))):
                positive(profile+"/"+label,original,basis,base,profile,phase,rows,good,
                         "source_retry",verify=verify,expected="SOURCE")
            for limit in (0,1,len(delta)//2,len(delta)-1):
                positive(f"{profile}/sink-{limit}",original,basis,base,profile,phase,rows,good,
                         "sink_retry",limit=limit,expected="SINK")
            for label,proposal in (
                ("stale",(request(rows,ENERGY,0,old=str(rows[ENERGY][1]+1)),)),
                ("late-range",(good[0],request(rows,SHIELDS,MAX+1))),
                ("locked",(request(rows,"flight.entry.energy",0),)),
                ("duplicate",(good[0],good[0]))):
                invoke(profile+"/"+label,original,basis,proposal,"invalid_plan",refuse="REFUSE_PLAN")
            # Deliberately reverse request order, with same source and target.
            _,_,reverse=positive(profile+"/reverse",original,basis,base,profile,phase,rows,
                                  tuple(reversed(good)),"reverse")
            need(reverse==delta,"request order affected bytes")

        need(sha(args.evidence.read_bytes())==EVIDENCE_SHA,"evidence changed")
        expected={"retained":166,"inverse":166,"invalid_source":120,"legal":6,"api":2,
                  "source_retry":12,"sink_retry":8,"invalid_plan":8,"reverse":2}
        need(dict(counts)==expected and all(metrics["edit_"+k]>0 for k in ("inserted","removed","replaced")),
             f"coverage mismatch: {counts}, {metrics}")
        report={"scope":"registered A/P C89 canonical plan delta only; Python test transport",
                "evidence_sha256":EVIDENCE_SHA,"verified_entries":len(sums),
                "compiler":subprocess.check_output([args.cc,"--version"],text=True).splitlines()[0],
                "sanitizers":args.sanitize,"leak_detection_disabled":args.sanitize and
                    "detect_leaks=0" in os.environ.get("ASAN_OPTIONS","").split(":"),
                "counts":dict(counts),"statuses":dict(statuses),"metrics":dict(metrics),
                "delta_size_bytes":{"min":min(sizes),"max":max(sizes)},
                "source_sha256":{f:sha((ROOT/f).read_bytes()) for f in SOURCES},"cases":results}
        if args.report:
            args.report.write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
        print(json.dumps({k:v for k,v in report.items() if k!="cases"},indent=2))


if __name__=="__main__":
    main()
