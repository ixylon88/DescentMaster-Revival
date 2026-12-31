#!/usr/bin/env python3
"""Read-only comparison of original I0/I1 and four later I1 replay processes.

Checks manifest claims, actual saved projections, declared host action schedules
and exact trace equivalence classes. It does not execute game data or infer an
instrumentation timing effect from unaligned host delays.
"""
import argparse
import ast
from collections import Counter
import csv
from io import BytesIO, StringIO
import json
from pathlib import Path, PurePosixPath
import re
from tempfile import TemporaryDirectory
from zipfile import BadZipFile

from verify_d1_runtime_evidence import (
    RUNS, EXPERIMENT, archive_members, blob, decode_trace, i0, i1,
    manifest, player_position, records, sha, verify_pinned,
)
from verify_d1_retail_bonus_pair import PLAYER, require
from verify_d1_retail_respawn import read_state, reactor

REPLAY_EXPERIMENT = "01ef2ff74fb410b65e70b702272f0219043c19e6"
RUNNER_BLOB = "6c24ad72de9aa3eb7e3f6e099d73b0eb57bc3b3f"
SHARED = {"DOS4GW.EXE", "DESCENT.CFG", "DESCENT.HOG", "DESCENT.PIG", "COMPARE.PLR", "COMPARE.SG0"}
HEADER = ("run", "level", "difficulty", "lives", "score", "level_kills", "total_kills",
          "segment", "game_time", "level_time", "energy", "shields", "x", "y", "z")
STAGES = ("start", "choose", "pilot", "restore", "level", "flight", "hall", "save",
          "abort", "menuquit", "quit", "end")
KEYS = {87:"w", 67:"c", 291:"f2", 73:"i", 256:"esc", 257:"enter", 264:"down", 265:"up"}
BOUNDARY = dict(status="complete_boundary_witness", records=19, level=1, frame=11,
                robot_slot=8, robot_signature=8, fallback=1, passes=1, native_kind=1,
                reported_segment_unqualified=8, caller=0)


def relative_links(witness):
    links = {}
    for name, digest in witness["baseline_link_inputs_sha256"].items():
        parts = PurePosixPath(name).parts
        require(parts.count("baseline") == 1 and ".." not in parts, "invalid baseline link path")
        relative = "/".join(parts[parts.index("baseline"):])
        require(relative.startswith(("baseline/obj/", "baseline/lib/")) and relative not in links
                and re.fullmatch(r"[a-f0-9]{64}", digest), "invalid or duplicate link identity")
        links[relative] = digest
    return links


def build_comparison(old, new):
    before, after = [records(m, "I0/RESULT.json") for m in (old, new)]
    sources = [records(m, "I0/SOURCE.json") for m in (old, new)]
    witnesses = [records(m, "I0/WITNESS.json") for m in (old, new)]
    require(before["experiment_commit"] == EXPERIMENT and after == dict(before, experiment_commit=REPLAY_EXPERIMENT),
            "replay build result relation differs")
    require(sources[0]["source_commit"] == EXPERIMENT and
            sources[1] == dict(sources[0], source_commit=REPLAY_EXPERIMENT), "replay source relation differs")
    require({k:v for k,v in witnesses[0].items() if k != "baseline_link_inputs_sha256"} ==
            {k:v for k,v in witnesses[1].items() if k != "baseline_link_inputs_sha256"},
            "replay witness build relation differs")
    left, right = map(relative_links, witnesses)
    require(set(left) == set(right) and len(left) == 83, "baseline link names differ")
    changed = sum(left[k] != right[k] for k in left)
    require(changed == 82, "unexpected link digest relation")
    print("PASS reported executable digests unchanged; 83 normalized link names,"
          " 82 different input digests, one same; underlying build files absent")
    return after


def original_route(data):
    """Project the original private interactive transcript into action tokens.

    No JS execution. Unknown statements in the selected execution groups fail
    closed; setup/capture commands outside those groups are not timing tokens.
    """
    s = data.decode("utf-8")
    initial = re.findall(r"await wait\((\d+)\);ci\.pause\(\);void 0", s)
    require(len(initial) == 1 and "await shot('start')" in s, "original start group")
    require(re.search(r"await getFile\('COMPARE\.SG0'\)", s) is not None, "original start readback missing")
    result = [["start", initial[0]]]
    for line in s.splitlines():
        if not line.startswith("ci.resume();"):
            continue
        match = re.fullmatch(r"ci\.resume\(\);(.*);ci\.pause\(\);await shot\('([a-z]+)'\)", line)
        require(match is not None, "unknown original input group")
        statements, step = match.groups()
        tokens = []
        for cmd in statements.split(";"):
            tap = re.fullmatch(r"await tap\((\d+)(?:,(\d+)(?:,(\d+))?)?\)", cmd)
            wait = re.fullmatch(r"await wait\((\d+)\)", cmd)
            if tap:
                key, hold, gap = tap.groups()
                require(int(key) in KEYS, "unknown original key")
                tokens.append(f"{KEYS[int(key)]}:{hold or '90'}:{gap or '170'}")
            elif wait:
                tokens.append(wait[1])
            elif cmd == "ci.sendKeyEvent(342,true)":
                tokens.append("+alt")
            elif cmd == "ci.sendKeyEvent(342,false)":
                tokens.append("-alt")
            elif cmd == 'await getFile("COMPARE.SG1")':
                tokens.append("read")
            else:
                raise ValueError("unknown original input token")
        # Runner uses the session parser's default 90 hold / 170 gap shorthand
        # only for individual keys; canonicalize both sides below.
        result.append([step, " ".join(tokens)])
    require(tuple(x[0] for x in result) == STAGES, "original route stages")
    return result


def normalized_route(route):
    require(isinstance(route, list) and all(isinstance(x, list) and len(x)==2 and
            all(isinstance(v, str) for v in x) for x in route), "route shape")
    require(tuple(x[0] for x in route) == STAGES, "route stages")
    def normalize(word):
        return word + ":90:170" if word in KEYS.values() else word
    return [[step, " ".join(normalize(w) for w in words.split())] for step,words in route]


def runner_route(path):
    data = path.read_bytes()
    require(blob(data) == RUNNER_BLOB, "wrong Win64 runner blob")
    match = re.search(r"const route = (\[.*?\]);", data.decode("utf-8"), flags=re.S)
    require(match is not None, "runner route absent")
    return normalized_route(ast.literal_eval(match[1]))


def end_row(label, data):
    state = read_state(data, 1, 2, 285)
    seg, x, y, z = player_position(data, state)
    return (label,1,2,state["lives"],state["score"],state["level_kills"],
            state["total_kills"],seg,state["game_time"],state["time_level"],
            state["energy"],state["shields"],x,y,z), state


def table(m, rows):
    reader = csv.reader(StringIO(m["I1/Endstaende.tsv"].decode("utf-8")), delimiter="\t")
    require(tuple(next(reader)) == HEADER, "endpoint header")
    require([(r[0],*map(int,r[1:])) for r in reader] == rows, "endpoint table mismatch")


def replay(old, new, build, pinned, tmp, route):
    common = new["I1/COMPARE.SG0"]
    require(common == old["I1/COMPARE.SG0"], "cross-series common save differs")
    initial_row, initial = end_row("start", common)
    rows, states, traces = [initial_row], {}, {}
    for label in RUNS:
        prefix = "I1/"+label+"/"
        instrumented = label.startswith("wit")
        role = "witness" if instrumented else "baseline"
        exe = "DESCWIT.EXE" if instrumented else "DESCREF.EXE"
        start = manifest(new[prefix+"start.sha256"])
        require(start == manifest(old[prefix+"start.sha256"]) and
                set(start) == SHARED|{exe} and start[exe] == build[role+"_sha256"] and
                start["COMPARE.SG0"] == sha(common), "cross-series input/executable digest differs")
        require(new[prefix+"session.conf"] == old[prefix+"session.conf"], "cross-series config differs")
        require(normalized_route(records(new,prefix+"inputs.json")) == route, "reported replay route differs")
        require(new[prefix+"STATUS.TXT"].strip() == b"OK", "replay exit status")
        nodes = records(new,prefix+"post.json")["nodes"]
        sizes = {n["name"]:n["size"] for n in nodes}
        require(len(sizes) == len(nodes) and set(start) <= sizes.keys() and
                not ({"DESCREF.EXE","DESCWIT.EXE"}-{exe}) & sizes.keys(), "unexpected drive listing")
        required = ["COMPARE.SG0","COMPARE.SG1","STATUS.TXT"] + (["D1WIT.TSV"] if instrumented else [])
        for name in required:
            actual = common if name == "COMPARE.SG0" else new[prefix+name]
            require(sizes.get(name) == len(actual), "drive readback length differs")
        require(("D1WIT.TSV" in sizes) == (prefix+"D1WIT.TSV" in new) == instrumented,
                "reference contamination or missing trace")
        for stage in ("level","flight","hall","end"):
            require(new[prefix+stage+".png"].startswith(b"\x89PNG\r\n\x1a\n"), "invalid PNG header")
        data = new[prefix+"COMPARE.SG1"]
        require(data[PLAYER:PLAYER+9] == common[PLAYER:PLAYER+9], "pilot mismatch")
        row, state = end_row(label,data)
        require(row[1:8] == (1,2,3,0,0,0,12), "unexpected saved milestone")
        rows.append(row)
        states[label] = state
        if instrumented:
            trace = new[prefix+"D1WIT.TSV"]
            require(decode_trace(trace,pinned,tmp)==BOUNDARY, "replay selected boundary differs")
            traces[label]=trace
    table(new, rows)
    print("PASS replay four endpoint projections, dual trace decoding, exact shared start/config,"
          " 12 equal declared host input groups")
    return rows, initial, states, traces


def summarize(old, new, old_rows, new_rows, initial, new_states, new_traces):
    traces = {("initial",label):old["I1/"+label+"/D1WIT.TSV"] for label in ("wit1","wit2")}
    traces.update({("replay",label):value for label,value in new_traces.items()})
    records_by_run = {k:v.decode("ascii").splitlines() for k,v in traces.items()}
    varying = {i for i in range(21) if len({v[i] for v in records_by_run.values()})>1}
    require(varying=={2,9},"unexpected varying selected boundary rows")
    require(traces["initial","wit1"] == traces["replay","wit2"] and
            len(set(traces.values()))==3, "unexpected exact trace equivalence classes")
    context = [list(map(int,r[2].split("\t"))) for r in records_by_run.values()]
    target = [list(map(int,r[9].split("\t"))) for r in records_by_run.values()]
    require({v[7] for v in context}=={199664,199666,199667} and
            {v[8] for v in context}=={2854,2855} and {v[7] for v in target}=={-30903,-30902,-30901},
            "unexpected trace field variation")
    print("PASS four complete traces, three distinct byte strings; initial wit1 == replay wit2;"
          " only context/target rows vary; game-time range 3 raw, frame-time 1, target y 2")
    old_states = {l:read_state(old["I1/"+l+"/COMPARE.SG1"],1,2,285) for l in RUNS}
    states = {(batch,l):p for batch,s in (("initial",old_states),("replay",new_states)) for l,p in s.items()}
    # Slot/signature/type/id identity, not full object state nor runtime liveness.
    def persistent(p):
        return {(slot,*o[:3]) for slot,o in p["objects"].items() if o[1] in (2,3,7,9)}
    base = persistent(initial)
    require(Counter(o[2] for o in base)=={2:39,3:2,7:24,9:1},"unexpected retained object categories")
    for p in states.values():
        require(persistent(p)==base and reactor(p,285)==reactor(initial,285), "retained object identity differs")
        require(p["flags"]==initial["flags"]==0 and p["passengers"]==p["rescued"]==0 and
                p["energy"]==initial["energy"], "player progress differs")
    first = old_states["ref1"]
    # Independent saved-object record projection; fireballs are transient records, not history.
    def without_fireballs(p):
        return {s:o for s,o in p["objects"].items() if o[1] != 1}
    require(all(without_fireballs(p)==without_fireballs(first) for p in states.values()),
            "non-fireball selected object projection differs")
    counts = [sum(o[1]==1 for o in p["objects"].values()) for p in states.values()]
    require(counts.count(1)==7 and counts.count(2)==1 and
            sum(o[1]==1 and bool(o[4]&2) for o in new_states["wit2"]["objects"].values())==1,
            "unexpected transient snapshot relation")
    print("PASS 66 persistent identities in all eight endpoints; seven single-fireball records,"
          " one with a second pending-deletion record")
    all_rows = old_rows[1:]+new_rows[1:]
    refs = [r for r in all_rows if r[0].startswith("ref")]
    wits = [r for r in all_rows if r[0].startswith("wit")]
    def span(rows,i):
        values=[r[i] for r in rows]
        return min(values),max(values)
    def diff(rows,i):
        return rows[1][i]-rows[0][i],rows[3][i]-rows[2][i]
    for i, label in ((8,"game time"),(11,"shield"),(12,"x"),(13,"y"),(14,"z")):
        print(label,"reference span",span(refs,i),"witness span",span(wits,i),
              "initial pair deltas",diff(old_rows[1:],i),"replay pair deltas",diff(new_rows[1:],i))
    require(span(refs,8)==(598327,601326) and span(wits,8)==(594531,601403) and
            diff(old_rows[1:],8)==(-1049,-5053) and diff(new_rows[1:],8)==(3076,-5110),
            "unexpected time relation")
    require(span(refs,11)==(5744210,5744362) and span(wits,11)==(5743201,5744221),
            "unexpected shield relation")
    a,b=old_rows[2],new_rows[4]
    require(a[8:]!=b[8:],"identical selected trace incorrectly implies equal end snapshot")
    print("Equal complete trace but later delta time/HP raw",b[8]-a[8],b[11]-a[11])
    print("Observation only: 4 reference + 4 witness processes, unaligned native ticks;"
          " not a statistical non-interference or timing-overhead proof")


def negative_controls(old,new,build,pinned,tmp,route):
    def reject(fn, expected):
        try:
            fn()
        except ValueError as exc:
            require(expected in str(exc),"wrong negative rejection: "+str(exc))
        else:
            raise AssertionError("accepted negative: "+expected)
    target="I1/ref1/"
    reject(lambda: replay(old,dict(new,**{target+"session.conf":b"wrong"}),build,pinned,tmp,route),
           "cross-series config differs")
    vals=records(new,target+"inputs.json")
    vals[5][1]="w:2171:520"
    reject(lambda: replay(old,dict(new,**{target+"inputs.json":json.dumps(vals).encode()}),build,pinned,tmp,route),
           "reported replay route differs")
    reject(lambda: replay(old,dict(new,**{target+"D1WIT.TSV":new["I1/wit1/D1WIT.TSV"]}),build,pinned,tmp,route),
           "reference contamination")
    reject(lambda: replay(old,dict(new,**{"I1/COMPARE.SG0":new[target+"COMPARE.SG1"]}),build,pinned,tmp,route),
           "cross-series common save differs")
    altered=records(new,"I0/WITNESS.json")
    first=next(iter(altered["baseline_link_inputs_sha256"]))
    altered["baseline_link_inputs_sha256"][first]="bad"
    reject(lambda: build_comparison(old,dict(new,**{"I0/WITNESS.json":json.dumps(altered).encode()})),
           "invalid or duplicate link identity")
    # Current decoder must reject truncation before invoking pinned subprocess.
    import verify_d1_dos_ai_witness as decoder
    truncated=tmp/"truncated.tsv"
    truncated.write_bytes(new["I1/wit1/D1WIT.TSV"][:-4])
    reject(lambda: decoder.parse(truncated),"missing complete last line")
    print("PASS six negative controls")


def contact_sheet(m, path):
    from PIL import Image, ImageDraw
    width,height=320,220
    sheet=Image.new("RGB",(width*4,height*4),"white")
    draw=ImageDraw.Draw(sheet)
    for row,label in enumerate(RUNS):
        for col,stage in enumerate(("level","flight","hall","end")):
            name=f"I1/{label}/{stage}.png"
            with Image.open(BytesIO(m[name])) as img:
                img.thumbnail((width,height-20))
                sheet.paste(img.convert("RGB"),(col*width,row*height+20))
                draw.text((col*width+4,row*height+3),label+"/"+stage,fill="black")
    sheet.save(path)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--original",type=Path,required=True)
    parser.add_argument("--replay",type=Path,required=True)
    parser.add_argument("--pinned-tools",type=Path,required=True)
    parser.add_argument("--win64-runner",type=Path,required=True)
    parser.add_argument("--negative-controls",action="store_true")
    parser.add_argument("--private-contact-sheet",type=Path)
    args=parser.parse_args()
    try:
        verify_pinned(args.pinned_tools)
        old,new=(archive_members(p) for p in (args.original,args.replay))
        require((len(old),len(new))==(63,48),"archive member count")
        print("PASS 63 + 48 manifest payloads")
        with TemporaryDirectory() as td:
            tmp=Path(td)
            first_build=i0(old,args.pinned_tools,tmp)
            old_rows=i1(old,first_build,args.pinned_tools,tmp,285)
            build=build_comparison(old,new)
            route=normalized_route(original_route(old["I1/Eingaben.txt"]))
            require(route==runner_route(args.win64_runner),"pinned runner route differs")
            new_rows,initial,states,traces=replay(old,new,build,args.pinned_tools,tmp,route)
            summarize(old,new,old_rows,new_rows,initial,states,traces)
            if args.negative_controls:
                negative_controls(old,new,build,args.pinned_tools,tmp,route)
        if args.private_contact_sheet:
            contact_sheet(new,args.private_contact_sheet)
    except (ValueError, KeyError, OSError, BadZipFile) as exc:
        parser.exit(1,"FAIL: "+str(exc)+"\n")


if __name__=="__main__":
    main()
