#!/usr/bin/env python3
"""Build a detached original/diagnostic pair and verify actual FVI boundary records.

Never edits the supplied Win64 or DOS checkout. Only a temporary generated
translation unit contains the added observation calls. No assets required.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile
from verify_d1_input_time_state import WIN64_BLOBS, require, source_check

HERE = Path(__file__).resolve().parent
WIN_FILES = {p: WIN64_BLOBS[p] for p in (
    "src/core/d1_collision.cpp", "src/core/d1_collision.h",
    "src/core/fixed_math.cpp", "src/core/fixed_math.h",
    "src/core/fixed_vector.cpp", "src/core/fixed_vector.h",
    "src/core/d1_effects.h", "src/core/d1_sine_table.h", "src/core/d1_acos_table.h",
    "tests/collision_fixtures.h", "src/core/d1_robot_ai.cpp",
    "src/core/d1_homing.cpp", "src/core/d1_reactor.cpp",
)}
DOS_FILES = {
    "MAIN/FVI.C": "b80747581e13ce2c2af220b410a66d2cd896d925",
    "MAIN/FVI.H": "9072a48d9807be59597367b6133def832e4e8498",
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
    "MAIN/PHYSICS.C": "604b1fbc8448004ef84a8854af2d1d0951a66397",
}
DOS_ANCHORS = {
    "MAIN/FVI.C": [(899, "get_seg_masks"), (907, "return"), (910, "segs_visited[0]"),
                   (918, "fvi_sub("), (923, "find_point_seg"), (930, "hit_seg == -1"),
                   (938, "fvi_sub("), (942, "hit_pnt = new_hit_pnt"),
                   (948, "FVI_SEGS"), (951, "FQ_GET_SEGLIST"), (990, "hit_type"),
                   (993, "fvi_hit_side"), (996, "wall_norm"), (1057, "seg->objects"),
                   (1082, "check_vector_to_object"), (1085, "d < closest_d"),
                   (1095, "rad = 0"), (1099, "startmask"), (1102, "endmask"),
                   (1129, "entry_seg"), (1136, "special_check_line_to_face"),
                   (1143, "check_line_to_face"), (1159, "WALL_IS_DOORWAY"),
                   (1162, "WID_FLY_FLAG"), (1164, "FQ_TRANSPOINT"),
                   (1177, "n_segs_visited"), (1184, "MAX_SEGS_VISITED"),
                   (1187, "fvi_sub("), (1193, "d < closest_d"),
                   (1203, "i<temp_n_segs"), (1210, "wall_norm = save_wall_norm"),
                   (1234, "d < closest_d"), (1276, "HIT_NONE"), (1280, "hit_none_seg")],
    "MAIN/FVI.H": [(78, "HIT_NONE"), (80, "HIT_OBJECT"), (81, "HIT_BAD_P0"),
                    (99, "FQ_CHECK_OBJS"), (100, "FQ_TRANSWALL"),
                    (101, "FQ_TRANSPOINT"), (102, "FQ_GET_SEGLIST")],
    "MAIN/AI.C": [(1010, "Believed_player_pos"), (1011, "F1_0/4"),
                   (1016, "find_vector_intersection"), (1021, "HIT_OBJECT"),
                   (1024, "field_of_view")],
    "MAIN/LASER.C": [(436, "rad"), (441, "find_vector_intersection"),
                      (442, "hit_seg"), (467, "0x10"), (472, "find_vector_intersection"),
                      (476, "HIT_NONE")],
    "MAIN/PHYSICS.C": [(597, "disable_new_fvi_stuff"), (728, "fq.p0"), (740, "FQ_GET_SEGLIST")],
}
# Insertion sites are after the pinned line number. No historical or
# Win64 implementation text is distributed; only the additional calls.
# Emit exclusively existing, initialized locals; do not evaluate callbacks.
AFTER = {
    20: '#include "d1_inner_fvi_probe.h"',
    387: 'dmr_fvi::emit("visit", {segment,entry,radius,static_cast<dmr_fvi::I>(visited.size()),path!=nullptr});',
    390: 'dmr_fvi::emit("masks", {segment,initial.faces,initial.center,final.faces,final.center});',
    403: 'dmr_fvi::emit("object", {segment,static_cast<dmr_fvi::I>(i),moving_radius,o.radius,distance,nearest});',
    406: 'dmr_fvi::hit("object_selected",result,visited.size(),exhausted,path?static_cast<dmr_fvi::I>(path->size()):-1);',
    418: 'dmr_fvi::emit("face", {segment,side,face,(initial.faces&bit)!=0,point[0],point[1],point[2],open_child});',
    424: 'dmr_fvi::emit("gate", {segment,side,face,child});',
    429: 'dmr_fvi::emit("descend", {segment,child,static_cast<dmr_fvi::I>(visited.size())});',
    431: 'dmr_fvi::hit("child_result",next,visited.size(),exhausted,path?static_cast<dmr_fvi::I>(next_path.size()):-1);',
    436: 'dmr_fvi::hit("child_selected",result,visited.size(),exhausted,path?static_cast<dmr_fvi::I>(path->size()):-1);',
    456: 'dmr_fvi::hit("wall_selected",result,visited.size(),exhausted,path?static_cast<dmr_fvi::I>(path->size()):-1);',
    507: 'dmr_fvi::emit("point_query", {segment,start[0],start[1],start[2],end[0],end[1],end[2]});',
    510: 'dmr_fvi::hit("point_first",hit,search.visited.size(),search.exhausted,-1);',
    529: 'dmr_fvi::emit("robot_caller", {static_cast<dmr_fvi::I>(contacts.size()),melee});',
    576: 'dmr_fvi::emit("query", {segment,start[0],start[1],start[2],end[0],end[1],end[2],radius,doors!=nullptr,path!=nullptr,objects?static_cast<dmr_fvi::I>(objects->size()):-1,ignored?static_cast<dmr_fvi::I>(ignored->size()):-1,walls!=nullptr,transwall,melee});',
    581: 'dmr_fvi::hit("first",hit,search.visited.size(),search.exhausted,path?static_cast<dmr_fvi::I>(path->size()):-1);',
    605: 'dmr_fvi::hit("located",hit,search.visited.size(),search.exhausted,path?static_cast<dmr_fvi::I>(path->size()):-1);',
    611: 'dmr_fvi::emit("retry", {point_search.radius,static_cast<dmr_fvi::I>(point_search.visited.size()),point_search.melee});',
    612: 'dmr_fvi::hit("retry_result",point_hit,point_search.visited.size(),point_search.exhausted,path?static_cast<dmr_fvi::I>(path->size()):-1);',
    618: 'dmr_fvi::hit("retry_applied",hit,point_search.visited.size(),point_search.exhausted,path?static_cast<dmr_fvi::I>(path->size()):-1);',
}
# Log paths that otherwise return immediately, preserving the original
# condition and return value; these wrappers have no new predicate.
BEFORE = {
    466: 'dmr_fvi::hit("visit_result",result,visited.size(),exhausted,path?static_cast<dmr_fvi::I>(path->size()):-1);',
    631: 'dmr_fvi::hit("final",hit,search.visited.size(),search.exhausted,path?static_cast<dmr_fvi::I>(path->size()):-1);',
}
# Additional entry/exit guards on original lines, without re-evaluating
# Contains or any geometry. Insert into existing one-line bodies.
INLINE = {
    427: ('exhausted=true;', 'dmr_fvi::emit("exhausted", {segment,child,static_cast<dmr_fvi::I>(visited.size())}); exhausted=true;'),
    432: ('return {};', '{ dmr_fvi::emit("visit_abort", {segment,child}); return {}; }'),
    530: ('return false;', 'dmr_fvi::emit("robot_guard", {}); return false;'),
    579: ('return {HitType::Invalid', 'dmr_fvi::emit("bad_start", {segment}); return {HitType::Invalid'),
    622: ('return {HitType::Invalid', 'dmr_fvi::emit("invalid_result", {search.exhausted,hit.segment}); return {HitType::Invalid'),
}
WIN_ANCHORS = {
    "src/core/d1_collision.cpp": [(387, "{"), (390, "GetMasks"), (403, "o.radius"),
        (406, "HitType::Object"), (418, "EdgeHit"), (424, "}"), (429, "visited.push_back"),
        (431, "Visit(child"), (436, "result=next"), (456, "mine.Contains"), (507, "point ray"),
        (510, "search.Visit"), (529, "sweep"), (530, "contacts.empty"),
        (576, "{"), (579, "Contains(start"), (581, "search.Visit"), (605, "}"),
        (611, "Search point_search"), (612, "point_search.Visit"), (618, "}"),
        (427, "exhausted=true"), (432, "exhausted"), (466, "return result"), (622, "hit.segment<0"),
        (631, "return hit"), (404, "distance<nearest"), (434, "Magnitude"),
        (442, "visited_count<next_path.size"), (534, "hit.object==0"),
        (521, "0x10"), (546, "Intersect(start"), (555, "Intersect(start")],
    "src/core/d1_robot_ai.cpp": [(399, "RobotMuzzle"), (405, "RobotSight"), (409, "ObserveSight")],
    "src/core/d1_homing.cpp": [(98, "ObjectVisible"), (167, "ObjectVisible")],
    "src/core/d1_reactor.cpp": [(113, "ReactorSight"), (119, "RobotMuzzle")],
}


def instrument(original, target):
    lines = original.read_text(encoding="utf-8").splitlines()
    out = []
    for n, line in enumerate(lines, 1):
        if n in BEFORE:
            out.append(BEFORE[n])
        if n in INLINE:
            a, b = INLINE[n]
            require(line.count(a) == 1, f"guard site {n}")
            # Existing single-line unbraced guard must remain one guarded block.
            at = line.index(a)
            if n == 530:
                line = line[:at] + "{ " + line[at:].replace(a, b) + " }"
            else:
                line = line[:at] + line[at:].replace(a, b)
        out.append(line)
        if n in AFTER:
            out.append(AFTER[n])
    target.write_text("\n".join(out) + "\n", encoding="utf-8")


def run_pair(win, compiler, tmp):
    original = win / "src/core/d1_collision.cpp"
    diagnostic = tmp / "collision_diagnostic.cpp"
    instrument(original, diagnostic)
    common = [compiler, "-std=c++17", "-O1", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
              "-I", str(HERE), "-I", str(win/"src"), "-I", str(win/"src/core"),
              "-I", str(win/"tests"), str(HERE/"probe_d1_win64_inner_fvi.cpp"),
              str(win/"src/core/fixed_math.cpp"), str(win/"src/core/fixed_vector.cpp")]
    results = []
    for label, src in (("original", original), ("diagnostic", diagnostic)):
        binary = tmp / label
        subprocess.run(common + [str(src), "-o", str(binary)], check=True)
        p = subprocess.run([str(binary)], check=True, capture_output=True, text=True)
        results.append(p)
    require(results[0].stdout == results[1].stdout, "instrumentation changes public outcomes")
    require(not results[0].stderr, "unexpected uninstrumented trace")
    return results[1].stdout, results[1].stderr


def parse(trace):
    cases = {}
    for line in trace.splitlines():
        case, event, *args = line.split("\t")
        require(event != "overflow", f"{case}: incomplete trace")
        cases.setdefault(case, []).append((event, tuple(map(int, args))))
    return cases


def public_records(text):
    rows = {}
    for line in text.splitlines():
        case, kind, *args = line.split("\t")
        require(case not in rows, f"{case}: duplicate public record")
        rows[case] = (kind, tuple(map(int, args)))
    return rows


def validate(rows, cases):
    checks = 0

    def check(ok, label):
        nonlocal checks
        require(ok, label)
        checks += 1

    def events(case, event):
        return [v for k, v in cases[case] if k == event]

    def sole(case, event):
        e = events(case, event)
        require(len(e) == 1, f"{case}: expected single {event}")
        return e[0]

    def expected_hit(kind, z, nz, seg, side_seg=-1, side=-1, obj=-1,
                     trans=0, texel=0, path=()):
        return ("hit", (kind, 0, 0, z, 0, 0, nz, seg, side_seg, side,
                        obj, trans, texel, len(path), *path))

    # From the constructed axial geometry: adjacent faces at z=20,60,100;
    # p1 at z=40 or 80; raw radius Q/4. Known compatibility witnesses
    # are explicit pinned observations, not the desired repaired behavior.
    q = 65536
    expected = {name: ("value", value) for name, value in {
        "empty_contacts": (0,0,0), "inactive_pilot": (0,0,0),
        "clear_guess": (1,0,0), "pilot_hit": (1,0,0), "blocker": (0,0,0),
        "tied_blocker": (0,0,0), "tied_inactive": (1,0,0),
        "closed": (0,1,0), "transparent": (1,1,0), "homing_transparent": (1,1,0),
        "muzzle_closed": (-1,1,0), "muzzle_open": (1,0,0),
        "invalid_start": (0,0,0), "reactor": (0,0,0),
    }.items()}
    expected.update({
        "transparent_pixel": expected_hit(0,40*q,0,1,texel=1),
        "physical_clear_path": expected_hit(0,80*q,0,2,path=(0,1,2)),
        "physical_wall_path": expected_hit(1,100*q-q//4,-q,2,2,4,path=(0,2)),
        "invalid_physical_path": expected_hit(2,40*q,0,0),
        "large_radius_retry": expected_hit(1,20*q,-q,0,0,4,path=(0,)),
        "mixed_retry": expected_hit(1,10*q,-q,0,0,4,path=(0,)),
        "tie_order_ab": expected_hit(3,35*q-9*q//4,0,1,obj=1),
        "tie_order_ba": expected_hit(3,35*q-9*q//4,0,1,obj=1),
        "visit_cap": expected_hit(2,0,0,0),
        "point_trace": expected_hit(0,80*q,0,2),
    })
    check(rows.keys() == cases.keys() == expected.keys(), "fixture case inventory")
    for case, row in expected.items():
        check(rows[case] == row, f"{case}: public record")
    for case in expected:
        # Distinguish an observed caller guard, a direct point trace, and an
        # actual Intersect entry for every selected fixture.
        if case not in ("empty_contacts", "inactive_pilot", "point_trace", "visit_cap"):
            check(len(events(case,"query"))==1, f"{case}: actual query entry")
    for case in ("empty_contacts", "inactive_pilot"):
        check([n for n,_ in cases[case]] == ["robot_caller","robot_guard"],
              f"{case}: no inner query")
    for case in ("invalid_start", "invalid_physical_path"):
        check(sole(case,"bad_start") == (0,) and not events(case,"visit")
              and not events(case,"final"), f"{case}: early return")
    for case, kind, obj in (("clear_guess",0,-1), ("pilot_hit",3,0),
            ("blocker",3,1), ("tied_blocker",3,1), ("tied_inactive",3,0),
            ("transparent",3,0), ("closed",1,-1)):
        final = sole(case,"final")
        check((final[0],final[10]) == (kind,obj), f"{case}: actual inner kind/identity")
        check(rows[case][1][0] == int(kind==0 or (kind==3 and obj==0)),
              f"{case}: actual caller accepts returned result")
    for case in ("tied_blocker", "tie_order_ab", "tie_order_ba"):
        a,b = events(case,"object")
        check((a[1],b[1]) == (1,0) and a[4]==b[4]==b[5] and a[4]>0,
              f"{case}: reverse order and exact tie")
        chosen = sole(case,"object_selected")
        check(chosen[10]==1, f"{case}: first tie wins")
    check(sole("blocker","child_result")[10]==0
          and not events("blocker","child_selected")
          and sole("blocker","final")[10]==1, "losing recursive hit")
    check(sole("pilot_hit","first")[7]==-1 and sole("pilot_hit","located")[7]==1,
          "membership recovery for object result")
    check(sole("closed","face")[-1]==-1 and sole("closed","gate")[-1]==-1
          and not events("closed","descend"), "closed gate")
    check(sole("transparent","face")[-1]==-1 and sole("transparent","gate")[-1]==1
          and len(events("transparent","descend"))==1, "transparent wall gate")
    for case,radius,flag,contacts in (("pilot_hit",q//4,1,1),
            ("homing_transparent",16,1,-1), ("muzzle_open",0,1,0),
            ("transparent_pixel",q//4,0,-1), ("reactor",0,1,2)):
        e = sole(case,"query")
        check((e[7],e[13],e[10]) == (radius,flag,contacts), f"{case}: actual query profile")
    check([o[3] for o in events("reactor","object")] == [9*q//4,2*q],
          "reactor contact radius only enlarged in first room")
    for case in ("physical_clear_path", "physical_wall_path", "point_trace"):
        check([v[0] for v in events(case,"visit")] == [0,1,2], f"{case}: actual visits")
    check(sole("physical_wall_path","first")[13]==1
          and sole("physical_wall_path","final")[13]==2, "path differs from visited sequence")
    check(not events("point_trace","query") and not events("point_trace","retry")
          and sole("point_trace","point_first")[7]==2, "distinct point wrapper")
    for case, kind, z in (("large_radius_retry",1,20*q), ("mixed_retry",0,10*q)):
        first, located, retry, result, applied, final = [
            sole(case,e) for e in ("first","located","retry","retry_result","retry_applied","final")]
        check(first[0]==1 and first[3]==-40*q and first[7]==-1 and located==first,
              f"{case}: unresolved first result")
        check(retry==(0,1,0) and result[0]==kind and result[3]==z and result[7]==0,
              f"{case}: actual zero-radius retry")
        check(applied==final and final[0]==1 and final[3]==z and final[7]==0
              and final[6]==-q and final[8:11]==(0,4,-1),
              f"{case}: mixed-field assembly")
        check([x[2] for x in events(case,"visit")]==[60*q,0], f"{case}: two passes")
    check([v[0] for v in events("visit_cap","visit")]==list(range(99)),
          "actual 99-room visited prefix")
    check(sole("visit_cap","exhausted") == (98,99,99)
          and len(events("visit_cap","visit_abort"))==98
          and sole("visit_cap","point_first")[12]==1, "algorithmic cap, not missing diagnostic data")
    # All positive candidate selections have the observed strict distance gate;
    # independently compare full public hit records with the final inner record
    # where a normal finalized Intersect result actually exists.
    for case, stream in cases.items():
        for j, (name, value) in enumerate(stream):
            if name=="object_selected":
                prev_name, prev = stream[j-1]
                check(prev_name=="object" and prev[4]!=0 and prev[4]<prev[5]
                      and value[10]==prev[1], f"{case}: selected object predicate")
        if rows[case][0]=="hit" and events(case,"final"):
            f = sole(case,"final")
            check(f[:11]==rows[case][1][:11], f"{case}: full public hit matches final")
    return checks


def rejection_controls(rows, traces):
    # Mutations are data-only; never execute corrupt simulation conditions.
    variants = [
        ("empty_contacts","robot_guard",None),
        ("pilot_hit","final",(0,)*14),
        ("tied_blocker","object_selected",None),
        ("closed","gate",(0,4,0,1)),
        ("physical_wall_path","first",None),
        ("mixed_retry","retry_result",(1,)*14),
        ("visit_cap","exhausted",None),
        ("transparent","query",None),
    ]
    for case, event, replacement in variants:
        modified = dict(traces)
        modified[case] = [(n,v if n!=event else replacement) for n,v in traces[case]
                          if n!=event or replacement is not None]
        try:
            validate(rows, modified)
        except (ValueError, KeyError, IndexError):
            continue
        raise ValueError(f"contradictory observation accepted: {case}/{event}")
    return len(variants)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--win64", required=True, type=Path)
    parser.add_argument("--dos", required=True, type=Path)
    parser.add_argument("--compiler", default="g++")
    parser.add_argument("--output", type=Path, help="optional new directory for the raw fixture results")
    args = parser.parse_args()
    win, dos = args.win64.resolve(), args.dos.resolve()
    files1, anchors1 = source_check(win, WIN_FILES, WIN_ANCHORS)
    files2, anchors2 = source_check(dos, DOS_FILES, DOS_ANCHORS)
    print(f"PASS {files1+files2} exact source blobs, {anchors1+anchors2} source anchors")
    with tempfile.TemporaryDirectory(prefix="dmr-fvi-") as directory:
        public, trace = run_pair(win, args.compiler, Path(directory))
    cases = parse(trace)
    rows = public_records(public)
    checks = validate(rows, cases)
    rejected = rejection_controls(rows, cases)
    print(f"PASS {checks} actual observation checks; {rejected} contradictory-record controls")
    if args.output:
        args.output.mkdir(parents=True, exist_ok=False)
        (args.output/"public.tsv").write_text(public)
        (args.output/"trace.tsv").write_text(trace)
    print(public, end="")
    print(f"PASS ordinary/diagnostic public records agree; {len(trace.splitlines())} inner events")


if __name__ == "__main__":
    main()
