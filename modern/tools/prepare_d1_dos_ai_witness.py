#!/usr/bin/env python3
"""Stage a one-query research overlay; optional Watcom relink of a supplied baseline.

No original files or baseline build objects are modified. No private source,
binary, telemetry or asset is bundled with the research repository.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

TOOL = Path(__file__).resolve().parent
HISTORICAL = {
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/FVI.C": "b80747581e13ce2c2af220b410a66d2cd896d925",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/FVI.H": "9072a48d9807be59597367b6133def832e4e8498",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/GAME.H": "1007a8648b8c7b3a0b1c7a73af07629632cf2602",
    "MAIN/PLAYER.H": "a5c8dd4d9a9d9036637b49c754f66189bec873dd",
    "MAIN/GAMESEQ.H": "393300615cd45f3eb3635a3fa59d30225df42766",
    "MAIN/NEWDEMO.H": "0e61a69ecedefa399263e40059615558e33e32b0",
    "MAIN/INFERNO.H": "e04cc2fa71f2e6c0cdfe91449d864c2f15d75e2c",
    "MAIN/SETTINGS.H": "4409062f2d04c357f0ffe7fbce1866dd20b940ce",
}
REFERENCE = {
    "tools/build_dos.py": "3472979923dc1907bb45ae4ab05bacc369901323",
    "patches/openwatcom-dos.patch": "7fea3fb5f16869ab545a28304cae0cc011620c18",
    "patches/reference-comments.patch": "6ead637108953d74ce49f99ab088417492ed3dd0",
}
CFLAGS = ("-zq", "-bt=dos", "-mf", "-3r", "-zp1", "-dNETWORK", "-dRELEASE", "-dNDEBUG")
SOURCES = ("ai.c", "fvi.c", "game.c")
EXTRAS = ("d1_dos_ai_witness.c", "d1_dos_ai_witness.h",
          "probe_d1_dos_witness.c", "d1_dos_fvi_abi.c")


def blob(data):
    return hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verify_tree(root, expected):
    for name, digest in expected.items():
        if blob((root / name).read_bytes()) != digest:
            raise ValueError(f"Exact Git blob mismatch: {name}")


def normalize(data):
    data = data.replace(b"\r\n", b"\n").replace(b"\x1a", b"")
    return re.sub(rb'(#\s*include\s*[<"])([^>"\n]+)',
                  lambda m: m[1] + m[2].replace(b"\\", b"/").lower(), data)


def reference_sources(historical, reference):
    """Match the pinned build recipe for just the files used here."""
    # git apply runs in a temporary working directory, not the caller cwd.
    historical, reference = historical.resolve(), reference.resolve()
    verify_tree(historical, HISTORICAL)
    verify_tree(reference, REFERENCE)
    with tempfile.TemporaryDirectory(prefix="d1w-original-") as tmp:
        tmp = Path(tmp)
        for name in HISTORICAL:
            dst = tmp / name
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(historical / name, dst)
        env = os.environ.copy()
        env["GIT_CEILING_DIRECTORIES"] = str(tmp.parent)
        for name in ("GIT_DIR", "GIT_WORK_TREE", "GIT_COMMON_DIR"):
            env.pop(name, None)
        for patch in ("openwatcom-dos.patch", "reference-comments.patch"):
            args = ["git", "apply", *("--include=" + n for n in HISTORICAL),
                    "--whitespace=nowarn", str(reference / "patches" / patch)]
            subprocess.run([*args[:2], "--check", *args[2:]], cwd=tmp, env=env, check=True)
            subprocess.run(args, cwd=tmp, env=env, check=True)
        return {Path(n).name.lower(): normalize((tmp / n).read_bytes())
                for n in HISTORICAL}


def replace_once(data, old, new):
    if data.count(old) != 1:
        raise ValueError(f"Nonunique/missing source anchor: {old[:90]!r}")
    return data.replace(old, new, 1)


def add_before_line(data, needle, added):
    # Preserve the complete original line, including historical whitespace.
    matches = re.findall(rb"(?m)^[^\n]*" + re.escape(needle) + rb"[^\n]*$", data)
    if len(matches) != 1:
        raise ValueError(f"Nonunique/missing line: {needle!r}")
    line = matches[0]
    return replace_once(data, line, added + b"\n" + line)


def add_after_line(data, needle, added):
    matches = re.findall(rb"(?m)^[^\n]*" + re.escape(needle) + rb"[^\n]*$", data)
    if len(matches) != 1:
        raise ValueError(f"Nonunique/missing line: {needle!r}")
    line = matches[0]
    return replace_once(data, line, line + b"\n" + added)


def instrument(sources):
    # Restrict modifications to the exact function regions. No bulk rewrite or
    # native field initialization; the original operations remain in place.
    ai = sources["ai.c"]
    start = ai.index(b"int player_is_visible_from_object(")
    end = ai.index(b"\n}", start) + 2
    body = ai[start:end]
    body = add_before_line(body, b"fq.p0", b"""\tint d1w_selected = 0;
\t/* D1W: select one live ordinary AI invocation. */
\tif (Game_mode == GM_NORMAL && Function_mode == FMODE_GAME &&
#ifdef NEWDEMO
\t    Newdemo_state == ND_STATE_NORMAL &&
#endif
\t    objp->type == OBJ_ROBOT &&
\t    d1w_eligible(Current_level_num, FrameCount, (int)(objp-Objects))) {
\t\tint d1w_pslot;
\t\td1w_begin(Current_level_num, FrameCount, GameTime, FrameTime,
\t\t          Difficulty_level, (int)(objp-Objects), objp->signature, objp->type);
\t\td1w_selected = 1;
\t\tif (Player_num >= 0 && Player_num < MAX_PLAYERS) {
\t\t\td1w_pslot = Players[Player_num].objnum;
\t\t\tif (d1w_pslot >= 0 && d1w_pslot < MAX_OBJECTS &&
\t\t\t    d1w_pslot <= Highest_object_index && Objects[d1w_pslot].type == OBJ_PLAYER)
\t\t\t\td1w_player(d1w_pslot, Objects[d1w_pslot].signature, Objects[d1w_pslot].type);
\t\t}
\t}""")
    body = add_after_line(body, b"move_towards_segment_center(objp);",
                          b"\t\t\tif (d1w_selected && d1w_active()) d1w_fallback(2);")
    # Wrap the two original single-statement arms, preserving their statements.
    old = re.search(rb"(?m)^\t\t} else\n\t\t\tfq\.startseg = segnum;\s*\n\t} else\n\t\tfq\.startseg[\t ]*= objp->segnum;", body)
    if old is None:
        raise ValueError("Missing original AI position arms")
    original = old.group()
    changed = re.sub(rb"} else\n", b"} else {\n", original)
    changed = changed.replace(b"fq.startseg = segnum;",
                              b"fq.startseg = segnum;\n\t\t\tif (d1w_selected && d1w_active()) d1w_fallback(1);\n\t\t}")
    changed += b"\n\t\tif (d1w_selected && d1w_active()) d1w_fallback(0);\n\t}"
    body = replace_once(body, original, changed)
    body = add_before_line(body, b"Hit_type = find_vector_intersection(", b"""\tif (d1w_selected && d1w_active()) {
\t\td1w_query(fq.startseg, fq.rad, fq.thisobjnum, fq.flags);
\t\td1w_point(1, fq.p0->x, fq.p0->y, fq.p0->z);
\t\td1w_point(2, fq.p1->x, fq.p1->y, fq.p1->z);
\t}""")
    for result in (2, 1, 0):
        payload = f"{result}, 1, dot, field_of_view" if result else "0, 0, 0, 0"
        body = add_before_line(body, f"return {result};".encode(),
                               f"{chr(9) * (3 if result else 2)}if (d1w_selected && d1w_active()) d1w_caller_exit({payload});".encode())
    ai = ai[:start] + body + ai[end:]
    ai = add_after_line(ai, b'#include "fvi.h"',
                        b'#include "newdemo.h"\n#include "d1_dos_ai_witness.h"')

    fvi = sources["fvi.c"]
    start = fvi.index(b"int find_vector_intersection(")
    end = fvi.index(b"\n}", start) + 2
    body = fvi[start:end]
    body = add_before_line(body, b"Assert(fq->ignore_obj_list", b"\tif (d1w_query_active()) d1w_wrapper_enter();")
    body = add_before_line(body, b"return hit_data->hit_type;",
                           b"\t\tif (d1w_query_active()) d1w_wrapper_exit(HIT_BAD_P0, fq->startseg);")
    # Exact first pass vs retry call sites (no additional geometry calls).
    for prefix, retry, radius, kind, segment in (
        (b"\thit_type = fvi_sub(", 0, "fq->rad", "hit_type", "hit_seg2"),
        (b"\t\tnew_hit_type = fvi_sub(", 1, "0", "new_hit_type", "new_hit_seg2"),
    ):
        body = add_before_line(body, prefix,
            f"{chr(9) * (2 if retry else 1)}if (d1w_query_active()) d1w_pass_enter({retry}, {radius}, n_segs_visited, fvi_nest_count);".encode())
        body = add_after_line(body, prefix,
            f"{chr(9) * (2 if retry else 1)}if (d1w_query_active()) d1w_pass_exit({kind}, {segment});".encode())
    body = add_before_line(body, b"return hit_type;",
                           b"\tif (d1w_query_active()) d1w_wrapper_exit(hit_type, hit_seg);")
    fvi = fvi[:start] + body + fvi[end:]
    fvi = add_after_line(fvi, b'#include "fvi.h"', b'#include "d1_dos_ai_witness.h"')

    game = sources["game.c"]
    game = add_after_line(game, b'#include "game.h"', b'#include "d1_dos_ai_witness.h"')
    start = game.index(b"void close_game()")
    end = game.index(b"\n}", start) + 2
    body = game[start:end]
    body = add_after_line(body, b"clear_warn_func(game_show_warning);", b"\td1w_export();")
    game = game[:start] + body + game[end:]
    return {"ai.c": ai, "fvi.c": fvi, "game.c": game}


def compile_overlay(out, baseline, watcom, sources, config):
    # Relink from untouched reference objects/libraries; never modify baseline.
    source = baseline / "source"
    for name, expected in sources.items():
        if (source / "main" / name).read_bytes() != expected:
            raise ValueError(f"Baseline normalized source differs: {name}")
    compiler = watcom / "binl64/wcc386"
    linker = watcom / "binl64/wlink"
    baseline_exe = baseline / "bin/DESCREF.EXE"
    if not baseline_exe.is_file():
        raise ValueError("No completed baseline executable")
    env = os.environ.copy()
    env["WATCOM"] = str(watcom)
    env["PATH"] = str(watcom / "binl64") + os.pathsep + env["PATH"]
    env["INCLUDE"] = ":".join(str(p) for p in (watcom / "h", source / "lib",
                                                source / "includes", source / "main"))
    log = []
    def run(argv, cwd):
        cmd = [str(x) for x in argv]
        result = subprocess.run(cmd, cwd=cwd, env=env, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        log.append({"argv": cmd, "cwd": str(cwd), "exit": result.returncode,
                    "output": result.stdout.decode("utf-8", errors="replace")})
        (out / "commands.json").write_text(json.dumps(log, indent=2) + "\n")
        result.check_returncode()

    # Actual native target header check; compile only, never linked.
    run([compiler, *CFLAGS, "-fo=" + str(out / "abi.obj"), out / "d1_dos_fvi_abi.c"], out)
    objects = {}
    defines = [f"-dD1W_{k.upper()}={v}" for k, v in config.items()]
    for name in (*SOURCES, "d1_dos_ai_witness.c"):
        target = out / (Path(name).stem + ".obj")
        run([compiler, *CFLAGS, *defines, "-fo=" + str(target), out / name], out)
        objects[target.name] = target
    # The reference recipe emits this exact simple response-file layout.
    response = (baseline / "descent.lnk").read_text().splitlines()
    if response[:2] != ["system dos4g", "option stack=50000"]:
        raise ValueError("Unexpected baseline linker profile")
    if len(response) < 5 or response[2] != "option map=" + str(baseline / "descent.map") or response[3] != "name " + str(baseline_exe):
        raise ValueError("Unexpected baseline map/executable path")
    link = [*response[:2], "option map=" + str(out / "witness.map"),
            "name " + str(out / "DESCWIT.EXE")]
    kept = {}
    replaced = set()
    for line in response[4:]:
        kind, sep, path = line.partition(" ")
        obj = Path(path)
        root = baseline / ("obj" if kind == "file" else "lib")
        if not sep or kind not in ("file", "library") or not obj.is_absolute() or not obj.is_relative_to(root) or not obj.resolve().is_relative_to(root.resolve()) or not obj.is_file():
            raise ValueError("Unexpected reference linker input: " + line)
        if str(obj) in kept:
            raise ValueError("Duplicate reference linker input: " + line)
        kept[str(obj)] = sha(obj)
        if kind == "file" and obj.name in objects:
            if obj.name in replaced or obj.parent != baseline / "obj/main":
                raise ValueError("Ambiguous replaced object: " + line)
            replaced.add(obj.name)
            link.append("file " + str(objects[obj.name]))
        else:
            link.append(line)
    if replaced != {"ai.obj", "fvi.obj", "game.obj"}:
        raise ValueError("Missing expected reference objects")
    link.insert(4, "file " + str(objects["d1_dos_ai_witness.obj"]))
    (out / "witness.lnk").write_text("\n".join(link) + "\n")
    before = sha(baseline_exe)
    run([linker, "@" + str(out / "witness.lnk")], out)
    if sha(baseline_exe) != before or any(sha(Path(p)) != v for p, v in kept.items()):
        raise ValueError("Baseline inputs changed during isolated build")
    return {"baseline_exe_sha256": before, "witness_exe_sha256": sha(out / "DESCWIT.EXE"),
            "compiler_sha256": sha(compiler), "linker_sha256": sha(linker),
            "baseline_link_inputs_sha256": kept}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--historical", type=Path, required=True)
    parser.add_argument("--reference", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--level", type=int, default=1)
    parser.add_argument("--frame", type=int, default=0)
    parser.add_argument("--slot", type=int, default=-1)
    parser.add_argument("--baseline-build", type=Path)
    parser.add_argument("--watcom", type=Path)
    args = parser.parse_args()
    if not (1 <= args.level <= 30 and 0 <= args.frame <= 2147483647 and -1 <= args.slot < 350):
        parser.error("Use positive normal level, nonnegative signed frame, slot -1 or 0..349")
    if bool(args.baseline_build) != bool(args.watcom):
        parser.error("Use both --baseline-build and --watcom or neither")
    out = args.out.resolve()
    roots = [args.historical.resolve(), args.reference.resolve()]
    if args.baseline_build:
        roots.extend((args.baseline_build.resolve(), args.watcom.resolve()))
    if any(out == root or out.is_relative_to(root) for root in [*roots, TOOL.parents[1]]):
        parser.error("Output must be outside all input trees")
    if any(any(c.isspace() for c in str(p)) for p in [out, *roots]):
        parser.error("Use paths without whitespace for legacy tools")
    sources = reference_sources(*roots[:2])
    overlay = instrument(sources)
    out.mkdir(parents=True, exist_ok=False)
    for name, data in overlay.items():
        (out / name).write_bytes(data)
    for name in EXTRAS:
        shutil.copyfile(TOOL / name, out / name)
    config = dict(level=args.level, frame=args.frame, slot=args.slot)
    manifest = {"status": "staged_only", "selector": config,
                "historical": "f6fb1c30a06725b403dfa7db4b251ecea1c3efc1",
                "reference": "dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac",
                "normalized_input_sha256": {n: hashlib.sha256(d).hexdigest()
                                             for n, d in sources.items()},
                "overlay_sha256": {n: sha(out / n) for n in [*SOURCES, *EXTRAS]}}
    (out / "WITNESS.json").write_text(json.dumps(manifest, indent=2) + "\n")
    if args.baseline_build:
        manifest.update(compile_overlay(out, *roots[2:], sources, config))
        manifest["status"] = "compiled_not_run"
        (out / "WITNESS.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(manifest["status"], out)


if __name__ == "__main__":
    main()
