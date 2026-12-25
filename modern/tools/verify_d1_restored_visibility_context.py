#!/usr/bin/env python3
"""Read-only evidence checks, not a save parser, ray tracer or engine."""
import argparse
from hashlib import sha1
from itertools import combinations
from pathlib import Path
import subprocess

REVISION = "f6fb1c30a06725b403dfa7db4b251ecea1c3efc1"
BLOBS = {
    "STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "WALL.C": "1112ebf08c652a60a7de5b42269fd1e0400de4f9",
    "WALL.H": "a2520988bda01a011d64565356276f25c4c0969e",
    "AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "FVI.C": "b80747581e13ce2c2af220b410a66d2cd896d925",
    "RENDER.C": "83d8e3e4c33ca012fd803dc96d1255f62f14b2a7",
    "LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
}


def source_checks(root):
    sources = {}
    for name, expected in BLOBS.items():
        raw = (root / "MAIN" / name).read_bytes()
        header = f"blob {len(raw)}\0".encode("ascii")
        assert sha1(header + raw).hexdigest() == expected, name
        sources[name] = raw.decode("latin-1").splitlines()
    count = 0

    def ordered(name, first, last, *fragments):
        nonlocal count
        area = " ".join(" ".join(sources[name][first-1:last]).split())
        for fragment in fragments:
            index = area.find(fragment)
            assert index >= 0, (name, first, last, fragment)
            area = area[index + len(fragment):]
            count += 1

    ordered("STATE.C", 707, 733, "fwrite( Objects,", "fwrite( Walls,",
            "fwrite( ActiveDoors,", "fwrite( Triggers,",
            "sides[j].wall_num", "sides[j].tmap_num,", "sides[j].tmap_num2")
    ordered("STATE.C", 899, 1034, "StartNewLevelSub(current_level, 0)",
            "fread( &Players[Player_num]", "Segments[segnum].objects = -1",
            "fread( Objects,", "Object_next_signature = 0",
            "obj->next = obj->prev = obj->segnum = -1",
            "if ( obj->type != OBJ_NONE )", "obj_link(i,segnum)",
            "special_reset_objects()", "Object_next_signature++",
            "fread( Walls,", "fread( ActiveDoors,", "fread( Triggers,",
            "sides[j].wall_num", "sides[j].tmap_num,", "sides[j].tmap_num2",
            "ai_restore_state( fp )")
    ordered("OBJECT.C", 1185, 1203, "obj->next = Segments[segnum].objects",
            "Segments[segnum].objects = objnum")
    ordered("GAME.C", 3969, 4046, "if (RenderFlag)", "game_render_frame()",
            "do_special_effects()", "wall_frame_process()", "triggers_frame_process()",
            "object_move_all()", "fuelcen_update_all()", "do_ai_frame_all()")
    ordered("WALL.H", 149, 211, "WID_FLY_FLAG 1", "WID_RENDPAST_FLAG 4",
            "children[(side)] == -1", "children[(side)] == -2",
            "sides[(side)].wall_num == -1", "wall_is_doorway((seg), (side))")
    ordered("WALL.C", 175, 188, "tmap_num2 & 0x3FFF",
            "BM_FLAG_TRANSPARENT", "tmap_num2 & 0x3FFF", "BM_FLAG_SUPER_TRANSPARENT")
    ordered("WALL.C", 221, 259, "type == WALL_OPEN", "type == WALL_ILLUSION",
            "type == WALL_BLASTABLE", "flags & WALL_DOOR_OPENED",
            "state == WALL_DOOR_OPENING", "return WID_TRANSPARENT_WALL",
            "check_transparency( seg, side)")
    ordered("FVI.C", 1055, 1092, "objnum=seg->objects", "OF_SHOULD_BE_DEAD",
            "thisobjnum == objnum", "CollisionResult", "attack_type",
            "check_vector_to_object", "if (d < closest_d)", "fvi_hit_object = objnum")
    ordered("FVI.C", 1155, 1165, "WALL_IS_DOORWAY", "WID_FLY_FLAG",
            "wid_flag == WID_TRANSPARENT_WALL", "FQ_TRANSWALL")
    ordered("AI.C", 1010, 1034, "Believed_player_pos", "F1_0/4",
            "FQ_TRANSWALL | FQ_CHECK_OBJS", "find_vector_intersection",
            "Hit_type == HIT_NONE", "Hit_data.hit_object == Players[Player_num].objnum")
    ordered("RENDER.C", 828, 839, "OBJ_ROBOT", "OBJ_PLAYER",
            "Ordered_rendered_object_list[Num_rendered_objects++] = objnum")
    ordered("RENDER.C", 2010, 2016, "Num_rendered_objects = 0")
    ordered("OBJECT.C", 1549, 1557, "obj_unlink(objnum)", "obj->type = OBJ_NONE",
            "obj->signature = -1", "obj_free(objnum)")
    ordered("OBJECT.C", 2034, 2046, "obj_delete_all_that_should_be_dead()")
    ordered("LASER.C", 565, 598, "Ordered_rendered_object_list[i]",
            "curobjp = &Objects[objnum]", "objnum == Players[Player_num].objnum",
            "curobjp->type == OBJ_ROBOT", "CLOAKED",
            "object_to_object_visibility", "best_objnum = objnum")
    ordered("LASER.C", 458, 483, "fq.p1 = &obj2->pos", "fq.flags = trans_type",
            "find_vector_intersection", "fate == HIT_NONE")
    # Door bookkeeping: source facts, not an instrumented execution.
    ordered("WALL.C", 581, 635, "p<d->n_parts", "d->time += FrameTime",
            "if (i >= n-1)", "ActiveDoors[i] = ActiveDoors[i+1]",
            "Num_open_doors--", "WALL_DOOR_WAITING", "ActiveDoors[Num_open_doors].time = 0")
    ordered("WALL.C", 668, 694, "front_wallnum[0]", "p<d->n_parts",
            "seg = &Segments[w->segnum]", "seg->objects", "csegp->objects")
    ordered("WALL.C", 696, 759, "p<d->n_parts", "front_wallnum[p]",
            "d->time += FrameTime", "wall_close_door(door_num)")
    ordered("WALL.C", 530, 565, "p<d->n_parts", "WALL_DOOR_CLOSED",
            "ActiveDoors[i] = ActiveDoors[i+1]", "Num_open_doors--")
    ordered("WALL.C", 948, 971, "i=0;i<Num_open_doors;i++",
            "do_door_open(i)", "do_door_close(i)", "d->time += FrameTime",
            "d->time > DOOR_WAIT_TIME")
    return count


# Evidence reduction over supplied masks, not wall-state or geometry simulation.
MASKS = (2, 3, 5, 6, 7, 8)
PASS = frozenset((3, 5, 6, 7))
BLOCK = frozenset((2, 8))


def gate(masks):
    outcomes = {bool(m & 1 or m == 6) for m in masks}
    return "unknown" if len(outcomes) != 1 else ("pass" if True in outcomes else "block")


def identity(captured, current):
    # Captured/current signatures supplied in the SAME observation lineage.
    # None denotes missing observation; absent is a known vacant slot.
    if current == "absent":
        return "absent"
    if captured is None or current is None:
        return "unknown"
    return "match" if captured == current else "different"


def witnesses():
    cases = 0
    for length in range(1, len(MASKS)+1):
        for subset in combinations(MASKS, length):
            values = set(subset)
            expected = "pass" if values <= PASS else "block" if values <= BLOCK else "unknown"
            assert gate(subset) == expected
            cases += 1
    assert gate((3, 7)) == "pass"  # illusion with unknown bitmap flags
    assert gate((2, 6)) == "unknown"  # transparency-dependent wall
    assert gate((6,)) == "pass"  # known opening state, not a pixel claim
    cases += 3
    for prior, now, result in [
        (17, 17, "match"), (17, 18, "different"),
        (17, "absent", "absent"), (None, 17, "unknown"),
        (17, None, "unknown"), (None, None, "unknown"),
        (None, "absent", "absent"),
    ]:
        assert identity(prior, now) == result
        cases += 1
    # Supplied equal strictly positive contacts in one segment; winner depends
    # on first visit. This is a label comparison, not another FVI calculation.
    player, blocker = 2, 5
    old_order, restored_order = (player, blocker), (blocker, player)
    assert old_order[0] == player and restored_order[0] != player
    cases += 1
    # Door witnesses are simple symbolic ledger facts. No level/door emulator.
    active, count = 0, 2
    assert active != count  # wrong timer destination in opening completion
    cases += 1
    expected_parts, inspected_parts = (0, 1), (0, 0)
    assert set(expected_parts) - set(inspected_parts) == {1}
    cases += 1
    # Removing a finished record changes ownership of the same array index.
    before, after = ("A", "B", "C"), ("B", "C")
    assert before[0] != after[0]  # intra-part loop retains address, not identity
    cases += 1
    assert after[1] == "C" and "B" not in after[1:]  # outer loop advances
    cases += 1
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--source", type=Path, help="pinned Git checkout")
    source.add_argument("--source-files", type=Path, help="detached exact MAIN files")
    args = parser.parse_args()
    root = args.source or args.source_files
    if args.source:
        head = subprocess.check_output(
            ["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
        assert head == REVISION, head
    anchors = source_checks(root)
    cases = witnesses()
    print(f"PASS: {len(BLOBS)} pinned source blobs, {anchors} ordered source anchors, "
          f"{cases} abstract evidence witnesses")


if __name__ == "__main__":
    main()
