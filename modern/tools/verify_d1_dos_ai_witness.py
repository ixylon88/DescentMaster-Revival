#!/usr/bin/env python3
"""Validate a prospective DOS boundary trace, or run independent host/staging tests."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

import prepare_d1_dos_ai_witness as prep

# Numeric values from the research buffer, not the public observation-v1 schema.
IDLE, RECORDING, COMPLETE, FULL, TOO_DEEP, INVALID = range(6)
OPEN, CLOSE, FINISH, QUERY, POINT, IDENTITY = range(1, 7)
PASS, SUB_RESULT, PUBLIC_RESULT, CALLER_RESULT, CONTEXT, FALLBACK = 9, 18, 20, 21, 23, 24
CALLER, WRAPPER, FIRST, RETRY = range(1, 5)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def parse(path):
    # Signed decimal values and explicit masks, not a native memory dump.
    data = path.read_bytes()
    require(len(data) <= 65536, "oversize diagnostic file")
    require(data.endswith(b"\n"), "missing complete last line")
    lines = data.decode("ascii").splitlines()
    require(len(lines) >= 2, "missing header/footer")
    header = lines[0].split("\t")
    require(len(header) == 7 and header[0] == "D1WIT1", "unknown header")
    state, count, depth, level, threshold, slot = map(int, header[1:])
    require(state in range(6) and 0 <= count <= 256 and 0 <= depth <= 16,
            "invalid status/count/depth")
    require(1 <= level <= 30 and 0 <= threshold <= 2147483647 and -1 <= slot < 350,
            "invalid selector")
    require(len(lines) == count + 2 and lines[-1] == f"END\t{count}",
            "missing or inconsistent footer")
    stack, next_id, kinds, events = [], 1, [], []
    for index, line in enumerate(lines[1:-1], 1):
        columns = line.split("\t")
        require(len(columns) == 9, "wrong column count")
        seq, scope, parent, kind, mask, *v = map(int, columns)
        require(seq == index and 0 <= mask <= 15, "invalid sequence/mask")
        require(kind in (OPEN, CLOSE, FINISH, QUERY, POINT, IDENTITY, PASS,
                         SUB_RESULT, PUBLIC_RESULT, CALLER_RESULT, CONTEXT, FALLBACK),
                "unknown boundary-only event kind")
        require(all(-2147483648 <= x <= 2147483647 for x in v), "raw word out of bounds")
        require(all(mask & (1 << i) or x == 0 for i, x in enumerate(v)),
                "nonzero absent payload")
        top = stack[-1][0] if stack else 0
        outer = stack[-2][0] if len(stack) > 1 else 0
        if kind == OPEN:
            require(scope == next_id and parent == top and mask == 1, "invalid open")
            allowed = (CALLER,) if not stack else ((WRAPPER,) if stack[-1][1] == CALLER
                       else (FIRST, RETRY) if stack[-1][1] == WRAPPER else ())
            require(v[0] in allowed and (stack or next_id == 1), "invalid nesting")
            next_id += 1
            stack.append((scope, v[0]))
            kinds.append((kind, v[0]))
        elif kind == FINISH:
            require(not stack and scope == parent == mask == 0 and index == count,
                    "invalid finish")
            kinds.append((kind, 0))
        else:
            require(stack and scope == top and parent == outer, "invalid record ownership")
            if kind == CLOSE:
                require(mask == 0, "invalid close")
                kinds.append((kind, stack[-1][1]))
                stack.pop()
            else:
                kinds.append((kind, 0))
            events.append((kind, mask, v))
    require(len(stack) == depth, "open scope count mismatch")
    # Incomplete traces retain a validated generic prefix; no guessed suffix.
    if state == IDLE:
        require(count == depth == 0, "IDLE must be empty")
        return {"status": "not_reached", "records": 0}
    if state != COMPLETE:
        require(not kinds or kinds[-1][0] != FINISH, "incomplete status with finish")
        return {"status": "incomplete", "native_status": state, "records": count,
                "open_scopes": depth}
    require(depth == 0, "complete trace has open scopes")
    # A complete one-call grammar. Player identity is optional if not qualified.
    grammar = [(OPEN, CALLER), (CONTEXT, 0), (IDENTITY, 0), (CONTEXT, 0)]
    player = len(kinds) > len(grammar) and kinds[len(grammar)] == (IDENTITY, 0)
    if player:
        grammar.append((IDENTITY, 0))
    grammar += [(FALLBACK, 0), (QUERY, 0), (POINT, 0), (POINT, 0), (OPEN, WRAPPER)]
    passes = 0
    if len(kinds) > len(grammar) and kinds[len(grammar)] == (OPEN, FIRST):
        grammar += [(OPEN, FIRST), (PASS, 0), (SUB_RESULT, 0), (CLOSE, FIRST)]
        passes = 1
        if len(kinds) > len(grammar) and kinds[len(grammar)] == (OPEN, RETRY):
            grammar += [(OPEN, RETRY), (PASS, 0), (SUB_RESULT, 0), (CLOSE, RETRY)]
            passes = 2
    grammar += [(PUBLIC_RESULT, 0), (CLOSE, WRAPPER), (CALLER_RESULT, 0),
                (CLOSE, CALLER), (FINISH, 0)]
    require(kinds == grammar, "complete trace violates selected-call grammar")
    fields = [(k, m, v) for k, m, v in events if k != CLOSE]
    context = fields[0]
    robot = fields[1]
    difficulty = fields[2]
    require(context[1] == 15 and context[2][0] == level and context[2][1] >= threshold,
            "frame/level not selected")
    require(robot[1] == 15 and robot[2][0] == 1 and 0 <= robot[2][1] < 350 and
            robot[2][3] == 2 and (slot == -1 or robot[2][1] == slot),
            "invalid selected robot")
    require(difficulty[1] == 3 and difficulty[2][0] == 1 and 0 <= difficulty[2][1] <= 4,
            "invalid difficulty context")
    pos = 3
    if player:
        v = fields[pos][2]
        require(fields[pos][1] == 15 and v[0] == 2 and 0 <= v[1] < 350 and v[3] == 4,
                "invalid player identity")
        pos += 1
    fallback, query, p0, p1 = fields[pos:pos+4]
    require(fallback[1] == 1 and fallback[2][0] in (0, 1, 2), "invalid fallback")
    require(query[1] == 15 and query[2][1:] == [16384, robot[2][1], 3],
            "not the selected AI query shape")
    require(p0[1] == p1[1] == 15 and p0[2][0] == 1 and p1[2][0] == 2,
            "missing effective input endpoints")
    pos += 4
    first = None
    for i in range(passes):
        pas, sub = fields[pos:pos+2]
        require(pas[1] == 15 and pas[2][:2] == [i, 16384 if i == 0 else 0],
                "invalid pass identity or radius")
        require(sub[1] == 3 and sub[2][0] in (0, 1, 2), "invalid native sub-result")
        if i == 0:
            require(pas[2][2:] == [1, 0], "invalid initial visit/cumulative count")
            first = sub[2][0]
        pos += 2
    public, caller = fields[pos:pos+2]
    require(public[1] == 3 and public[2][0] == (first if passes else 3),
            "invalid public result kind or pass relation")
    require(caller[2][0] in (0, 1, 2) and caller[1] == (7 if caller[2][0] else 1),
            "invalid caller result/dot availability")
    if public[2][0] in (1, 3):
        require(caller[2][0] == 0, "wall/BAD_P0 cannot take clear branch")
    if public[2][0] == 0:
        require(caller[2][0] in (1, 2), "NONE must take clear branch")
    return {"status": "complete_boundary_witness", "records": count,
            "level": level, "frame": context[2][1], "robot_slot": robot[2][1],
            "robot_signature": robot[2][2], "fallback": fallback[2][0],
            "passes": passes, "native_kind": public[2][0],
            "reported_segment_unqualified": public[2][1], "caller": caller[2][0]}


FIXTURE = r'''
#include "d1_dos_ai_witness.h"
#include <stdlib.h>
int main(int argc, char **argv)
{
    int mode = argc > 1 ? atoi(argv[1]) : 0;
    if (mode == 3) { d1w_export(); return 0; }
    d1w_wrapper_enter(); /* unarmed, ignored */
    if (d1w_eligible(2, 0, 5)) return 8;
    if (!d1w_eligible(1, 42, 5)) return 9;
    d1w_begin(1, 42, 2000L, 1000L, 2, 5, 37, 2);
    d1w_player(0, 8, 4);
    d1w_fallback(0);
    d1w_query(7, 16384L, 5, 3);
    d1w_point(1, 0L, -1L, 5L);
    d1w_point(2, 4L, 2L, 1L);
    d1w_wrapper_enter();
    if (mode == 4) { d1w_export(); return 0; }
    if (mode != 2) {
        d1w_pass_enter(0, 16384L, 1, 0);
        d1w_pass_exit(mode == 0 ? 0 : 1, 7);
        if (mode == 1) {
            d1w_pass_enter(1, 0L, 4, 3);
            d1w_pass_exit(0, 8);
        }
    }
    d1w_wrapper_exit(mode == 0 ? 0 : mode == 2 ? 3 : 1, mode == 1 ? 8 : 7);
    d1w_caller_exit(mode == 0 ? 2 : 0, mode == 0, 300L, 150L);
    if (d1w_eligible(1, 42, 6)) return 10;
    d1w_export();
    d1w_export();
    return 0;
}
'''


def test(historical, reference, cc):
    sources = prep.reference_sources(historical, reference)
    # Regression: git apply changes cwd internally. Relative roots must give
    # the same normalized source bytes as absolute roots (same-volume paths).
    try:
        relative = tuple(Path(os.path.relpath(root)) for root in (historical, reference))
    except ValueError:  # Windows paths on different drives cannot be relative.
        relative = None
    if relative is not None:
        require(prep.reference_sources(*relative) == sources, "relative source roots differ")
    overlay = prep.instrument(sources)
    require(set(overlay) == set(prep.SOURCES), "overlay changed unexpected files")
    # Input blob identities before/after; only the private temporary copy changed.
    prep.verify_tree(historical, prep.HISTORICAL)
    prep.verify_tree(reference, prep.REFERENCE)
    try:
        prep.instrument({**sources, "ai.c": sources["ai.c"].replace(
            b"Hit_type = find_vector_intersection(", b"Hit_type = different_call(", 1)})
    except ValueError:
        pass
    else:
        raise ValueError("altered anchor incorrectly accepted")
    with tempfile.TemporaryDirectory(prefix="d1w-fixture-") as tmp:
        tmp = Path(tmp)
        fixture = tmp / "fixture.c"
        fixture.write_text(FIXTURE)
        result_count = 0
        for variant in (["-O2"], ["-O1", "-fsanitize=undefined",
                                  "-fno-sanitize-recover=all"]):
            exe = tmp / "fixture"
            subprocess.run([cc, "-std=c89", "-pedantic-errors", "-Wall", "-Wextra",
                            "-Werror", *variant, "-I", str(prep.TOOL), str(fixture),
                            str(prep.TOOL / "d1_dos_ai_witness.c"), "-o", str(exe)], check=True)
            for mode in range(5):
                cwd = tmp / f"case-{variant[0][2:]}-{mode}"
                cwd.mkdir()
                subprocess.run([exe, str(mode)], cwd=cwd, check=True)
                path = cwd / "D1WIT.TSV"
                result = parse(path)
                expected = ("complete_boundary_witness" if mode <= 2 else
                            "not_reached" if mode == 3 else "incomplete")
                require(result["status"] == expected, str(result))
                if mode <= 2:
                    require(result["passes"] == (2 if mode == 1 else 0 if mode == 2 else 1),
                            "unexpected pass count")
                original = path.read_bytes()
                subprocess.run([exe, "3"], cwd=cwd, check=True)
                require(path.read_bytes() == original, "existing file overwritten")
                result_count += 1
                malformed = tmp / "broken.tsv"
                malformed.write_bytes(original[:-4])
                try:
                    parse(malformed)
                except (ValueError, UnicodeError):
                    pass
                else:
                    raise ValueError("truncated output accepted")
        print(f"PASS: {len(prep.HISTORICAL)+len(prep.REFERENCE)} exact blobs, staged 3 game modules,"
              f" {result_count} native adapter/decoder scenarios, 10 truncation and 10 no-overwrite tests")
    print("No game runtime or Watcom compiler executed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trace", type=Path)
    parser.add_argument("--historical", type=Path)
    parser.add_argument("--reference", type=Path)
    parser.add_argument("--cc", default="gcc")
    args = parser.parse_args()
    if args.trace:
        if args.historical or args.reference:
            parser.error("Choose trace validation OR host/staging tests")
        print(parse(args.trace))
    else:
        if not args.historical or not args.reference:
            parser.error("Both pinned input trees are required for host/staging tests")
        test(args.historical, args.reference, args.cc)


if __name__ == "__main__":
    main()
