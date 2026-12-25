#!/usr/bin/env python3
"""Check pinned observation sites and synthetic capture-policy cases; no engine execution."""
import argparse
from copy import deepcopy
from hashlib import sha1
from pathlib import Path

import verify_d1_visibility_observations as observations

DOS_REV = "f6fb1c30a06725b403dfa7db4b251ecea1c3efc1"
WIN_REV = "4aeaec9d1e4cc07ff8a14881414dd2e1468e0a88"
# Each anchor is a literal fragment inside an inclusive source line range.
# These are insertion/inspection sites, not an instrumented implementation.
DOS = {
    "MAIN/GAME.C": ("a8b96b8c0dab275761f8e181b8dd225f85a4e19d", (
        (3969, 3978, "game_render_frame();"),
        (3984, 3997, "GameTime += FrameTime"),
        (4010, 4023, "wall_frame_process();"),
        (4035, 4047, "object_move_all();"),
        (4040, 4047, "do_ai_frame_all();"),
    )),
    "MAIN/OBJECT.C": ("abecf7abceb472073d56a69375a301185520a731", (
        (1943, 1952, "do_ai_frame(obj);"),
        (2034, 2062, "object_move_one( objp );"),
    )),
    "MAIN/AI.C": ("85a092e4844ff0f3ff17405438052a91883ce876", (
        (993, 1020, "move_towards_segment_center(objp);"),
        (1008, 1030, "find_vector_intersection(&fq,&Hit_data)"),
        (1020, 1040, "Overall_agitation << 9"),
        (1829, 1847, "if (!*flag)"),
        (1838, 1847, "Ai_cloak_info[cloak_index].last_position"),
        (1854, 1862, "vm_vec_normalized_dir_quick"),
        (1890, 1905, "*flag = 1"),
        (2703, 2728, "if (aip->SKIP_AI_COUNT)"),
        (2990, 3010, "compute_vis_and_vec"),
    )),
    "MAIN/FVI.C": ("b80747581e13ce2c2af220b410a66d2cd896d925", (
        (895, 910, "HIT_BAD_P0"),
        (912, 922, "fvi_sub(&hit_pnt"),
        (918, 930, "find_point_seg(&hit_pnt"),
        (932, 945, "fvi_sub(&new_hit_pnt"),
        (947, 957, "hit_data->n_segs = i+1"),
        (990, 1001, "hit_data->hit_wallnorm"),
        (1047, 1069, "for (objnum=seg->objects"),
        (1151, 1169, "WALL_IS_DOORWAY(seg, side)"),
        (1171, 1187, "n_segs_visited++"),
        (1187, 1206, "for (ii=0;i<temp_n_segs"),
        (1210, 1225, "ii<temp_n_segs"),
        (1275, 1310, "return hit_type;"),
    )),
    "MAIN/LASER.C": ("4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647", (
        (458, 484, "fate = find_vector_intersection"),
        (510, 527, "dot >= Min_trackable_dot"),
        (565, 595, "Ordered_rendered_object_list[i]"),
        (580, 595, "dot > max_dot"),
        (650, 669, "dist < MAX_TRACKABLE_DIST"),
        (681, 693, "^ FrameCount"),
        (810, 840, "track_goal = find_homing_object"),
        (948, 965, "track_goal = track_track_goal"),
    )),
    "MAIN/RENDER.C": ("83d8e3e4c33ca012fd803dc96d1255f62f14b2a7", (
        (827, 840, "Ordered_rendered_object_list[Num_rendered_objects++]"),
        (1758, 1764, "FrameCount++"),
        (2010, 2019, "Num_rendered_objects = 0"),
    )),
}
WIN = {
    "src/core/flight_simulation.cpp": ("c7787f6734dd018772eba5957f9f79333f36517e", (
        (184, 192, "const auto dt="),
        (195, 207, "WarnRenderedRobots"),
        (288, 295, "MoveRobots"),
        (308, 315, "AdvanceProjectiles"),
        (348, 360, "++ticks_"),
    )),
    "src/core/d1_robot_ai.cpp": ("0365ee4b55a65f80285aaaea178ad8071f601c9d", (
        (130, 136, "RobotAwareness::ObserveSight"),
        (330, 340, "if (ai.skip)"),
        (367, 373, "world_->RobotSight"),
        (383, 389, "ai.since_check <= interval"),
        (395, 404, "world_->RobotMuzzle"),
        (403, 409, "world_->RobotSight"),
        (405, 412, "ai.ObserveSight"),
    )),
    "src/core/d1_collision.cpp": ("2a4a076895381d6f0b8edd44cff00c95abbcdb9f", (
        (373, 383, "if (!ClosestLines"),
        (386, 409, "WallHit Visit("),
        (410, 424, "projectile_walls->Transparent"),
        (425, 433, "visited.push_back(child)"),
        (433, 445, "visited_count<next_path.size()"),
        (517, 522, "0x10"),
        (524, 535, "hit.object==0"),
        (537, 548, "ReactorSight"),
        (550, 557, "RobotMuzzle"),
        (573, 581, "path->clear()"),
        (582, 605, "Contains(hit.position"),
        (606, 619, "point_search.Visit"),
        (620, 632, "path->erase"),
    )),
    "src/core/d1_homing.cpp": ("1e3afdcfd480af45e3d34649809c5bee639bfb7f", (
        (96, 100, "world_->ObjectVisible"),
        (102, 127, "if (dot > score && CanSee"),
        (102, 127, "rendered_.Slot"),
        (129, 150, "bolt.goal"),
        (129, 150, "object ^ frame_"),
        (129, 150, "Guide(bolt,dt"),
        (152, 172, "TrackPlayer"),
    )),
    "src/core/d1_robot_contact.cpp": ("590b336b11b4dc8b2c13afa11c5b9b6abe431f19", (
        (220, 232, "for (std::size_t i = 0; i < robots_.size(); ++i)"),
        (234, 241, "contacts.push_back"),
        (249, 253, "contacts.push_back"),
        (254, 263, "UpdateRobot(i,dt,contacts,ship,mass)"),
        (263, 275, "bodies_[i].position = body.position"),
    )),
    "src/scene/projectile_walls.cpp": ("d07f7f4a18760aa5ea557c902ce508a30f32a7f1", (
        (196, 199, "Passes(segment, side, nullptr"),
        (201, 205, "Passes(segment, side, &mine"),
    )),
    "src/core/d1_doors.cpp": ("7aa8b3e37300209df4c70a2ef8b9068445181785", (
        (200, 206, "active_.size()>=50"),
        (253, 263, "for (const auto& s : door.sides)"),
        (267, 286, "state.phase.fill(DoorPhase::Waiting)"),
        (288, 298, "active_.erase"),
    )),
    "src/core/d1_doorway.cpp": ("6f288343912c869a5a3f49929292a1cd08c2dc78", (
        (21, 38, "D1WallType::Illusion"),
        (21, 38, "D1DoorState::Opening"),
    )),
}


def check_sources(root, mapping):
    count = 0
    for name, (digest, anchors) in mapping.items():
        raw = (root / name).read_bytes()
        assert sha1(b"blob " + str(len(raw)).encode() + b"\0" + raw).hexdigest() == digest, name
        lines = raw.decode("latin1").splitlines()
        for start, end, fragment in anchors:
            assert fragment in "\n".join(lines[start-1:end]), (name, start, end, fragment)
            count += 1
    return count


def self_test():
    base = observations.fixture()
    cases = 0

    def compare(other, status):
        nonlocal cases
        assert observations.compare(base, other)["status"] == status
        cases += 1

    # A caller's known result changes even if the mask could not be captured.
    other = deepcopy(base)
    other["events"][0]["visits"]["entries"][0].update(mask=None, gate="block")
    other["events"][0]["ai_label"] = 0
    compare(other, "different")
    # Explicit guard differs from an observed call. Absence of the whole call
    # (e.g. exhausted diagnostic storage) is instead incomplete.
    other = deepcopy(base)
    other["events"][0].update(reach="skipped", guard="skip-ai",
                              source=None, candidate=None, query=None, visits=None,
                              result=None, ai_label=None)
    compare(other, "different")
    other["events"].clear()
    compare(other, "incomplete")
    # A retained prefix never establishes completeness.
    other = deepcopy(base)
    other["events"][0]["visits"]["coverage"] = "prefix"
    compare(other, "incomplete")
    # First-pass/retry provenance is independent of the raw result value.
    other = deepcopy(base)
    other["events"][0]["result"]["point"]["origin"] = "retry"
    compare(other, "different")
    # Launch and retain must not be silently aligned via equal result.
    other = deepcopy(base)
    other["events"][0].update(site="homing-acquire", ai_label=None)
    compare(other, "different")
    # Native widened clock or a field without known lineage: unknown, not zero.
    other = deepcopy(base)
    other["events"][0]["clock"]["game_time"] = None
    other["events"][0]["result"]["normal"] = {"value": None, "origin": "unknown"}
    compare(other, "incomplete")

    # A purely synthetic collector copies already-produced immutable events,
    # never calls the producer, and marks a truncated visit sequence.
    def collect(capacity):
        produced, captured = [], []
        truncated = False
        for item in (("first", 1), ("first", 2), ("retry", 1)):
            produced.append(item)
            if capacity is not None:
                if len(captured) < capacity:
                    captured.append(item)
                else:
                    truncated = True
        return tuple(produced), tuple(captured), truncated

    off = collect(None)
    full = collect(3)
    bounded = collect(1)
    assert off[0] == full[0] == bounded[0] and off[1] == ()
    assert full[1] == full[0] and not full[2]
    assert bounded[1] == bounded[0][:1] and bounded[2]
    cases += 3
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dos-source-files", type=Path)
    parser.add_argument("--win64-source-files", type=Path)
    args = parser.parse_args()
    if bool(args.dos_source_files) != bool(args.win64_source_files):
        parser.error("supply both pinned source roots or neither")
    print(f"PASS: {self_test()} synthetic capture-policy checks")
    if args.dos_source_files:
        d = check_sources(args.dos_source_files, DOS)
        w = check_sources(args.win64_source_files, WIN)
        print(f"PASS: {len(DOS)+len(WIN)} pinned blobs, {d+w} source anchors ({d} DOS, {w} Win64)")
    else:
        print("Source checks not run (both source roots required)")


if __name__ == "__main__":
    main()
