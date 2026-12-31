#!/usr/bin/env python3
"""Read-only follow-up: private R2a retail snapshots and I0/I1 target evidence.

Does not execute archive members, inspect absent executables/resources, infer
a causal damage producer, or claim perturbation-free instrumentation.
"""
import argparse
import ast
import csv
import hashlib
import io
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from struct import unpack_from
from zipfile import BadZipFile

from inspect_d1_layout import Cursor, FIXED_END
from verify_d1_retail_bonus_pair import PLAYER, require
from verify_d1_retail_normal_handoff import archive_members, member, level_time
from verify_d1_retail_respawn import read_state, compare, fixture
import verify_d1_dos_ai_witness as decoder

PINNED = {
    "verify_d1_dos_ai_witness.py": "00ac4a1fdd4c99d335c55b153a0d6f3fdafa83a7",
    "prepare_d1_dos_ai_witness.py": "a8f6ce0ffd64ee0849f4d90a4229708d3ec0827c",
}
HISTORICAL = "f6fb1c30a06725b403dfa7db4b251ecea1c3efc1"
REFERENCE = "dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac"
RESEARCH = "6c8e276c5858486366aece2051455518288ad5e9"
EXPERIMENT = "c0657e644498c5885f1079c2cbc84ac1bd9c4e89"
RUNS = ("ref1", "wit1", "ref2", "wit2")


def sha(data):
    return hashlib.sha256(data).hexdigest()


def blob(data):
    return hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()


def player_position(data, state):
    slot = unpack_from("<i", data, PLAYER+16)[0]
    rec = state["objects"].get(slot)
    require(rec is not None and rec[1] == 4 and not rec[4] & 3, "not a live player slot")
    count, start = Cursor(data, FIXED_END).counted(350, 264)
    require(0 <= slot < count, "player slot outside table")
    return rec[3], *unpack_from("<iii", data, start+slot*264+18)


def robots(state):
    return {(slot, *rec[:3]) for slot, rec in state["objects"].items() if rec[1] == 2}


def respawn_observation(before, after, d, segments, slots, score_delta, lost):
    # Independently supplied score increment and lost snapshot identities;
    # reject unexpected changes rather than silently relaxing quiet comparison.
    require(score_delta >= 0 and before["score"]+score_delta == after["score"],
            "observed score delta differs")
    require(before["score"]//50000 == after["score"]//50000,
            "life-credit crossing outside this case")
    require(robots(before)-robots(after) == set(lost) and not robots(after)-robots(before),
            "robot snapshot loss/gain differs")
    require(after["level_kills"]-before["level_kills"] ==
            after["total_kills"]-before["total_kills"] == len(lost), "kill delta differs")
    projected = dict(before, score=before["score"]+score_delta,
                     level_kills=before["level_kills"]+len(lost),
                     total_kills=before["total_kills"]+len(lost))
    return compare(projected, after, d, segments, slots)


def r2(path, collateral, level, difficulty, segments):
    members = archive_members(path)
    c = member(members, r"C\.SG[0-9]")
    report = member(members, r"README\.txt").decode("utf-8")
    require(sha(c) in report, "common hash absent from trial report")
    print("R2a", "collateral" if collateral else "quiet", len(members), "verified member digests")
    trials = [(label, c, member(members, label+r"/R\.SG[0-9]"),
               (200, [(18,18,2,3)]) if collateral else (0, []), [20,25,34,35])
              for label in ("A","B")]
    if collateral:
        trials += [(label, member(members, "Zusatz/"+label+r"/Anker\.SG[0-9]"),
                    member(members, "Zusatz/"+label+r"/Folge\.SG[0-9]"),
                    expected, []) for label, expected in
                   (("Q", (200, [(18,18,2,3)])), ("F", (200, [(16,16,2,3)])),
                    ("N", (300, [(43,43,2,4)])))]
    for label, old, new, (delta, loss), slots in trials:
        require(old[PLAYER:PLAYER+9] == new[PLAYER:PLAYER+9], "pilot mismatch")
        b, a = (read_state(v, level, difficulty, segments) for v in (old,new))
        if collateral:
            try:
                compare(b, a, difficulty, segments, slots)
            except ValueError as exc:
                require("ledger changed: score" in str(exc), "not expected quiet rejection")
            else:
                raise ValueError("collateral wrongly passed quiet model")
        res = respawn_observation(b,a,difficulty,segments,slots,delta,loss)
        print(label, "PASS scoped", "score", b["score"], a["score"],
              "kills", b["level_kills"], a["level_kills"], "robots", len(robots(b)), len(robots(a)),
              "loss", loss, "flags", b["flags"], a["flags"], "lives", b["lives"], a["lives"],
              "energy/shields", (b["energy"],b["shields"]), (a["energy"],a["shields"]),
              "ammo", b["ammo"][5], a["ammo"][5], "time", level_time(b), level_time(a),
              "segments", player_position(old,b)[0], player_position(new,a)[0], res)
    print("Source of damage remains unobserved by the snapshots; additional Q/F/N are unpaired.")


def records(members, prefix):
    return json.loads(members[prefix].decode("utf-8"))


def manifest(data):
    vals = {}
    for line in data.decode("ascii").splitlines():
        fields = line.split("  ",1)
        require(len(fields)==2 and re.fullmatch(r"[a-f0-9]{64}",fields[0]), "invalid start manifest")
        digest, name = fields
        require(name not in vals, "duplicate start manifest entry")
        vals[name]=digest
    return vals


def verify_pinned(directory):
    for name, expected in PINNED.items():
        require(blob((directory/name).read_bytes()) == expected, "pinned decoder dependency mismatch")


def decode_trace(data, pinned, temp):
    path = temp/"D1WIT.TSV"
    path.write_bytes(data)
    expected = ast.literal_eval(subprocess.check_output(
        [sys.executable, str((pinned/"verify_d1_dos_ai_witness.py").resolve()),
         "--trace", str(path.resolve())], text=True))
    actual = decoder.parse(path)
    require(actual == expected, "current and pinned decoder differ")
    return actual


def i0(m, pinned, tmp):
    result, source, witness = (records(m, name) for name in
        ("I0/RESULT.json","I0/SOURCE.json","I0/WITNESS.json"))
    require((result["historical_commit"],result["reference_commit"],result["research_commit"],
             result["experiment_commit"]) == (HISTORICAL,REFERENCE,RESEARCH,EXPERIMENT), "source pins mismatch")
    require(source["source_commit"]==EXPERIMENT and source["upstream_commit"]==HISTORICAL
            and source["source_dirty"] is False, "source manifest mismatch")
    require(witness["historical"]==HISTORICAL and witness["reference"]==REFERENCE and
            witness["selector"]=={"level":1,"frame":0,"slot":-1}, "witness source/selector mismatch")
    require(result["status"]=="target_build_and_data_free_checks_pass" and
            result["gameplay_witness"]=="not_run" and witness["status"]=="compiled_not_run",
            "I0 status inconsistent")
    for role in ("baseline","witness"):
        require(result[role+"_sha256"] == witness[role+"_exe_sha256"], "built executable manifests differ")
        require(result["smoke_"+role]=="pass" and
                m["I0/smoke-"+role+"/STATUS.TXT"].strip()==b"EXPECTED_ERROR_EXIT" and
                b"Cannot open file DESCENT.TEX or DESCENT.TXB" in m["I0/smoke-"+role+"/SMOKE.LOG"],
                "data-free smoke status")
    require(result["baseline_sha256"]!=result["witness_sha256"], "same executable reported")
    require(result["baseline_graphics"]=="pass" and m["I0/graphics/STATUS.TXT"].strip()==b"PASS"
            and b"1990" in m["I0/graphics/GRAPHICS.LOG"], "graphics result absent")
    a,b=(records(m,"I0/"+x+"/commands.json") for x in ("I0a","I0b"))
    require(len(a)==2 and [x["exit"] for x in a]==[0,1] and "E1139" in a[1]["output"]
            and "-dD1W_SLOT=-1" in a[1]["argv"], "first build failure differs")
    require(len(b)==6 and all(x["exit"]==0 for x in b) and a[1]["argv"]==b[1]["argv"]
            and "DOS/4G executable" in b[-1]["output"], "second build log differs")
    want=records(m,"I0/synthetic/results.json")
    require(want==result["synthetic_target_fixtures"] and len(want)==5, "fixture lists differ")
    for index,row in enumerate(want):
        dec=decode_trace(m[f"I0/synthetic/case-{index}/D1WIT.TSV"],pinned,tmp)
        require(row=={"mode":index,**dec}, "synthetic trace summary differs")
        print("I0 fixture",index,dec["status"],dec["records"])
    require([x["status"] for x in want]==["complete_boundary_witness"]*3+["not_reached","incomplete"],
            "fixture outcome classes differ")
    print("I0 manifest/log/5 target traces PASS; executable and compiler bytes not present")
    return result


def i1(m, result, pinned, tmp, segments):
    c = m["I1/COMPARE.SG0"]
    configs, hashes, traces, end_rows = [],[],[],[]
    columns=("run","level","difficulty","lives","score","level_kills","total_kills",
             "segment","game_time","level_time","energy","shields","x","y","z")
    def end_row(label,data):
        state=read_state(data,1,2,segments)
        seg,x,y,z=player_position(data,state)
        return (label,1,2,state["lives"],state["score"],state["level_kills"],
                state["total_kills"],seg,state["game_time"],state["time_level"],
                state["energy"],state["shields"],x,y,z)
    end_rows.append(end_row("start",c))
    for label in RUNS:
        pref="I1/"+label+"/"
        instrumented=label.startswith("wit")
        role="witness" if instrumented else "baseline"
        exe="DESCWIT.EXE" if instrumented else "DESCREF.EXE"
        start=manifest(m[pref+"start.sha256"])
        require(start.pop(exe)==result[role+"_sha256"] and start["COMPARE.SG0"]==sha(c),
                "run executable/common identity differs")
        require(set(start)=={"DOS4GW.EXE","DESCENT.CFG","DESCENT.HOG","DESCENT.PIG","COMPARE.PLR","COMPARE.SG0"},
                "unexpected run input set")
        hashes.append(start)
        configs.append(m[pref+"session.conf"].replace(exe.encode(),b"PROGRAM.EXE"))
        require(m[pref+"STATUS.TXT"].strip()==b"OK","run did not exit normally")
        nodes={n["name"]:n["size"] for n in records(m,pref+"post.json")["nodes"]}
        require(("D1WIT.TSV" in nodes)==instrumented and
                (pref+"D1WIT.TSV" in m)==instrumented,"unexpected trace presence")
        require(nodes["COMPARE.SG1"]==len(m[pref+"COMPARE.SG1"]) and
                nodes["COMPARE.SG0"]==len(c),"saved slot length differs")
        end=m[pref+"COMPARE.SG1"]
        require(end[PLAYER:PLAYER+9]==c[PLAYER:PLAYER+9],"pilot mismatch")
        end_rows.append(end_row(label,end))
        if instrumented:
            data=m[pref+"D1WIT.TSV"]
            require(nodes["D1WIT.TSV"]==len(data),"trace length differs")
            dec=decode_trace(data,pinned,tmp)
            require(dec==ast.literal_eval(m[pref+"decode.txt"].decode()),"reported trace summary differs")
            require(dec==dict(status="complete_boundary_witness", records=19, level=1,
                              frame=11, robot_slot=8, robot_signature=8, fallback=1,
                              passes=1, native_kind=1, reported_segment_unqualified=8,caller=0),
                    "selected boundary differs")
            traces.append(data.decode("ascii").splitlines())
            print(label, dec)
    require(all(v==hashes[0] for v in hashes) and all(v==configs[0] for v in configs),
            "reported common inputs/config differ")
    reader=csv.reader(io.StringIO(m["I1/Endstaende.tsv"].decode("utf-8")),delimiter="\t")
    require(tuple(next(reader))==columns,"end row header differs")
    require([(r[0],*map(int,r[1:])) for r in reader]==end_rows,"end snapshot transcription differs")
    require(all(row[1:8]==(1,2,3,0,0,0,12) for row in end_rows[1:]),"endpoint milestone differs")
    require(len(traces[0])==len(traces[1]),"trace lengths differ")
    differences=[(i,a,b) for i,(a,b) in enumerate(zip(*traces)) if a!=b]
    require([x[0] for x in differences]==[2,9],"trace differences outside expected records")
    for i,a,b in differences:
        print("trace record", i, a, b)
    for row in end_rows:
        print("endpoint",*row)
    require(end_rows[1][8:]!=end_rows[3][8:],
            "reference endpoint variability missing")
    print("I1 four endpoint projections, seven pinned/current trace decodes total with I0, matching input manifests PASS;"
          " no internal reference observation or non-interference proof")
    return end_rows


def instrumented(path, pinned, segments):
    verify_pinned(pinned)
    m=archive_members(path)
    print("I0/I1",len(m),"member digests verified")
    with tempfile.TemporaryDirectory() as td:
        tmp=Path(td)
        result=i0(m,pinned,tmp)
        i1(m,result,pinned,tmp,segments)
        # In-memory negative controls, never mutate an evidence member on disk.
        altered=dict(m)
        altered["I1/ref1/start.sha256"]=m["I1/ref1/start.sha256"].replace(
            sha(m["I1/COMPARE.SG0"]).encode(), b"0"*64)
        try:
            i1(altered,result,pinned,tmp,segments)
        except ValueError as exc:
            require("identity differs" in str(exc),"wrong negative manifest result")
        else:
            raise AssertionError("altered common identity accepted")
        # A non-exporting reference is not equivalent to an IDLE witness.
        altered=dict(m)
        altered["I1/ref1/D1WIT.TSV"]=m["I1/wit1/D1WIT.TSV"]
        try:
            i1(altered,result,pinned,tmp,segments)
        except ValueError as exc:
            require("trace presence" in str(exc),"wrong negative presence result")
        else:
            raise AssertionError("reference trace accepted")
        path=tmp/"truncated.tsv"
        path.write_bytes(m["I1/wit1/D1WIT.TSV"][:-4])
        try:
            decoder.parse(path)
        except ValueError:
            pass
        else:
            raise AssertionError("truncated trace accepted")
        print("PASS 3 private in-memory/temporary negative controls")


def cross_inputs(quiet, collateral, target):
    reports=[archive_members(p)["README.txt"].decode("utf-8") for p in (quiet,collateral)]
    keys=("DESCENT.HOG","DESCENT.PIG")
    start=manifest(archive_members(target)["I1/ref1/start.sha256"])
    for filename in keys:
        for report in reports:
            found=re.findall(r"^([0-9a-f]{64})  "+re.escape(filename)+r"\s*$",report,re.M)
            require(found==[start[filename]],"reported cross-lane asset identity differs")
    print("Both retail reports and the instrumented run manifest agree on HOG/PIG identity; external asset bytes absent")


def self_test():
    c, r=(read_state(v,2,2,3) for v in (fixture(),fixture(True)))
    # Existing fixture contains no robot, so add one artificial snapshot witness.
    c["objects"][4]=(99,2,3,0,0)
    r=dict(r, score=400, level_kills=c["level_kills"]+1,total_kills=c["total_kills"]+1)
    lost=[(4,99,2,3)]
    respawn_observation(c,r,2,3,[2],200,lost)
    for bad,delta,ident,expected in (
        (r,201,lost,"score delta"),
        (r,200,[],"snapshot loss"),
        (dict(r,total_kills=c["total_kills"]),200,lost,"kill delta"),
        (dict(r,lives=c["lives"]),200,lost,"life debit"),
        (dict(r,flags=0),200,lost,"flags"),
        (dict(r,entry=101),200,lost,"ledger changed: entry"),
    ):
        try:
            respawn_observation(c,bad,2,3,[2],delta,ident)
        except ValueError as exc:
            require(expected in str(exc),"unexpected negative result: "+str(exc))
        else:
            raise AssertionError("accepted wrong observation")
    print("PASS artificial collateral projection and six negative controls")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    parser.add_argument("--quiet",type=Path)
    parser.add_argument("--collateral",type=Path)
    parser.add_argument("--instrumented",type=Path)
    parser.add_argument("--pinned-tools",type=Path)
    parser.add_argument("--level",type=int,default=1)
    parser.add_argument("--difficulty",type=int,default=2)
    parser.add_argument("--segments",type=int,required=False)
    args=parser.parse_args()
    try:
        if args.self_test:
            self_test()
        if args.quiet or args.collateral or args.instrumented:
            require(args.segments is not None,"independent segment count required")
        if args.quiet:
            r2(args.quiet,False,args.level,args.difficulty,args.segments)
        if args.collateral:
            r2(args.collateral,True,args.level,args.difficulty,args.segments)
        if args.instrumented:
            require(args.pinned_tools is not None,"pinned decoder directory required")
            instrumented(args.instrumented,args.pinned_tools,args.segments)
        if args.quiet and args.collateral and args.instrumented:
            cross_inputs(args.quiet,args.collateral,args.instrumented)
        require(args.self_test or args.quiet or args.collateral or args.instrumented,"no operation selected")
    except (ValueError,OSError,KeyError,BadZipFile,subprocess.CalledProcessError) as exc:
        parser.exit(1,"INCOMPLETE OR INCOMPARABLE: "+str(exc)+"\n")


if __name__=="__main__":
    main()
