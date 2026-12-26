#!/usr/bin/env python3
"""Check pinned input/time source files and independent fixture observations."""
import argparse
import hashlib
import json
from pathlib import Path
import sys

WIN64_REV = "ebd9561782520c944d4ccf215f340132dc876221"
DOS_REV = "f6fb1c30a06725b403dfa7db4b251ecea1c3efc1"

# Complete portable core/header subset used to compile the independent probe,
# plus specifically inspected application/scene files. No game assets.
WIN64_BLOBS = {
    "src/core/d1_acos_table.h": "33f290432ca90ae994f83d4fa9e25a5b5ece474d",
    "src/core/d1_bonus.cpp": "44b45a3fc59b2af304f0f35dca73a37196a4f0e1",
    "src/core/d1_bonus.h": "6887f743fc762fb8a3b6f4feb10d3b54f6435ede",
    "src/core/d1_collision.cpp": "2a4a076895381d6f0b8edd44cff00c95abbcdb9f",
    "src/core/d1_collision.h": "dffc86ccffe52455e913e1497229b767e9c5b214",
    "src/core/d1_death.cpp": "5dbbba5629703c2d35558d907c22c10d2d8d8603",
    "src/core/d1_death.h": "1c586b520b28a7e09d3655d19cbc33b692eb1a86",
    "src/core/d1_death_effects.cpp": "668e1caf000ea829973aab86b7f09d080d96ff6d",
    "src/core/d1_death_effects.h": "a69bdc7dfacd8b2a1eb9159065d48364de3507e2",
    "src/core/d1_doors.cpp": "7aa8b3e37300209df4c70a2ef8b9068445181785",
    "src/core/d1_doors.h": "818754cb9e06b361b6cebf1aed73076d6931ab60",
    "src/core/d1_doorway.cpp": "6f288343912c869a5a3f49929292a1cd08c2dc78",
    "src/core/d1_doorway.h": "c5d178cd8ab392003e39166066657a2309fffcb2",
    "src/core/d1_drops.cpp": "fb40828c547524247057ba162ab786876cd9fac9",
    "src/core/d1_effects.cpp": "dd7a00a88b679899c5d1b104f766e5170ab66625",
    "src/core/d1_effects.h": "722bd99ad20d9e2fd041776bf158b95bfb840e1d",
    "src/core/d1_endlevel.cpp": "e98d291dece0784642feeaf559817c85c7ed85c4",
    "src/core/d1_endlevel.h": "bce7b282095f3ec6ddfe9fe4874fb9034f8d0b88",
    "src/core/d1_explosion.cpp": "b279f1cdb44f49d06a12f5078475729a32d29179",
    "src/core/d1_explosion.h": "503ab8a0cfaafc7a226578d2980ebdc87597001d",
    "src/core/d1_flash.h": "41b8148a716b3b452faf2275c9ad312f1c8d6e2c",
    "src/core/d1_fusion.cpp": "b973b51273124f99b829cbbad6c195c8ee27584a",
    "src/core/d1_fusion.h": "565bcef21cb132e03050d66ba3407072a68b3009",
    "src/core/d1_homing.cpp": "1e3afdcfd480af45e3d34649809c5bee639bfb7f",
    "src/core/d1_homing.h": "3d3351b598fbead23b3e4122c925572d0aed2ad4",
    "src/core/d1_inventory.cpp": "a6200703b495e04b627491635db446781cc23535",
    "src/core/d1_inventory.h": "1755d1b9a9be4c9190cd13bab930328b242bb8d3",
    "src/core/d1_laser.cpp": "15371450ec538e26c8096886cf7e7e1c2df576d8",
    "src/core/d1_laser.h": "abe3fa88b36f6629f737062cb9700333d2e7e458",
    "src/core/d1_matcen.cpp": "03c7f052e17293a67595f58fe51afc2ba08a7194",
    "src/core/d1_matcen.h": "da58d188441fac96b93344e0ab5f10c0d9798d10",
    "src/core/d1_pickup_feedback.cpp": "49c6f5bf499786c7803d208caea5d59ba7bd24aa",
    "src/core/d1_pickups.cpp": "d2c0790701e88feeb84235c0bd940af786e2b081",
    "src/core/d1_pickups.h": "3701d1c71216150ccac4ed52ea077ed7ea31f82f",
    "src/core/d1_powerup_animation.cpp": "c2be68c6ab30536d643f566631b939ed6ba087e8",
    "src/core/d1_powerup_animation.h": "1b81cf9adaf949ea4f932fa1b581ef50a586de74",
    "src/core/d1_progression.cpp": "71d15301f07cbc6dbd20be5f8af8210eca6b04e9",
    "src/core/d1_progression.h": "dc5db0afaf32118e861fa71d50952a9bafa09006",
    "src/core/d1_proximity.cpp": "c96beb184b42f0989e9d6e06565127635886cef1",
    "src/core/d1_random.h": "4e90ff9055b0da77512b0d8283ba208e0198855c",
    "src/core/d1_reactor.cpp": "26768d4a663df88b19a35898d2e568a38d92ab54",
    "src/core/d1_reactor.h": "7039d59134b286056c57819bde58e36358aa9a15",
    "src/core/d1_robot_ai.cpp": "0365ee4b55a65f80285aaaea178ad8071f601c9d",
    "src/core/d1_robot_ai.h": "5fe53e87ca5da7d67ab04b90c7d8bb2ccb59ee61",
    "src/core/d1_robot_boss.cpp": "ae9ebf0caffaf1d7ff73c3a6ff32cab913cd25a1",
    "src/core/d1_robot_boss.h": "7418990ea1a6d97f9d6611b029ce00288a8843ec",
    "src/core/d1_robot_cloak.cpp": "6ae0aa70b977b005d0eef82ad5f68bc66f7defa0",
    "src/core/d1_robot_contact.cpp": "590b336b11b4dc8b2c13afa11c5b9b6abe431f19",
    "src/core/d1_robot_evasion.cpp": "c086fd0681576c0f243524912faa43bcf5576d77",
    "src/core/d1_robot_factory.cpp": "f52f74fe6a5750f9d03427f245af8c12ec2475b4",
    "src/core/d1_robot_fire.cpp": "86a0af5c8c2e537bb38c51df64f6c48a9e338074",
    "src/core/d1_robot_flee.cpp": "b3c7d2d325faa49496ccdce370e4672536d2ce70",
    "src/core/d1_robot_hits.cpp": "1f2e625efd437b7d2e8cccea8a979de6b65166a8",
    "src/core/d1_robot_joints.cpp": "191ac5144e1ee0b9260fef005b48d1f7c3fea3ba",
    "src/core/d1_robot_joints.h": "56b183a09dab88246e9d89fb7015c6fde5b8b1f5",
    "src/core/d1_robot_offspring.cpp": "e39c0fdb5975c9f0778af0ef6735307fb26de5f7",
    "src/core/d1_robot_offspring.h": "7046d12100b2dc71f87af63cd2cac878956baa74",
    "src/core/d1_robot_path.cpp": "cf1af43437a8b27bbdb01f611d911713c4867d03",
    "src/core/d1_sine_table.h": "631db762bacf6e826ea372e556d750cc47969740",
    "src/core/d1_smart.cpp": "21e3001b9d83e52006641b9eb95ea37353971d7a",
    "src/core/d1_triggers.cpp": "440b0aec8f68ec5767f255cdefe889316491b33c",
    "src/core/d1_triggers.h": "59cccd5aff8c684df5336036ce0d40a6b22e9841",
    "src/core/fixed_math.cpp": "00554fa155416c9183ba90adc075ea83abeb18e7",
    "src/core/fixed_math.h": "7cc4cddd17197cab171267545ed0aa797bb7c921",
    "src/core/fixed_vector.cpp": "7aed203e8d97da058c2d2cb9e6201fe5bf5b8060",
    "src/core/fixed_vector.h": "0ef4ef819289c8c82c0eb41999b8d9986dba3376",
    "src/core/flight_alignment.cpp": "78bd29b87bcb92172db456bf5fbc176c11452a4d",
    "src/core/flight_alignment.h": "75bac4290e3867e6ab97e27dc951df6ed6ecd1a4",
    "src/core/flight_physics.cpp": "0bf136f2d9bef25b11ea07da20179d88fae56cef",
    "src/core/flight_physics.h": "164f3570893007f96c442879f8b50e84c3f027b6",
    "src/core/flight_simulation.cpp": "c7787f6734dd018772eba5957f9f79333f36517e",
    "src/core/flight_simulation.h": "22f1771b7fa6d87f7269cd6d8dafa24f755b0b9f",
    "src/core/menu_commands.h": "f2b5eb5ada857ace10755b5cae81195276326cdb",
    "src/core/menu_input.h": "807fb25e336a82deadb4b16c5dd9c3aa8eb5fa3b",
    "src/core/pilot_controls.cpp": "47e3c357dc2526a050af317381987c5534286f8f",
    "src/core/pilot_controls.h": "8f555b7b35b12d8159105be79229e0ac279a8b5b",
    "src/core/ship_movement.cpp": "c2c96a9900330d8a26b36548875833a8256acaa7",
    "src/core/ship_movement.h": "421f4f5de28323485189ae03d1fcb70ac118ef2d",
    "tests/collision_fixtures.h": "85f59a58d791c275d4e591fe2d4fd99549f386ed",
    "src/app/main.cpp": "66fc10da508de4ea20a3a0544554539c4bb88c3a",
    "src/app/frame_timing.cpp": "21f4dbead33cd34ff7e46bb707071796ebad9efc",
    "src/scene/flight_camera.h": "5208f0aa966f20ea2517a61a471c1d0f4a91ca58",
    "src/scene/object_order.cpp": "38e2957ade805534dd6920ee49008e6e644768ca",
}
DOS_BLOBS = {
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/CONTROLS.C": "cec47edd6ba1927149d838e57a146e723f606e73",
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
}

# These anchors identify boundaries, not all behavior of either engine.
WIN64_ANCHORS = {
    "src/core/flight_simulation.h": [(76, "TimeAt(ticks_)"), (82, "TimeAt(std::uint64_t tick)"),
                                    (84, "tick/60"), (107, "pending_ = 0, ticks_ = 0")],
    "src/core/flight_simulation.cpp": [
        (75, "pitch_=heading_=0"), (76, "pending_fire_=pending_secondary_=pending_flare_=false"),
        (83, "pending_=0"), (109, "pending_=ticks_=0"), (144, "FlushControls()"),
        (155, "axes.stop_cruise"), (158, "elapsed_ns > 100'000'000"),
        (160, "pending_fire_ || axes.fire"), (165, "pending_drops_+std::min"),
        (166, "pending_+=elapsed_ns*60"), (172, "pending_ >= 1'000'000'000"),
        (183, "max_seconds="), (186, "before_tick=GameTime()"), (187, "TimeAt(ticks_+1)"),
        (188, "time-before_tick"), (190, "++ticks_"), (200, "WarnRenderedRobots"),
        (204, "FireFlare(before_tick"), (206, "FireSecondary(before_tick"),
        (208, "pending_drops_"), (231, "controls ="), (234, "cruise_percent_="),
        (240, "BeginTick(time)"), (269, "StepFlight(state_"), (279, "Exit()!=MineExit::None"),
        (285, "finish_tick()"), (292, "MoveRobots(dt"), (310, "AdvanceProjectiles(dt"),
        (321, "finish_tick()"), (338, "AdvancePrimary(dt,time"), (349, "finish_tick()"),
        (356, "EndTick()"), (358, "pending_fire_=pending_secondary_=pending_flare_=false"),
        (359, "pitch_=controls.pitch"), (360, "pending_-=1'000'000'000; ++ticks_"),],
    "src/core/d1_pickups.h": [(100, "game_time_ = game_time")],
    "src/core/d1_pickups.cpp": [(70, "EndTimedPowerups(TimedPowerupChange::Expired)")],
    "src/core/d1_laser.h": [(355, "fusion_.Suspend()")],
    "src/core/d1_laser.cpp": [(43, "difficulty<2 ? Multiply"), (336, "inventory.primary = slot"), (338, "clock_.next = time + one"),
                              (356, "next_missile_ = time + one"), (822, "++frame_")],
    "src/core/d1_homing.h": [(73, "count_ = 0; drawn_.reset()"), (74, "drawn_[slot]"),
                            (79, "drawn_[slot]=true"), (80, "count_ /= 2"), (81, "objects_[count_++]")],
    "src/core/d1_robot_evasion.cpp": [(36, "pending_warning_=0"), (40, "rendered_.WasDrawn(slot)")],
    "src/scene/object_order.cpp": [(39, "rendered->Clear()"), (103, "rendered->Record")],
    "src/app/main.cpp": [(1647, "window.PollInput"), (1712, "flight->FlushControls()"),
                         (1759, "flight->Suspend()"), (1772, "flight->ContinueAfterDeath()"),
                         (1883, "flight->SelectPrimary"), (1887, "flight->SelectMega()"),
                         (1897, "flight->Advance"), (2101, "build_visible(matrix,viewport)")],
}
DOS_ANCHORS = {
    "MAIN/GAME.C": [(1238, "void game_flush_inputs"), (1245, "memset(&Controls,0"),
                    (1254, "void calc_frame_time"), (1263, "FrameTime = timer_value - last_timer_value"),
                    (1287, "RealFrameTime = FrameTime"), (1288, "F1_0/150"),
                    (1289, "F1_0/5"), (1297, "fixed_frametime"), (2869, "void ReadControls"),
                    (3974, "game_render_frame()"), (3984, "calc_frame_time()"),
                    (3991, "ReadControls()"), (3995, "GameTime += FrameTime"),
                    (4038, "object_move_all()"), (4046, "do_ai_frame_all()"),
                    (4049, "Controls.fire_primary_state || Controls.fire_primary_down_count")],
    "MAIN/CONTROLS.C": [(218, "void read_flying_controls"), (233, "Controls.pitch_time"),
                         (244, "Controls.forward_thrust_time"), (254, "fix_fastsincos(GameTime")],
    "MAIN/STATE.C": [(668, "fwrite( &GameTime"), (872, "fread( &GameTime"),
                      (1039, "Fusion_next_sound_time = GameTime"),
                      (1040, "Auto_fire_fusion_cannon_time = 0"),
                      (1041, "Next_laser_fire_time = GameTime"),
                      (1042, "Next_missile_fire_time = GameTime"),
                      (1043, "Last_laser_fired_time = GameTime")],
}
ONE = 65536
NS_TICK = 1_000_000_000
TICK_LIMIT = ((2**63 - 1) // ONE - 32768) * 60
LATCHES = ("fire", "secondary", "flare", "drops")
POSE = ("position", "velocity", "rotation", "orientation", "turnroll", "segment",
        "wall_contacts", "rejected_moves")


def require(ok, label):
    if not ok:
        raise ValueError(label)


def blob_id(data):
    return hashlib.sha1(f"blob {len(data)}\0".encode("ascii") + data).hexdigest()


def source_check(root, manifest, anchors):
    for path, digest in manifest.items():
        data = (root / path).read_bytes()
        require(blob_id(data) == digest, "Git blob mismatch: " + path)
        if path in anchors:
            lines = data.decode("latin-1").splitlines()
            for n, token in anchors[path]:
                require(n <= len(lines) and token in lines[n-1],
                        f"Source anchor mismatch: {path}:{n}")
    return len(manifest), sum(len(x) for x in anchors.values())


def time_at(tick):
    # Infinite-precision reference, not a reconstruction of a native clock.
    return tick * ONE // 60


def state_shape(state):
    require(type(state) is dict and set(state) == {"tick", "time", "pending", "pitch",
            "heading", "cruise", *LATCHES, *POSE}, "temporal state keys")
    for field in ("tick", "time", "pending", "pitch", "heading", "cruise", "drops",
                  "turnroll", "segment", "wall_contacts", "rejected_moves"):
        require(type(state[field]) is int, "integer " + field)
    require(0 <= state["tick"] <= TICK_LIMIT and state["time"] == time_at(state["tick"]),
            "native completed tick time")
    require(0 <= state["pending"] < NS_TICK, "poll-boundary pending remainder")
    require(0 <= state["cruise"] <= 100 and 0 <= state["drops"] <= 10, "runtime bounds")
    require(all(type(state[k]) is bool for k in LATCHES[:3]), "latch type")
    for v in [state[k] for k in POSE[:3]] + state["orientation"]:
        require(type(v) is list and len(v) == 3 and all(type(x) is int for x in v), "raw pose")
    require(len(state["orientation"]) == 3, "orientation dimensions")


def pose(state):
    return tuple(state[name] for name in POSE)


def no_latches(state):
    return not any(state[k] for k in LATCHES)


def validate_probe(data):
    count = 0

    def check(ok, label):
        nonlocal count
        require(ok, label)
        count += 1

    check(set(data) == {"clock", "wide_clock", "checkpoint", "after", "modes", "weapon",
                        "render_publication"}, "probe schema")
    check(type(data["clock"]) is list and all(type(x) is int for x in data["clock"]) and
          data["clock"] == [time_at(i) for i in range(1, 61)], "actual recurrence")
    dt = [b-a for a,b in zip([0]+data["clock"], data["clock"])]
    check(dt.count(1092) == 44 and dt.count(1093) == 16 and sum(dt) == ONE, "exact second")
    wrap = 32768 * 60
    w = data["wide_clock"]
    check(type(w["limit_guard"]) is bool and all(type(w[k]) is int for k in w if k!="limit_guard") and
          w == {"before_i32_boundary": time_at(wrap-1), "at_i32_boundary": time_at(wrap),
                "after_i32_boundary": time_at(wrap+1), "limit_tick": TICK_LIMIT,
                "limit_guard": True}, "wide time and actual guard")
    c = data["checkpoint"]
    a = data["after"]
    m = data["modes"]
    wp = data["weapon"]
    check(set(a)=={"reference","subset_clone","omit_pending","omit_ramps","omit_cruise","omit_tick"} and
          set(m)=={"before","flush","stop_cruise_zero_tick","suspend","stall","reset"} and
          set(wp)=={"before","reference","subset_clone","omit_primary_latch"}, "fixture groups")
    numbers={"salvos","bolts","energy","pickup_time","next_fire"}
    check(all(set(x)==numbers|{"temporal"} and all(type(x[k]) is int for k in numbers)
              for x in wp.values()), "exact native weapon integers")
    for s in [c, *a.values(), *m.values(), *(x["temporal"] for x in wp.values())]:
        state_shape(s)
    check(c["tick"] == 6 and c["pending"] == 480_000_000 and c["cruise"] == 30 and
          c["pitch"]>0 and c["heading"]<0 and c["drops"]==10 and
          all(c[k] for k in LATCHES[:3]), "zero-tick taps and partial clock")
    ref = a["reference"]
    check(ref["tick"] == 7 and ref["pending"] == 20 and no_latches(ref), "next poll committed")
    check(ref == a["subset_clone"], "subset clone result")
    check(a["omit_pending"]["tick"] == 6 and a["omit_pending"]["pending"] == 520_000_020,
          "pending remainder loss")
    check(pose(ref) != pose(a["omit_ramps"]), "ramp loss changes actual next pose")
    check(pose(ref) != pose(a["omit_cruise"]), "cruise loss changes actual next pose")
    check(a["omit_tick"]["tick"] == 1 and a["omit_tick"]["time"] != ref["time"],
          "tick loss changes time")
    check(m["before"] == c, "same prefix")
    f = m["flush"]
    check(pose(f)==pose(c) and f["tick"]==c["tick"] and f["pending"]==c["pending"] and
          f["cruise"]==c["cruise"] and f["pitch"]==f["heading"]==0 and no_latches(f),
          "flush is not a neutral snapshot")
    s = m["stop_cruise_zero_tick"]
    check(s["tick"]==f["tick"] and s["pending"]==f["pending"] and s["cruise"]==0 and
          pose(s)==pose(f), "zero-tick cruise mutation")
    check(m["suspend"]["pending"]==0 and m["suspend"]["tick"]==s["tick"] and
          pose(m["suspend"])==pose(s), "suspend discards fractional time")
    check(m["stall"]==m["suspend"], "long stall does not queue input")
    check(m["reset"]["tick"]==m["reset"]["time"]==m["reset"]["pending"]==0 and
          m["reset"]["cruise"]==0 and no_latches(m["reset"]), "full reset clock")
    check(wp["before"]["salvos"]==0 and wp["before"]["temporal"]["tick"]==0 and
          wp["before"]["temporal"]["fire"], "tap before simulation")
    check(wp["reference"]==wp["subset_clone"], "actual weapon subset transfer")
    wr, wl = wp["reference"], wp["omit_primary_latch"]
    check(wr["salvos"]==1 and wr["bolts"]==2 and wl["salvos"]==wl["bolts"]==0,
          "loss of primary latch changes actual weapon update")
    check(wr["energy"]==wp["before"]["energy"]-3*ONE//4 and wl["energy"]==wp["before"]["energy"] and
          wr["pickup_time"]==wl["pickup_time"]==time_at(1), "actual cost and committed pickup time")
    pub = data["render_publication"]
    check(set(pub)=={"count","ordered_slots","drawn_slots","clear_count","clear_drawn49"} and
          type(pub["count"]) is int and type(pub["clear_count"]) is int and
          all(type(v) is int for v in pub["ordered_slots"]+pub["drawn_slots"]) and
          pub["count"]==26 and pub["ordered_slots"]==list(range(25))+[50],
          "actual homing list truncation")
    check(pub["drawn_slots"]==list(range(51)) and 49 not in pub["ordered_slots"],
          "drawn set not inferable from list")
    check(pub["clear_count"]==0 and pub["clear_drawn49"] is False, "actual publication reset")
    return count


def self_test():
    # Arithmetic and checker controls do not depend on a compiled fixture.
    times = [time_at(n) for n in range(61)]
    require(times[-1] == ONE and all(b-a in (1092,1093) for a,b in zip(times,times[1:])),
            "reference recurrence")
    require(time_at(32768*60)==2**31, "signed DOS numerical boundary")
    require(time_at(TICK_LIMIT)+32768*ONE <= 2**63-1, "reserved absolute deadline interval")
    require(blob_id(b"")=="e69de29bb2d1d6434b8b29ae775ad8c2e48c5391", "empty blob")
    return 4


def read_probe(path):
    def pairs(xs):
        result = {}
        for k,v in xs:
            require(k not in result, "duplicate JSON key")
            result[k]=v
        return result
    with path.open("rb") as f:
        raw = f.read(1024*1024+1)
    require(len(raw)<=1024*1024, "input exceeds bound")
    return json.loads(raw.decode("utf-8"), object_pairs_hook=pairs)


def negative_controls(data):
    from copy import deepcopy
    edits = [
        lambda x: x["clock"].__setitem__(0, 1093),
        lambda x: x["clock"].__setitem__(0, 1092.0),
        lambda x: x["weapon"]["reference"].update(salvos=True),
        lambda x: x["checkpoint"].update(pending=0),
        lambda x: x["after"]["subset_clone"].update(cruise=0),
        lambda x: x["after"].update(omit_ramps=deepcopy(x["after"]["reference"])),
        lambda x: x["weapon"]["omit_primary_latch"].update(salvos=1),
        lambda x: x["render_publication"].update(drawn_slots=x["render_publication"]["ordered_slots"]),
        lambda x: x["modes"]["flush"].update(pending=0),
        lambda x: x["modes"]["stop_cruise_zero_tick"].update(cruise=30),
    ]
    n=0
    for edit in edits:
        changed=deepcopy(data)
        edit(changed)
        try:
            validate_probe(changed)
        except (ValueError, KeyError, TypeError):
            n+=1
        else:
            raise ValueError("contradictory fixture accepted")
    return n


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--self-test", action="store_true")
    modes.add_argument("--source-files", nargs=2, type=Path, metavar=("WIN64_ROOT", "DOS_ROOT"))
    modes.add_argument("--probe", type=Path, metavar="JSON")
    args = parser.parse_args()
    try:
        if args.self_test:
            print(f"PASS: {self_test()} independent arithmetic/checksum controls")
        elif args.source_files:
            w,d=args.source_files
            wc,wa=source_check(w, WIN64_BLOBS, WIN64_ANCHORS)
            dc,da=source_check(d, DOS_BLOBS, DOS_ANCHORS)
            print(f"PASS: {wc+dc} pinned Git blobs ({wc} Win64, {dc} DOS); {wa+da} source anchors")
        else:
            data=read_probe(args.probe)
            print(f"PASS: {validate_probe(data)} actual fixture observations; "
                  f"{negative_controls(data)} contradictory-record controls")
        return 0
    except (ValueError, OSError, TypeError, KeyError, RecursionError) as e:
        print(f"FAIL: {e}",file=sys.stderr)
        return 2


if __name__=="__main__":
    sys.exit(main())
