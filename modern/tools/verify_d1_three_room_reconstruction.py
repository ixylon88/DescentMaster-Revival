#!/usr/bin/env python3
"""Independent readback verification of the native A/P inverse experiment."""
import argparse
from pathlib import Path
import verify_d1_three_room_projection as v


def parse_restored(path, profile):
    """Reuse the strict diagnostic row reader with a distinct header/itinerary.

    The native output has two snapshots per input phase, not the original
    experiment's cold/warm/repeated lanes. Validate exact identity/order here;
    the shared row grammar and integer domain checks remain independent of C++.
    """
    v.require(path.stat().st_size <= 64 * 1024 * 1024, "restored projection too large")
    phases, _ = v.itinerary(profile)
    result = {}
    with path.open(encoding="ascii", newline="") as stream:
        v.require(stream.readline() == f"D1-NATIVE-RECONSTRUCTION\t1\t{profile}\n", "inverse output header")
        for phase in phases:
            for lane in ("restored", "end"):
                v.require(stream.readline() == f"SNAP\t{lane}\t{phase}\n", f"missing {lane}/{phase}")
                rows = v.read_fields(stream)
                result[lane, phase] = rows
        v.require(stream.readline() == "DONE\n" and not stream.read(1), "extra or incomplete output")
    return result


def compare(actual, expected, cache_zero, context):
    diff = {k for k in actual.keys() | expected.keys() if actual.get(k) != expected.get(k)}
    cache = "observation.pilot_radius"
    v.require(actual.get(cache) == ("i32", 0 if cache_zero else v.ONE), f"{context}: cache phase")
    v.require(diff == ({cache} if cache_zero else set()), f"{context}: fields differ {sorted(diff)}")


def verify(profile, reference, output):
    original = v.parse(reference, profile)
    restored = parse_restored(output, profile)
    phases, _ = v.itinerary(profile)
    base = original["base", "unplayed"]
    for phase in phases:
        state = original["control", phase]
        actual = restored["restored", phase]
        last = restored["end", phase]
        n = v.tick_for(("control", phase))
        v.validate(actual, n, profile)
        v.validate(last, 40, profile)
        compare(actual, state, True, f"{profile}/{phase} immediate")
        compare(last, original["control", "tick40"], phase == "tick40", f"{profile}/{phase} suffix end")
        v.require(v.logical(actual) == v.rebuild(base, v.make_delta(base, state)), "native readback differs from independent overlay")
        if profile == "P":
            v.pickup_phase(actual, ("control", phase))
            v.pickup_phase(last, ("control", "tick40"))
            v.require(v.pickup_membership(base, v.logical(actual)) == v.group(actual, "derived.pickups"), "native placed membership")
    # Negative controls for the comparison, based on actual restored output.
    first = restored["restored", "first"]
    expected = original["control", "first"]
    for key, value in (("observation.pilot_radius", ("i32", v.ONE)),
                       ("flight.remainder", ("u64", 0)),
                       ("launcher.warning.elapsed", ("i32", 0))):
        bad = dict(first)
        bad[key] = value
        try:
            compare(bad, expected, True, key)
        except ValueError:
            continue
        raise ValueError(f"comparison accepted incorrect restored {key}")
    print(f"INDEPENDENT NATIVE READBACK {profile} PASS: {len(phases)} immediate + {len(phases)} suffix endpoints; 3 negative comparisons")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", choices=("A", "P"), required=True)
    parser.add_argument("reference", type=Path)
    parser.add_argument("restored", type=Path)
    args = parser.parse_args()
    verify(args.profile, args.reference, args.restored)


if __name__ == "__main__":
    main()
