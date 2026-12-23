#!/usr/bin/env python3
"""Bounded D1 far-path probability, move helper and reached visit-clock witnesses."""
import argparse
import ctypes as C
from fractions import Fraction
from itertools import product
from pathlib import Path
import re
import random
import subprocess
import tempfile

from verify_d1_robot_modes import block, strip, REV, Q
from verify_d1_robot_transitions import sliced

BLOBS = {
    "MAIN/AIPATH.C": "1ebce952cdc89715a76c9d689d4a3dbf346c93cf",
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/AISTRUCT.H": "e21563cfd7e3e5839e3c2672674fed3ff620916b",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/GAME.H": "1007a8648b8c7b3a0b1c7a73af07629632cf2602",
    "MAIN/ROBOT.H": "348df42c7122178906a5cd9ca2f56ad3f080a4d8",
    "FIX/FIX.INC": "3a3517d114e8f76c163c2bf08857df04e57abf3d",
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
}
RANGE = 32768
SHIFTED = 16384
HIDE, STILL, FOLLOW = 5, 0, 2


def source(root):
    def git(*args):
        return subprocess.check_output(["git","-C",str(root),*args],text=True).strip()
    assert git("rev-parse","HEAD")==REV
    for p, sha in BLOBS.items():
        assert git("rev-parse","HEAD:"+p)==git("hash-object",p)==sha
    game=(root/"MAIN/GAME.C").read_text(encoding="latin1")
    assert "rand() is in 0..32767" in game  # historical assumption, not CRT binary evidence
    src={p:strip((root/p).read_text(encoding="latin1")) for p in BLOBS}
    for key,value in (("GM_MULTI",38),):
        assert re.search(r"#define\s+"+key+r"\s+"+str(value)+r"\b",src["MAIN/GAME.H"])
    for key,value in (("AIB_STATION",133),("AIM_FOLLOW_PATH",2),("AIM_HIDE",5),
                      ("AIM_STILL",0),("PA_WEAPON_ROBOT_COLLISION",4)):
        assert int(re.search(r"#define\s+"+key+r"\s+(0x[0-9a-fA-F]+|[0-9]+)\b",src["MAIN/AISTRUCT.H"])[1],0)==value
    print(f"{len(BLOBS)} pinned source blobs; historical 15-bit RNG assumption documented in GAME.C",flush=True)
    return src


def compile_fragments(src, directory, cc):
    path,ai=src["MAIN/AIPATH.C"],src["MAIN/AI.C"]
    follow=block(path,"void ai_follow_path(")
    far=block(follow,"if ((dist_to_player > F1_0*200)")
    move=block(path,"void move_object_to_goal(")
    do_ai=block(ai,"void do_ai_frame(")
    gate=block(do_ai,"if (ailp->player_awareness_type < PA_WEAPON_ROBOT_COLLISION-1)")
    clock=do_ai[do_ai.index("if (ailp->time_since_processed < F1_0*256)"):do_ai.index("previous_visibility = ailp->previous_visibility")]
    reset=re.search(r"ailp->time_since_processed\s*=\s*-\s*\(\(objnum\s*&\s*0x03\)\s*\*\s*FrameTime\s*\)\s*/\s*2;",do_ai)[0]
    assert do_ai.index("if (aip->SKIP_AI_COUNT)") < do_ai.index(clock) < do_ai.index(gate) < do_ai.index(reset)
    assert follow.index("if (Player_is_dead)") < follow.index(far)
    assert "ailp->time_since_processed" not in far
    header="""
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) abort(); } while(0)
#define Assert(x) CHECK(x)
#define Int3() (++traps)
#define mprintf(x) ((void)0)
#define F1_0 65536
#define GM_MULTI 38
#define AIB_STATION 133
#define AIM_HIDE 5
#define AIM_STILL 0
#define AIM_FOLLOW_PATH 2
#define PA_WEAPON_ROBOT_COLLISION 4
#define PATH_DIR dir
typedef int fix;
typedef struct { fix x,y,z; } vms_vector;
typedef struct { int dummy; } segment;
typedef struct { short hide_segment,cur_path_index,path_length; int dir,behavior; } ai_static;
typedef struct { int player_awareness_type,mode; fix time_since_processed; } ai_local;
typedef struct { int id,segnum; struct { ai_static ai_info; } ctype; vms_vector pos,velocity; } object;
typedef struct { fix max_speed[5]; } robot_info;
static object Objects[1];
static robot_info Robot_info[1];
static segment Segments[8];
static int FrameTime,Game_mode,Difficulty_level,draw,draws,attempts,near,replan,relinked,traps,find_result,find_calls;
static fix fixmul(fix a,fix b) { long w=(long)a*b; CHECK(w>=0 && w/F1_0<=INT_MAX);return (fix)(w/F1_0); }
static fix fixdiv(fix a,fix b) { CHECK(b>0 && a>=0 && (long)a*F1_0/b<=INT_MAX);return (fix)((long)a*F1_0/b); }
static int supplied_rand(void) { ++draws;return draw; }
#define rand() supplied_rand()
static void create_path_to_station(object *o,int depth) { (void)o;CHECK(depth==15);++replan; }
static int find_object_seg(object *o) { (void)o;++find_calls;return find_result; }
static void compute_segment_center(vms_vector *pos,segment *seg) { pos->x=(int)(seg-Segments)*F1_0;pos->y=0;pos->z=0; }
static void obj_relink(int n,int s) { CHECK(n==0);Objects[n].segnum=s;++relinked; }
"""
    glue="""
static void invoked(object *o,vms_vector *g,int seg) { ++attempts;move_object_to_goal(o,g,seg); }
#define move_object_to_goal invoked
static void far_visit(object *objp,ai_local *ailp,fix dist_to_player,fix dist_to_goal) {
    vms_vector goal_point;int goal_seg=5;goal_point.x=7*F1_0;goal_point.y=F1_0;goal_point.z=0;
    FAR
    near=1;
}
void run_far(int player,int goal,int maximum,int f,int mode,int game,int supplied,int *out) {
    ai_local l;object *o=Objects;
    CHECK(sizeof(int)==4 && sizeof(long)>=8 && -3/2==-1);
    memset(o,0,sizeof(*o));memset(&l,0,sizeof(l));
    o->id=0;o->segnum=2;o->ctype.ai_info.cur_path_index=1;o->ctype.ai_info.path_length=4;o->ctype.ai_info.dir=1;
    Robot_info[0].max_speed[0]=maximum;Difficulty_level=0;FrameTime=f;Game_mode=game;draw=supplied;l.mode=mode;
    near=draws=attempts=replan=relinked=traps=find_calls=0;find_result=5;
    far_visit(o,&l,player,goal);
    out[0]=attempts;out[1]=draws;out[2]=near;out[3]=l.mode;
}
void run_move(int behavior,int cursor,int dir,int found,int *out) {
    object *o=Objects;vms_vector goal;memset(o,0,sizeof(*o));
    o->segnum=2;o->pos.x=3*F1_0;o->velocity.x=9*F1_0;
    o->ctype.ai_info.behavior=behavior;o->ctype.ai_info.cur_path_index=(short)cursor;
    o->ctype.ai_info.dir=dir;o->ctype.ai_info.path_length=4;
    goal.x=7*F1_0;goal.y=F1_0;goal.z=0;
    attempts=replan=relinked=traps=find_calls=0;find_result=found;
    invoked(o,&goal,5);
    out[0]=o->ctype.ai_info.cur_path_index;out[1]=o->ctype.ai_info.dir;
    out[2]=o->pos.x;out[3]=o->pos.y;out[4]=o->segnum;out[5]=o->velocity.x;
    out[6]=replan;out[7]=relinked;out[8]=traps;out[9]=find_calls;
}
static void reached_slice(object *obj,ai_local *ailp,fix dist_to_player,int objnum,int *passed) {
    ai_static *aip=&obj->ctype.ai_info;
    CLOCK
    GATE
    RESET
    *passed=1;
}
void run_slice(int distance,int awareness,int station,int since,int f,int slot,int *out) {
    object *o=Objects;ai_local l;memset(o,0,sizeof(*o));memset(&l,0,sizeof(l));
    o->segnum=2;o->ctype.ai_info.behavior=station?AIB_STATION:132;
    o->ctype.ai_info.hide_segment=(short)(station==1?3:2);
    l.mode=station==2?AIM_STILL:AIM_FOLLOW_PATH;l.player_awareness_type=awareness;
    l.time_since_processed=since;FrameTime=f;
    out[0]=0;reached_slice(o,&l,distance,slot,&out[0]);out[1]=l.time_since_processed;
}
""".replace("FAR",far).replace("CLOCK",clock).replace("GATE",gate).replace("RESET",reset)
    inp,out=directory/"far.c",directory/"far.so"
    inp.write_text(header+move+glue)
    subprocess.run([cc,"-std=c89","-pedantic","-Wall","-Wextra","-Werror","-DNDEBUG",
                    "-fsanitize=undefined","-fno-sanitize-recover=all","-shared","-fPIC",
                    str(inp),"-o",str(out)],check=True)
    lib=C.CDLL(str(out))
    for name,count in (("run_far",7),("run_move",4),("run_slice",6)):
        fn=getattr(lib,name)
        fn.argtypes=[C.c_int]*count+[C.POINTER(C.c_int)]
        fn.restype=None
    return lib


def far_probability(goal,maximum,f):
    """Probability of helper invocation, assuming a uniform supplied 15-bit draw."""
    travel=maximum//2*f//Q
    if goal<2*Q or travel>=goal:
        return Fraction(1),0,None
    q=travel*Q//goal
    return Fraction(min(SHIFTED,q),SHIFTED),1,q


def oracle_far(player,goal,maximum,f,mode,game,r):
    if player<=200*Q or game&38:
        return (0,0,1,mode)
    _,draws,q=far_probability(goal,maximum,f)
    invoke=not draws or r<2*min(q,SHIFTED)
    return (int(invoke),draws,0,STILL if mode==HIDE else mode)


def checks(lib):
    def run_far(*args):
        result=(C.c_int*4)()
        lib.run_far(*args,result)
        assert tuple(result)==oracle_far(*args),(args,tuple(result),oracle_far(*args))
        return tuple(result)
    def run_slice(*args):
        result=(C.c_int*2)()
        lib.run_slice(*args,result)
        dist,a,station,s,f,slot=args
        aged=s+f if s<256*Q else s
        passes=not sliced(a,dist,aged,station==1)
        assert tuple(result)==(int(passes),-((slot%4)*f//2) if passes else aged),(args,tuple(result))
        return tuple(result)
    n=0
    for player,goal,maximum,f,mode,game,r in product(
            (200*Q-1,200*Q,200*Q+1,250*Q+1),(0,2*Q-1,2*Q,2*Q+1,10*Q),
            (0,20*Q,160*Q),(0,546,1092,16384),(0,2,4,5),(0,8,2,4,32),(0,1,32766,32767)):
        run_far(player,goal,maximum,f,mode,game,r)
        n+=1
    print(f"{n} strict distance/time/mode/GM_MULTI/draw-boundary cases")
    rng=random.Random(274)
    for _ in range(10000):
        run_far(220*Q,rng.randrange(2*Q,50*Q+1),rng.randrange(0,200*Q+1),
                rng.randrange(0,Q//5+1),rng.choice((FOLLOW,HIDE)),0,rng.randrange(RANGE))
    print("10000 seeded raw arithmetic cases (including odd speed and quantization)")
    for f in (Q-1,Q,Q+1):
        for r in (0,32767):
            output=run_far(201*Q,2*Q,4*Q,f,FOLLOW,0,r)
            assert output[:2]==(1,int(f<Q))
    print("6 travel=goal boundary comparisons (including saturation with a draw)")
    # Real arithmetic inputs yielding every q in [0,Q) exactly: max=4Q,
    # goal=2Q, F=q. Selected F may exceed historical FrameTime bounds;
    # the fixture exhausts the arithmetic domain, not reachable game frames.
    n=0
    for q in range(Q):
        for r in sorted({0,32767,max(0,min(32767,2*q-1)),min(32767,2*q)}):
            run_far(201*Q,2*Q,4*Q,q,FOLLOW,0,r)
            n+=1
    print(f"{n} comparisons at all 65,536 stochastic threshold values")
    for q in (0,1,2,4096,8192,16383,16384,16385,32767,65535):
        count=0
        for r in range(RANGE):
            count+=run_far(201*Q,2*Q,4*Q,q,FOLLOW,0,r)[0]
        assert count==2*min(q,SHIFTED)
        print(f"q={q:5d}: {count:5d}/{RANGE} accepted draws")
    print("327680 exhaustive supplied-draw comparisons")
    n=0
    for behavior,cursor,dir,found in product((132,133),range(4),(-1,1),(-1,5,6)):
        result=(C.c_int*10)()
        lib.run_move(behavior,cursor,dir,found,result)
        j=cursor+dir
        boundary=j<=0 or j>=4
        if behavior==133 and boundary:
            expected=(j,dir,3*Q,0,2,9*Q,1,0,0,0)
        else:
            expected=(max(0,min(j,3)),-dir if boundary else dir,
                      2*Q if found==-1 else 7*Q,0 if found==-1 else Q,
                      2 if found==-1 else found,9*Q,0,int(found!=-1),int(found==-1),1)
        assert tuple(result)==expected,(tuple(result),expected)
        n+=1
    print(f"{n} actual move helper fragment cases (station replan and geometric search stubs)")
    n=0
    for d,a,station,s,f,slot in product(
            (100*Q-1,100*Q,100*Q+1,150*Q-1,150*Q,150*Q+1,200*Q,200*Q+1,250*Q,250*Q+1),
            range(5),range(3),(-Q,0,Q//2-1,Q//2,Q-1,Q,2*Q-1,2*Q,256*Q-1,256*Q),
            (0,1,1092),range(4)):
        run_slice(d,a,station,s,f,slot)
        n+=1
    print(f"{n} reached clock/slice/reset comparisons")
    # Coupled submodel: freeze distance, awareness, resource, mode and goal;
    # after reset repeatedly age by a constant supplied F and gate.
    n=0
    for hz,slot,d,a,station in product((30,60,120),range(4),(220*Q,260*Q),(0,3),(0,1)):
        f=Q//hz
        w=0 if a>=3 or (station and d<=250*Q) else (2*Q if d>250*Q else Q)
        m=1 if w==0 else (w+slot*f//2)//f+1
        s=-(slot*f//2)
        for i in range(1,m+1):
            passed,s=run_slice(d,a,station,s,f,slot)
            assert passed==(i==m)
        n+=m
    print(f"{n} successive constant-clock visits across 96 supplied schedules")
    for hz in (30,60,120):
        f=Q//hz
        p,_,q=far_probability(10*Q,20*Q,f)
        assert q==f and p==Fraction(f,SHIFTED)
        wait=Fraction(f,Q)/p
        m1=Q//f+1
        m2=2*Q//f+1
        print(f"{hz}Hz F={f} p={float(p)*100:.6f}%: every visit {float(wait):.3f}s; >200..250 {m1} ticks {float(wait*m1):.3f}s; >250 {m2} ticks {float(wait*m2):.3f}s")
    # Nonlinear repeated-trial probability versus a single same-total-time
    # supplied ratio; not a claim of independent historical CRT outputs.
    for n in (1,2,4,8):
        f=4096//n
        p,_,_=far_probability(10*Q,20*Q,f)
        print(f"equal 1/16 s partition {n} visits: probability at least one {float(1-(1-p)**n):.9f}")
    print("PASS")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path,required=True)
    parser.add_argument("--cc",default="cc")
    args=parser.parse_args()
    src=source(args.source)
    with tempfile.TemporaryDirectory() as tmp:
        checks(compile_fragments(src,Path(tmp),args.cc))


if __name__=="__main__":
    main()
