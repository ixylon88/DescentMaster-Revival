#!/usr/bin/env python3
"""Check the first synthetic field contract and small independent logical oracles.

No engine execution, native reader/writer, file schema or editor permission.
"""
import argparse
import copy
import csv
import hashlib
import json
from pathlib import Path
import unittest

FORMATS = Path("docs/file-formats")
FIELDS = FORMATS / "D1_THREE_ROOM_FIELDS.tsv"
EVIDENCE = FORMATS / "D1_THREE_ROOM_EVIDENCE.json"
CLASSIFICATION = FORMATS / "D1_LOGICAL_DIFF_CLASSIFICATION.tsv"
HEADER = ("record", "members", "mode", "domain", "groups", "source", "rule")
MODES = set("ANCHOR BASIS CONTEXT DERIVE FIXED GATE LIFE NEW ORDER OUTSIDE PATCH".split())

# Independent inventory of the reviewed native declarations and proposed
# logical envelope/explicit omissions. This is not a C++ parser or ABI.
# Nested records are expanded once and instantiated by the named owner(s).
EXPECTED = {
    "Envelope": "contract_version rules_id recipe_id phase profile resource_identity campaign_ledger automap GPU_preview",
    "Recipe": "start ship_parameters radius collision gun_points weapon_definitions robot_placements pickup_placements appearance_duration appearance_sound capabilities",
    "FlightCheckpoint": "segments difficulty auto_level debris_limit animated_pickups entry pilot ship ticks remainder pitch heading cruise fire secondary flare drops doors triggers effects palette launcher feedback items",
    "Derived": "flight_time pickup_time used_slots bodies pilot_radius",
    "PlayerResources": "energy shields flags lives hostages_on_board dead ghost endlevel inventory cloak_time invulnerable_time signature total_kills score",
    "WeaponInventory": "primary_flags secondary_flags laser_level primary_ammo secondary_ammo primary secondary",
    "FlightState": "position velocity rotational_velocity orientation turnroll segment",
    "LauncherCheckpoint": "level_slots clock next_flare next_missile offset primary secondary side_port frame spread_horizontal proximity smart mega shot_sequence pending_warning weapon_random pursuit_random item_random offspring_random path_random robot_random claw_random alert_random cloak agitation robot_fire pending_alerts alerts muzzle_lights next_muzzle_light bolts impacts fusion reactor free_slots targets bosses generated deaths factories debris rendered warning appearance appearance_sound_pending sounds wall_sounds",
    "LaserClock": "next last",
    "CloakCheckpoint": "random active",
    "MuzzleLight": "position segment remaining",
    "Alert": "room strength",
    "LaserBolt": "slot pilot_shot weapon level position velocity orientation segment life radius damage_multiplier age shields goal tracking last_hit owner_robot bouncing silent pilot_distance stuck_segment stuck_side",
    "LevelRobot": "slot segment position type behavior mounts weapon animated movable shields motion awareness joints",
    "RobotAwareness": "intent pursuit path goal_side visibility previous_visibility since_check memory alert last_seen skip pursuing danger_shot next_fire gun rapid stimulus",
    "RobotPath": "count index direction submode segments points",
    "RobotJoints": "angles goals rates current goal",
    "D1Flash": "palette_ mixed_ pickup_random_ pending_fusion_draw_",
    "RenderedRobots": "objects_ count_ drawn_",
    "HomingWarning": "distance_ elapsed_ pending_",
    "PlayerAppearance": "position remaining left right segment",
    "CombatSound": "id segment position left right cue",
    "FeedbackCheckpoint": "added score_time message_time messages sounds selections",
    "PickupResult": "id used value kind",
    "SelectionSound": "id restart",
    "PickupCheckpoint": "placed removed last_rescue slots live equipment_random",
    "Removed": "slot kind id",
    "FactoryCheckpoint": "count duration changed random",
    "D1Debris": "debris_ random_",
    "DeferredNative": "lava_random_ last_lava_hiss_ death_state failed_escape exit_motion pending_births pending_item_drops pending_kills matcen_audio",
    "External": "secondary_launch_report observers host_input device_audio render_cache",
}
# Critical dispositions are independent of representational width.
REQUIRED_MODES = {
    "FlightCheckpoint.entry": "ANCHOR",
    "FlightCheckpoint.ticks": "ANCHOR",
    "FlightCheckpoint.remainder": "ANCHOR",
    "FlightCheckpoint.fire": "PATCH",
    "FlightCheckpoint.doors": "FIXED",
    "LauncherCheckpoint.primary": "DERIVE",
    "LauncherCheckpoint.secondary": "DERIVE",
    "LauncherCheckpoint.frame": "ANCHOR",
    "LauncherCheckpoint.free_slots": "ORDER",
    "LauncherCheckpoint.bolts": "ORDER",
    "LaserBolt.pilot_shot": "NEW",
    "LaserBolt.slot": "NEW",
    "LaserBolt.goal": "NEW",
    "LaserBolt.tracking": "NEW",
    "RenderedRobots.drawn_": "ORDER",
    "RenderedRobots.objects_": "ORDER",
    "D1Flash.palette_": "PATCH",
    "D1Flash.pickup_random_": "ANCHOR",
    "HomingWarning.elapsed_": "PATCH",
    "PickupCheckpoint.removed": "LIFE",
    "PickupCheckpoint.equipment_random": "ANCHOR",
    "DeferredNative.lava_random_": "GATE",
    "DeferredNative.last_lava_hiss_": "GATE",
    "Envelope.phase": "GATE",
    "Envelope.resource_identity": "OUTSIDE",
    "External.secondary_launch_report": "OUTSIDE",
}
ONE = 65536
NS_SCALE = 1_000_000_000
POOL = 256
MAX_TICKS = ((2**63 - 1) // ONE - 32768) * 60


def check(ok, message):
    if not ok:
        raise ValueError(message)


def load_rows(path):
    with path.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream, delimiter="\t")
        check(tuple(reader.fieldnames or ()) == HEADER, "wrong field header")
        return list(reader)


def git_blob(path):
    data = path.read_bytes()
    return hashlib.sha1(f"blob {len(data)}\0".encode("ascii") + data).hexdigest()


def verify_pins(root, pins):
    for name, sha in pins.items():
        check(len(sha) == 40 and all(c in "0123456789abcdef" for c in sha), f"invalid pin {name}")
        check(git_blob(root / name) == sha, f"source changed: {name}")
    return len(pins)


def verify_catalog(rows, groups, sources):
    seen = {}
    mapped = set()
    for row in rows:
        check(set(row) == set(HEADER) and all(row[x] for x in HEADER), "missing field metadata")
        record = row["record"]
        check(record in EXPECTED, f"unknown record {record}")
        check(row["mode"] in MODES, f"unknown mode {row['mode']}")
        check(row["source"] in sources, f"unreviewed source {row['source']}")
        group_ids = row["groups"].split(",")
        check(set(group_ids) <= groups and len(set(group_ids)) == len(group_ids), "unknown or duplicate group")
        mapped.update(group_ids)
        for member in row["members"].split(","):
            key = f"{record}.{member}"
            check(member in EXPECTED[record].split() and key not in seen, f"unknown or duplicate field {key}")
            seen[key] = row["mode"]
    required = {f"{record}.{member}" for record, members in EXPECTED.items() for member in members.split()}
    check(set(seen) == required, f"field coverage differs: {sorted(required-set(seen))}")
    check(mapped == groups, "not all prior groups have a disposition")
    for key, mode in REQUIRED_MODES.items():
        check(seen.get(key) == mode, f"wrong authority/disposition: {key}")
    for key in ("weapon_random", "pursuit_random", "item_random", "offspring_random", "path_random",
                "robot_random", "claw_random", "alert_random"):
        check(seen[f"LauncherCheckpoint.{key}"] == "ANCHOR", f"missing RNG anchor: {key}")
    return len(seen), len(mapped)


# These independent arithmetic examples are NOT the native state or wire format.
def integer(value, low, high):
    check(type(value) is int and low <= value <= high, "integer domain")
    return value


def time_at(tick):
    integer(tick, 0, MAX_TICKS - 1)
    return (tick // 60) * ONE + ((tick % 60) * ONE) // 60


def advance_residue(tick, remainder, ns):
    integer(tick, 1, 40)
    integer(remainder, 0, NS_SCALE - 1)
    integer(ns, 0, 100_000_000)
    n, residue = divmod(remainder + 60 * ns, NS_SCALE)
    return tick + n, residue


def validate_subset(s):
    """Small abstract projection only: identity, ordered pool, target, key and clock."""
    integer(s["tick"], 1, 40)
    integer(s["remainder"], 0, NS_SCALE - 1)
    integer(s["frontier"], 0, 2**64 - 1)
    integer(s["warning"], 0, s["frontier"])
    check(type(s["tap"]) is bool, "tap type")
    integer(s["random"], 0, 2**32 - 1)
    claimed = set()
    prior = 0
    check(len(s["bolts"]) <= 128, "bolt cap")
    for slot, seq, goal, lock, life in s["bolts"]:
        integer(slot, 0, POOL - 1)
        integer(seq, prior + 1, s["frontier"])
        prior = seq
        check(slot not in claimed, "duplicate occupied pool slot")
        claimed.add(slot)
        for ref in (goal, lock):
            check(ref is None or (type(ref) is int and ref == 1), "not a placed robot reference")
        integer(life, 0, 2**31 - 1)
    for slot in s["free"]:
        integer(slot, 0, POOL - 1)
        check(slot not in claimed, "duplicate or occupied free slot")
        claimed.add(slot)
    check(claimed == set(range(POOL)), "incomplete pool partition")
    check(len(s["candidates"]) <= 50, "candidate cap")
    for slot in s["candidates"] + s["drawn"]:
        integer(slot, 1, 1)
    check(len(set(s["drawn"])) == len(s["drawn"]) and set(s["candidates"]) <= set(s["drawn"]), "draw projection")
    check(s["profile"] in ("A", "P"), "unknown profile")
    check(type(s["removed"]) is list and (not s["removed"] or
          (s["profile"] == "P" and s["removed"] == [(0, "Powerup", 4)])), "invalid tombstone")
    if s["removed"]:
        slot, kind, item_id = s["removed"][0]
        integer(slot, 0, 0)
        check(type(kind) is str and kind == "Powerup", "tombstone kind")
        integer(item_id, 4, 4)
    integer(s["flags"], 0, 2)
    check(s["flags"] == (2 if s["removed"] else 0), "key/removal conflict")
    return s


def example():
    return {"profile": "A", "tick": 1, "remainder": 200_000_000, "frontier": 7,
            "warning": 5, "tap": False, "random": 0,
            "bolts": [(2, 5, 1, None, ONE), (4, 7, None, None, 0)],
            "free": [i for i in range(POOL) if i not in (2, 4)],
            "candidates": [1], "drawn": [1], "removed": [], "flags": 0}


def scalar_overlay(base, replacements):
    result = copy.deepcopy(base)
    for key, value in replacements.items():
        check(key in base and type(value) is type(base[key]), "unknown or wrong-typed replacement")
        result[key] = value
    return result


def self_test(rows, groups, sources):
    class ContractTests(unittest.TestCase):
        def reject_catalog(self, change):
            mutant = copy.deepcopy(rows)
            change(mutant)
            with self.assertRaises(ValueError):
                verify_catalog(mutant, groups, sources)

        def reject_model(self, change):
            mutant = example()
            change(mutant)
            with self.assertRaises(ValueError):
                validate_subset(mutant)

        def test_catalog_missing(self):
            self.reject_catalog(lambda r: r.pop())

        def test_catalog_duplicate(self):
            self.reject_catalog(lambda r: r.append(r[0]))

        def test_catalog_wrong_ownership(self):
            self.reject_catalog(lambda r: next(x for x in r if x["members"] == "free_slots").update(mode="DERIVE"))

        def test_catalog_unknown_group(self):
            self.reject_catalog(lambda r: r[0].update(groups="BOGUS"))

        def test_catalog_unknown_source(self):
            self.reject_catalog(lambda r: r[0].update(source="missing.h"))

        def test_catalog_lost_lava_gate(self):
            self.reject_catalog(lambda r: next(x for x in r if x["members"] == "lava_random_,last_lava_hiss_").update(mode="DERIVE"))

        def test_clock_exact(self):
            self.assertEqual(time_at(1), 1092)
            self.assertEqual(time_at(60), ONE)
            self.assertEqual(advance_residue(1, 200_000_000, 13_333_333), (1, 999_999_980))
            self.assertEqual(advance_residue(1, 999_999_980, 1), (2, 40))
            self.assertEqual(advance_residue(2, 40, 16_666_666), (3, 0))
            self.assertEqual(advance_residue(2, 20, 16_666_666), (2, 999_999_980))
            with self.assertRaises(ValueError):
                time_at(MAX_TICKS)

        def test_pool_order_distinct(self):
            a = validate_subset(example())
            b = copy.deepcopy(a)
            b["free"][0], b["free"][1] = b["free"][1], b["free"][0]
            validate_subset(b)
            self.assertEqual(set(a["free"]), set(b["free"]))
            self.assertNotEqual(a["free"][0], b["free"][0])

        def test_pool_rejection(self):
            self.reject_model(lambda s: s["free"].__setitem__(0, 2))
            self.reject_model(lambda s: s["free"].pop())
            self.reject_model(lambda s: s["free"].__setitem__(1, s["free"][0]))

        def test_shot_and_target_rejection(self):
            self.reject_model(lambda s: s["bolts"].__setitem__(1, (4, 5, None, None, 0)))
            self.reject_model(lambda s: s["bolts"].__setitem__(1, (4, 7, 0, None, 0)))
            self.reject_model(lambda s: s.update(warning=8))

        def test_empty_draw_distinct(self):
            s = example()
            s["candidates"] = []
            validate_subset(s)
            self.assertEqual(s["drawn"], [1])
            self.reject_model(lambda a: a.update(drawn=[]))

        def test_pickup_tombstone(self):
            valid = example()
            valid.update(profile="P", removed=[(0, "Powerup", 4)], flags=2)
            validate_subset(valid)
            self.reject_model(lambda s: s.update(removed=[(0, "Powerup", 4)], flags=2))
            self.reject_model(lambda s: s.update(profile="P", removed=[(1, "Powerup", 5)], flags=2))
            self.reject_model(lambda s: s.update(profile="P", removed=[(0, "Powerup", 4)], flags=0))
            self.reject_model(lambda s: s.update(profile="P", removed=[(False, "Powerup", 4)], flags=2))

        def test_typed_overlay_fresh(self):
            base = {"amount": 100, "tap": True, "clock": 6}
            changes = {"amount": 0, "tap": False}
            self.assertEqual(scalar_overlay(base, changes), {"amount": 0, "tap": False, "clock": 6})
            self.assertEqual(scalar_overlay(base, {}), base)
            self.assertEqual(base, {"amount": 100, "tap": True, "clock": 6})
            with self.assertRaises(ValueError):
                scalar_overlay(base, {"tap": 0})

        def test_numeric_type_and_bounds(self):
            validate_subset(example())  # zero RNG, zero life and no-target valid
            self.reject_model(lambda s: s.update(remainder=NS_SCALE))
            self.reject_model(lambda s: s.update(tap=0))
            self.reject_model(lambda s: s.update(random=-1))
            self.reject_model(lambda s: s.update(tick=True))
            self.reject_model(lambda s: s.update(frontier=2**64))

    result = unittest.TextTestRunner(verbosity=2).run(unittest.defaultTestLoader.loadTestsFromTestCase(ContractTests))
    check(result.wasSuccessful(), "self-test failed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--win64", type=Path, help="independently obtained pinned Win64 source tree")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    evidence = json.loads((args.root / EVIDENCE).read_text(encoding="utf-8"))
    rows = load_rows(args.root / FIELDS)
    with (args.root / CLASSIFICATION).open(encoding="utf-8", newline="") as stream:
        groups = {r["id"] for r in csv.DictReader(stream, delimiter="\t")}
    check(len(groups) == 86, "unexpected earlier catalog")
    count, covered = verify_catalog(rows, groups, evidence["win64"]["files"])
    research = verify_pins(args.root, evidence["research"]["files"])
    native = verify_pins(args.win64, evidence["win64"]["files"]) if args.win64 else "not checked"
    if args.self_test:
        self_test(rows, groups, evidence["win64"]["files"])
    print(f"THREE ROOM FIELD CONTRACT PASS: {len(rows)} clauses, {count} named members, "
          f"{len(EXPECTED)} records, {covered} group dispositions, "
          f"{research} research pins; native pins: {native}")
    print("Structural catalog and abstract subset only; no native disk run or engine test.")


if __name__ == "__main__":
    main()
