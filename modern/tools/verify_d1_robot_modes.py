#!/usr/bin/env python3
"""Read-only pinned-source movement-mode checks; no full engine execution."""
import argparse
import ctypes as C
from itertools import product
from pathlib import Path
import re
import subprocess
import tempfile

from verify_d1_robot_transitions import BLOBS, Q
from verify_d1_player_weapon_relation import REV

SOURCE_BLOBS = {**{p: BLOBS[p] for p in ("MAIN/AI.C", "MAIN/AISTRUCT.H",
                                        "MAIN/AI.H", "MAIN/STATE.C", "MAIN/OBJECT.H")},
                "MAIN/AIPATH.C": "1ebce952cdc89715a76c9d689d4a3dbf346c93cf",
                "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c"}
BEHAVIORS = ("STILL", "NORMAL", "HIDE", "RUN_FROM", "FOLLOW_PATH", "STATION")
MODES = ("STILL", "WANDER", "FOLLOW_PATH", "CHASE_OBJECT", "RUN_FROM_OBJECT",
         "HIDE", "FOLLOW_PATH_2", "OPEN_DOOR")
INITIAL = (0, 3, 5, 4, 2, 0)
STILL, NORMAL, HIDE, FLEE, PATROL, STATION = range(128, 134)
M_STILL, M_WANDER, M_PATH, M_CHASE, M_FLEE, M_HIDE, M_PATH2, M_DOOR = range(8)


def strip(source):
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", source, flags=re.S)


def block(source, marker):
    """Extract one balanced block from comment-free pinned source."""
    start = source.index(marker)
    brace = source.index("{", start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[start:end]


def probe(root):
    def git(*args):
        return subprocess.check_output(["git", "-C", str(root), *args], text=True).strip()
    assert git("rev-parse", "HEAD") == REV
    for p, sha in SOURCE_BLOBS.items():
        assert git("rev-parse", "HEAD:"+p) == sha
        assert git("hash-object", p) == sha
    src = {p: strip((root/p).read_text(encoding="latin1")) for p in SOURCE_BLOBS}
    h = src["MAIN/AISTRUCT.H"]
    constants = {**{"AIB_"+n: 128+i for i,n in enumerate(BEHAVIORS)},
                 **{"AIM_"+n: i for i,n in enumerate(MODES)},
                 "MIN_BEHAVIOR": 128, "MAX_BEHAVIOR": 133, "AISM_GOHIDE": 0, "AISM_HIDING": 1,
                 "PA_PLAYER_COLLISION": 3, "PA_WEAPON_ROBOT_COLLISION": 4}
    for key, val in constants.items():
        assert int(re.search(r"^#define\s+"+key+r"\s+(\w+)", h, re.M)[1], 0) == val
    ai = src["MAIN/AI.C"]
    # Identify the six real dispatcher branches, distinct from retry/debug switches.
    dispatcher = ai.split("switch (ailp->mode) {")[-1].split("default:", 1)[0]
    cases = set(re.findall(r"case\s+AIM_(\w+)\s*:", dispatcher))
    assert cases == {"STILL", "FOLLOW_PATH", "CHASE_OBJECT", "RUN_FROM_OBJECT", "HIDE", "OPEN_DOOR"}
    assert re.search(r"#define\s+CT_AI\s+1\b", src["MAIN/OBJECT.H"])
    assert re.search(r"#define\s+AVOID_SEG_LENGTH\s+7\b", src["MAIN/AIPATH.C"])
    print(f"{len(src)} pinned source blobs and working files; 6 behaviors, 8 mode enums, 6 dispatch cases")
    return src, constants


def compile_fragments(src, constants, directory, cc):
    """Compile verbatim extracted routines with minimal isolated record stubs."""
    ai, path = src["MAIN/AI.C"], src["MAIN/AIPATH.C"]
    mapping = block(ai, "int ai_behavior_to_mode(")
    hit = block(ai, "void do_ai_robot_hit(")
    init = block(ai, "void init_ai_object(")
    init_slice = init[init.index("if (behavior == 0)"):init.index("vm_vec_zero(")]
    # The first branch is the actual wrap decision; append its paired else.
    wrap = block(path, "if (fate != HIT_WALL)")
    after = path[path.index(wrap)+len(wrap):].lstrip()
    wrap += "\n" + block(after, "else")
    flee_case = ai.rsplit("case AIM_RUN_FROM_OBJECT:",1)[1]
    promote = block(flee_case, "if (player_visibility)")
    reset_match = re.search(r"if \(player_visibility\)\s*\{\s*ailp->player_awareness_type = 1;", path)
    reset = block(path[reset_match.start():], "if (player_visibility)")
    advance = "aip->cur_path_index += aip->PATH_DIR;"
    assert advance in path
    prelude = "\n".join(f"#define {k} {v}" for k,v in constants.items())
    # No historical code is stored here; the pinned checkout supplies it.
    harness = """
#define CT_AI 1
#define SUBMODE flags[4]
#define PATH_DIR flags[3]
#define HIT_WALL 1
#define F1_0 65536L
#define mprintf(x) ((void)0)
static int traps;
#define Int3() (++traps)
typedef struct { unsigned char behavior; signed char flags[11]; short cur_path_index; } ai_static;
typedef struct { signed char mode, previous_visibility, player_awareness_type; long player_awareness_time; } ai_local;
typedef struct { int control_type; struct { ai_static ai_info; } ctype; } object;
static object Objects[1];
static ai_local Ai_local_info[1];
"""
    glue = """
int run_hit(int b, int m, int s, int type, int control) {
    Objects[0].control_type=control;
    Objects[0].ctype.ai_info.behavior=(unsigned char)b;
    Objects[0].ctype.ai_info.SUBMODE=(signed char)s;
    Ai_local_info[0].mode=(signed char)m;
    do_ai_robot_hit(&Objects[0], type);
    return 256*(unsigned char)Objects[0].ctype.ai_info.SUBMODE+(unsigned char)Ai_local_info[0].mode;
}
int run_init(int b, int m, int behavior) {
    object *objp = Objects;
    ai_static *aip = &objp->ctype.ai_info;
    ai_local *ailp = Ai_local_info;
    aip->behavior=(unsigned char)b; ailp->mode=(signed char)m;
    INIT_FRAGMENT
    return 256*aip->behavior+(unsigned char)ailp->mode;
}
long run_flee(int a, int player_visibility, int reached) {
    ai_local *ailp=Ai_local_info;
    ailp->player_awareness_type=(signed char)a; ailp->player_awareness_time=123;
    PROMOTE_FRAGMENT
    if (reached) {
        RESET_FRAGMENT
    }
    return 256L*ailp->player_awareness_time+ailp->player_awareness_type;
}
int run_wrap(int cursor, int dir, int opposite_end_index, int fate) {
    ai_static a;
    ai_static *aip=&a;
    aip->cur_path_index=(short)cursor; aip->PATH_DIR=(signed char)dir;
    ADVANCE_FRAGMENT
    WRAP_FRAGMENT
    return 256*(aip->cur_path_index+1)+(unsigned char)aip->PATH_DIR;
}
""".replace("INIT_FRAGMENT", init_slice).replace("ADVANCE_FRAGMENT", advance).replace("WRAP_FRAGMENT", wrap).replace("PROMOTE_FRAGMENT", promote).replace("RESET_FRAGMENT", reset)
    cfile = directory/"fragments.c"
    cfile.write_text(prelude+harness+mapping+"\n"+hit+"\n"+glue)
    libfile = directory/"fragments.so"
    subprocess.run([cc,"-std=c89","-pedantic","-Wall","-Wextra","-Werror",
                    "-fsanitize=undefined","-fno-sanitize-recover=all","-shared","-fPIC",
                    str(cfile),"-o",str(libfile)],check=True)
    lib=C.CDLL(str(libfile))
    for name,n in (("ai_behavior_to_mode",1),("run_hit",5),("run_init",3),("run_wrap",4),("run_flee",3)):
        fn=getattr(lib,name)
        fn.argtypes=[C.c_int]*n
        fn.restype=C.c_long if name=="run_flee" else C.c_int
    return lib


def fragments(lib):
    for b in range(256):
        assert lib.ai_behavior_to_mode(b)==(INITIAL[b-128] if b in range(128,134) else 0)
    count=0
    for b,m,arg in product(range(256),range(8),(-1,0,*range(128,134))):
        expected_b=(b if 128<=b<=133 else NORMAL) if arg==-1 else (NORMAL if arg==0 else arg)
        expected_m=0 if arg==-1 else INITIAL[expected_b-128]
        assert lib.run_init(b,m,arg)==256*expected_b+expected_m
        count+=1
    print(f"256 actual mapper calls, {count} actual init-fragment cases; -1 resets mode to STILL")
    count=valid=wrong=0
    for b,m,s,t,control in product(range(256),range(8),(-1,0,1),range(5),(0,1)):
        trigger=control==1 and t in (3,4)
        expected=(0 if trigger and b==5 else s,3 if trigger and b==0 else m)
        actual=lib.run_hit(b,m,s,t,control)
        assert actual==256*(expected[0]&255)+expected[1]
        if 128<=b<=133:
            assert actual==256*(s&255)+m
            valid+=1
        if expected!=(s,m):
            wrong+=1
        count+=1
    print(f"{count} actual hit-handler cases ({valid} valid-behavior cases all unchanged; {wrong} changes only on invalid behavior 0/5)")
    count=0
    for length,dir,fate in product(range(2,31),(-1,1),(0,1,2,3)):
        before=0 if dir==-1 else length-1
        opposite=length-1 if dir==-1 else 0
        expected=(before+dir,-dir) if fate==1 else (opposite,dir)
        assert lib.run_wrap(before,dir,opposite,fate)==256*(expected[0]+1)+(expected[1]&255)
        count+=1
    print(f"{count} actual endpoint fragments; wall reversal leaves cursor -1 or length")
    count=0
    for a,v,reached in product(range(5),range(3),(0,1)):
        expected=(1,Q) if v and reached else (4 if v and not a else a,123)
        assert lib.run_flee(a,v,reached)==256*expected[1]+expected[0]
        count+=1
    print(f"{count} actual fleeing awareness fragments, with/without reached reset to 1")


def selected_models():
    # Selected phase inputs, not an entire do_ai_frame.
    eligible = {NORMAL,HIDE,STATION}
    n=0
    for b,m,a,brain in product(range(128,134),range(8),range(5),(False,True)):
        result=M_CHASE if a>=3 and b not in (STILL,PATROL,FLEE) and not brain else m
        assert result==(M_CHASE if b in eligible and a in (3,4) and not brain else m)
        n+=1
    print(f"{n} early awareness-to-chase combinations")
    n=0
    for b,m,v,brain,attack in product(range(128,134),range(8),range(3),(False,True),(0,1)):
        # Input M is the mode *after* ai_follow_path, not necessarily FOLLOW_PATH.
        if v==2 and b not in (PATROL,FLEE) and not brain:
            out=(M_CHASE if attack==0 else m,False)
        elif v==0 and b==NORMAL and m==M_PATH:
            out=(M_STILL,True)
        else:
            out=(m,False)
        chase=v==2 and b in (STILL,NORMAL,HIDE,STATION) and not brain and attack==0
        clear=v==0 and b==NORMAL and m==M_PATH
        assert out==(M_CHASE if chase else M_STILL if clear else m,clear)
        n+=1
    print(f"{n} reached FOLLOW_PATH tail cases (including changes by helper)")
    # Predicates for chase mode before later timeout or firing routines.
    n=0
    for b,v,p,d,multi,age in product(range(128,134),range(3),range(3),
            (70*Q-1,70*Q,70*Q+1,80*Q-1,80*Q,80*Q+1),(False,True),
            (8*Q-1,8*Q,8*Q+1)):
        lost=v<2 and p==2
        far=not multi and v==0 and d>80*Q
        first="player8" if lost else ("station15" if b==STATION else "random5") if far else "none"
        second="break" if first in ("station15","random5") else (
            "still-return" if multi and v==0 and d>70*Q else "player10") if age>8*Q else "continue"
        assert (first,second)==(
            "player8" if lost else "station15" if far and b==STATION else "random5" if far else "none",
            "break" if far and not lost else "continue" if age<=8*Q else
            "still-return" if multi and not v and d>70*Q else "player10")
        n+=1
    print(f"{n} chase branch and strict time/distance cases (supplied age at timeout)")
    # Reached endpoint examples: AI helper returns even though earlier state changed.
    for length in (2,3,7,30):
        for dir in (-1,1):
            cursor=0 if dir==-1 else length-1
            raw=cursor+dir
            assert raw in (-1,length)
            assert max(0,min(raw,length-1))==cursor
    print("Explicit endpoint clamp witnesses; actual path indexing is not executed")


def validator(path):
    if path is None:
        print("Existing C89 validator comparison skipped (no --ai-library)")
        return
    class Refs(C.Structure):
        _fields_=[("objects",C.c_ubyte*44),("points",C.c_ubyte*313),("steps",C.c_ubyte*313)]
    lib=C.CDLL(str(path.resolve()))
    lib.dms_d1_ai_object.argtypes=[C.POINTER(Refs),C.c_uint,C.POINTER(C.c_ubyte)]
    lib.dms_d1_ai_local.argtypes=[C.POINTER(Refs),C.c_uint,C.POINTER(C.c_ubyte)]
    lib.dms_d1_ai_object.restype=lib.dms_d1_ai_local.restype=C.c_int
    obj=(C.c_ubyte*264)()
    local=(C.c_ubyte*184)()
    obj[4],obj[10]=2,1
    for b in range(256):
        r=Refs()
        obj[158]=b
        before=bytes(obj)
        assert bool(lib.dms_d1_ai_object(C.byref(r),0,obj))==(128<=b<=133)
        assert bytes(obj)==before
    count=0
    for b,m in product(range(128,134),range(256)):
        r=Refs()
        obj[158]=b
        assert lib.dms_d1_ai_object(C.byref(r),0,obj)
        local[3]=m
        before=bytes(local)
        assert bool(lib.dms_d1_ai_local(C.byref(r),0,local))==(m<8)
        assert lib.dms_d1_ai_local(C.byref(r),1,local)
        assert bytes(local)==before
        count+=2
    print(f"256 behavior encodings and {count} active/inactive mode cases; all 48 declared pairings accepted")
    count=0
    obj[158]=PATROL
    obj[172]=10 # pool offset
    for length,dir,cursor_case in product(range(2,31),(-1,1),("in","out")):
        cursor=0 if dir==-1 else length-1
        if cursor_case=="out":
            cursor+=dir
        # After the source wall reversal, direction is reversed but cursor is not clamped.
        obj[162]=(-dir if cursor_case=="out" else dir)&255
        obj[174]=length
        obj[176],obj[177]=cursor&255,(cursor>>8)&255
        before=bytes(obj)
        assert bool(lib.dms_d1_ai_object(C.byref(Refs()),0,obj))==(cursor_case=="in")
        assert bytes(obj)==before
        count+=1
    print(f"{count} in-range / reversed endpoint cursor records; current validator rejects out-of-span cursors")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path,required=True)
    parser.add_argument("--cc",default="cc")
    parser.add_argument("--ai-library",type=Path)
    args=parser.parse_args()
    src,constants=probe(args.source)
    with tempfile.TemporaryDirectory() as tmp:
        fragments(compile_fragments(src,constants,Path(tmp),args.cc))
    selected_models()
    validator(args.ai_library)
    print("PASS: bounded robot mode and source fragment witnesses")


if __name__=="__main__":
    main()
