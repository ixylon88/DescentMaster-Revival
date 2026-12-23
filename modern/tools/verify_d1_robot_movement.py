#!/usr/bin/env python3
"""Isolated D1 movement controllers, raw fixed-point witnesses; no gameplay replay."""
import argparse
import ctypes as C
from itertools import product
from pathlib import Path
import random
import re
import subprocess
import tempfile

from verify_d1_robot_modes import block, strip, REV
from verify_d1_homing_direction import Q, ResearchArithmetic

BLOBS = {
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/PLAYER.H": "a5c8dd4d9a9d9036637b49c754f66189bec873dd",
    "MAIN/ROBOT.H": "348df42c7122178906a5cd9ca2f56ad3f080a4d8",
    "MAIN/GAME.H": "1007a8648b8c7b3a0b1c7a73af07629632cf2602",
    "MAIN/RENDER.C": "83d8e3e4c33ca012fd803dc96d1255f62f14b2a7",
    "VECMAT/VECMAT.ASM": "7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4",
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
}
X, Y, Z = (Q, 0, 0), (0, Q, 0), (0, 0, Q)
ZERO = (0, 0, 0)
FIELDS = ("action slot frame f difficulty attack fast shield strength fov limit "
          "object_flags player_flags next_fire wait distance circle evade_only dead draw "
          "reference laser_render laser_distance laser_sign").split()
VECTORS = ("velocity goal forward up right").split()


class Case(C.Structure):
    _fields_ = [(name,C.c_int) for name in FIELDS]+[(name,C.c_int*3) for name in VECTORS]


def case(**kwargs):
    values = dict(action=0, slot=0, frame=0, f=1092, difficulty=2, attack=0,
                  fast=-1, shield=10*Q, strength=10*Q, fov=Q//2, limit=100*Q,
                  object_flags=0, player_flags=0, next_fire=0, wait=4*Q,
                  distance=20*Q, circle=10*Q, evade_only=0, dead=0, draw=0,
                  reference=-1, laser_render=1, laser_distance=10*Q, laser_sign=-1,
                  velocity=ZERO, goal=X, forward=X, up=Y, right=Z)
    values.update(kwargs)
    return Case(*(values[k] for k in FIELDS), *((C.c_int*3)(*values[k]) for k in VECTORS))


def source(root):
    def git(*args):
        return subprocess.check_output(["git","-C",str(root),*args],text=True).strip()
    assert git("rev-parse","HEAD")==REV
    for p, sha in BLOBS.items():
        assert git("rev-parse","HEAD:"+p)==git("hash-object",p)==sha
    src={p:strip((root/p).read_text(encoding="latin1")) for p in BLOBS}
    obj=src["MAIN/OBJECT.H"]
    player=src["MAIN/PLAYER.H"]
    assert re.search(r"typedef struct object\s*\{[^}]*?\bubyte\s+flags\s*;",obj,re.S)
    assert re.search(r"\buint\s+flags\s*;",player)
    assert re.search(r"#define\s+PLAYER_FLAGS_CLOAKED\s+2048\b",player)
    assert re.search(r"#define\s+OBJ_WEAPON\s+5\b",obj)
    assert re.search(r"#define\s+RT_POLYOBJ\s+1\b",obj)
    assert src["MAIN/RENDER.C"].count("FrameCount++")==2
    ai=src["MAIN/AI.C"]
    assert "ConsoleObject->flags & PLAYER_FLAGS_CLOAKED" in ai
    assert "Players[Player_num].flags & PLAYER_FLAGS_CLOAKED" in ai
    print(f"{len(BLOBS)} pinned source blobs; object flag width, player cloak mask and render counter verified",flush=True)
    return ai


def compile_controller(ai, directory, cc):
    names=("move_towards_vector","move_towards_player","move_around_player","move_away_from_player")
    code="\n".join(block(ai,"void "+n+"(") for n in names)
    # Negative signed left shift has undefined C semantics. Evaluate only the
    # documented bounded historical two's-complement arithmetic interpretation.
    assert code.count("-FrameTime << 5")==2
    code=code.replace("-FrameTime << 5","-(FrameTime << 5)")
    relative=block(ai,"void ai_move_relative_to_player(")
    radius=ai[ai.index("circle_distance = robptr->circle_distance"):ai.index("compute_vis_and_vec",ai.index("circle_distance = robptr->circle_distance"))]
    header="""
#include <assert.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#define F1_0 65536
#define OBJ_WEAPON 5
#define RT_POLYOBJ 1
#define PLAYER_FLAGS_CLOAKED 2048
#define Assert(x) assert(x)
#define Int3() abort()
#define i2f(x) ((x)*F1_0)
typedef int fix;
typedef struct { fix x,y,z; } vms_vector;
typedef struct { vms_vector rvec,uvec,fvec; } matrix;
typedef struct { vms_vector velocity; } physics_info;
typedef struct { int danger_laser_num,danger_laser_signature; } ai_static;
typedef struct { fix next_fire; } ai_local;
typedef struct {
    int id,type,signature,render_type;
    unsigned char flags;
    fix shields,size;
    vms_vector pos;
    matrix orient;
    struct { physics_info phys_info; } mtype;
    struct { ai_static ai_info; } ctype;
} object;
typedef struct { int attack_type; fix strength,max_speed[5],field_of_view[5],firing_wait[5],circle_distance[5]; int evade_speed[5]; } robot_info;
static object Objects[350], *ConsoleObject=&Objects[349];
static robot_info Robot_info[1];
static int FrameTime,FrameCount,Difficulty_level,Player_is_dead,ai_evaded,draw,draws,action;
static fix checked(long n) { assert(n>=INT_MIN && n<=INT_MAX); return (fix)n; }
static long floor_q(long n) { return n<0?-((-n+F1_0-1)/F1_0):n/F1_0; }
static fix fixmul(fix a,fix b) { return checked(floor_q((long)a*b)); }
static fix fixdiv(fix a,fix b) { assert(b>0); return checked((long)a*F1_0/b); }
static fix vm_vec_mag_quick(vms_vector *v) {
    int a=abs(v->x), b=abs(v->y), c=abs(v->z), t;
    if(a<b) { t=a;a=b;b=t; } if(b<c) { t=b;b=c;c=t; } if(a<b) { t=a;a=b;b=t; }
    t=b/4+c/8;
    return a+t+t/2;
}
static fix vm_vec_normalize_quick(vms_vector *v) {
    fix m=vm_vec_mag_quick(v); if(m) { v->x=fixdiv(v->x,m);v->y=fixdiv(v->y,m);v->z=fixdiv(v->z,m); } return m;
}
static fix vm_vec_dot(vms_vector *a,vms_vector *b) {
    return checked(floor_q((long)a->x*b->x+(long)a->y*b->y+(long)a->z*b->z));
}
static void vm_vec_scale(vms_vector *v,fix s) { v->x=fixmul(v->x,s);v->y=fixmul(v->y,s);v->z=fixmul(v->z,s); }
static void vm_vec_scale_add2(vms_vector *a,vms_vector *b,fix s) { a->x+=fixmul(b->x,s);a->y+=fixmul(b->y,s);a->z+=fixmul(b->z,s); }
static void vm_vec_sub(vms_vector *a,vms_vector *b,vms_vector *c) { a->x=b->x-c->x;a->y=b->y-c->y;a->z=b->z-c->z; }
static int supplied_rand(void) { ++draws;return draw; }
#define rand() supplied_rand()
"""
    # Keep numerical routines unchanged except the two disclosed shifts;
    # record the relative dispatcher calls with wrappers.
    wrappers="""
static void toward(object *o,vms_vector *g) { action=1;move_towards_player(o,g); }
static void around(object *o,vms_vector *g,int flag) { action=2;move_around_player(o,g,flag); }
static void away(object *o,vms_vector *g,int attack) { action=3;move_away_from_player(o,g,attack); }
#define move_towards_player toward
#define move_around_player around
#define move_away_from_player away
"""
    glue="""
typedef struct {
    int FIELDS;
    vms_vector VECTORS;
} test_case;
void run(test_case *c, int *out) {
    robot_info *r=Robot_info;
    object *o=&Objects[c->slot], *laser=&Objects[348];
    ai_local l;
    int d=c->difficulty;
    assert(sizeof(int)==4 && sizeof(long)>=8 && UCHAR_MAX==255 && -3/2==-1);
    memset(Objects,0,sizeof(Objects)); memset(r,0,sizeof(*r));
    o->mtype.phys_info.velocity=c->velocity; o->orient.fvec=c->forward;
    o->orient.uvec=c->up; o->orient.rvec=c->right;
    o->shields=c->shield; ConsoleObject->flags=(unsigned char)c->object_flags;
    /* player_flags belongs to the actual Player, not the object; the
       historical routines do not read it. */
    o->ctype.ai_info.danger_laser_num=c->reference<0?-1:348;
    o->ctype.ai_info.danger_laser_signature=7;
    laser->type=c->reference==1?4:OBJ_WEAPON;
    laser->signature=c->reference==2?8:7;
    laser->render_type=c->laser_render; laser->pos.x=c->laser_distance;
    laser->orient.fvec.x=c->laser_sign*F1_0; laser->mtype.phys_info.velocity.x=c->laser_sign*4*F1_0;
    r->attack_type=c->attack;r->strength=c->strength;r->max_speed[d]=c->limit;
    r->field_of_view[d]=c->fov;r->firing_wait[d]=c->wait;r->evade_speed[d]=c->fast;
    l.next_fire=c->next_fire;FrameTime=c->f;FrameCount=c->frame;Difficulty_level=d;
    Player_is_dead=c->dead;draw=c->draw;draws=0;ai_evaded=0;action=0;
    if(c->action==1) toward(o,&c->goal);
    else if(c->action==2) around(o,&c->goal,c->fast);
    else if(c->action==3) away(o,&c->goal,c->attack);
    else ai_move_relative_to_player(o,&l,c->distance,&c->goal,c->circle,c->evade_only);
    out[0]=o->mtype.phys_info.velocity.x;out[1]=o->mtype.phys_info.velocity.y;out[2]=o->mtype.phys_info.velocity.z;
    out[3]=action;out[4]=ai_evaded;out[5]=draws;out[6]=o->ctype.ai_info.danger_laser_num;
}
int run_radius(int slot,int attack,fix resource,fix size) {
    int objnum=slot; fix circle_distance; robot_info *robptr=Robot_info;
    Difficulty_level=0; robptr->attack_type=attack; robptr->circle_distance[0]=resource; ConsoleObject->size=size;
    RADIUS
    return circle_distance;
}
""".replace("FIELDS",",".join(FIELDS)).replace("VECTORS",",".join(VECTORS)).replace("RADIUS",radius)
    path=directory/"movement.c"
    path.write_text(header+code+wrappers+relative+glue)
    libpath=directory/"movement.so"
    subprocess.run([cc,"-std=c89","-pedantic","-Wall","-Wextra","-Werror",
                    "-Wno-type-limits","-fsanitize=undefined","-fno-sanitize-recover=all",
                    "-shared","-fPIC",str(path),"-o",str(libpath)],check=True)
    lib=C.CDLL(str(libpath))
    lib.run.argtypes=[C.POINTER(Case),C.POINTER(C.c_int)]
    lib.run.restype=None
    lib.run_radius.argtypes=[C.c_int]*4
    lib.run_radius.restype=C.c_int
    return lib


def trunc(n,d):
    return abs(n)//d*(-1 if n<0 else 1)


def phase(f,frame,slot):
    # Independent closed-form partition, not a copied while loop.
    k=3 if f<Q//16 else 2 if f<Q//8 else 1 if f<Q//4 else 0
    return ((frame+13*(k+1)*slot)//(16<<k))%4, k


def rotation(g,d):
    x,y,z=g
    return ((z,y,-x),(-z,y,x),(-y,x,z),(y,-x,z))[d]


def expected(a,c):
    v,g,forward,up,right=(tuple(getattr(c,n)) for n in VECTORS)
    action,evaded,draws,reference=c.action,0,0,(-1 if c.reference<0 else 348)
    fast=c.fast
    if not action:
        if c.reference==0:
            threat=(c.laser_distance>0 and a.dot(X,forward)>c.fov and c.laser_sign==-1
                    and c.laser_distance<80*Q)
            if threat:
                action=2; evaded=1
        elif c.attack==0 and c.evade_only:
            pass
        else:
            reference=-1
            if c.attack==1:
                if (c.next_fire>trunc(c.wait,4) and c.distance<30*Q) or c.dead:
                    draws=1; action=2 if c.draw<8192 else 3; fast=-1
                else:
                    action=1
            else:
                action=3 if c.distance<c.circle else 2 if c.distance<2*c.circle else 1
                fast=-1
    limit=c.limit
    if action==1:
        unit,_=a.direction(v)
        if a.dot(unit,forward)<3*Q//4:
            v=tuple(trunc(x,2)+a.mul(y,32*c.f) for x,y in zip(v,g))
        else:
            v=tuple(x+trunc(a.mul(y,64*c.f)*(c.difficulty+5),4) for x,y in zip(v,g))
        if c.attack==1:
            limit*=2
    elif action==2 and fast:
        d,_=phase(c.f,c.frame,c.slot)
        delta=tuple(a.mul(x,32*c.f) for x in rotation(g,d))
        if fast>0 and a.dot(g,forward)>c.fov:
            factor=fast*Q+max(0,min(Q,a.div(c.shield,c.strength)))
            delta=tuple(a.mul(x,factor) for x in delta)
        v=tuple(x+y for x,y in zip(v,delta))
    elif action==3:
        v=tuple(x-a.mul(y,16*c.f) for x,y in zip(v,g))
        if c.attack:
            p=(c.slot^((c.frame+3*c.slot)//32))%4
            basis=up if p<2 else right
            v=tuple(x+a.mul(y,32*c.f*(1 if p%2==0 else -1)) for x,y in zip(v,basis))
    if action and not(action==2 and fast==0) and a.mag(v)>limit:
        v=tuple(trunc(x*3,4) for x in v)
    return (*v,action,evaded,draws,reference)


def tests(lib):
    a=ResearchArithmetic(None)
    def check(c):
        out=(C.c_int*7)()
        lib.run(C.byref(c),out)
        assert tuple(out)==expected(a,c),(tuple(out),expected(a,c),{n:getattr(c,n) for n in FIELDS})
        return tuple(out)
    n=0
    rng=random.Random(273)
    for act,attack,diff,f,slot,g,v in product((1,2,3),(0,1),range(5),(436,1092,2184,4096,8192,16384),(0,7,31), (X,Y,Z,(Q//2,Q//2,Q//2)), (ZERO,(9*Q,8*Q,0),(-7*Q,5*Q,2*Q))):
        check(case(action=act,attack=attack,difficulty=diff,f=f,slot=slot,frame=rng.randrange(1024),goal=g,velocity=v,limit=8*Q,fast=rng.choice((-1,0,1,4)),shield=rng.choice((-Q,0,5*Q,20*Q))))
        n+=1
    print(f"{n} movement kernel comparisons")
    n=0
    for f,slot in product((1,436,1092,2047,2048,4095,4096,8191,8192,16383,16384,16385),(0,1,15,349-2)):
        for frame in range(512):
            # no clipping, axis target: each direction has distinct signature
            g=(Q//2,Q//4,Q//8)
            check(case(action=2,f=f,slot=slot,frame=frame,goal=g,limit=100*Q))
            n+=1
    print(f"{n} direction phase comparisons")
    n=0
    for attack,d,wait,fire,dead,draw,only in product((0,1),(10*Q-1,10*Q,20*Q-1,20*Q,30*Q-1,30*Q),(4*Q,),(Q-1,Q,Q+1),(0,1),(8191,8192),(0,1)):
        check(case(attack=attack,distance=d,wait=wait,next_fire=fire,dead=dead,draw=draw,evade_only=only))
        n+=1
    print(f"{n} no-threat dispatcher boundary comparisons")
    n=0
    for ref,attack,only,dist,sign,render,forward,fov,fast in product((-1,0,1,2),(0,1),(0,1),(79*Q,80*Q,81*Q),(-1,1),(1,2),(X,Y),(0,Q),(0,3)):
        check(case(reference=ref,attack=attack,evade_only=only,laser_distance=dist,laser_sign=sign,laser_render=render,forward=forward,fov=fov,fast=fast))
        n+=1
    print(f"{n} threat dispatcher cases (supplied valid slot/type/signature/geometry)")
    for slot,attack in product(range(350),(0,1)):
        assert lib.run_radius(slot,attack,10*Q,2*Q)==12*Q+((slot%16)*Q//2 if not attack else 0)
    print("700 circle radius cases")
    # Exhaust every object flag byte, player cloak state, and boost boundary.
    n=0
    for flag,cloak,shield in product(range(256),(0,2048),(-Q,0,5*Q,10*Q,20*Q)):
        c=case(action=2,fast=3,object_flags=flag,player_flags=cloak,shield=shield)
        check(c)
        assert check(c)==check(case(action=2,fast=3,shield=shield))
        n+=1
    print(f"{n} object-flags/player-cloak/strength cases; cloak cannot suppress boost in this controller")
    for v in ((9*Q,8*Q-64,0),(9*Q,8*Q,0),(9*Q,8*Q+16,0)):
        result=check(case(action=1,velocity=v,limit=100*Q))
        print("approach dot",a.dot(a.direction(v)[0],X),"velocity",result[:3])
    v=check(case(action=3,velocity=(-40*Q,0,0),limit=10*Q))
    assert a.mag(v[:3])>10*Q
    print("soft limit witness:",v[:3])
    for hz in (30,60,120):
        f=Q//hz
        _,k=phase(f,0,0)
        print(f"nominal {hz}Hz, raw F={f}: {16<<k} frames/direction = {(16<<k)/hz:.6f}s (one frame/visit assumption)")
        # Fixed perpendicular facing and goal, no physics or orientation
        # updates. Identical total elapsed raw time, different visit counts.
        v=(0,8*Q,0)
        base,rem=divmod(Q,hz)
        for i in range(hz):
            assert a.dot(a.direction(v)[0],Z)==0
            v=check(case(action=1,frame=i,f=base+(i<rem),velocity=v,
                         goal=X,forward=Z,limit=100*Q))[:3]
        print(f"  equal one-second turn-damping witness: raw velocity {v}")
    for fov,fast,shield in ((Q,3,5*Q),(Q-1,3,5*Q),(Q-1,3,0),(Q-1,3,20*Q),(Q-1,0,5*Q)):
        v=check(case(action=2,fov=fov,fast=fast,shield=shield))
        print(f"  evasion raw FOV={fov}, fast={fast}, shields={shield}: {v[:3]}")
    for g in (X,Y,Z,(Q//2,Q//2,Q//2)):
        for d in range(4):
            w=rotation(g,d)
            assert sum(x*x for x in w)==sum(x*x for x in g)
            assert sum(x*y for x,y in zip(g,w))==(g[1] if d<2 else g[2])**2
    print("16 exact squared-length/radial projection identities")
    print("PASS")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path,required=True)
    parser.add_argument("--cc",default="cc")
    args=parser.parse_args()
    ai=source(args.source)
    with tempfile.TemporaryDirectory() as tmp:
        tests(compile_controller(ai,Path(tmp),args.cc))


if __name__=="__main__":
    main()
