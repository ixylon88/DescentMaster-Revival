#!/usr/bin/env python3
"""Independent field-role inspection and prospective edit-plan checks."""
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
from verify_d1_research_envelope import EVIDENCE_SHA, ROOT, need, sha
from verify_d1_research_delta import verify_basis_shape
from verify_d1_research_candidate import field_rows, retained_series, SOURCES as CANDIDATE_SOURCES

CORE = ["modern/core/dms_research_envelope.c", "modern/core/dms_research_delta.c",
        "modern/core/dms_research_candidate.c", "modern/core/dms_research_edit.c"]
PROBE = "modern/tools/d1_research_edit_probe.c"
SOURCES = list(dict.fromkeys([*CANDIDATE_SOURCES, *CORE, "modern/core/dms_research_edit.h",
                              PROBE, "modern/tools/verify_d1_research_edit.py"]))
ENERGY, SHIELDS = "flight.pilot.energy", "flight.pilot.shields"
ONE = 65536
MAX = 100 * ONE


def raw_value(typ, value):
    return str(value).lower() if typ == "bool" else str(value)


def inspection_line(key, typ, val):
    # Independent prior Python schema for anchors/owners; the deliberate
    # two-field editor policy is stated separately, not read from C.
    if key.startswith("flight.entry."):
        role = "ENTRY"
    elif oracle.required(key):
        role = "ANCHOR"
    elif oracle.collection(key):
        role = "ORDERED_OWNER"
    elif key in (ENERGY, SHIELDS):
        need(typ == "i32", "resource logical type")
        role = "PLAN_RESOURCE"
    else:
        role = "LOCKED_SCALAR"
    bounds = ("0", str(MAX), "fix16.16") if role == "PLAN_RESOURCE" else ("-", "-", "-")
    return ("\t".join(("I", role, key, typ, raw_value(typ,val), *bounds))+"\n").encode("ascii")


def inspection_rows(rows):
    return b"".join(inspection_line(k,t,v) for k,(t,v) in sorted(rows.items()))


def request(rows, key, value, typ=None, old=None):
    actual_type, actual_value=rows[key]
    return (key,typ or actual_type,raw_value(actual_type,actual_value) if old is None else old,str(value))


def expected_plan(base, source, profile, phase, edits):
    # Apply the promised logical edits independently, not using the C
    # planner or its overlay. Re-run the established full Python oracle.
    result=dict(source)
    need(1<=len(edits)<=2 and len({e[0] for e in edits})==len(edits),"invalid positive plan")
    for key,typ,old,new in edits:
        need(key in (ENERGY,SHIELDS) and typ=="i32" and source[key]==(typ,int(old)), "invalid positive source")
        need(0<=int(new)<=MAX and str(int(new))==new and new!=old, "invalid positive value")
        result[key]=(typ,int(new))
    oracle.semantic(base[0],result,profile,phase)
    diff={k for k in source.keys()|result.keys() if source.get(k)!=result.get(k)}
    need(diff=={e[0] for e in edits},"positive plan changed other fields")
    return field_rows(result)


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
    counts,statuses=collections.Counter(),collections.Counter()
    roles=collections.Counter()
    cases,plan_sizes=[],[]
    inspected_rows=0
    compared_source_rows=0
    compared_preview_rows=0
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
        exe,fault=tmp/"probe",tmp/"fault-probe"
        subprocess.run(flags+[str(ROOT/f) for f in (*CORE,PROBE)]+["-o",str(exe)],check=True)
        objects=[]
        for i,src in enumerate(CORE[2:]):
            obj=tmp/f"fault-{i}.o"
            subprocess.run(flags+["-Dmalloc=dms_test_malloc","-Dfree=dms_test_free","-c",
                                 str(ROOT/src),"-o",str(obj)],check=True)
            objects.append(str(obj))
        subprocess.run(flags+["-DDMS_TEST_ALLOCATOR",*objects]+
                       [str(ROOT/f) for f in (*CORE[:2],PROBE)]+["-o",str(fault)],check=True)

        def invoke(label,data,basis,mode,arguments,category,program=exe):
            a,b=tmp/"input.zip",tmp/"basis.tsv"
            a.write_bytes(data); b.write_bytes(basis)
            p=subprocess.run([str(program),str(a),str(b),mode,*arguments],
                             capture_output=True,timeout=20)
            need(not p.stderr,f"{label}: diagnostic {p.stderr!r}")
            need(a.read_bytes()==data and b.read_bytes()==basis,"input mutation")
            lines=p.stdout.splitlines(keepends=True)
            need(bool(lines),f"{label}: empty response ({p.returncode})")
            head=lines[0].decode("ascii").split()
            record={"case":label,"category":category,"archive_sha256":sha(data),"status":head[0]}
            counts[category]+=1
            cases.append(record)
            return p,lines,head,record

        def section(lines,start,label):
            need(start<len(lines) and lines[start]==label+b"\n",f"missing {label!r}")
            end=start+1
            while end<len(lines) and lines[end]!=b"END\n":
                need(lines[end].startswith(b"F\t"),"not a canonical F row")
                end+=1
            need(end<len(lines),"missing END")
            return b"".join(lines[start+1:end]),end+1

        def source_refusal(label,data,basis,mode):
            # Exercise a concrete proposal as well as read-only inspection;
            # even a plausible request cannot make an invalid source valid.
            proposal=(ENERGY,"i32","6422528","0") if mode=="plan" else ()
            p,lines,head,r=invoke(label,data,basis,mode,proposal,"invalid_source")
            need(p.returncode==1 and len(head)==2 and head[0]=="REFUSE_SOURCE" and len(lines)==1,
                 f"{label}: invalid source reached inspection/plan")
            r["status"]=head[0]+" "+head[1]; statuses[r["status"]]+=1

        def inspect(label,data,basis,phase,rows,category):
            nonlocal inspected_rows
            p,lines,head,r=invoke(label,data,basis,"inspect",(),category)
            with zipfile.ZipFile(io.BytesIO(data)) as a:
                delta=sha(a.read("delta.json"))
            need(p.returncode==0 and head==["INSPECTED",profile,phase,str(len(rows)),sha(basis),delta]
                 and lines[-1]==b"END\n",f"{label}: inspection header")
            body=b"".join(lines[1:-1])
            need(body==inspection_rows(rows),f"{label}: independent field role/value mismatch")
            n=len(rows); inspected_rows+=n
            for line in lines[1:-1]:
                roles[line.split(b"\t")[1].decode()]+=1
            r.update({"rows":n,"inspection_sha256":sha(body),"authority_sha256":sha(field_rows(rows))})
            statuses["INSPECTED"]+=1

        def lookup(label,data,basis,rows,key,status=None):
            p,lines,head,r=invoke(label,data,basis,"lookup",(key,),"lookup")
            if status:
                need(p.returncode==1 and head==["REFUSE",status] and len(lines)==1,f"{label}: {p.stdout[:200]!r}")
                r["status"]="REFUSE "+status
            else:
                need(p.returncode==0 and head==["INSPECTED"] and lines[1:]==[inspection_line(key,*rows[key])],
                     f"{label}: exact lookup")
            statuses[r["status"]]+=1

        def plan(label,data,basis,phase,rows,edits,category,expected_status=None,mode="plan",program=exe):
            nonlocal compared_source_rows,compared_preview_rows
            p,lines,head,r=invoke(label,data,basis,mode,tuple(x for e in edits for x in e),category,program)
            original=field_rows(rows)
            if expected_status:
                need(p.returncode==1 and head==["REFUSE",expected_status],f"{label}: got {p.returncode} {p.stdout[:200]!r}")
                original_after,end=section(lines,1,b"SOURCE")
                need(original_after==original and end==len(lines),"refused plan exposed preview or changed source")
                r["status"]="REFUSE "+expected_status
            else:
                ours,other=(edits[:1],edits[1:]) if mode=="dual" else (edits,edits)
                our_body=expected_plan(base,rows,profile,phase,ours)
                other_body=expected_plan(base,rows,profile,phase,other)
                with zipfile.ZipFile(io.BytesIO(data)) as a:
                    delta=sha(a.read("delta.json"))
                need(p.returncode==0 and len(head)==8 and
                     head[:5]==["PLAN_ONLY",profile,phase,str(len(rows)),str(len(ours))]
                     and head[6:]==[sha(basis),delta],f"{label}: {p.stdout[:200]!r}")
                alloc=int(head[5]); need(0<alloc<=512,"plan must not clone the full authority")
                plan_sizes.append(alloc)
                expected_e=b"".join(("\t".join(("E",*e))+"\n").encode() for e in sorted(ours))
                expected_e2=b"".join(("\t".join(("E2",*e))+"\n").encode() for e in sorted(other))
                start=1+len(ours)+len(other)
                need(b"".join(lines[1:start])==expected_e+expected_e2,"plan old/new/ordering differs")
                original_after,end=section(lines,start,b"SOURCE")
                preview,end=section(lines,end,b"PREVIEW")
                repeat,end=section(lines,end,b"REPEAT")
                need(end==len(lines) and original_after==original and preview==our_body and repeat==other_body,
                     f"{label}: independent source/preview comparison failed")
                r.update({"changes":len(ours),"source_rows":len(rows),"preview_rows":len(rows)*2,
                          "preview_sha256":sha(preview),"repeat_sha256":sha(repeat),"plan_owned_bytes":alloc})
                compared_preview_rows+=len(rows)*2
            compared_source_rows+=len(rows)
            r["source_sha256"]=sha(original)
            statuses[r["status"]]+=1

        for profile in "AP":
            basis=z.read(f"neutral/{profile}/basis.tsv"); verify_basis_shape(basis,profile)
            path=tmp/"registered.tsv"; path.write_bytes(basis)
            base=oracle.read_basis(path,profile)
            retained=z.read(f"neutral/{profile}/authority.tsv")
            for name in (f"win-final/decoded-{profile}.tsv",f"python-final/authority-{profile}.tsv",
                         f"native-external/authority-{profile}.tsv"):
                need(z.read(name)==retained,"retained authority source differs")
            snapshots=retained_series(retained,profile)
            need(list(snapshots)==oracle.fields.itinerary(profile)[0],"retained itinerary")
            for anchor,body in snapshots.items():
                filename=anchor+".d1research.zip"
                py=z.read(f"neutral/{profile}/archives/{filename}")
                cpp=z.read(f"win-final/disk-{profile}/{filename}")
                need(py==cpp,"writer bytes differ")
                phase,rows=oracle.decode_bytes(py,base,profile)
                need(phase==anchor and field_rows(rows)==body,"independent source differs from retained authority")
                # Reset energy to B when it differs; explicitly plan an
                # exact raw zero on shields where possible. No silent clamp.
                e=base[0][ENERGY][1]
                e=e if rows[ENERGY][1]!=e else 0
                sh=0 if rows[SHIELDS][1] else MAX
                requests=(request(rows,SHIELDS,sh),request(rows,ENERGY,e))
                for writer,data in (("python",py),("cpp",cpp)):
                    label=f"{writer}/{profile}/{anchor}"
                    inspect(label+"/inspect",data,basis,anchor,rows,"retained_inspection")
                    plan(label+"/plan",data,basis,anchor,rows,requests,"retained_plan")
            for cpp in (False,True):
                folder=f"win-final/cases-{profile}" if cpp else f"neutral/{profile}"
                for case in json.loads(z.read(folder+"/cases.json")):
                    name=folder+("/" if cpp else "/cases/")+case["file"]
                    data=z.read(name)
                    need(sha(data)==case["file_sha256"],"inherited archive hash")
                    if not case["accept"]:
                        source_refusal(name+"/inspect",data,basis,"inspect")
                        source_refusal(name+"/plan",data,basis,"plan")
                    else:
                        phase,rows=oracle.decode_bytes(data,base,profile)
                        need(field_rows(rows)!=snapshots[phase],"legal control not different")
                        inspect(name+"/inspect",data,basis,phase,rows,"inherited_legal_inspection")
                        v=0 if rows[ENERGY][1] else MAX
                        plan(name+"/plan",data,basis,phase,rows,(request(rows,ENERGY,v),),"inherited_legal_plan")

            data=z.read(f"neutral/{profile}/archives/first.d1research.zip")
            phase,rows=oracle.decode_bytes(data,base,profile)
            old_e=rows[ENERGY][1]; old_s=rows[SHIELDS][1]
            def positive(label,edit,mode="plan",program=exe,category="new_plan"):
                plan(f"{profile}/{label}",data,basis,phase,rows,edit,category,mode=mode,program=program)
            def refusal(label,edit,status,mode="plan",program=exe,category="new_refusal"):
                plan(f"{profile}/{label}",data,basis,phase,rows,edit,category,status,mode,program)

            for key in (ENERGY,SHIELDS,"flight.entry.energy","flight.ticks","launcher.weapon_random",
                        "launcher.bolts.0.slot","launcher.free_slots.10","flight.pilot.inventory.secondary"):
                lookup(f"{profile}/lookup/{key}",data,basis,rows,key)
            for key,status in (("derived.flight_time","NON_AUTHORITY"),("recipe.radius","NON_AUTHORITY"),
                               ("observation.pilot_radius","NON_AUTHORITY"),("gate.robot_ai","NON_AUTHORITY"),
                               ("launcher.primary","NON_AUTHORITY"),("launcher.secondary","NON_AUTHORITY"),
                               ("flight.pilot.energy.0","NOT_FIELD"),("Flight.pilot.energy","NOT_FIELD"),
                               ("x"*129,"NOT_FIELD"),("","NOT_FIELD"),("items.removed.99.id","NOT_FIELD")):
                lookup(f"{profile}/lookup/{key}",data,basis,rows,key,status)

            for value in (0,1,ONE+1,MAX-1,MAX):
                need(value!=old_e,"positive unchanged")
                positive(f"energy-{value}",(request(rows,ENERGY,value),))
            for value in (0,1,ONE+1,MAX-1):
                need(value!=old_s,"positive unchanged")
                positive(f"shields-{value}",(request(rows,SHIELDS,value),))
            good_e=request(rows,ENERGY,0)
            good_s=request(rows,SHIELDS,0)
            positive("independent-plans-same-field",(good_e,request(rows,ENERGY,MAX)),mode="dual")
            positive("independent-plans-two-fields",(good_s,good_e),mode="dual")
            positive("tracked-two-field-plan",(good_s,good_e),program=fault,category="tracked_success")
            positive("tracked-independent-plan",(good_e,request(rows,ENERGY,MAX)),mode="dual",
                     program=fault,category="tracked_success")

            for key in ("flight.entry.energy","flight.entry.shields","flight.ticks","launcher.weapon_random",
                        "launcher.frame","launcher.shot_sequence","launcher.free_slots.0",
                        "launcher.bolts.0.pilot_shot","flight.pilot.flags","flight.pilot.lives",
                        "flight.pilot.inventory.secondary_ammo.1","launcher.warning.elapsed",
                        "flight.ship.position.0","palette.palette.0","items.removed.count"):
                typ,val=rows[key]
                refusal(f"locked/{key}",((key,typ,raw_value(typ,val),"1"),),"LOCKED")
            for key in ("derived.flight_time","recipe.radius","observation.pilot_radius",
                        "gate.robot_ai","launcher.primary","launcher.secondary"):
                refusal(f"excluded/{key}",((key,"i32","0","1"),),"NON_AUTHORITY")
            for key in ("flight.pilot.energy.0","Flight.pilot.energy","items.removed.99.id","x"*129):
                refusal(f"unknown/{key}",((key,"i32","0","1"),),"NOT_FIELD")
            refusal("wrong-type",(request(rows,ENERGY,0,typ="u32"),),"TYPE")
            refusal("stale",(request(rows,ENERGY,0,old=str(old_e-1)),),"STALE")
            refusal("noncanonical-old",(request(rows,ENERGY,0,old="0"+str(old_e)),),"STALE")
            refusal("no-op",(request(rows,ENERGY,old_e),),"REDUNDANT")
            refusal("shield-no-op",(request(rows,SHIELDS,old_s),),"REDUNDANT")
            for value,status in (("-1","VALUE"),("-2147483648","VALUE"),("6553601","VALUE"),
                                 ("2147483647","VALUE"),("99999999999999999999","VALUE"),
                                 ("-0","SYNTAX"),("+1","SYNTAX"),("01","SYNTAX"),("1.0","SYNTAX"),
                                 ("1e0","SYNTAX"),("0x10","SYNTAX"),("1 ","SYNTAX"),(" 1","SYNTAX"),
                                 ("","SYNTAX"),("true","SYNTAX"),("１","SYNTAX")):
                refusal(f"value/{value!r}",(request(rows,ENERGY,value),),status)
            refusal("duplicate",(good_e,request(rows,ENERGY,MAX)),"DUPLICATE")
            refusal("late-stale",(good_e,request(rows,SHIELDS,0,old=str(old_s-1))),"STALE")
            refusal("late-range",(good_e,request(rows,SHIELDS,MAX+1)),"VALUE")
            refusal("late-type",(good_e,request(rows,SHIELDS,0,typ="i64")),"TYPE")
            refusal("late-locked",(good_e,request(rows,"flight.entry.energy",0)),"LOCKED")
            refusal("late-no-op",(good_e,request(rows,SHIELDS,old_s)),"REDUNDANT")
            refusal("early-range",(request(rows,SHIELDS,MAX+1),good_e),"VALUE")
            refusal("empty-plan",(),"EXTENT")
            refusal("three-changes",(good_s,good_e,request(rows,ENERGY,MAX)),"EXTENT")
            refusal("plan-alloc-failure",(good_e,),"MEMORY",mode="fault",program=fault,category="tracked_failure")
            refusal("two-field-alloc-failure",(good_s,good_e),"MEMORY",mode="fault",program=fault,category="tracked_failure")
            p,lines,head,r=invoke(f"{profile}/api",data,basis,"api",(),"api",fault)
            actual,end=section(lines,1,b"SOURCE")
            need(p.returncode==0 and head==["API_OK"] and end==len(lines) and actual==field_rows(rows),
                 "API/invalid internal prospective view controls")
            compared_source_rows+=len(rows)
            r["source_sha256"]=sha(actual); statuses["API_OK"]+=1
            need(path.read_bytes()==basis,"registered basis changed")

        need(sha(args.evidence.read_bytes())==EVIDENCE_SHA,"evidence changed")
        expected={"retained_inspection":166,"retained_plan":166,
                  "inherited_legal_inspection":6,"inherited_legal_plan":6,
                  "invalid_source":240,"lookup":38,"new_plan":22,"new_refusal":110,
                  "tracked_success":4,"tracked_failure":4,"api":2}
        need(all(counts[k]==v for k,v in expected.items()),"inherited scope mismatch")
        report={"scope":"registered A/P immutable inspection and in-memory edit plan only",
                "evidence_sha256":EVIDENCE_SHA,"verified_entries":len(sums),
                "compiler":subprocess.check_output([args.cc,"--version"],text=True).splitlines()[0],
                "sanitizers":args.sanitize,"leak_detection_disabled":args.sanitize and
                    "detect_leaks=0" in os.environ.get("ASAN_OPTIONS","").split(":"),
                "counts":dict(counts),"statuses":dict(statuses),"inspection_roles":dict(roles),
                "inspected_rows":inspected_rows,"compared_source_rows":compared_source_rows,
                "compared_preview_rows":compared_preview_rows,
                "plan_owned_allocation_bytes":{"min":min(plan_sizes),"max":max(plan_sizes),
                    "scope":"requested plan object only; immutable source retained, not cloned"},
                "source_sha256":{f:sha((ROOT/f).read_bytes()) for f in SOURCES},"cases":cases}
        if args.report:
            args.report.write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
        print(json.dumps({k:v for k,v in report.items() if k!="cases"},indent=2))


if __name__=="__main__":
    main()
