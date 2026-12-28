#!/usr/bin/env python3
"""Data-free transition/ownership witnesses, not a simulator or save writer."""
import argparse
from dataclasses import dataclass, replace
from fractions import Fraction
from itertools import product
from pathlib import Path

from verify_d1_wall_response import Q, check, verify_blobs

DOS = {
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "MAIN/GAMESEQ.C": "5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/GAMESAVE.C": "60653fc8a80c4f41a5e799bbba13be31b3180f64",
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/AIPATH.C": "1ebce952cdc89715a76c9d689d4a3dbf346c93cf",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/FUELCEN.C": "8af10e2644805f1dd41a73df71b24198d386c0bd",
    "MAIN/PLAYER.H": "a5c8dd4d9a9d9036637b49c754f66189bec873dd",
    "MAIN/PLAYSAVE.C": "c8d4dc1bae99b33d01236cb841f24c8cdb47d025",
    "MAIN/MORPH.C": "6c4d7b123bd0a4749e3c0486300e01de2240564c"
}
WIN = {
    "docs/savegames.md": "da8ea928efc80a3d2d4a1621d41f70543425b8fb",
    "src/core/d1_death.h": "1c586b520b28a7e09d3655d19cbc33b692eb1a86",
    "src/core/d1_progression.cpp": "71d15301f07cbc6dbd20be5f8af8210eca6b04e9",
    "src/core/flight_simulation.cpp": "4f54d5fbdbf24dd376948abbd8d92fa9a4817c40",
    "src/core/d1_laser.cpp": "4c720959a4b8a49901d33e3cba4b4c99f5fc6d17",
    "src/core/d1_robot_hits.cpp": "0dd03f683a58a8c17f12100d09fbb5658ed2bd15"
}

HOUR = 3600 * Q


@dataclass(frozen=True)
class Identity:
    mine: int
    slot: int
    generation: int


@dataclass(frozen=True)
class Entity:
    identity: Identity
    kind: str
    exploding: bool = False


def retained(entity, clear_mines):
    """Category relation; no actual engine deletion or object access."""
    transient = {"shot", "fireball", "debris"}
    return not (entity.kind in transient or
                (clear_mines and entity.kind == "mine") or entity.exploding)


def level_clock(hours, remainder, step):
    """One bounded crossing, expressed in the fixed-point clock domain."""
    combined = remainder + step
    if combined > HOUR:
        return hours + 1, combined - HOUR
    return hours, combined


def level_reset(hours, *, correct):
    return (0 if correct else hours), 0


def difficulty_state(d):
    return (7-d, Fraction(5) - Fraction(d, 2), 3+d)


def camera_ownership(initial, retries):
    """Abstract resource ownership; a viewer is always borrowed on failure."""
    return "owned" if initial or any(retries) else "borrowed"


@dataclass(frozen=True)
class Morph:
    fraction: Fraction
    owning_context: bool
    state: str = "morph"


def model_serialized_morph(morph):
    # A model of the documented normalizing policy, not game code.
    return replace(morph, fraction=Fraction(1) if morph.owning_context else morph.fraction,
                   owning_context=False,
                   state="complete" if morph.owning_context else "discard")


def identities_and_cleanup():
    kinds = ("ship", "robot", "pickup", "mine", "shot", "fireball", "debris")
    n = 0
    for kind, exploding, clear_mines in product(kinds, (False, True), (False, True)):
        entity = Entity(Identity(1, 7, 42), kind, exploding)
        expected = not exploding and (kind in ("ship", "robot", "pickup") or
                                       (kind == "mine" and not clear_mines))
        check(retained(entity, clear_mines) == expected, "cleanup category")
        fresh = replace(entity, identity=Identity(2, 7, 42))
        check(entity.identity != fresh.identity, "new mine is new identity scope")
        check(replace(entity).identity == entity.identity, "same-mine retention")
        n += 1
    # Slot is not a generation; captured update order is not serialization order.
    old, reused = Identity(1, 4, 20), Identity(1, 4, 21)
    check(old != reused and old.slot == reused.slot, "reused slot")
    saved = (Identity(1, 17, 7), Identity(1, 2, 99), Identity(1, 0, 0))
    check(max((0, *(i.generation for i in saved))) + 1 == 100, "DOS reconstructed frontier")
    sorted_records = tuple(sorted(saved, key=lambda x: x.slot))
    check(sorted_records != saved and set(sorted_records) == set(saved), "separate live order")
    for lives, reactor in product((1, 2, 3), (False, True)):
        outcome = "game-over" if lives == 1 else "advance" if reactor else "same-mine"
        check((outcome == "same-mine") == (lives > 1 and not reactor), "respawn boundary")
    return n


def clocks():
    n = 0
    for h, offset, dt in product(range(8), range(-16, 1), range(17)):
        r = HOUR + offset
        a, b = level_clock(h, r, dt)
        check(a * HOUR + b == h * HOUR + r + dt, "rollover conserves elapsed time")
        check(0 <= b <= HOUR, "bounded remainder")
        check((a != h) == (r + dt > HOUR), "historical strict threshold")
        check(level_reset(a, correct=True) == (0, 0), "reset both components")
        check(level_reset(a, correct=False)[0] == a, "historical stale component")
        n += 1
    check(level_clock(0, HOUR, 0) == (0, HOUR), "exact boundary")
    check(level_clock(0, HOUR, 1) == (1, 1), "one unit crossing")
    check(level_reset(2, correct=False) == (2, 0), "LVL-01 two stale hours")
    return n


def camera_cases():
    n = 0
    for initial, retries in product((False, True),
                                    [r for length in range(5) for r in product((False, True), repeat=length)]):
        ownership = camera_ownership(initial, retries)
        # Compare abstract cleanup authorization, never actual deletion.
        desired_release = ownership == "owned"
        historical_release = True
        check(desired_release == (initial or any(retries)), "release only owned camera")
        check((historical_release != desired_release) == (not initial and not any(retries)),
              "RSP-01 persistent fallback")
        n += 1
    return n


def restore_cases():
    d_cases = 0
    for old, saved in product(range(5), repeat=2):
        before, desired = difficulty_state(old), difficulty_state(saved)
        check((before != desired) == (old != saved), "RST-01 derived state mismatch")
        # A saved complete midlevel overlay is a control for the dormant path.
        overlay = desired
        check(overlay == difficulty_state(saved), "midlevel overlay control")
        check(before[0] - desired[0] == saved-old, "minimum ammo difference")
        check(before[1] - desired[1] == Fraction(saved-old, 2), "gate interval difference")
        check(before[2] - desired[2] == old-saved, "capacity difference")
        d_cases += 1

    p_cases = 0
    for old, saved, highwater, level in product((False, True), (False, True), (1, 5), (1, 4, 7)):
        # Illustrative intended policy: evaluate the restored flag, not the outgoing session.
        history = highwater if old else max(highwater, level)
        expected = highwater if saved else max(highwater, level)
        check((history != expected) == (old != saved and level > highwater), "RST-02 policy mismatch")
        p_cases += 1

    lunacy_cases = 0
    for old, saved in product((False, True), repeat=2):
        history = old or saved
        check((history != saved) == (old and not saved), "RST-03 retained active mode")
        lunacy_cases += 1
    return d_cases, p_cases, lunacy_cases


def morph_cases():
    n = 0
    for part, context in product(range(9), (False, True)):
        live = Morph(Fraction(part, 8), context)
        record = model_serialized_morph(live)
        observed = replace(live)
        check(observed == live and observed is not live, "observational capture")
        check(record != live, "historical normalization changes active state")
        check(record.state == ("complete" if context else "discard"), "separate owner outcomes")
        check(live.fraction == Fraction(part, 8), "reference unmodified")
        n += 1
    return n


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dos-root", type=Path)
    parser.add_argument("--win-root", type=Path)
    args = parser.parse_args()
    if args.dos_root is not None:
        verify_blobs(args.dos_root, DOS)
    if args.win_root is not None:
        verify_blobs(args.win_root, WIN)
    cleanup = identities_and_cleanup()
    clock = clocks()
    camera = camera_cases()
    difficulty, policy, lunacy = restore_cases()
    morph = morph_cases()
    print(f"PASS: {cleanup} cleanup cases, 6 death branches, {clock} clock cases, "
          f"{camera} camera ownership cases, {difficulty} difficulty pairs, "
          f"{policy} pilot-policy cases, {lunacy} Lunacy pairs, {morph} morph cases; "
          "identity/frontier/order controls. Symbolic only.")


if __name__ == "__main__":
    main()
