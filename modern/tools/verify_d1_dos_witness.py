#!/usr/bin/env python3
"""Verify pinned DOS site/ABI evidence and run the independent C89 witness.

Supply exact historical and reference-build trees separately. No game assets,
DOS executable, source modifications, network or third-party Python packages.
"""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import tempfile

HISTORICAL = {
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/FVI.C": "b80747581e13ce2c2af220b410a66d2cd896d925",
    "MAIN/FVI.H": "9072a48d9807be59597367b6133def832e4e8498",
    "MAIN/MAKEFILE": "4712289fa8a1065d2c1c40aa140e01f9f6761ddf",
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
    "VECMAT/VECMAT.H": "af173a6e46e2526ed8bf15abb08509b9bb9a6299",
}
REFERENCE = {
    "tools/build_dos.py": "3472979923dc1907bb45ae4ab05bacc369901323",
    "tools/dos_abi_check.c": "2d793eaffb7a019e0d543524199dd194166179ca",
    "docs/building.md": "8302d806d92381666b08cd75f91333175c3d36fb",
}


def read_tree(root, expected):
    result = {}
    for path, digest in expected.items():
        data = (root / path).read_bytes()
        actual = hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()
        if actual != digest:
            raise ValueError(f"{path}: expected {digest}, got {actual}")
        result[path] = data.decode("latin-1").splitlines()
    return result


# Exact lines anchor the proposed sites; the full blob identity is checked first.
# All tokens below describe existing operations, not proposed replacements.
AI = {
    998: "fq.p0", 1000: "find_point_seg(", 1003: "*pos =",
    1005: "move_towards_segment_center(", 1010: "Believed_player_pos",
    1011: "F1_0/4", 1012: "objp-Objects", 1013: "NULL",
    1014: "FQ_TRANSWALL | FQ_CHECK_OBJS", 1016: "find_vector_intersection(",
    1018: "Hit_data.hit_pnt", 1019: "Hit_data.hit_seg",
    1021: "Players[Player_num].objnum", 1022: "vm_vec_dot(",
    1024: "Overall_agitation << 9", 1026: "return 2", 1029: "return 1",
    1033: "return 0",
}
FVI = {
    14: "NEW_FVI_STUFF 1", 502: "find_plane_line_intersection(",
    504: "return IT_NONE", 547: "*t1 =", 554: "*t2 =", 556: "return 1",
    581: "return check_line_to_face(", 593: "return check_line_to_face(",
    611: "check_line_to_line(", 615: "move_t<0", 648: "vm_vec_scale_add(newp",
    676: "mag_d == 0", 678: "*intp = *p0", 679: "int_dist<sphere_rad",
    707: "*intp = *p0", 711: "vm_vec_scale_add(intp", 720: "return int_dist",
    848: "check_vector_to_sphere_1(", 853: "MAX_SEGS_VISITED 100",
    855: "short segs_visited", 857: "int fvi_nest_count",
    881: "find_vector_intersection(", 890: "fvi_hit_seg = -1",
    891: "fvi_hit_side = -1", 893: "fvi_hit_object = -1",
    899: "get_seg_masks(", 901: "HIT_BAD_P0", 902: "*fq->p0",
    903: "fq->startseg", 904: "hit_side = hit_data->hit_object = 0",
    905: "hit_side_seg = -1", 907: "return hit_data->hit_type",
    910: "segs_visited[0]", 912: "n_segs_visited=1", 914: "fvi_nest_count = 0",
    916: "hit_seg2 = fvi_hit_seg2", 918: "hit_type = fvi_sub(",
    920: "hit_seg2!=-1", 921: "hit_seg = hit_seg2",
    923: "find_point_seg(", 928: "hit_seg = fvi_hit_seg2",
    930: "hit_seg == -1", 938: "new_hit_type = fvi_sub(",
    940: "new_hit_seg2 != -1", 941: "hit_seg = new_hit_seg2",
    942: "hit_pnt = new_hit_pnt", 947: "FQ_GET_SEGLIST",
    949: "hit_data->n_segs++", 954: "hit_data->n_segs = i+1",
    990: "= hit_type", 991: "= hit_pnt", 992: "= hit_seg",
    993: "= fvi_hit_side", 994: "= fvi_hit_side_seg", 995: "= fvi_hit_object",
    996: "= wall_norm", 1001: "return hit_type",
    1022: "int fvi_sub(", 1037: "cur_nest_level = fvi_nest_count",
    1041: "stackavail()", 1047: "FQ_GET_SEGLIST", 1049: "*n_segs=1",
    1053: "fvi_nest_count++", 1056: "FQ_CHECK_OBJS",
    1082: "check_vector_to_object(", 1084: "if (d)", 1085: "d < closest_d",
    1086: "fvi_hit_object = objnum", 1089: "closest_hit_point = hit_point",
    1095: "rad = 0", 1099: "startmask = get_seg_masks", 1102: "endmask =",
    1104: "centermask = masks.centermask", 1135: "startmask & bit",
    1136: "special_check_line_to_face(", 1143: "check_line_to_face(",
    1149: "if (face_hit_type)", 1155: "WALL_IS_DOORWAY(",
    1157: "WID_FLY_FLAG", 1159: "WALL_IS_DOORWAY(",
    1162: "wid_flag & WID_FLY_FLAG", 1164: "check_trans_wall(",
    1169: "save_wall_norm = wall_norm", 1170: "save_hit_objnum=fvi_hit_object",
    1175: "newsegnum =", 1177: "n_segs_visited", 1179: "i==n_segs_visited",
    1182: "segs_visited[n_segs_visited++]", 1184: "MAX_SEGS_VISITED",
    1187: "sub_hit_type = fvi_sub(", 1189: "sub_hit_type != HIT_NONE",
    1193: "d < closest_d", 1196: "closest_hit_point = sub_hit_point",
    1198: "hit_seg = sub_hit_seg", 1203: "i<temp_n_segs",
    1210: "wall_norm = save_wall_norm", 1211: "fvi_hit_object = save_hit_objnum",
    1216: "wall_norm = save_wall_norm", 1217: "hit_none_seg = sub_hit_seg",
    1224: "hit_none_n_segs = temp_n_segs", 1234: "d < closest_d",
    1236: "closest_hit_point = hit_point", 1237: "HIT_WALL",
    1240: "get_side_normal(", 1242: "wall_norm = seg->sides",
    1247: "hit_seg = startseg", 1249: "fvi_hit_seg2 = startseg",
    1257: "fvi_hit_seg = hit_seg", 1258: "fvi_hit_side =", 1259: "fvi_hit_side_seg =",
    1273: "quit_looking:", 1279: "*intp = *p1", 1280: "*ints = hit_none_seg",
    1292: "*n_segs=0", 1296: "*intp = closest_hit_point",
    1299: "*ints = fvi_hit_seg2", 1301: "*ints = hit_none_seg",
    1303: "*ints = hit_seg", 1308: "return hit_type",
}


def check_sites(sources, reference):
    tables = [
        (sources["MAIN/AI.C"], AI), (sources["MAIN/FVI.C"], FVI),
        (sources["MAIN/MAKEFILE"], {42: "/l=dos4g", 45: "wcc386", 117: "wcc386"}),
        (sources["FIX/FIX.H"], {72: "typedef long fix"}),
        (sources["VECMAT/VECMAT.H"], {156: "typedef struct vms_vector", 157: "fix x,y,z"}),
        (sources["MAIN/FVI.H"], {83: "MAX_FVI_SEGS 100", 86: "struct fvi_info",
                               105: "struct fvi_query", 109: "short thisobjnum"}),
        (reference["tools/build_dos.py"], {14: "f6fb1c30", 15: '"-zp1"',
                                          142: "wcc386", 151: "dos_abi_check.c",
                                          169: "system dos4g"}),
        (reference["tools/dos_abi_check.c"], {17: "sizeof(short) == 2",
          18: "sizeof(int) == 4", 19: "sizeof(long) == 4", 20: "sizeof(void *) == 4",
          21: "sizeof(struct packing_probe) == 5", 24: "sizeof(vms_vector) == 12"}),
        (reference["docs/building.md"], {134: "-bt=dos -mf -3r -zp1"}),
    ]
    total = 0
    for lines, anchors in tables:
        for line, token in anchors.items():
            if token not in lines[line - 1]:
                raise ValueError(f"source anchor failed at {line}: {token!r}")
            total += 1
    print(f"Source: {len(sources) + len(reference)} exact blobs, {total} anchors", flush=True)


def abi_source(sources, packed):
    # Extract declarations only from exact local original headers. No game
    # source is distributed here. Strip historical C++ comments for C89.
    def extract(path, start, end):
        return "\n".join(re.sub(r"//.*", "", line)
                         for line in sources[path][start - 1:end])

    types = "\n".join([
        extract("FIX/FIX.H", 72, 72),
        extract("VECMAT/VECMAT.H", 156, 158),
        extract("MAIN/FVI.H", 83, 83),
        extract("MAIN/FVI.H", 86, 96),
        extract("MAIN/FVI.H", 105, 112),
    ])
    checks = [
        ("sizeof(char)", 1), ("sizeof(short)", 2), ("sizeof(int)", 4),
        ("sizeof(long)", 4), ("sizeof(void *)", 4), ("sizeof(fix)", 4),
        ("sizeof(vms_vector)", 12), ("sizeof(fvi_info)", 448),
        ("sizeof(fvi_query)", 26 if packed else 28),
    ]
    for structure, field_offsets in [
        ("fvi_info", dict(hit_type=0, hit_pnt=4, hit_seg=16, hit_side=20,
                         hit_side_seg=24, hit_object=28, hit_wallnorm=32,
                         n_segs=44, seglist=48)),
        ("fvi_query", dict(p0=0, p1=4, startseg=8, rad=12, thisobjnum=16,
                          ignore_obj_list=18 if packed else 20,
                          flags=22 if packed else 24)),
    ]:
        checks.extend((f"offsetof({structure}, {field})", offset)
                      for field, offset in field_offsets.items())
    lines = ["#include <stddef.h>", types]
    lines.extend(f"typedef char check_{i}[({expression} == {expected}) ? 1 : -1];"
                 for i, (expression, expected) in enumerate(checks))
    return "\n".join(lines) + "\n", len(checks)


def run(args):
    subprocess.run([str(x) for x in args], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--historical", type=Path, required=True)
    parser.add_argument("--reference", type=Path, required=True)
    parser.add_argument("--cc", default="gcc", help="GCC executable (supports -m32)")
    args = parser.parse_args()
    sources = read_tree(args.historical, HISTORICAL)
    reference = read_tree(args.reference, REFERENCE)
    check_sites(sources, reference)
    probe = Path(__file__).with_name("probe_d1_dos_witness.c").resolve()
    flags = [args.cc, "-std=c89", "-pedantic-errors", "-Wall", "-Wextra", "-Werror"]
    with tempfile.TemporaryDirectory(prefix="d1-dos-witness-") as tmp:
        tmp = Path(tmp)
        for packed in (True, False):
            source, checks = abi_source(sources, packed)
            path = tmp / "abi.c"
            path.write_text(source, encoding="ascii")
            obj = tmp / "abi.o"
            run([*flags, "-m32", "-ffreestanding",
                 "-fpack-struct=1" if packed else "-fpack-struct=4",
                 "-c", path, "-o", obj])
            # ELF class, byte order, machine (little-endian i386).
            image = obj.read_bytes()
            if image[:6] != b"\x7fELF\x01\x01" or image[18:20] != b"\x03\x00":
                raise ValueError("not a 32-bit little-endian i386 object")
            print(f"ABI model: {checks} checks, {'packed' if packed else 'aligned'} i386", flush=True)
        for extra in (["-O2"], ["-O1", "-g", "-fsanitize=undefined",
                              "-fno-sanitize-recover=all"]):
            exe = tmp / "witness"
            run([*flags, *extra, "-DWITNESS_TEST", probe, "-o", exe])
            run([exe])
        obj = tmp / "witness.o"
        run([*flags, "-O2", "-m32", "-ffreestanding", "-fpack-struct=1",
             "-DWITNESS_GCC_FREESTANDING", "-c", probe, "-o", obj])
        image = obj.read_bytes()
        if image[:6] != b"\x7fELF\x01\x01" or image[18:20] != b"\x03\x00":
            raise ValueError("not a 32-bit little-endian i386 witness object")
        print("Witness: packed freestanding i386 object compiled (not Watcom/DOS)")
    print("PASS: no game execution or instrumentation performed")


if __name__ == "__main__":
    main()
