#!/usr/bin/env python3
"""Verify pinned historical findings without executing DOS or processing saves."""
import argparse
from hashlib import sha1
from pathlib import Path
import subprocess

REVISION = "f6fb1c30a06725b403dfa7db4b251ecea1c3efc1"
BLOBS = {
    "FIREBALL.C": "8dcc41ebacbeb04e8ae41509917326d725779b84",
    "LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
    "OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "POLYOBJ.C": "9776ff78dd36a92e6e13c41cad607da45a70ada0",
    "POWERUP.C": "d28b300527063ab5170b2d694f3ea2f33791c67a",
    "WALL.C": "1112ebf08c652a60a7de5b42269fd1e0400de4f9",
    "WALL.H": "a2520988bda01a011d64565356276f25c4c0969e",
}


def source_checks(root):
    data = {}
    for name, digest in BLOBS.items():
        b = (root / "MAIN" / name).read_bytes()
        assert sha1(f"blob {len(b)}\0".encode() + b).hexdigest() == digest, name
        data[name] = b.decode("latin-1").splitlines()
    count = 0

    def anchors(name, first, last, *parts):
        nonlocal count
        s = " ".join(" ".join(data[name][first-1:last]).split())
        for part in parts:
            i = s.find(part)
            assert i >= 0, (name, first, last, part)
            s = s[i+len(part):]
            count += 1

    # EXP-01: declared ownerless effect and reached robot filter.
    anchors("FIREBALL.C", 1259, 1274, "object_create_badass_explosion( NULL",
            "i2f(4)", "i2f(20)", "i2f(50)", "-1")
    anchors("FIREBALL.C", 152, 195, "if (objnum < 0 )", "if (maxdamage > 0)",
            "obj0p->type==OBJ_ROBOT", "Objects[parent].type",
            "Objects[parent].id", "vm_vec_dist_quick", "object_to_object_visibility")
    # EXP-02: ordinary callback return followed by a second terminal check.
    anchors("OBJECT.C", 1917, 1996, "obj->lifeleft -= FrameTime",
            "case CT_POWERUP", "case CT_WEAPON:", "Laser_do_weapon_sequence(obj)",
            "if (obj->lifeleft < 0 )", "OF_SHOULD_BE_DEAD",
            "Weapon_info[obj->id].damage_radius", "explode_badass_weapon(obj)",
            "if (obj->type == OBJ_NONE || obj->flags&OF_SHOULD_BE_DEAD)")
    anchors("LASER.C", 911, 920, "if (obj->lifeleft < 0 )",
            "OF_SHOULD_BE_DEAD", "Weapon_info[obj->id].damage_radius",
            "explode_badass_weapon(obj)", "return;")
    anchors("FIREBALL.C", 274, 303, "object_create_explosion_sub",
            "if (objp != NULL)", "create_smart_children", "return rval",
            "object *explode_badass_weapon", "digi_link_sound_to_object",
            "return object_create_badass_explosion")
    # EXP-03: exact-zero effect condition vs generic negative retirement.
    anchors("POWERUP.C", 194, 216, "void do_powerup_frame",
            "if (obj->lifeleft <= 0)", "object_create_explosion",
            "digi_link_sound_to_object")
    # DW-05: admission and reserve assumptions independent of scheduler.
    anchors("WALL.H", 108, 108, "#define MAX_DOORS 50")
    anchors("WALL.C", 462, 466, "ActiveDoors[Num_open_doors]",
            "d->time = 0", "Num_open_doors++", "Assert( Num_open_doors < MAX_DOORS )")
    anchors("WALL.C", 561, 565, "i<Num_open_doors", "ActiveDoors[i] = ActiveDoors[i+1]",
            "Num_open_doors--")
    anchors("WALL.C", 628, 635, "WALL_DOOR_WAITING", "ActiveDoors[Num_open_doors].time")
    # Audit-only evidence: not a statement of adverse route reachability.
    anchors("LASER.C", 314, 324, "while (Objects[highest_parent].type == OBJ_WEAPON)",
            "parent_num", "parent_type", "parent_signature")
    anchors("LASER.C", 946, 967, "track_goal", "track_track_goal")
    anchors("OBJECT.C", 640, 652, "bm_ptrs[10]", "i<pm->n_textures",
            "draw_polygon_model")
    anchors("POLYOBJ.C", 537, 560, "po->simpler_model", "po = &Polygon_models",
            "if (alt_textures)", "i<po->n_textures", "alt_textures[i]")
    anchors("FIREBALL.C", 808, 844, "case OBJ_ROBOT:",
            "obj_create(OBJ_ROBOT, objp->contains_id",
            "Robot_info[ObjId[objp->contains_type]]")
    return count


def abstract_checks():
    # Requested-event and predicate ledger only; no original object updates.
    cases = 0
    for remaining, radius, normal_return, expected in (
        (-1, 1, True, 2), (-1, 1, False, 1), (-1, 0, True, 0),
        (0, 1, True, 0), (1, 1, True, 0),
    ):
        requested = int(remaining < 0 and radius != 0)
        requested += int(normal_return and remaining < 0 and radius != 0)
        assert requested == expected
        cases += 1
    for values, expected in (((1, 0, -1), 2), ((1, -1), 1), ((1, 0), 1)):
        requests = 0
        for remaining in values:
            requests += int(remaining <= 0)
            if remaining < 0:
                break
        assert requests == expected
        cases += 1
    # Reserve requirement 0 <= active < capacity, not a game-level witness.
    for count, expected in ((0, True), (48, True), (49, True), (50, False)):
        assert (0 <= count < 50) == expected
        cases += 1
    # Environmental source has no parent role; a robot filter must not need
    # a real parent identity to classify this case.
    for parent_status, may_read in (("absent", False), ("live", True)):
        assert (parent_status == "live") == may_read
        cases += 1
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--source", type=Path)
    source.add_argument("--source-files", type=Path)
    args = parser.parse_args()
    if args.source:
        head = subprocess.check_output(
            ["git", "-C", str(args.source), "rev-parse", "HEAD"], text=True).strip()
        assert head == REVISION, head
    anchors = source_checks(args.source or args.source_files)
    cases = abstract_checks()
    print(f"PASS: {len(BLOBS)} pinned blobs, {anchors} ordered anchors, {cases} abstract checks")


if __name__ == "__main__":
    main()
