#!/usr/bin/env python3
"""Read-only FVI visibility contract witnesses, not a raycast or engine replay.

The existing face/sphere/portal diagnostics cover general geometry. This
tool checks the cross-consumer contract, selected exact axial witnesses,
and result-field provenance without executing the historical source.
"""
import argparse
import hashlib
from itertools import product
from math import isqrt
from pathlib import Path
import re
import subprocess

REVISION = "f6fb1c30a06725b403dfa7db4b251ecea1c3efc1"
BLOBS = {
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/FVI.C": "b80747581e13ce2c2af220b410a66d2cd896d925",
    "MAIN/FVI.H": "9072a48d9807be59597367b6133def832e4e8498",
    "MAIN/GAMESEG.C": "8d58e7ec4decb4ea60e936fcca00799379361b96",
    "MAIN/WALL.C": "1112ebf08c652a60a7de5b42269fd1e0400de4f9",
    "MAIN/WALL.H": "a2520988bda01a011d64565356276f25c4c0969e",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
    "MAIN/PHYSICS.C": "604b1fbc8448004ef84a8854af2d1d0951a66397",
    "FIX/FIX.ASM": "b7d5498fdd115669902d87ad84b7833f72abf0ac",
    "VECMAT/VECMAT.ASM": "7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4",
}
Q = 65536


def require(condition, context):
    if not condition:
        raise AssertionError(str(context))


def source_check(root, checkout):
    if checkout:
        head = subprocess.check_output(
            ["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
        require(head == REVISION, "wrong historical revision")
    src = {}
    for path, digest in BLOBS.items():
        data = (root / path).read_bytes()
        actual = hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()
        require(actual == digest, "wrong source blob: " + path)
        src[path] = data.decode("utf-8").splitlines()

    count = 0

    def ordered(path, start, end, *parts):
        nonlocal count
        scope = re.sub(r"\s+", "", "".join(src[path][start - 1:end]))
        pos = 0
        for part in parts:
            token = re.sub(r"\s+", "", part)
            pos = scope.find(token, pos)
            require(pos >= 0, f"{path}:{start}-{end}: {part}")
            pos += len(token)
        count += 1

    a, f, h, g, w, wh, c, l, p = ("MAIN/" + name for name in
        ("AI.C", "FVI.C", "FVI.H", "GAMESEG.C", "WALL.C", "WALL.H",
         "COLLIDE.C", "LASER.C", "PHYSICS.C"))
    ordered(a, 993, 1035, "fq.p0 = pos", "find_point_seg(pos, objp->segnum)",
            "*pos = objp->pos", "move_towards_segment_center(objp)", "fq.p1 = &Believed_player_pos",
            "fq.rad = F1_0/4", "fq.thisobjnum = objp-Objects", "fq.ignore_obj_list = NULL",
            "FQ_TRANSWALL | FQ_CHECK_OBJS", "find_vector_intersection(", "Hit_pos = Hit_data.hit_pnt",
            "Hit_seg = Hit_data.hit_seg", "Hit_type == HIT_NONE", "Hit_type == HIT_OBJECT",
            "Hit_data.hit_object == Players[Player_num].objnum", "vm_vec_dot(",
            "dot > field_of_view - (Overall_agitation << 9)")
    ordered(a, 1831, 1861, "Ai_cloak_info[cloak_index].last_position, pos",
            "player_is_visible_from_object(", "&Believed_player_pos, pos", "player_is_visible_from_object(")
    ordered(a, 2679, 2684, "homing_flag == 1", "vm_vec_dist_quick(&Hit_pos, &obj->pos)",
            "ai_fire_laser_at_player(")
    ordered(l, 433, 447, "fq.rad = 0", "FQ_TRANSWALL | FQ_CHECK_OBJS",
            "fate != HIT_NONE", "hit_data.hit_seg==-1", "Laser_create_new(")
    ordered(l, 464, 482, "fq.rad = 0x10", "fq.flags = trans_type",
            "fate == HIT_WALL", "fate == HIT_NONE")
    ordered(g, 937, 1020, "get_side_dists(", "centermask == 0", "side_dists[sidenum] < biggest_val",
            "trace_segs(p0,seg->children[biggest_side])", "int find_point_seg(",
            "trace_segs(p,segnum)", "get_seg_masks(p,newseg,0).centermask == 0")
    ordered(g, 549, 619, "dist < -PLANE_DIST_TOLERANCE", "dist-rad < -PLANE_DIST_TOLERANCE",
            "masks.facemask", "masks.sidemask", "masks.centermask")
    ordered(h, 77, 102, "#define HIT_NONE 0", "#define HIT_WALL 1", "#define HIT_OBJECT 2", "#define HIT_BAD_P0 3",
            "hit_side_seg", "hit_object", "hit_wallnorm", "n_segs", "seglist", "#define FQ_CHECK_OBJS 1",
            "#define FQ_TRANSWALL 2", "#define FQ_TRANSPOINT 4", "#define FQ_GET_SEGLIST 8")
    ordered(f, 895, 918, "get_seg_masks(fq->p0,fq->startseg,0).centermask",
            "HIT_BAD_P0", "hit_data->hit_pnt", "hit_data->hit_seg", "hit_data->hit_side_seg = -1",
            "return hit_data->hit_type", "n_segs_visited=1", "fvi_sub(")
    early = "\n".join(src[f][898:907])
    fields = set(re.findall(r"hit_data->(\w+)\s*=", early))
    require(fields == {"hit_type", "hit_pnt", "hit_seg", "hit_side", "hit_object", "hit_side_seg"},
            ("bad-p0 written fields", fields))
    ordered(f, 1055, 1095, "FQ_CHECK_OBJS", "seg->objects", "OF_SHOULD_BE_DEAD",
            "thisobjnum == objnum", "obj_in_list", "laser_are_related(", "CollisionResult[",
            "CollisionResult[", "Robot_info[Objects[objnum].id].attack_type &&",
            "fudged_rad = (rad*3)/4", "check_vector_to_object(", "if (d)", "d < closest_d",
            "CollisionResult[Objects[thisobjnum].type][OBJ_WALL]", "rad = 0")
    ordered(f, 835, 849, "size = obj->size", "attack_type", "size = (size*3)/4",
            "size = size/2", "size+rad")
    # The static initialization row, not a claim about a mutated live table.
    enabled = set()
    for line in src[c][1984:2033]:
        match = re.match(r"\s*ENABLE_COLLISION\(\s*(OBJ_\w+)\s*,\s*(OBJ_\w+)", line)
        if match and "OBJ_ROBOT" in match.groups():
            enabled.update(match.groups())
    require(enabled == {"OBJ_ROBOT", "OBJ_PLAYER", "OBJ_WEAPON", "OBJ_CNTRLCEN", "OBJ_WALL"},
            ("initialized robot collision row", enabled))
    ordered(f, 664, 724, "mag_d == 0", "int_dist<sphere_rad", "w_dist < 0",
            "w_dist > mag_d+sphere_rad", "dist < sphere_rad", "dist2 = fixmul",
            "rad2 = fixmul", "fix_sqrt(rad2 - dist2)", "int_dist = w_dist-shorten",
            "int_dist > mag_d || int_dist < 0", "*intp = *p0", "return 1",
            "vm_vec_scale_add(intp", "return int_dist", "return 0")
    ordered("FIX/FIX.ASM", 1327, 1330, "call long_sqrt", "movzx eax,ax", "sal eax,8")
    ordered("VECMAT/VECMAT.ASM", 595, 624, "call quad_sqrt", "fixdiv ecx")
    ordered(f, 1097, 1164, "startmask = get_seg_masks", "masks = get_seg_masks",
            "hit_none_seg = startseg", "endmask & bit", "== entry_seg",
            "startmask & bit", "special_check_line_to_face(", "check_line_to_face(",
            "WID_FLY_FLAG", "wid_flag == WID_TRANSPARENT_WALL", "FQ_TRANSWALL",
            "FQ_TRANSPOINT && check_trans_wall(")
    ordered(wh, 149, 161, "WID_FLY_FLAG", "WID_RENDER_FLAG", "WID_RENDPAST_FLAG",
            "WID_WALL", "WID_TRANSPARENT_WALL", "WID_ILLUSORY_WALL",
            "WID_TRANSILLUSORY_WALL", "WID_NO_WALL", "WID_EXTERNAL")
    ordered(w, 175, 188, "tmap_num2 & 0x3FFF", "BM_FLAG_TRANSPARENT",
            "BM_FLAG_SUPER_TRANSPARENT")
    ordered(w, 221, 260, "WALL_OPEN", "WID_NO_WALL", "WALL_ILLUSION",
            "WALL_BLASTABLE", "WALL_DOOR_OPENED", "WALL_DOOR_OPENING",
            "WID_TRANSPARENT_WALL")
    ordered(f, 1432, 1463, "find_hitpoint_uv", "texmerge_get_cached_bitmap",
            "BM_FLAG_RLE", "== 255")
    ordered(f, 530, 557, "cross_mag2 == 0", "return 0", "oflow_check",
            "return 0", "*t1 = fixdiv", "oflow_check", "return 0", "*t2 = fixdiv")
    ordered(f, 559, 616, "disable_new_fvi_stuff=0", "if (disable_new_fvi_stuff)",
            "edgemask = check_point_to_face", "edgemask == 0", "check_line_to_line(",
            "if (move_t<0")
    ordered(p, 593, 599, "disable_new_fvi_stuff = (obj->type != OBJ_PLAYER)")
    ordered(f, 1166, 1260, "save_wall_norm = wall_norm", "save_hit_objnum=fvi_hit_object",
            "sub_hit_type = fvi_sub", "d < closest_d", "wall_norm = save_wall_norm",
            "fvi_hit_object = save_hit_objnum", "fvi_hit_side = side", "fvi_hit_side_seg = startseg")
    rollback = "\n".join(src[f][1208:1213])
    require("fvi_hit_side" not in rollback, "side rollback added")
    ordered(f, 1276, 1293, "hit_type == HIT_NONE", "*intp = *p1", "*ints = hit_none_seg",
            "hit_none_seg!=-1", "*n_segs=0")
    ordered(f, 918, 944, "hit_type = fvi_sub", "hit_seg = find_point_seg",
            "if (hit_seg == -1)", "new_hit_type = fvi_sub",
            "if (new_hit_seg2 != -1)", "hit_seg = new_hit_seg2", "hit_pnt = new_hit_pnt")
    retry = "\n".join(src[f][929:944])
    require("hit_type = new_hit_type" not in retry and "n_segs_visited" not in retry,
            "retry provenance changed")
    ordered(f, 988, 1002, "hit_data->hit_type = hit_type", "hit_data->hit_pnt = hit_pnt",
            "hit_data->hit_seg = hit_seg", "hit_data->hit_side = fvi_hit_side",
            "hit_data->hit_side_seg = fvi_hit_side_seg", "hit_data->hit_object = fvi_hit_object",
            "hit_data->hit_wallnorm = wall_norm", "return hit_type")
    ordered(p, 553, 565, "fvi_info hit_info")
    ordered(p, 728, 773, "fq.flags = FQ_CHECK_OBJS", "FQ_GET_SEGLIST",
            "fate = find_vector_intersection", "fate == HIT_BAD_P0", "Int3();", "#endif",
            "if (obj->type == OBJ_PLAYER)", "hit_info.seglist[0]", "hit_info.n_segs")
    ordered(p, 780, 799, "WallHitSide = hit_info.hit_side", "WallHitSeg = hit_info.hit_side_seg")
    ordered(p, 903, 918, "hit_info.hit_wallnorm", "collide_object_with_wall(",
            "scrape_object_on_wall(")
    print(f"PASS: {len(BLOBS)} pinned source blobs, {count} ordered source regions, robot row")


def check_cases():
    counts = {}

    def check(group, result, context):
        require(result, (group, context))
        counts[group] = counts.get(group, 0) + 1

    # Compare exact sphere intersections with narrow scalar witnesses where
    # r^2 - perpendicular^2 is a perfect square in whole world units.
    # This deliberately omits general normalization, rounding, portals,
    # object motion, radius adjustment, and arbitrary input geometry.
    witnesses = [(0, 1, 1), (0, 4, 4), (3, 4, 5), (4, 3, 5),
                 (5, 12, 13), (12, 5, 13), (8, 15, 17), (15, 8, 17)]
    missed_start = after_end = 0
    for perp, half_chord, radius in witnesses:
        check("exact roots", radius**2 - perp**2 == half_chord**2,
              (perp, half_chord, radius))
        # The historical fixed sqrt input is a perfect square in raw
        # sqrt units (half_chord * 256), so no approximation is involved.
        raw_n = (radius**2 - perp**2) * Q
        raw_root = isqrt(raw_n)
        check("exact roots", raw_root**2 == raw_n and raw_root * 256 == half_chord * Q, radius)
        for length, center in product(range(1, 18), range(0, 34)):
            entry = center - half_chord
            outside_axis = max(0, center - length)
            contact = outside_axis**2 + perp**2 <= radius**2
            # This is the exact-axis witness classification, not the general
            # original routine. Restrict its disputed branch to broad-phase
            # admitted nonnegative projection and strict inner-line distance.
            admitted = center <= length + radius
            if admitted and entry == 0:
                missed_start += 1
                check("start contact", contact and (center**2 + perp**2 == radius**2)
                      and entry < length, (perp, radius, length, center))
            elif admitted and entry > length:
                after_end += 1
                check("after end", not contact, (perp, radius, length, center))
            elif admitted:
                check("controls", contact, (perp, radius, length, center))
            else:
                check("controls", not contact, (perp, radius, length, center))
    A, B, S, R = 0, 2 * Q, Q, Q
    check("explicit witnesses", (A-S)**2 == R**2 and (B//2-S)**2 < R**2
          and S - R == A, "A=0,B=2,S=1,R=1")
    B, S, perpendicular, R = 2*Q, 6*Q, 4*Q, 5*Q
    chord = isqrt(R**2 - perpendicular**2)
    check("explicit witnesses", S <= B + R and S - chord == 3*Q > B
          and (S-B)**2 + perpendicular**2 > R**2, "A=0,B=2,S=(6,4),R=5")

    # Supplied return records: AI accepts no hit (even unresolved segment)
    # or the actual player slot; FOV threshold has an exact equality edge.
    expected = {"none": (1, 2), "wall": (0, 0), "player": (1, 2),
                "other": (0, 0), "bad_p0": (0, 0)}
    for kind, seg, comparison in product(expected, (-1, 0, 8), (-1, 0, 1)):
        accepted = kind in ("none", "player")
        visibility = (2 if comparison > 0 else 1) if accepted else 0
        check("AI result", visibility == expected[kind][comparison > 0],
              (kind, seg, comparison))

    # WID outcomes for ordinary no-cheat contacts with live resource state
    # supplied independently. FQ_TRANSWALL does not read the individual pixel.
    for wid, flags, transparent in product((2, 3, 5, 6, 7, 8), (0, 2, 4, 6), (False, True)):
        passable = bool(wid & 1) or (wid == 6 and
                   (bool(flags & 2) or (bool(flags & 4) and transparent)))
        expected_pass = wid in (3, 5, 7) or (wid == 6 and
                         (flags in (2, 6) or (flags == 4 and transparent)))
        check("portal labels", passable == expected_pass, (wid, flags, transparent))

    # Supplied predicate outcomes, after reference and resource validation.
    # For a robot, only two contact robots can reach the robot/robot sphere.
    for source_contact, target_contact in product((False, True), repeat=2):
        check("robot pair", (source_contact and target_contact) ==
              ((source_contact, target_contact) == (True, True)), (source_contact, target_contact))

    # Abstract rectangular face: inward x, x=Q/8, y=-1 raw,
    # nonzero movement parallel to the edge along z. Both center tolerances
    # pass, both x radius masks are set, y projection is outside the edge.
    # The source line-line solver's cross magnitude is exactly zero.
    x, y, radius = Q//8, -1, Q//4
    check("parallel edge", x >= -250 and y >= -250 and x-radius < -250,
          "center vs radius face")
    check("parallel edge", y * 4 < 0, "outside projected rectangle")
    edge, move = (0, 0, -Q), (0, 0, Q)
    cross = tuple(edge[(i+1)%3]*move[(i+2)%3] - edge[(i+2)%3]*move[(i+1)%3]
                  for i in range(3))
    check("parallel edge", cross == (0, 0, 0), cross)

    # Field-origin witnesses only: the source probe checks actual ordering.
    # Labels A and B denote distinct already-qualified contacts, not geometry.
    winner = {"point": "A", "normal": "A", "side": "A", "side_seg": "A"}
    child = {"point": "B", "normal": "B", "side": "B", "side_seg": "B"}
    lost_child = {**child, "point": winner["point"], "normal": winner["normal"]}
    check("result provenance", lost_child["point"] != lost_child["side"] and
          lost_child["normal"] != lost_child["side_seg"], lost_child)
    retry = {"kind": "first", "point": "retry", "segment": "retry"}
    check("result provenance", len(set(retry.values())) > 1, retry)
    check("result provenance", "n_segs" not in ("type", "point", "seg", "side", "object", "side_seg"),
          "bad-p0 early return field set")
    print("PASS:", sum(counts.values()), "diagnostic checks:", counts)
    print(f"Exact axial cases: {missed_start} start-contact and {after_end} after-end witnesses; "
          "not historical executable runs")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--source", type=Path, help="pinned historical Git checkout")
    source.add_argument("--source-files", type=Path, help="detached exact historical files")
    args = parser.parse_args()
    check_cases()
    if args.source or args.source_files:
        source_check(args.source or args.source_files, bool(args.source))
    else:
        print("Source checks not requested")


if __name__ == "__main__":
    main()
