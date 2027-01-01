#!/usr/bin/env python3
"""Build a typed native-adapter input from independently reconstructed A/P overlays.

This is a research interchange, not the save-file grammar. The only input to
native construction is the complete logical authority map reconstructed in
Python; no native checkpoint, copied object bytes, or derived caches cross it.
"""
import argparse
from pathlib import Path
import verify_d1_three_room_projection as v


def prepare(profile, projection, output):
    snapshots = v.parse(projection, profile)
    base = snapshots["base", "unplayed"]
    anchors, _ = v.itinerary(profile)
    v.validate_anchors(snapshots, profile)
    rows_count = 0
    # Basis and all controls are independently checked before any interchange.
    v.validate(base, 0, profile)
    if profile == "P":
        v.pickup_phase(base, ("base", "unplayed"))
    with output.open("x", encoding="ascii", newline="\n") as f:
        f.write(f"D1-RECONSTRUCT\t1\t{profile}\n")
        for a in anchors:
            state = snapshots["control", a]
            v.validate(state, v.tick_for(("control", a)), profile)
            delta = v.make_delta(base, state)
            rebuilt = v.rebuild(base, delta)
            v.require(rebuilt == v.logical(state), f"{a}: reconstructed authority differs")
            if profile == "P":
                v.pickup_phase(state, ("control", a))
                v.require(v.pickup_membership(base, rebuilt) == v.group(state, "derived.pickups"),
                          f"{a}: reconstructed pickup membership differs")
            # Deliberately no recipe fields (registered by recipient), derived
            # views, gate observations or mirrored weapon selections.
            v.require(not any(k.startswith(("recipe.", "gate.", "derived.", "observation."))
                              or k in ("launcher.primary", "launcher.secondary") for k in rebuilt),
                      "non-authority field")
            f.write(f"SNAP\t{a}\n")
            for key, (typ, value) in sorted(rebuilt.items()):
                val = ("true" if value else "false") if typ == "bool" else str(value)
                f.write(f"F\t{key}\t{typ}\t{val}\n")
            f.write("END\n")
            rows_count += len(rebuilt)
        f.write("DONE\n")
    print(f"RECONSTRUCTED AUTHORITY {profile}: {len(anchors)} anchors, {rows_count} typed field rows")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", choices=("A", "P"), required=True)
    parser.add_argument("projection", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    prepare(args.profile, args.projection, args.output)


if __name__ == "__main__":
    main()
