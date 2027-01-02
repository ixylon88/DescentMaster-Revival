#!/usr/bin/env python3
"""Compare the C89 absolute candidate with independent retained authorities."""
import argparse
import collections
import copy
import io
import json
import math
import os
from pathlib import Path
import subprocess
import tempfile
import zipfile

import read_d1_research_save as oracle
from verify_d1_research_envelope import EVIDENCE_SHA, ROOT, archive, canon, manifest, need, sha
from verify_d1_research_delta import verify_basis_shape

SOURCES = [
    "modern/core/dms_research_envelope.h", "modern/core/dms_research_envelope.c",
    "modern/core/dms_research_stream.h", "modern/core/dms_research_delta.h",
    "modern/core/dms_research_delta.c", "modern/core/dms_research_delta_internal.h",
    "modern/core/dms_research_candidate.h", "modern/core/dms_research_candidate.c",
    "modern/tools/d1_research_candidate_probe.c",
    "modern/tools/verify_d1_research_envelope.py", "modern/tools/verify_d1_research_delta.py",
    "modern/tools/read_d1_research_save.py", "modern/tools/verify_d1_three_room_projection.py",
    "modern/tools/verify_d1_research_candidate.py",
    "modern/core/dms_research_candidate_internal.h",
    "modern/core/dms_research_hash_internal.h",
]
CORE = [SOURCES[i] for i in (1, 4, 7)]
PROBE = SOURCES[8]
ONE = 65536


def field_rows(rows):
    return "".join(f"F\t{k}\t{t}\t{str(v).lower() if t == 'bool' else v}\n"
                   for k, (t, v) in sorted(rows.items())).encode("ascii")


def retained_series(data, profile):
    stream = io.BytesIO(data)
    need(stream.readline() == f"D1-RECONSTRUCT\t1\t{profile}\n".encode(), "authority header")
    snapshots = {}
    while True:
        line = stream.readline()
        if line == b"DONE\n":
            need(not stream.read(1), "authority trailer")
            return snapshots
        need(line.startswith(b"SNAP\t") and line.endswith(b"\n"), "authority anchor")
        anchor = line[5:-1].decode("ascii")
        need(anchor not in snapshots, "duplicate anchor")
        rows = []
        while True:
            line = stream.readline()
            if line == b"END\n":
                break
            need(line.startswith(b"F\t") and line.endswith(b"\n"), "authority row")
            rows.append(line)
        snapshots[anchor] = b"".join(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence", required=True, type=Path)
    parser.add_argument("--cc", default="cc")
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    if args.report:
        need(args.report.resolve() != args.evidence.resolve() and
             not (args.report.exists() and args.report.samefile(args.evidence)), "report alias")
    raw = args.evidence.read_bytes()
    need(sha(raw) == EVIDENCE_SHA, "wrong retained exchange")
    counts, statuses = collections.Counter(), collections.Counter()
    results, series, sizes = [], {}, []
    with zipfile.ZipFile(io.BytesIO(raw)) as z, tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        sums = {}
        for line in z.read("SHA256SUMS.txt").decode("ascii").splitlines():
            digest, name = line.split("  ", 1)
            need(name not in sums and sha(z.read(name)) == digest, f"source hash: {name}")
            sums[name] = digest
        names = z.namelist()
        need(len(names) == len(set(names)) and set(names) == set(sums) | {"SHA256SUMS.txt"}, "inventory")
        flags = [args.cc, "-std=c89", "-pedantic-errors", "-Wall", "-Wextra", "-Werror", "-O2"]
        if args.sanitize:
            flags += ["-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-pie", "-no-pie"]
        exe = tmp / "probe"
        subprocess.run(flags + [str(ROOT / f) for f in (*CORE, PROBE)] + ["-o", str(exe)], check=True)
        # Instrument only allocations made by the candidate module; parser
        # and earlier field/envelope probes stay production-identical.
        obj, fault = tmp / "candidate.o", tmp / "fault-probe"
        subprocess.run(flags + ["-Dmalloc=dms_test_malloc", "-Dfree=dms_test_free",
                                "-c", str(ROOT / CORE[2]), "-o", str(obj)], check=True)
        subprocess.run(flags + ["-DDMS_TEST_ALLOCATOR", str(obj)] +
                       [str(ROOT / f) for f in (*CORE[:2], PROBE)] + ["-o", str(fault)], check=True)

        def run(label, data, basis, category, expected=None, expected_status=None,
                program=exe, extra=()):
            a,b = tmp / "input.zip",tmp / "basis.tsv"
            a.write_bytes(data); b.write_bytes(basis)
            p = subprocess.run([str(program),str(a),str(b),*extra], capture_output=True, timeout=15)
            lines=p.stdout.splitlines(keepends=True)
            head=lines[0].decode("ascii").split() if lines else []
            need(not p.stderr, f"{label}: diagnostic {p.stderr!r}")
            if expected is not None:
                phase, authority = expected
                need(p.returncode == 0 and len(head)==5 and head[0]=="CANDIDATE_ONLY" and
                     head[1:3]==[profile,phase], f"{label}: rejected: {p.stdout[:200]!r}")
                body=b"".join(lines[1:-1])
                n, allocated=map(int,head[3:])
                need(lines[-1]==b"END\n" and n==len(authority.splitlines()) and
                     body==authority, f"{label}: canonical authority differs")
                need(0<allocated<4096*240+4096, "unbounded allocation metric")
                result={"rows":n,"authority_sha256":sha(body),"allocated_bytes":allocated}
                sizes.append(allocated)
                status=head[0]
            else:
                need(p.returncode==1 and len(head)==2 and len(lines)==1 and head[0]=="REFUSE",
                     f"{label}: refusal expected: {p.returncode} {p.stdout[:250]!r}")
                status=head[1]
                if expected_status:
                    need(status==expected_status, f"{label}: expected {expected_status}, got {status}")
                result={}
            need(a.read_bytes()==data and b.read_bytes()==basis, "input mutation")
            counts[category]+=1; statuses[status]+=1
            results.append({"case":label,"category":category,"status":status,"archive_sha256":sha(data),**result})
            return result

        for profile in "AP":
            basis=z.read(f"neutral/{profile}/basis.tsv")
            verify_basis_shape(basis,profile)
            base_path=tmp/"registered.tsv"; base_path.write_bytes(basis)
            base=oracle.read_basis(base_path,profile)
            prior=z.read(f"neutral/{profile}/authority.tsv")
            for name in (f"win-final/decoded-{profile}.tsv",f"python-final/authority-{profile}.tsv",
                         f"native-external/authority-{profile}.tsv"):
                need(z.read(name)==prior, f"retained authority source differs: {name}")
            snapshots=retained_series(prior,profile)
            need(list(snapshots)==oracle.fields.itinerary(profile)[0], "retained series manifest")
            series[profile]={"authority_sha256":sha(prior),"anchors":len(snapshots),
                             "rows":sum(len(r.splitlines()) for r in snapshots.values())}
            for anchor, body in snapshots.items():
                filename=anchor+".d1research.zip"
                py=z.read(f"neutral/{profile}/archives/{filename}")
                cpp=z.read(f"win-final/disk-{profile}/{filename}")
                need(py==cpp,"writer bytes differ")
                phase,logical=oracle.decode_bytes(py,base,profile)
                need(phase==anchor and field_rows(logical)==body, "live independent Python reader differs")
                run(f"python/{profile}/{anchor}",py,basis,"positive_python",(anchor,body))
                run(f"cpp/{profile}/{anchor}",cpp,basis,"positive_cpp",(anchor,body))
            for cpp in (False,True):
                folder=f"win-final/cases-{profile}" if cpp else f"neutral/{profile}"
                for case in json.loads(z.read(folder+"/cases.json")):
                    name=folder+("/" if cpp else "/cases/")+case["file"]
                    data=z.read(name)
                    need(sha(data)==case["file_sha256"],"inherited archive hash")
                    expectation=None
                    try:
                        phase,logical=oracle.decode_bytes(data,base,profile)
                    except (ValueError,TypeError,KeyError,UnicodeError,OverflowError):
                        need(not case["accept"],name+" oracle rejected a legal case")
                    else:
                        need(case["accept"],name+" oracle accepted a negative")
                        expectation=(phase,field_rows(logical))
                        need(expectation[1]!=snapshots[phase],"legal control not different")
                    stage={"invalid bolt frontier":"RELATION","missing pending cue":"PICKUP"}.get(case["description"])
                    category=("inherited_legal" if case["accept"] else
                              "inherited_deferred_refused" if stage else "inherited_other_refused")
                    run(name+" "+case["description"],data,basis,category,expectation,stage)

            original=z.read(f"neutral/{profile}/archives/first.d1research.zip")
            with zipfile.ZipFile(io.BytesIO(original)) as f:
                good=json.loads(f.read("delta.json"))
            basis_authority=oracle.authority(base[0])
            first=oracle.apply(base[0],good)
            def scalar(d,k,typ,v):
                candidate=(typ,v)
                if candidate==basis_authority[k] and not oracle.required(k):
                    d["set"].pop(k,None)
                else:
                    d["set"][k]=[typ,v]

            # Exact phase and shape are inherited; new cases recompute
            # canonical JSON and both ZIP/manifest checks independently.
            def mutate(label,change,valid,stage=None):
                d=copy.deepcopy(good); change(d)
                delta=canon(d); data=archive(canon(manifest(profile,basis,delta)),delta)
                expected=None
                try:
                    phase,logical=oracle.decode_bytes(data,base,profile)
                except (ValueError,TypeError,KeyError):
                    need(not valid,label+": independent oracle rejected legal control")
                else:
                    need(valid,label+": independent oracle accepted negative control")
                    expected=(phase,field_rows(logical))
                    need(expected[1]!=snapshots[phase],label+": no actual change")
                run(f"{profile}/new/{label}",data,basis,"new_legal" if valid else "new_refused",expected,stage)

            def setcase(k,t,v,valid,stage=None,label=None):
                mutate(label or k,lambda d:scalar(d,k,t,v),valid,stage)

            setcase("launcher.shot_sequence","u64",2**64-1,True,label="wide-frontier")
            setcase("launcher.clock.last","i64",-2**63,True,label="wide-clock")
            setcase("flight.pilot.energy","i32",0,True,label="energy-zero")
            setcase("flight.pilot.lives","u8",4,False,"DOMAIN")
            setcase("flight.pilot.inventory.secondary_ammo.1","u16",3,False,"DOMAIN")
            setcase("flight.pilot.inventory.secondary","u8",2,False,"DOMAIN")
            setcase("launcher.factories.count","u32",1,False,"DOMAIN")
            setcase("launcher.targets.1.shields","i32",1000*ONE+1,False,"DOMAIN")
            setcase("flight.ship.position.0","i32",20*ONE,True,label="inclusive-room-boundary")
            setcase("flight.ship.position.0","i32",20*ONE+1,False,"GEOMETRY",label="outside-room")
            setcase("launcher.targets.1.motion.segment","i32",0,False,"GEOMETRY")
            setcase("launcher.muzzle_lights.7.remaining","i32",ONE+1,False,"GEOMETRY")
            setcase("launcher.targets.1.awareness.path.count","i32",32,False,"GEOMETRY")
            path="launcher.targets.1.awareness.path"
            setcase(path+".points.0.0","i32",2**31-1,True,label="inactive-path-tail")
            setcase(path+".segments.0","i32",-1,True,label="inactive-path-sentinel")
            setcase(path+".count","i32",1,True,label="active-path-valid")
            def path_state(d,point=None,index=None,seg=None):
                scalar(d,path+".count","i32",1)
                for suffix,v in ((".points.0.0",point),(".index",index),(".segments.0",seg)):
                    if v is not None: scalar(d,path+suffix,"i32",v)
            mutate("active-path-outside-room",lambda d:path_state(d,point=20*ONE+1),False,"GEOMETRY")
            mutate("active-path-invalid-room",lambda d:path_state(d,seg=-1),False,"GEOMETRY")
            mutate("active-path-invalid-cursor",lambda d:path_state(d,index=1),False,"GEOMETRY")
            setcase(path+".direction","i32",0,False,"GEOMETRY")
            setcase(path+".submode","i32",254,False,"GEOMETRY")
            setcase("launcher.muzzle_lights.7.position.0","i32",2**31-1,True,label="inactive-light-position")
            setcase("launcher.muzzle_lights.7.remaining","i32",1,False,"GEOMETRY",label="active-light-no-room")
            def active_light(d):
                scalar(d,"launcher.muzzle_lights.7.segment","i32",0)
                scalar(d,"launcher.muzzle_lights.7.remaining","i32",1)
            mutate("active-light-valid",active_light,True)
            setcase("launcher.pending_warning","u64",2**64-1,False,"RELATION")
            setcase("launcher.targets.1.awareness.danger_shot","u64",2**64-1,False,"RELATION")
            setcase("launcher.pending_alerts","u32",1,False,"RELATION")
            setcase("palette.palette.0","i32",31,False,"DOMAIN")
            def matrix(d,m):
                for i in range(3):
                    for j in range(3):
                        scalar(d,f"flight.ship.orientation.{i}.{j}","i32",m[i][j])
            lo=math.isqrt((9*ONE*ONE+9)//10)
            while 10*lo*lo<9*ONE*ONE: lo+=1
            hi=math.isqrt(11*ONE*ONE//10)
            for label,x,valid in (("norm-lower-in",lo,True),("norm-lower-out",lo-1,False),
                                  ("norm-upper-in",hi,True),("norm-upper-out",hi+1,False)):
                mutate(label,lambda d,x=x:matrix(d,[[x,0,0],[0,ONE,0],[0,0,ONE]]),valid,None if valid else "GEOMETRY")
            for sign in (-1,1):
                for dot,valid in ((ONE//10,True),(ONE//10+1,False)):
                    mutate(f"signed-dot-{sign}-{dot}",
                           lambda d,x=sign*dot:matrix(d,[[ONE,0,0],[x,ONE,0],[0,0,ONE]]),valid,
                           None if valid else "GEOMETRY")
            def swap(d):
                slots=d["replace"]["launcher.free_slots"]
                slots["2"],slots["10"]=slots["10"],slots["2"]
            mutate("numeric-free-order",swap,True)
            def pool_conflict(d):
                d["replace"]["launcher.free_slots"]["0"]=d["replace"]["launcher.bolts"]["0.slot"]
            mutate("cross-owner-slot",pool_conflict,False,"RELATION")
            def pool_short(d):
                slots=d["replace"]["launcher.free_slots"]; n=slots["count"][1]
                del slots[str(n-1)]; slots["count"][1]-=1
            mutate("pool-hole",pool_short,False,"RELATION")
            def shot_duplicate(d):
                bolts=d["replace"]["launcher.bolts"]; bolts["1.pilot_shot"]=bolts["0.pilot_shot"]
            mutate("duplicate-shot-id",shot_duplicate,False,"RELATION")
            def shot_order(d):
                bolts=d["replace"]["launcher.bolts"]
                bolts["0.pilot_shot"],bolts["1.pilot_shot"]=bolts["1.pilot_shot"],bolts["0.pilot_shot"]
            mutate("reversed-shot-id",shot_order,False,"RELATION")
            mutate("unattached-bolt-room",lambda d:d["replace"]["launcher.bolts"].update({"0.stuck_segment":["i32",0]}),
                   False,"RELATION")
            def alerts(d,reversed_order):
                scalar(d,"launcher.pending_alerts","u32",2)
                d["replace"]["launcher.alerts"]={
                    "count":["u32",2],"0.room":["u32",int(reversed_order)],"0.strength":["enum","Shot"],
                    "1.room":["u32",int(not reversed_order)],"1.strength":["enum","Wall"]}
            mutate("alert-order-valid",lambda d:alerts(d,False),True)
            mutate("alert-order-invalid",lambda d:alerts(d,True),False,"RELATION")
            def attachment(d,room):
                d["replace"]["launcher.bolts"].update({"0.weapon":["enum","Flare"],
                    "0.stuck_segment":["i32",room],"0.stuck_side":["i32",4]})
            mutate("portal-attachment",lambda d:attachment(d,0),False,"RELATION")
            mutate("solid-wall-attachment",lambda d:attachment(d,2),True)
            def bolt_burst(d,n):
                bolts=d["replace"]["launcher.bolts"]
                leaves={k[2:]:v for k,v in bolts.items() if k.startswith("0.")}
                need(len(leaves)==34,"bolt record extent")
                d["replace"]["launcher.bolts"]={
                    **{f"{i}.{key}":([typ,i] if key=="slot" else
                        [typ,i+1] if key=="pilot_shot" else [typ,val])
                       for i in range(n) for key,(typ,val) in leaves.items()},"count":["u32",n]}
            mutate("absolute-authority-budget",lambda d:bolt_burst(d,111),False,"EXTENT")
            mutate("replacement-leaf-budget",lambda d:bolt_burst(d,128),False,"EXTENT")
            mutate("rendered-prefix",lambda d:d["replace"].pop("launcher.rendered.drawn"),False,"RELATION")
            if profile=="P":
                mutate("missing-tombstone",lambda d:d["replace"].pop("items.removed"),False,"PICKUP")
                mutate("missing-key-flag",lambda d:d["set"].pop("flight.pilot.flags"),False,"PICKUP")
                mutate("missing-cue",lambda d:d["replace"].pop("feedback.sounds"),False,"PICKUP")
                mutate("wrong-cue",lambda d:d["replace"]["feedback.sounds"].update({"0":["i32",75]}),False,"PICKUP")
                mutate("incorrect-color",lambda d:d["replace"]["palette.mixed"].update({"2":["i32",14]}),False,"PICKUP")
                setcase("palette.pickup_random","u32",2,False,"PICKUP")
                setcase("feedback.message_time","i32",0,False,"PICKUP")
            else:
                setcase("palette.palette.0","i32",30,True,label="legal-A-palette")

            # Allocation-failure injection: first, early, middle, final
            # row. Success here verifies all tracked blocks are freed.
            n=len(first)
            for i in (0,1,16,n//2,n):
                run(f"{profile}/alloc/{i}",original,basis,"allocation_refused",None,"MEMORY",fault,(str(i),))
            run(f"{profile}/alloc/after-final",original,basis,"allocation_success",
                ("first",snapshots["first"]),None,fault,(str(n+1),))
            # A corrupted digest takes precedence over a provisional
            # grammar or allocation failure after the candidate exists.
            bad=archive(canon(manifest(profile,basis,canon(good))),b"not-json")
            run(f"{profile}/bad-digest",bad,basis,"new_refused",None,"DELTA_DIGEST")
            m=manifest(profile,basis,canon(good)); m["delta_sha256"]="0"*64
            bad=archive(canon(m),canon(good))
            run(f"{profile}/digest-over-allocation",bad,basis,"new_refused",None,"DELTA_DIGEST",fault,("1",))
            # Track cleanup on an oversized, otherwise well-formed overlay.
            burst=copy.deepcopy(good); bolt_burst(burst,111); delta=canon(burst)
            run(f"{profile}/alloc-cleanup-extent",archive(canon(manifest(profile,basis,delta)),delta),
                basis,"new_refused",None,"EXTENT",fault)
            need(base_path.read_bytes()==basis,"registered basis changed")

        need(sha(args.evidence.read_bytes())==EVIDENCE_SHA,"evidence changed")
        need(all(counts[k]==v for k,v in {"positive_python":83,"positive_cpp":83,
                 "inherited_legal":6,"inherited_other_refused":117,"inherited_deferred_refused":3,
                 "allocation_refused":10,"allocation_success":2}.items()),"inherited scope mismatch")
        report={"scope":"registered A/P absolute authority; not native save or editor admission",
                "evidence_sha256":EVIDENCE_SHA,"verified_entries":len(sums),"retained_series":series,
                "compiler":subprocess.check_output([args.cc,"--version"],text=True).splitlines()[0],
                "sanitizers":args.sanitize,"leak_detection_disabled":args.sanitize and
                    "detect_leaks=0" in os.environ.get("ASAN_OPTIONS","").split(":"),
                "counts":dict(counts),"statuses":dict(statuses),
                "candidate_owned_allocation_bytes":{"min":min(sizes),"max":max(sizes),
                   "scope":"sum of requested live row and candidate bytes, excludes allocator overhead and stack"},
                "source_sha256":{f:sha((ROOT/f).read_bytes()) for f in SOURCES},"cases":results}
        if args.report:
            args.report.write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
        print(json.dumps({k:v for k,v in report.items() if k!="cases"},indent=2))


if __name__=="__main__":
    main()
