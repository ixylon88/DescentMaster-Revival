#!/usr/bin/env python3
"""Stage exact C89 research ZIP bytes, close, reopen and validate entire plan."""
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
from verify_d1_research_candidate import field_rows, retained_series
from verify_d1_research_delta import verify_basis_shape
from verify_d1_research_edit import CORE, ENERGY, SHIELDS, MAX, request
from verify_d1_research_encode import ENCODER, SOURCES as ENCODE_SOURCES, independent_diff

STAGE = "modern/core/dms_research_stage.c"
PROBE = "modern/tools/d1_research_stage_probe.c"
SOURCES = list(dict.fromkeys([*ENCODE_SOURCES, STAGE, "modern/core/dms_research_stage.h",
                              "modern/core/dms_research_hash_internal.h", PROBE,
                              "modern/tools/verify_d1_research_stage.py"]))


def receipt(data):
    _,delta=oracle.unzip(data)
    logical=json.loads(delta)
    return [str(len(data)),str(len(delta)),str(len(logical["set"])),str(len(logical["replace"])),
            str(sum(len(v) for v in logical["replace"].values())),sha(delta)]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence",required=True,type=Path)
    parser.add_argument("--cc",default="cc")
    parser.add_argument("--sanitize",action="store_true")
    parser.add_argument("--report",type=Path)
    args=parser.parse_args()
    if args.report:
        need(args.report.resolve()!=args.evidence.resolve() and
             not (args.report.exists() and args.report.samefile(args.evidence)),"report alias")
    raw=args.evidence.read_bytes()
    need(sha(raw)==EVIDENCE_SHA,"wrong retained exchange")
    counts,statuses,metrics=collections.Counter(),collections.Counter(),collections.Counter()
    results,sizes=[],[]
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
        exe,fault=tmp/"stage-probe",tmp/"fault-probe"
        subprocess.run(flags+[str(ROOT/f) for f in (*CORE,ENCODER,STAGE,PROBE)]+["-o",str(exe)],check=True)
        objects=[]
        for i,src in enumerate(CORE[2:]):
            obj=tmp/f"fault-{i}.o"
            subprocess.run(flags+["-Dmalloc=dms_test_malloc","-Dfree=dms_test_free","-c",
                                 str(ROOT/src),"-o",str(obj)],check=True)
            objects.append(str(obj))
        subprocess.run(flags+["-DDMS_TEST_ALLOCATOR",*objects]+
                       [str(ROOT/f) for f in (*CORE[:2],ENCODER,STAGE,PROBE)]+["-o",str(fault)],check=True)
        a,b,va,vb,staged=(tmp/s for s in ("input.zip","basis.tsv","verify.zip","verify.tsv","stage.zip"))
        def run_stage(label,data,basis,edits,category,verify=None,mode="-",refuse=None):
            verified=verify or (data,basis)
            files={a:data,b:basis,va:verified[0],vb:verified[1]}
            for path,content in files.items():
                path.write_bytes(content)
            staged.unlink(missing_ok=True)
            # Exclusive fresh private stage file; C writer streams to it
            # directly through redirected stdout. Child closes stdout;
            # parent closes its handle before reopening to inspect/verify.
            with staged.open("xb") as target:
                p=subprocess.run([str(exe),"stage",str(a),str(b),str(va),str(vb),str(mode),
                                  *(s for edit in edits for s in edit)],stdout=target,
                                 stderr=subprocess.PIPE,timeout=25)
            need(all(path.read_bytes()==content for path,content in files.items()),"input mutation")
            lines=p.stderr.splitlines(keepends=True)
            need(bool(lines),f"{label}: missing metadata {p.returncode}")
            head=lines[0].decode("ascii").split()
            r={"case":label,"category":category,"status":head[0],
               "archive_sha256":sha(data),"basis_sha256":sha(basis)}
            counts[category]+=1; statuses[head[0]]+=1; results.append(r)
            actual=staged.read_bytes()
            if refuse:
                need(p.returncode==1 and head[0]==refuse and len(head)==2 and len(lines)==1 and
                     not actual,f"{label}: wrong refusal {p.returncode} {p.stderr[:500]!r}")
            else:
                need(p.returncode==0 and len(head)==9,f"{label}: {p.returncode} {p.stderr[:500]!r}")
            return actual,lines,head,r

        def verify_stage(label,data,basis,stage_data,stage_basis,edits,receipts,expected,
                         source=None,target=None,mode="verify",program=exe):
            # Always create a separate private file and fully close it
            # before launching the second C process.
            files={a:data,b:basis,vb:stage_basis}
            for path,content in files.items():
                path.write_bytes(content)
            if not staged.exists() or staged.read_bytes()!=stage_data:
                staged.unlink(missing_ok=True)
                with staged.open("xb") as f:
                    f.write(stage_data)
            p=subprocess.run([str(program),mode,str(a),str(b),str(staged),str(vb),*receipts,
                              *(s for edit in edits for s in edit)],
                             capture_output=True,timeout=25)
            need(not p.stderr,f"{label}: {p.stderr!r}")
            lines=p.stdout.splitlines(keepends=True)
            head=lines[0].decode("ascii").split() if lines else []
            need(head and head[0]==expected,f"{label}: {p.returncode} {p.stdout[:200]!r}")
            if expected in ("VERIFIED_STAGE","ALLOC_RETRY"):
                need(p.returncode==0 and head==[expected,str(len(target))] and
                     b"".join(lines[1:])==b"SOURCE\n"+field_rows(source)+b"END\nPLAN\n"+
                     field_rows(target)+b"END\n","verification rows or matched count")
            else:
                need(p.returncode==1 and len(head)==1 and len(lines)==1,f"{label}: refusal")
            need(staged.read_bytes()==stage_data and
                 all(path.read_bytes()==content for path,content in files.items()),"readback mutation")
            return head[0]

        def positive(label,data,basis,base,profile,phase,source,edits,category,
                     verify=None,mode="-",expected="STAGED_ONLY"):
            target=dict(source)
            for k,t,old,new in edits:
                need(k in (ENERGY,SHIELDS) and (t,int(old))==source[k] and old!=new and
                     0<=int(new)<=MAX,"invalid expected edit")
                target[k]=(t,int(new))
            need({k for k in target if target[k]!=source[k]}=={e[0] for e in edits},"edit scope")
            oracle.semantic(base[0],target,profile,phase)
            diff=independent_diff(base[0],target)
            delta=canon(diff)
            expected_zip=archive(canon(manifest(profile,basis,delta,phase)),delta)
            actual,lines,head,r=run_stage(label,data,basis,edits,category,verify,mode)
            need(head[0]==expected,f"{label}: {head}")
            prefix,calls=map(int,head[1:3])
            if expected=="SINK":
                need(prefix==int(mode) and calls>0,"sink stopped at unexpected prefix")
            elif mode=="late-source":
                need(prefix==30+13+len(canon(manifest(profile,basis,delta,phase)))+30+10
                     and calls>0,"late source did not stop at second-pass boundary")
            else:
                need(prefix==calls==0,"premature callback")
            need(actual==expected_zip,f"{label}: exact physical ZIP differs")
            receipts=receipt(expected_zip)
            need(head[3:]==receipts,"stage receipt divergence")
            src=field_rows(source); dest=field_rows(target)
            need(b"".join(lines[1:])==b"SOURCE\n"+src+b"END\nPLAN\n"+dest+b"END\n",
                 f"{label}: source or plan mutated")
            actual_phase,actual_rows=oracle.decode_bytes(actual,base,profile)
            need(actual_phase==phase and actual_rows==target,"Python complete readback")
            # Verify actual C-emitted file, without replacing with Python bytes.
            need(staged.read_bytes()==actual,"staging identity")
            verify_stage(label,data,basis,actual,basis,edits,receipts,"VERIFIED_STAGE",source,target)
            need(actual==staged.read_bytes(),"verified bytes changed")
            metrics["source_rows"]+=len(source)
            metrics["plan_rows"]+=len(target)
            metrics["c89_verified_rows"]+=len(target)
            metrics["python_readback_rows"]+=len(target)
            metrics["exact_archives"]+=1
            r.update({"archive_bytes":len(actual),"delta_bytes":len(delta),"delta_sha256":sha(delta),
                      "output_sha256":sha(actual),"source_rows_sha256":sha(src),
                      "readback_rows_sha256":sha(dest),"rows":len(target),
                      "rejected_prefix_bytes":prefix,"rejected_sink_calls":calls})
            sizes.append(len(actual))
            return actual,target

        def negative_read(label,data,basis,stage_data,stage_basis,edits,receipts,expected,
                          source,target,category="readback_refusal",program=exe,mode="verify"):
            status=verify_stage(label,data,basis,stage_data,stage_basis,edits,receipts,expected,
                                source,target,program=program,mode=mode)
            counts[category]+=1; statuses[status]+=1
            results.append({"case":label,"category":category,"status":status,
                            "archive_sha256":sha(data),"staged_sha256":sha(stage_data),
                            "staged_basis_sha256":sha(stage_basis),"receipt":receipts})
            # Every refused actual staging is followed by a fresh
            # successful verification of the known-good staged bytes.
            if expected in ("READBACK","MISMATCH"):
                verified=written  # actual previously C-emitted and closed bytes
                verify_stage(label+"/retry",data,basis,verified,basis,edits,receipt(verified),
                             "VERIFIED_STAGE",source,target)
                metrics["readback_retry_rows"]+=len(target)
                metrics["readback_retries"]+=1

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
                    written,target=positive(label,data,basis,base,profile,phase,rows,ordered,"retained")
                    if writer=="cpp":
                        need(expected_archive==written,"writer/request-order independence")
                    else:
                        expected_archive=written
                    inverse=tuple(request(target,k,rows[k][1]) for k,_,_,_ in reversed(edits))
                    restored,restored_rows=positive(label+"/inverse",written,basis,base,profile,
                                                     phase,target,inverse,"inverse")
                    need(restored==data and restored_rows==rows,"exact inverse archive not original")
                    metrics["exact_inverse_archives"]+=1
            invalid=[]
            for cpp in (False,True):
                folder=f"win-final/cases-{profile}" if cpp else f"neutral/{profile}"
                for case in json.loads(z.read(folder+"/cases.json")):
                    name=folder+("/" if cpp else "/cases/")+case["file"]
                    data=z.read(name)
                    need(sha(data)==case["file_sha256"],"inherited archive hash")
                    if not case["accept"]:
                        run_stage(name,data,basis,((ENERGY,"i32","0","1"),),"invalid_source",
                                  refuse="REFUSE_SOURCE")
                        invalid.append((name,data))
                    else:
                        phase,rows=oracle.decode_bytes(data,base,profile)
                        need(field_rows(rows)!=snapshots[phase],"legal control not different")
                        edits=(request(rows,ENERGY,0 if rows[ENERGY][1] else MAX),)
                        positive(name,data,basis,base,profile,phase,rows,edits,"legal")
            original=z.read(f"neutral/{profile}/archives/first.d1research.zip")
            phase,rows=oracle.decode_bytes(original,base,profile)
            good=(request(rows,ENERGY,MAX if rows[ENERGY][1]!=MAX else 0),
                  request(rows,SHIELDS,0 if rows[SHIELDS][1] else MAX))
            written,target=positive(profile+"/api",original,basis,base,profile,phase,rows,good,"api",mode="api")
            other=z.read(f"neutral/{profile}/archives/buffered.d1research.zip")
            wrong_basis=z.read(f"neutral/{'P' if profile=='A' else 'A'}/basis.tsv")
            for label,verify in (("other-phase",(other,basis)),("other-delta",(written,basis)),
                                 ("wrong-basis",(original,wrong_basis)),
                                 ("damaged-basis",(original,basis[:-1]+b"X")),
                                 ("truncated-source",(original[:-1],basis)),
                                 ("damaged-source",(original[:100]+bytes([original[100]^1])+original[101:],basis))):
                positive(profile+"/"+label,original,basis,base,profile,phase,rows,good,
                         "source_retry",verify=verify,mode="source",expected="SOURCE")
            positive(profile+"/late-source",original,basis,base,profile,phase,rows,good,
                     "late_source_retry",mode="late-source",expected="SOURCE")
            manifest_raw,delta_raw=oracle.unzip(written)
            delta_start=30+13+len(manifest_raw)+30+10
            central_start=delta_start+len(delta_raw)
            # Fail within every ZIP record, including first and final byte.
            limits=(0,1,29,42,43+len(manifest_raw)-1,delta_start-1,delta_start,
                    delta_start+len(delta_raw)//2,central_start-1,central_start+1,
                    central_start+59+1,len(written)-1)
            need(len(set(limits))==12,"distinct sink boundaries")
            for limit in limits:
                positive(f"{profile}/sink-{limit}",original,basis,base,profile,phase,rows,good,
                         "sink_retry",mode=limit,expected="SINK")
            for label,proposal in (
                ("stale",(request(rows,ENERGY,0,old=str(rows[ENERGY][1]+1)),)),
                ("late-range",(good[0],request(rows,SHIELDS,MAX+1))),
                ("locked",(request(rows,"flight.entry.energy",0),)),
                ("duplicate",(good[0],good[0]))):
                run_stage(profile+"/"+label,original,basis,proposal,"invalid_plan",refuse="REFUSE_PLAN")
            _,rev=positive(profile+"/reverse",original,basis,base,profile,phase,rows,
                            tuple(reversed(good)),"reverse")
            need(rev==target and staged.read_bytes()==written,"request order affected bytes")
            rec=receipt(written)
            # Every inherited invalid container is also rejected by the
            # actual staging reader, regardless of earlier writer refusal.
            for label,bad in invalid:
                negative_read(label+"/stage",original,basis,bad,basis,good,rec,"READBACK",rows,target,
                              category="invalid_stage")
            def reject(label,bad,expected="READBACK",receipts=None,bs=basis):
                negative_read(profile+"/"+label,original,basis,bad,bs,good,
                              rec if receipts is None else receipts,expected,rows,target)
            corrupt=bytearray(written); corrupt[delta_start+5]^=1
            bad_central=bytearray(written); bad_central[central_start+42]^=1
            bad_eocd=bytearray(written); bad_eocd[-22]^=1
            bad_m=dict(json.loads(manifest_raw)); bad_m["delta_sha256"]="0"*64
            for label,bad in (("truncated",written[:-1]),("trailing",written+b"X"),
                              ("crc",bytes(corrupt)),("central-offset",bytes(bad_central)),
                              ("eocd-signature",bytes(bad_eocd)),
                              ("manifest-digest",archive(canon(bad_m),delta_raw)),
                              ("rehashed-malformed-json",archive(canon(manifest(profile,basis,b"{}",phase)),b"{}"))):
                reject(label,bad)
            reject("wrong-stage-basis",written,bs=wrong_basis)
            reject("damaged-stage-basis",written,bs=basis[:-1]+b"X")
            for idx in range(len(rec)):
                bad_rec=list(rec)
                bad_rec[idx]=str(int(rec[idx])+1) if idx<5 else "f"*64
                reject(f"wrong-receipt-{idx}",written,"MISMATCH",bad_rec)
            # Legal, canonically rehashed alternate state with matching
            # forged receipt: must still fail exact planned-row comparison.
            alternate=dict(target)
            alternate[ENERGY]=("i32",1 if target[ENERGY][1]!=1 else 2)
            oracle.semantic(base[0],alternate,profile,phase)
            alt_delta=canon(independent_diff(base[0],alternate))
            alt=archive(canon(manifest(profile,basis,alt_delta,phase)),alt_delta)
            need(oracle.decode_bytes(alt,base,profile)==(phase,alternate),"legal alternate")
            reject("legal-alternate-forged-receipt",alt,"MISMATCH",receipt(alt))
            alternate=dict(target)
            k0,k1="launcher.free_slots.0","launcher.free_slots.1"
            alternate[k0],alternate[k1]=alternate[k1],alternate[k0]
            need(alternate[k0]!=target[k0],"free slot swap distinct")
            oracle.semantic(base[0],alternate,profile,phase)
            alt_delta=canon(independent_diff(base[0],alternate))
            alt=archive(canon(manifest(profile,basis,alt_delta,phase)),alt_delta)
            need(oracle.decode_bytes(alt,base,profile)==(phase,alternate),"legal ordered owner alternate")
            reject("legal-owner-order-forged-receipt",alt,"MISMATCH",receipt(alt))
            reject("legal-other-phase-forged-receipt",other,"MISMATCH",receipt(other))
            # The original is legal but not the edited planned state.
            reject("original-forged-receipt",original,"MISMATCH",receipt(original))
            for mode in ("verify-fault","verify-fault-late"):
                negative_read(profile+"/"+mode,original,basis,written,basis,good,rec,"ALLOC_RETRY",
                              rows,target,category="allocation_retry",program=fault,mode=mode)
                metrics["allocation_retry_rows"]+=len(target)
        need(sha(args.evidence.read_bytes())==EVIDENCE_SHA,"evidence changed")
        expected={"retained":166,"inverse":166,"legal":6,"api":2,"source_retry":12,
                  "sink_retry":24,"invalid_source":120,"invalid_plan":8,"reverse":2,
                  "invalid_stage":120,"readback_refusal":38,"allocation_retry":4,"late_source_retry":2}
        need(dict(counts)==expected,f"coverage mismatch: {counts}")
        report={"scope":"registered A/P C89 canonical ZIP staged member and full closed-file readback",
                "evidence_sha256":EVIDENCE_SHA,"verified_entries":len(sums),
                "compiler":subprocess.check_output([args.cc,"--version"],text=True).splitlines()[0],
                "sanitizers":args.sanitize,"leak_detection_disabled":args.sanitize and
                    "detect_leaks=0" in os.environ.get("ASAN_OPTIONS","").split(":"),
                "counts":dict(counts),"statuses":dict(statuses),"metrics":dict(metrics),
                "archive_size_bytes":{"min":min(sizes),"max":max(sizes)},
                "source_sha256":{f:sha((ROOT/f).read_bytes()) for f in SOURCES},"cases":results}
        if args.report:
            args.report.write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
        print(json.dumps({k:v for k,v in report.items() if k!="cases"},indent=2))


if __name__=="__main__":
    main()
