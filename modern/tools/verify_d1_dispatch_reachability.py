#!/usr/bin/env python3
"""Read-only source qualification and finite diagnostic checks; not a game replay."""
import argparse
import hashlib
import itertools
from pathlib import Path
import re
import subprocess

REVISION = "f6fb1c30a06725b403dfa7db4b251ecea1c3efc1"
BLOBS = {
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/RENDER.C": "83d8e3e4c33ca012fd803dc96d1255f62f14b2a7",
    "MAIN/MORPH.C": "6c4d7b123bd0a4749e3c0486300e01de2240564c",
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "MAIN/SEGMENT.H": "9633bb7e7126795d6759d87bd241d204ccf155a5",
    "LIB/ERROR.H": "d7313dc37fbf8bc6d96e15e33f3ab37c387a801b",
    "MISC/ERROR.C": "2b995202658216e9023410543438b743002829be",
    "MAIN/LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
}
CALLS = (3001, 3057, 3074, 3097, 3181, 3239, 3249, 3282, 3288,
         3302, 3388, 3439, 3449, 3461, 3470, 3484, 3506)
TAIL = 3388
Q = 65536


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def source_check(root, checkout):
    if checkout:
        head = subprocess.check_output(
            ["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
        require(head == REVISION, "wrong historical revision")
    sources = {}
    for path, expected in BLOBS.items():
        data = (root / path).read_bytes()
        digest = hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()
        require(digest == expected, "wrong source blob: " + path)
        sources[path] = data.decode("utf-8").splitlines()

    def ordered(path, start, end, *parts):
        scope = "".join(sources[path][start - 1:end])
        scope = re.sub(r"\s+", "", scope)
        index = 0
        for part in parts:
            token = re.sub(r"\s+", "", part)
            index = scope.find(token, index)
            require(index >= 0, f"{path}:{start}-{end}: {part}")
            index += len(token)

    g, o, a, r, m, s = ("MAIN/" + p + ".C" for p in
                         ("GAME", "OBJECT", "AI", "RENDER", "MORPH", "STATE"))
    ordered(g, 3969, 4046, "if (RenderFlag)", "game_render_frame();",
            "calc_frame_time();", "GameTime += FrameTime;", "if (Endlevel_sequence)",
            "return;", "ND_STATE_PLAYBACK", "newdemo_playback_one_frame();",
            "object_move_all();", "if (Endlevel_sequence)", "return;",
            "fuelcen_update_all();", "do_ai_frame_all();")
    ordered(o, 2042, 2061, "obj_delete_all_that_should_be_dead();",
            "i<=Highest_object_index", "objp->type != OBJ_NONE",
            "OF_SHOULD_BE_DEAD", "object_move_one( objp )")
    ordered(o, 1918, 2003, "obj->lifeleft -= FrameTime", "case CT_MORPH:",
            "do_morph_frame(obj);", "case CT_AI:", "SUSP_ROBOTS) return;",
            "do_ai_frame(obj);", "obj->lifeleft < 0", "OF_SHOULD_BE_DEAD",
            "obj->type == OBJ_NONE", "return;", "case MT_PHYSICS:")
    ordered(a, 3637, 3649, "process_awareness_events();", "control_type == CT_AI",
            "New_awareness[Objects[i].segnum] >", "player_awareness_time =")
    ordered(a, 3732, 3742, "set_player_awareness_all();")
    ordered(a, 2703, 2812, "visibility_and_vec_computed = 0",
            "aip->SKIP_AI_COUNT", "return;", "objnum ^ FrameCount",
            "time_since_processed += FrameTime", "vis_vec_pos = gun_point",
            "vis_vec_pos = obj->pos")
    ordered(a, 2888, 2898, "ai_follow_path(obj, 1);", "return;")
    ordered(a, 2985, 3046, "case 1:", "do_boss_stuff(obj);", "case 2:",
            "compute_vis_and_vec(", "do_super_boss_stuff(", "player_awareness_type <",
            "dist_to_player > F1_0*250", "time_since_processed <= F1_0*2",
            "AIB_STATION", "dist_to_player > F1_0*150",
            "time_since_processed <= F1_0", "dist_to_player > F1_0*100",
            "time_since_processed <= F1_0/2", "time_since_processed = -")
    found = tuple(i for i, line in enumerate(sources[a], 1)
                  if 2703 <= i <= 3540 and line.lstrip().startswith("compute_vis_and_vec("))
    require(found == CALLS, "visibility call-site inventory changed")
    ordered(a, 1829, 1903, "if (!*flag)", "vm_vec_normalized_dir_quick(",
            "player_is_visible_from_object(", "*flag = 1", "time_player_seen = GameTime")
    ordered(a, 3054, 3084, "ai_multiplayer_awareness(obj, 97)", "return;",
            "compute_vis_and_vec(", "compute_vis_and_vec(", "if (player_visibility)",
            "ai_multiplayer_awareness(obj, 50)", "return;")
    ordered(a, 3279, 3303, "case AIM_HIDE:", "ai_multiplayer_awareness(obj, 71)",
            "compute_vis_and_vec(", "return;", "compute_vis_and_vec(",
            "case AIM_STILL:", "dist_to_player <", "compute_vis_and_vec(")
    ordered(a, 3362, 3389, "case AIM_OPEN_DOOR:", "ai_multiplayer_awareness(obj, 62)",
            "return;", "compute_vis_and_vec(")
    ordered(r, 1686, 1764, "render_endlevel_frame(", "FrameCount++;", "return;",
            "render_mine(", "FrameCount++;")
    ordered(r, 830, 864, "Ordered_rendered_object_list[Num_rendered_objects++]",
            "obj->next == objnum", "return;", "render_object(obj)")
    ordered(o, 839, 880, "obj == Viewer", "case RT_NONE", "case RT_POLYOBJ",
            "set_robot_location_info(obj)", "case RT_MORPH")
    ordered(o, 640, 675, "tmap_override != -1", "PLAYER_FLAGS_CLOAKED",
            "ctype.ai_info.CLOAKED")
    ordered(s, 647, 710, "render_frame(0)", "fwrite( &GameTime",
            "find_morph_data", "render_type = RT_POLYOBJ", "OF_SHOULD_BE_DEAD",
            "fwrite( Objects")
    ordered(a, 1854, 1861, "vm_vec_normalized_dir_quick(", "player_is_visible_from_object(")
    ordered(a, 993, 1035, "fq.p0", "find_point_seg(", "*pos = objp->pos",
            "fq.p1", "find_vector_intersection(", "vm_vec_dot(vec_to_player,")
    ordered(m, 332, 339, "find_morph_data", "md == NULL", "OF_SHOULD_BE_DEAD", "return;")
    ordered(m, 544, 564, "find_morph_data", "Assert(md != NULL);", "draw_model(")
    ordered(m, 455, 474, "i<pm->n_models", "md->submodel_active[i]")
    ordered("LIB/ERROR.H", 93, 101, "void Assert(int expr);")
    ordered("MISC/ERROR.C", 121, 125, "void Assert(int my_expr)", "return;")
    ordered(r, 886, 900, "int window_check=1", "#define window_check 1")
    ordered(r, 1837, 1844, "ch=seg->children[c]", "!visited[ch]", "WID_RENDPAST_FLAG")
    ordered("MAIN/SEGMENT.H", 150, 152, "IS_CHILD(segnum) (segnum > -1)")
    print(f"PASS: {len(BLOBS)} pinned source blobs, {len(CALLS)} local visibility call sites")


def slice_skip(low, away_station, distance, elapsed):
    """Classify already-qualified operands, not calculate game state."""
    limits = [(250 * Q, 2 * Q)]
    if not away_station:
        limits += [(150 * Q, Q), (100 * Q, Q // 2)]
    return low and any(distance > d and elapsed <= t for d, t in limits)


def slice_oracle(low, away_station, distance, elapsed):
    if not low or distance <= 100 * Q:
        return False
    if distance > 250 * Q and elapsed <= 2 * Q:
        return True
    if away_station:
        return False
    return elapsed <= (Q if distance > 150 * Q else Q // 2)


def memo_trace(sites):
    """Label an observed, ordered subset; does not determine branch reachability."""
    require(tuple(sorted(set(sites))) == tuple(sites), "not an ordered visit")
    require(all(site in CALLS for site in sites), "unknown call site")
    require(not any(site > TAIL for site in sites) or TAIL in sites,
            "post-tail call without common tail")
    return tuple((site, "fresh" if i == 0 else "memo") for i, site in enumerate(sites))


def synthetic_checks():
    checks = 0

    def check(value, context):
        nonlocal checks
        require(value, str(context))
        checks += 1

    # Full cross-product at each strict distance and inclusive time boundary.
    distances = [base * Q + delta for base in (100, 150, 250) for delta in (-1, 0, 1)]
    times = [-1, 0] + [base + delta for base in (Q // 2, Q, 2 * Q)
                       for delta in (-1, 0, 1)]
    for args in itertools.product((False, True), (False, True), distances, times):
        check(slice_skip(*args) == slice_oracle(*args), args)

    # Explicit, source-qualified witness projections. Each assumes earlier
    # consumers return, valid references, and the specified runtime gate outcomes.
    for sites, expected in (
        ((), ()),  # skip counter or single-player materializer path
        ((3001,), ("fresh",)),  # super boss then time-slice
        ((3074,), ("fresh",)),  # brain STILL then denied authority
        ((3282,), ("fresh",)),  # hide fallback then return
        ((3097, 3388, 3461), ("fresh", "memo", "memo")),
        ((3239, 3249), ("fresh", "memo")),
        ((3388, 3484), ("fresh", "memo")),
        ((3001, 3097, 3388, 3506), ("fresh", "memo", "memo", "memo")),
    ):
        check(tuple(kind for _, kind in memo_trace(sites)) == expected, sites)
    for invalid in ((3439,), (3388, 3388), (3388, 3001), (2703,)):
        try:
            memo_trace(invalid)
        except AssertionError:
            check(True, invalid)
        else:
            check(False, invalid)

    # Separate outer-phase reachability: observations at each boundary, not
    # an assertion that the flags in a serialized object stay constant.
    for render, pre_end, demo, post_end in itertools.product((False, True), repeat=4):
        phases = (["render"] if render else []) + ["clock"]
        if not pre_end:
            phases += ["demo"] if demo else ["objects"]
            if not demo and not post_end:
                phases += ["fuel", "global-awareness"]
        check(("global-awareness" in phases) == (not pre_end and not demo and not post_end),
              (render, pre_end, demo, post_end))
        check(("objects" in phases) == (not pre_end and not demo), phases)

    # Explicit object-pass witnesses. Later awareness inputs are sampled
    # independently, rather than inferred from a snapshot of the entry.
    # (eligible, morph, suspended, terminal, later AI, stronger event)
    cases = (
        ((False, False, False, False, False, True), (False, False, False, False)),
        ((True, False, False, False, True, True), (False, True, True, True)),
        ((True, False, True, False, True, True), (False, False, False, True)),
        ((True, True, True, False, True, True), (True, False, False, True)),
        ((True, True, True, False, False, True), (True, False, False, False)),
        ((True, True, False, True, False, True), (True, True, False, False)),
        ((True, True, False, False, True, False), (True, True, True, False)),
        ((True, False, False, True, True, True), (False, True, False, True)),
    )
    for values, expected in cases:
        eligible, morph, suspended, terminal, ct_ai_later, stronger = values
        # motion_guard is reachability of the movement switch, not physics itself.
        actual = (eligible and morph, eligible and not suspended,
                  eligible and not suspended and not terminal, ct_ai_later and stronger)
        check(actual == expected, values)
    # At the object-render append site, the prior debug gate is assumed
    # passed and the candidate is a robot (rather than a player).
    for values, expected in (
        ((True, False, False, False), (True, False, False)),  # viewer
        ((False, True, False, False), (True, False, False)),  # RT_NONE
        ((False, False, True, True), (True, False, False)),  # self link
        ((False, False, False, True), (True, True, True)),  # polygon
        ((False, False, False, False), (True, True, False)),  # morph
    ):
        viewer, none, self_link, poly = values
        dispatched = not (viewer or none or self_link)
        check((True, dispatched, dispatched and poly) == expected, values)

    # Render counter phase only: fixed representable count, independent of
    # simulation time. One call may instead be a thumbnail or an endlevel draw.
    for initial, slot in itertools.product(range(4), range(4)):
        by_draws = [((slot ^ (initial + draws)) & 3) for draws in range(4)]
        check(len(set(by_draws)) == 4, (initial, slot))
    # A conditional direction inconsistency in one-dimensional, exact units.
    # No claim that these abstract endpoints fit an actual level/gun model.
    gun, center, belief = 2 * Q, 0, Q
    check(belief - gun < 0 < belief - center, "KI-19 opposite direction")
    print(f"PASS: {checks} finite diagnostic checks (no game execution)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--source", type=Path, help="pinned historical Git checkout")
    source.add_argument("--source-files", type=Path, help="detached exact historical files")
    args = parser.parse_args()
    synthetic_checks()
    if args.source or args.source_files:
        source_check(args.source or args.source_files, bool(args.source))
    else:
        print("Source checks not requested")


if __name__ == "__main__":
    main()
