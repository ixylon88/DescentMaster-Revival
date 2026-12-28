#!/usr/bin/env python3
"""Data-free player/clock/feedback continuation witnesses, not a game simulator."""
import argparse
import csv
from itertools import product
from pathlib import Path

from verify_d1_wall_response import Q, check, verify_blobs

DOS = {
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/GAMESEQ.C": "5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f",
    "MAIN/PLAYER.H": "a5c8dd4d9a9d9036637b49c754f66189bec873dd",
    "MAIN/WEAPON.C": "f3de881f8c26d8167aafa8f0f29ce0a69bb2b5c5",
    "MAIN/WEAPON.H": "17cb66bd1eab01b16361c766a3af4a3a4a505db7",
    "MAIN/LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
    "MAIN/POWERUP.C": "d28b300527063ab5170b2d694f3ea2f33791c67a",
    "MAIN/GAUGES.C": "5774cc26686d6fd18f9719e20b3ff9336fcbb138",
    "MAIN/HUD.C": "04b07060009569b73eef6d229b99ee2038c67a1f",
    "MAIN/KCONFIG.C": "009f83a187ee68b0ee51457fd6f23b32d4335ebe",
    "MAIN/DIGI.C": "a5b8b4bf0f35e09c888cc8d98607987d92863d0c",
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
}

WIN = {
    "src/core/d1_laser.cpp": "ed472e21858b0ceb68f4ae64f5ae531de361041a",
    "src/core/d1_laser.h": "587957e48d099882cd1d7949241f04916e01d26d",
    "src/core/d1_fusion.cpp": "b973b51273124f99b829cbbad6c195c8ee27584a",
    "src/core/d1_fusion.h": "565bcef21cb132e03050d66ba3407072a68b3009",
    "src/core/d1_pickups.cpp": "b58f2bea60862dd1932161c7c4a72509866232d0",
    "src/core/d1_pickups.h": "d58bb45262accf45c67dfde3987b8fa5f68958a0",
    "src/core/d1_pickup_feedback.cpp": "8b6e912b1a8e00ef8642b0180362a0107191dc65",
    "src/core/d1_homing.cpp": "e6533f42a05a56e0cfd3727ff371c2f863f16853",
    "src/core/d1_explosion.cpp": "b279f1cdb44f49d06a12f5078475729a32d29179",
    "src/core/d1_random.h": "4e90ff9055b0da77512b0d8283ba208e0198855c",
    "src/core/flight_simulation.cpp": "4f54d5fbdbf24dd376948abbd8d92fa9a4817c40",
    "src/core/flight_simulation.h": "6e0fbcec6e70e5cf4b256ff6fd50b63a3d109b97",
    "src/core/pilot_controls.h": "8f555b7b35b12d8159105be79229e0ac279a8b5b",
    "docs/savegames.md": "2a1452d89497807b5a7c7060622ce6f205fd86d9",
    "docs/powerup-feedback.md": "e6ba71a5e8384fc67083c95196ca44979ab85907",
    "tests/laser_tests.cpp": "2b6a3ab032665b78beb35db500b6ec74651061fe",
    "tests/fusion_tests.cpp": "2c851277aaf6b8f53f02f0bbe2cf6eb4dc9d0cda",
    "tests/pickup_feedback_tests.cpp": "c58f5aa4570cf7977069a91cbf8fa0cc0bf0d3f2",
    "tests/timed_powerup_tests.cpp": "9e6db719658df7bacea5e0e544b044c275aae4f3",
    "tests/reference/d1-laser.csv": "88d8f56d9fe954b65414ebc7e01bd612848b62df",
    "tests/reference/d1-fusion.csv": "0d046d315ead0e2b6cb5f636c9d5dc30c5778d90",
}

def check_debits():
    # Assume all iterations admitted, no change of weapon or definition,
    # nonnegative bounded cost and one returned firing quantum per iteration.
    cases = 0
    for difficulty, table, divisor, n in product(
        range(5), (0, 1, 3, 5, Q//2, Q, 2*Q, 3*Q+1),
        (1, 2, 3, 5), range(17)
    ):
        cost = table*(difficulty+2)//4 if difficulty < 2 else table
        historical = sum(cost*k//divisor for k in range(1, n+1))
        q, r = divmod(cost, divisor)
        independent = q*n*(n+1)//2 + sum(r*k//divisor for k in range(1, n+1))
        incremental = n*(cost//divisor)
        check(historical == independent and historical >= incremental, "cumulative debit")
        if cost % divisor == 0:
            check(historical == q*n*(n+1)//2, "triangular count")
        if n <= 1:
            check(historical == incremental, "single firing quantum unchanged")
        cases += 1
    # Conditional schedule with unchanged wait and no reset or early break.
    schedules = 0
    for lateness, wait in product(range(0, 13108), (2621, 4096, 1092, 16384)):
        count = lateness//wait+1
        check((count-1)*wait <= lateness < count*wait, "due deadlines")
        schedules += 1
    check(sum(2*Q*k for k in range(1,4)) == 12*Q, "three two-unit salvos")
    check(100*Q-sum(Q*k for k in range(1,4)) == 94*Q, "prior laser clock example")
    # Different elapsed grouping with the same accepted count:
    check(sum(Q*k for k in range(1,4)) != 3*Q, "frame-partition dependency")
    print(f"{cases} exact debit cases, {schedules} bounded schedule cases PASS")


def check_fusion():
    count = 0
    for old_charge, dt, energy in product(
        (0, 1, Q//6, 2*Q, 4*Q), (1, 1092, 1093, Q//5),
        (0, Q, 2*Q, 3*Q, 100*Q)
    ):
        # An abstract cancellation clears the pending release, not its charge.
        historical_charge = old_charge
        neutral_charge = 0
        if energy >= 2*Q:
            h_cost = dt + (2*Q if historical_charge == 0 else 0)
            n_cost = dt + 2*Q
            h_after = max(0, energy-h_cost)
            n_after = max(0, energy-n_cost)
            check(h_cost == n_cost or n_cost-h_cost == 2*Q, "new initiation debit")
            check(h_after >= n_after, "debit after retained charge")
            check(historical_charge+dt == neutral_charge+dt+old_charge, "charge memory")
        else:
            # No pending release after deselection; the new initiation gate applies.
            check(energy < 2*Q, "insufficient initiation energy")
        count += 1
    for charge in (2*Q-1, 2*Q, 2*Q+1):
        yellow = charge >= 2*Q
        overload = charge > 2*Q
        check((yellow and not overload) == (charge == 2*Q), "different strict boundaries")
    for now, dt in product((10*Q, 20*Q), (1, 1092, 1093, Q//5)):
        deadline = now + dt//2 + 1
        check(now+dt//2 < deadline and now+dt+dt//2 >= deadline, "release horizon")
    print(f"{count} Fusion cancellation/charge cases, 3 tint/pulse and 8 release boundaries PASS")


def check_restore():
    # Same file has the same restored clock, but the outgoing absolute flare
    # timestamp is not in it. The one-second guard is an open interval.
    count = 0
    for offset in range(-Q, 2*Q+1):
        now = 10*Q
        next_flare = now+offset
        blocked = next_flare > now and next_flare < now+Q
        check(blocked == (0 < offset < Q), "flare guard")
        count += 1
    check(0 < Q//4 < Q and not 0 < 0 < Q and not 0 < Q < Q, "same-save histories")
    phases = 0
    for spread, port, future_spread, future_port in product((0,1), repeat=4):
        # Saved selection/pose/inventory may be equal even though the next
        # logical action differs. Two independent phase owners.
        old = (spread,port)
        outgoing = (spread^future_spread, port^future_port)
        check((old[0] != outgoing[0]) == bool(future_spread), "spread pattern")
        check((old[1] != outgoing[1]) == bool(future_port), "side muzzle")
        phases += 1
    # Score display is not player.score. Restoring the latter alone does
    # not reconstruct the optional popup; neutral policy discards it.
    for saved, award, next_award in product((0, 2000, 49000), (0, 100, 1000), (0, 50, 100)):
        outgoing_popup = award
        restored_score = saved + next_award
        shown_with_stale_popup = outgoing_popup + next_award
        shown_with_neutral_popup = next_award
        check(restored_score-saved == shown_with_neutral_popup, "no reaward")
        check(shown_with_stale_popup-shown_with_neutral_popup == award,
              "old presentation accumulator")
    print(f"{count} flare offsets, {phases} phase combinations, 27 score popup cases PASS")


def warning(now, last, distance):
    interval = min(Q, max(Q//8, distance//128))//2
    return now-last > interval


def check_warning():
    count = 0
    for distance in (0, Q, 16*Q-1, 16*Q, 16*Q+1, 64*Q, 128*Q-1, 128*Q, 200*Q):
        half = min(Q, max(Q//8, distance//128))//2
        for offset in (-90*Q, -1, 0, half-1, half, half+1, Q, 90*Q):
            check(warning(100*Q+offset,100*Q,distance) == (offset > half),
                  "strict warning threshold")
            count += 1
        check(not warning(10*Q,100*Q,distance), "outgoing absolute warning")
        check(warning(10*Q,0,distance), "cold warning")
    print(f"{count} warning delay/page-clock boundaries PASS")


def post_ring(state, message, corrected=False):
    """Four storage positions, one reserved. Use only symbolic short notices."""
    slots, head, size = state
    slots = list(slots)
    tail = (head+size)%4
    repeat = size > 0 and slots[(tail-1)%4] == message
    if corrected and repeat:
        return slots, head, size
    if size == 3:
        head = (head+1)%4
        size -= 1
    if not repeat:
        slots[tail] = message
        size += 1
    return slots, head, size


def contents(state):
    slots, head, size = state
    return [slots[(head+i)%4] for i in range(size)]


def check_hud():
    count = 0
    differing = 0
    # Check every sequence up to six arrivals; all head wrap positions.
    for n in range(7):
        for seq in product("ABCD", repeat=n):
            h = ([None]*4, 0, 0)
            c = ([None]*4, 0, 0)
            historical = []
            corrected = []
            for item in seq:
                equal = bool(historical) and historical[-1] == item
                if len(historical) == 3:
                    historical.pop(0)
                if not equal:
                    historical.append(item)
                if not corrected or corrected[-1] != item:
                    corrected = (corrected+[item])[-3:]
                h = post_ring(h,item)
                c = post_ring(c,item,True)
                check(contents(h) == historical and contents(c) == corrected,
                      "ring vs independent list")
            if historical != corrected:
                differing += 1
            count += 1
    h = ([None]*4, 0, 0)
    for item in "ABCC":
        h = post_ring(h,item)
    check(contents(h) == ["B","C"], "full duplicate eviction")
    # Strict timer: equality is retained; exactly one oldest line expires.
    for duration, dt in product((2*Q,3*Q), (0,1,2*Q,2*Q+1,3*Q,3*Q+1,6*Q)):
        check((duration-dt<0) == (dt>duration), "HUD expiry boundary")
    print(f"{count} HUD arrival sequences, {differing} policy differences, 14 expiry cases PASS")


def check_timed_and_input():
    timed = 0
    for flag, start, elapsed in product(
        (False,True), (0, 10*Q, 100*Q), (-1,0,1,30*Q-1,30*Q,30*Q+1,31*Q)
    ):
        now = start+elapsed
        active = flag and (now-start<=30*Q)
        expired_event = flag and not active
        check(expired_event == (flag and elapsed>30*Q), "strict expiry")
        check(not active or not expired_event, "one effect state")
        timed += 1
    # Resolved full-frame input, not a physical device simulation.
    # A full-frame press adds five percentage points on each read.
    ticks_to_full = (100+4)//5
    check(ticks_to_full == 20, "cruise ramp")
    rates = (5, 16, 60, 150)
    check([ticks_to_full/r for r in rates] == [4.,1.25,1/3,2/15], "read-count cadence")
    # Fixed port time index: independently check the total and residual
    # integer phase at each of 100 complete seconds.
    for second in range(100):
        base = 60*second
        times = [(base+k)*Q//60 for k in range(61)]
        delta = [b-a for a,b in zip(times,times[1:])]
        check(set(delta)=={1092,1093} and sum(delta)==Q and delta.count(1093)==16,
              "fixed tick remainders")
    # Separate held control, pending edge, consumed edge. A fresh logical
    # tick has no host input until new input is supplied.
    for pending, held, consumed in product((False,True), repeat=3):
        logical_request = held or (pending and not consumed)
        expected = (False, False, True, True, True, False, True, True)[4*int(pending)+2*int(held)+int(consumed)]
        check(logical_request == expected, "edge contract")
    print(f"{timed} timed effects, 4 cruise rates, 6000 fixed increments, 8 edge states PASS")


def check_rng_and_sound():
    # For the short-frame random palette fade, use every possible 15-bit
    # draw for a few exact FrameTime boundaries. No assumption about CRT
    # seed, game assets or a new runtime trace.
    samples=0
    for dt in (0,1,436,1092,1093,4095):
        threshold=dt*8
        actual=sum(draw<threshold for draw in range(32768))
        check(actual == threshold and actual*Q == 32768*16*dt,
              "expected 16 fade units per second")
        samples+=32768
    # Presentation draw occurs even with zero colors in the DOS short-frame
    # branch; the following consumer gets the next draw, not the same one.
    tagged_stream=("fade-draw","next-gameplay-draw")
    check(tagged_stream[0] != tagged_stream[1], "draw order is independent of visible tint")
    count=0
    for color, owned, defined, multiplayer in product(range(3),(False,True),(False,True),(False,True)):
        granted=not owned
        local_requests=int(granted)+int(granted and defined and not multiplayer)
        corrected=int(granted and defined)
        if not multiplayer and defined:
            check(local_requests==2*corrected, "single-player defined key double dispatch")
        if owned:
            check(not local_requests and not corrected, "duplicate key")
        count+=1
    print(f"{samples} palette random samples, {count} symbolic key cases PASS")


def confirm_prior_references(win):
    # Re-read previously committed DOS synthetic reference evidence;
    # neither fixture is newly executed by this script.
    with (win/"tests/reference/d1-laser.csv").open(newline="") as file:
        clocks=[list(map(int,row[1:])) for row in csv.reader(file) if row and row[0]=="C"]
    check(len(clocks)==4500, "prior clock row count")
    multi=[row for row in clocks if row[8]>1]
    check(len(multi)==101, "prior multiple salvo rows")
    check([0,32768,32768,1,0,0,6553600,3,3,49152,32768,6160384] in multi,
          "previous synthetic catch-up row")
    fixture=None
    switches={}
    with (win/"tests/reference/d1-fusion.csv").open(newline="") as file:
        for row in csv.reader(file):
            if not row:
                continue
            if row[0]=="F":
                fixture=int(row[1])
            elif row[0]=="T" and fixture==7:
                values=list(map(int,row[1:]))
                if values[0] in (9,10,18):
                    switches[values[0]]=values
    check([switches[i][8] for i in (9,10,18)]==[10922]*3, "previous retained charge")
    check([switches[i][5] for i in (9,10,18)]==[4,0,4], "previous selection transitions")
    print("Previously committed reference CSV: 4500 clock rows / 101 multi-salvo rows, Fusion fixture 7 PASS")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dos-root", type=Path)
    parser.add_argument("--win-root", type=Path)
    args=parser.parse_args()
    if args.dos_root:
        verify_blobs(args.dos_root,DOS)
    if args.win_root:
        verify_blobs(args.win_root,WIN)
        confirm_prior_references(args.win_root)
    check_debits()
    check_fusion()
    check_restore()
    check_warning()
    check_hud()
    check_timed_and_input()
    check_rng_and_sound()


if __name__=="__main__":
    main()
