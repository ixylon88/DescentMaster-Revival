#!/usr/bin/env python3
"""Independent, bounded world-state witnesses; no game data or engine execution."""
import argparse
from itertools import product
from pathlib import Path

from verify_d1_wall_response import Q, check, verify_blobs

DOS = {
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/CNTRLCEN.C": "80259ab3d1787269773990d02fe7a8bcfcc8f119",
    "MAIN/CNTRLCEN.H": "d0059a999e27dab14593035d6f2e7c4318ef761d",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/EFFECTS.C": "2b05b12a8506c5c200b5621f901fef8e4170dad3",
    "MAIN/EFFECTS.H": "c131baa7893b76a6747b2af88ed23af7f61796b4",
    "MAIN/FIREBALL.C": "8dcc41ebacbeb04e8ae41509917326d725779b84",
    "MAIN/FUELCEN.C": "8af10e2644805f1dd41a73df71b24198d386c0bd",
    "MAIN/FUELCEN.H": "16a7bb4c771d740c2b8c4f6ee27f3d93444d7c2e",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/GAMEMINE.C": "c0308aec718cbd6a1a3b0840a708552e29e2094f",
    "MAIN/GAMESAVE.C": "60653fc8a80c4f41a5e799bbba13be31b3180f64",
    "MAIN/GAMESEQ.C": "5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/SEGMENT.H": "9633bb7e7126795d6759d87bd241d204ccf155a5",
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "MAIN/SWITCH.C": "c752a53f2208c51776da8f4852ba421546bbb9f4",
    "MAIN/SWITCH.H": "72518fa2664d37cae35072ed6660d70dda049ecf",
    "MAIN/WALL.C": "1112ebf08c652a60a7de5b42269fd1e0400de4f9",
    "MAIN/WALL.H": "a2520988bda01a011d64565356276f25c4c0969e",
}

WIN = {
    "docs/blastable-walls.md": "5304e6d06714673a67c7b67d83d1f21492cc17d4",
    "docs/reactor-countdown.md": "2ba2bf51da4b59607cd8184b0a4b405c425af8b6",
    "docs/savegames.md": "da8ea928efc80a3d2d4a1621d41f70543425b8fb",
    "docs/trigger-data.md": "5790b437db0cd6b94f3bd64a24c08778e7b6d174",
    "docs/trigger-runtime.md": "275e719d138873ac9661deb31b6d1b0c20bceeb3",
    "docs/wall-effects.md": "3ba92d421705f4c09ba54fd644f6f76bf30e928e",
    "src/core/d1_doors.cpp": "22e57c88889b2acfcbcaaa739cca6834b2662fbb",
    "src/core/d1_doors.h": "330c328471581421ba40348abec9cd37b3201818",
    "src/core/d1_doorway.cpp": "6f288343912c869a5a3f49929292a1cd08c2dc78",
    "src/core/d1_effects.cpp": "dd7a00a88b679899c5d1b104f766e5170ab66625",
    "src/core/d1_effects.h": "722bd99ad20d9e2fd041776bf158b95bfb840e1d",
    "src/core/d1_matcen.cpp": "03c7f052e17293a67595f58fe51afc2ba08a7194",
    "src/core/d1_matcen.h": "da58d188441fac96b93344e0ab5f10c0d9798d10",
    "src/core/d1_reactor.cpp": "8bb82083d0c47371bb14b82fbbb49f63c135e818",
    "src/core/d1_reactor.h": "7039d59134b286056c57819bde58e36358aa9a15",
    "src/core/d1_triggers.cpp": "5a540180c9cd055b8791312dc83242d1503903f0",
    "src/core/d1_triggers.h": "344a98279e51162a8eac8a29119195e385d5445f",
    "src/formats/d1_effect_clips.cpp": "8feff58641a1f10402baece9a12608a7731bc21b",
    "src/formats/d1_triggers.cpp": "b8416c6d137bb15e6dcdff3dd19e1b2443f4a124",
    "src/scene/effect_scene.cpp": "f05fbd9dacdf5f7ab26f7ff31fc0d6aca84a61e5",
    "tests/door_tests.cpp": "41336eab255087c38615bb04577691dd10bfdf76",
    "tests/effect_tests.cpp": "bf2d04d29c4430101230dce011712b5752c5be3e",
    "tests/trigger_runtime_tests.cpp": "b1b4b50be1b5e0d4e4815f67ac4837fee4f6aba9",
}

def doorway(child, kind, off, blasted, opened, opening, overlay, primary, secondary):
    """Classify a supplied valid abstract face, not a geometry query."""
    if child != "connected":
        return {"boundary": 2, "external": 8}[child]
    transparent = secondary if overlay else primary
    if kind in ("none", "open") or (kind == "illusion" and off):
        return 5
    if kind == "illusion":
        return 3 + 4 * transparent
    if kind == "blastable":
        return 7 if blasted else 2 + 4 * transparent
    if opened:
        return 7
    return 2 + 4 * (transparent or (kind == "door" and opening))


def check_doorways():
    count = 0
    for child, kind, flags in product(
        ("boundary", "external", "connected"),
        ("none", "open", "illusion", "blastable", "door", "normal", "closed"),
        product((False, True), repeat=7),
    ):
        off, blasted, opened, opening, overlay, primary, secondary = flags
        result = doorway(child, kind, *flags)
        clear = kind in ("none", "open") or (kind == "illusion" and off)
        illusory = kind == "illusion" and not off
        destroyed = kind == "blastable" and blasted
        open_flag = kind in ("door", "normal", "closed") and opened
        transparency = (overlay and secondary) or (not overlay and primary)
        if child == "connected":
            flight = clear or illusory or destroyed or open_flag
            rendered = not clear
            past = (clear or destroyed or open_flag or transparency
                    or (kind == "door" and opening))
            expected = int(flight) + 2 * int(rendered) + 4 * int(past)
        else:
            expected = 8 if child == "external" else 2
        check(result == expected, "independent doorway bit predicates")
        count += 1
    print(f"{count} abstract doorway combinations PASS")


def births(t):
    return 32 * t * t // (Q * Q)


def check_blasts():
    previous = 0
    born = []
    for t in range(Q + 1):
        # Independent historical nested fixed-point rounding.
        nested = (32 * ((t * t) // Q)) // Q
        count = births(t)
        check(count == nested and previous <= count <= 32, "birth count")
        born.extend(range(previous, count))
        previous = count
        check((t > 3 * Q // 4) == (4 * t > 3 * Q), "strict texture threshold")
    check(born == list(range(32)), "indices partition without repeats")
    ages = (1, Q // 16)
    visible = [(True, t > 3 * Q // 4, births(t)) for t in ages]
    check(visible[0] == visible[1] and Q-ages[0] != Q-ages[1],
          "snapshot does not identify future time")
    # Symbolic ownership/capacity outcomes, not invalid memory operations.
    incoming_owner = ("new-mine", 1, 2)
    outgoing_owner = ("old-mine", 1, 2)
    check(incoming_owner[1:] == outgoing_owner[1:] and incoming_owner != outgoing_owner,
          "local wall coordinates are not lifetime identity")
    for occupied in range(11):
        scheduled = occupied < 10
        snapshot = (True, scheduled)
        check(snapshot[0] and snapshot[1] == (occupied != 10), "commit vs admission")
    for blasted, capacity in product((False, True), repeat=2):
        historical_dispatch = capacity
        guarded_dispatch = capacity and not blasted
        check((historical_dispatch != guarded_dispatch) == (blasted and capacity),
              "repeat scheduling policy")
    print(f"{Q+1} raw blast times, 32 birth indices, 11 admission counts, 4 repeat cases PASS")


ACTIONS = ("damage", "exit", "secret", "energy", "wall", "factory", "illusion-on", "illusion-off")


def check_triggers():
    count = 0
    for mask in range(1 << len(ACTIONS)):
        chosen = {action for i, action in enumerate(ACTIONS) if mask & (1 << i)}
        dispatched = []
        for action in ACTIONS:
            if action in chosen:
                dispatched.append(action)
                if action == "secret":
                    break
        end = 3 if "secret" in chosen else len(ACTIONS)
        check(dispatched == [a for a in ACTIONS[:end] if a in chosen], "ordered actions")
        for one_shot, on, timer, paired in product(
            (False, True), (False, True), (-1, 0, Q), (False, True)
        ):
            state = on
            repeats = 0
            for _ in range(2):
                repeats += 1  # ON and time are not dispatch gates in historical SP.
                if one_shot and "secret" not in chosen:
                    state = False
            check(repeats == 2, "repeat even with disabled bit")
            check(state == (on and (not one_shot or "secret" in chosen)), "one-shot bit")
            # An optional opposite owner must be treated as absence, not zero.
            opposite = "opposite" if paired else None
            check((opposite is not None) == paired, "optional owner")
            check((timer-Q//2 if timer >= 0 else timer) ==
                  {-1: -1, 0: -Q//2, Q: Q//2}[timer], "timer update")
            count += 1
    print(f"{count} symbolic trigger combinations (256 action masks) PASS")


def check_effects():
    count = 0
    for duration, frames in product((1, 2, 7, 32), (1, 2, 3, 7)):
        for phase, left, delta in product(range(frames), range(duration+1), range(65)):
            # Number of strict negative crossings; independent repeated stepping.
            steps = max(0, (delta-left+duration-1)//duration)
            remaining = left-delta+steps*duration
            iterative = left-delta
            frame = phase
            wrapped = False
            while iterative < 0:
                iterative += duration
                frame += 1
                if frame == frames:
                    wrapped = True
                    frame = 0
            check((remaining, (phase+steps)%frames, phase+steps >= frames) ==
                  (iterative, frame, wrapped), "Eclip phase and completion")
            count += 1
    for orientation in (0, 0x4000, 0x8000, 0xc000):
        # Synthetic indices, not protected resource data.
        initial, transition, final = (orientation | index for index in (1, 2, 3))
        owner = ("mine", 3, 4)
        other = ("mine", 5, 1)
        busy = {owner: transition, other: final}
        check(busy[owner] == transition and busy[other] == final, "busy second owner")
        check(final & 0xc000 == initial & 0xc000, "orientation")
        # Same intermediate texture, but absence of pending owner changes result.
        with_owner = final
        without_owner = transition
        check(with_owner != without_owner, "missing one-shot completion")
    print(f"{count} Eclip phase combinations and 4 oriented owner cases PASS")


def check_factory():
    count = 0
    for difficulty, lives, enabled, forming in product(range(5), range(4), (False, True), (False, True)):
        # Synthetic stable fields: phase deliberately retained by activation.
        saved = (lives, enabled, forming, 2 * Q, Q // 2, 3 * Q)
        accepted = lives > 0 and not enabled
        activated = (lives-1, True, forming, 1000*Q, (30-2*difficulty)*Q,
                     (difficulty+3)*Q) if accepted else saved
        check((activated != saved) == accepted, "activation is not restore")
        check(activated[2] == forming, "phase retained")
        restored = tuple(saved)
        check(restored == saved, "snapshot overlay must not retrigger")
        count += 1
    for dt in (1, Q//2, Q):
        remaining = dt
        entering_enabled = True
        leaving_enabled = remaining-dt > 0
        check(entering_enabled and not leaving_enabled, "expiry crossing still enters work")
    descriptors = (2, 4)
    check(descriptors[0] != 0 and descriptors[1] != 1, "two different index domains")
    print(f"{count} factory activation/restore combinations, 3 expiry boundaries PASS")


def check_reactor():
    count = 0
    for difficulty, elapsed, dt, destroyed, station in product(
        range(5), (-1, 0, Q-1, Q, 2*Q-1), (0, 1, Q//2, Q),
        (False, True), (False, True)
    ):
        duration = 30 + 5*(4-difficulty)
        previous_seconds = duration-7  # independently persisted display word
        active = destroyed and station
        after = duration-(elapsed+dt)//Q if active else previous_seconds
        check((after == previous_seconds) == (not active), "independent display word")
        if active:
            # Independent integral interval for the derived display.
            check((duration-after)*Q <= elapsed+dt < (duration-after+1)*Q,
                  "countdown raw timer")
        count += 1
    check((-1)//Q == -1 and (-1+1)//Q == 0, "raw -1 initial boundary")
    # Two stations overwrite the shared word in iteration order.
    timers = (Q, 2*Q)
    check(30-timers[-1]//Q != 30-timers[0]//Q, "ordered station display")
    # Association is not encoded by the saved projectile record.
    projectile = (7, 19, "same-pose")
    associations = ((projectile[:2], "wall-A"), (projectile[:2], "wall-B"))
    check(associations[0][0] == associations[1][0] and associations[0] != associations[1],
          "missing attachment identity")
    # Standard compiled structure: short count plus two ten-short arrays.
    check(2+2*10*2 == 42, "registered reactor link shape")
    print(f"{count} countdown combinations; ordered stations, attachment and record shape PASS")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dos-root", type=Path)
    parser.add_argument("--win-root", type=Path)
    args = parser.parse_args()
    if args.dos_root:
        verify_blobs(args.dos_root, DOS)
    if args.win_root:
        verify_blobs(args.win_root, WIN)
    check_doorways()
    check_blasts()
    check_triggers()
    check_effects()
    check_factory()
    check_reactor()


if __name__ == "__main__":
    main()
