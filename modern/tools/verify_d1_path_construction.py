#!/usr/bin/env python3
"""Read-only path construction, door policy and retry witnesses from pinned D1 fragments."""
import argparse
from collections import Counter, deque
import ctypes as C
from itertools import product
from pathlib import Path
import random
import re
import subprocess
import tempfile

from verify_d1_robot_modes import REV, block, strip

BLOBS = {
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/AIPATH.C": "1ebce952cdc89715a76c9d689d4a3dbf346c93cf",
    "MAIN/WALL.C": "1112ebf08c652a60a7de5b42269fd1e0400de4f9",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/PHYSICS.C": "604b1fbc8448004ef84a8854af2d1d0951a66397",
    "MAIN/WALL.H": "a2520988bda01a011d64565356276f25c4c0969e",
    "MAIN/SEGMENT.H": "9633bb7e7126795d6759d87bd241d204ccf155a5",
    "MAIN/AI.H": "30a83719971fb9d778b126e0336b6e14640c4825",
    "MAIN/AISTRUCT.H": "e21563cfd7e3e5839e3c2672674fed3ff620916b",
    "MAIN/GAME.H": "1007a8648b8c7b3a0b1c7a73af07629632cf2602",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "INCLUDES/TYPES.H": "199eee1cbe8e84537dfed07fa6077fe330fb2611",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/GAMESEG.C": "8d58e7ec4decb4ea60e936fcca00799379361b96",
}
R = 32768
Q = 65536
NORMAL, STILL, FLEE, STATION = 129, 128, 131, 133


def load(root):
    def git(*args):
        return subprocess.check_output(["git", "-C", str(root), *args], text=True).strip()
    assert git("rev-parse", "HEAD") == REV
    for p, sha in BLOBS.items():
        assert git("rev-parse", "HEAD:"+p) == git("hash-object", p) == sha
    raw = {p: (root/p).read_text(encoding="latin1") for p in BLOBS}
    assert "rand() is in 0..32767" in raw["MAIN/GAME.C"]
    assert re.search(r"typedef\s+signed char\s+byte", raw["INCLUDES/TYPES.H"])
    src = {p: strip(s) for p,s in raw.items()}
    assert src["MAIN/OBJECT.C"].index("do_ai_frame(obj);") < src["MAIN/OBJECT.C"].index("do_physics_sim(obj);")
    return src


def compile_probe(src, d, cc):
    ai, path, wall, phys = (src["MAIN/"+n+".C"] for n in ("AI","AIPATH","WALL","PHYSICS"))
    macros = []
    for p, names in [
        ("MAIN/WALL.H", "WALL_NORMAL WALL_BLASTABLE WALL_DOOR WALL_ILLUSION WALL_OPEN WALL_CLOSED WALL_BLASTED WALL_DOOR_OPENED WALL_DOOR_LOCKED WALL_DOOR_AUTO WALL_ILLUSION_OFF WALL_DOOR_CLOSED WALL_DOOR_OPENING WALL_DOOR_WAITING WALL_DOOR_CLOSING KEY_NONE WID_FLY_FLAG WID_WALL WID_TRANSPARENT_WALL WID_ILLUSORY_WALL WID_TRANSILLUSORY_WALL WID_NO_WALL WID_EXTERNAL_FLAG WALL_IS_DOORWAY"),
        ("MAIN/AI.H", "MAX_PATH_LENGTH ROBOT_BRAIN"),
        ("MAIN/AISTRUCT.H", "AIB_STILL AIB_NORMAL AIB_HIDE AIB_RUN_FROM AIB_FOLLOW_PATH AIB_STATION AIM_STILL AIM_WANDER AIM_FOLLOW_PATH AIM_CHASE_OBJECT AIM_RUN_FROM_OBJECT AIM_HIDE AIM_FOLLOW_PATH_2 AIM_OPEN_DOOR MAX_POINT_SEGS"),
        ("MAIN/SEGMENT.H", "MAX_SIDES_PER_SEGMENT MAX_GAME_SEGMENTS"),
        ("MAIN/GAME.H", "GM_MULTI"),
        ("MAIN/OBJECT.H", "OBJ_PLAYER OBJ_ROBOT CT_AI"),
    ]:
        for name in names.split():
            macros.append(re.search(r"^\s*#define\s+"+name+r"(?=\s|\()[^\n]*",src[p],re.M)[0].strip())
    header = """
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NDEBUG
#define Assert(x) ((void)0)
#define CHECK(x) do { if(!(x)) abort(); } while(0)
#define mprintf(x) ((void)0)
#define MAX_SEGMENTS MAX_GAME_SEGMENTS
#define PATH_DIR dir
typedef signed char byte;
typedef struct { int x,y,z; } vms_vector;
typedef struct { int segnum; vms_vector point; } point_seg;
typedef struct { short start,end; } seg_seg;
typedef struct { short wall_num; } sideinfo;
typedef struct { short children[6]; sideinfo sides[6]; } segment;
typedef struct { unsigned char type,keys,flags,state; } wall;
typedef struct { int behavior,hide_segment,hide_index,cur_path_index,path_length,dir; } ai_static;
typedef struct { byte retry_count,consecutive_retries; int mode; } ai_local;
typedef struct { int type,id,segnum,control_type; struct {ai_static ai_info;} ctype;
  struct {struct {vms_vector velocity;} phys_info;} mtype;
} object;
static segment Segments[MAX_SEGMENTS];
static wall Walls[20];
static point_seg Point_segs[MAX_POINT_SEGS];
static ai_local Ai_local_info[2];
static object Objects[2], *ConsoleObject=&Objects[1];
static int Highest_segment_index,transparency,draws,draw_values[6],resets,opens,opened_side;
static int Game_mode,Overall_agitation,Difficulty_level,Total_retries,Total_sims;
static int actions[8],n_actions;
static void action(int n) { CHECK(n_actions<8); actions[n_actions++]=n; }
static int given_rand(void) { CHECK(draws<6);return draw_values[draws++]; }
#undef RAND_MAX
#define RAND_MAX 32767
#define rand() given_rand()
static int check_transparency(segment *s,int side) { (void)s;(void)side;return transparency; }
static void wall_open_door(segment *s,int side) { (void)s;++opens;opened_side=side; }
static void ai_reset_all_paths(void) { ++resets; }
static void compute_segment_center(vms_vector *v,segment *s) {
    v->x=(int)(s-Segments)*1200;v->y=(int)(s-Segments)*-160;v->z=0;
}
static void compute_center_point_on_side(vms_vector *v,segment *s,int side) {
    vms_vector a,b;compute_segment_center(&a,s);compute_segment_center(&b,&Segments[s->children[side]]);
    v->x=(a.x+b.x)/2;v->y=(a.y+b.y)/2;v->z=0;
}
static void vm_vec_sub(vms_vector *v,vms_vector *a,vms_vector *b) {
    v->x=a->x-b->x;v->y=a->y-b->y;v->z=a->z-b->z;
}
static void move_towards_segment_center(object *o) { (void)o;action(1); }
static void create_path_to_station(object *o,int d) { (void)o;action(100+d); }
"""
    # The historical shuffle has implicit int and no return; use void in the harness.
    fragments = [
        block(src["MAIN/GAMESEG.C"],"int find_connect_side("),
        block(wall, "int wall_is_doorway ("),
        block(ai,"int ai_door_is_openable("),
        block(ai,"int openable_doors_in_segment("),
        block(src["MAIN/COLLIDE.C"],"void collide_robot_and_wall(").replace("fix hitspeed","int hitspeed"),
        "void "+block(path,"create_random_xlate("),
        block(path,"void insert_center_points("),
        block(path,"int create_path_points("),
        block(path,"void attempt_to_resume_path("),
    ]
    retry_start=ai.index("if ((ailp->retry_count) && !(Game_mode & GM_MULTI))")
    retry_end=ai.index("ailp->consecutive_retries /= 2;",retry_start)+len("ailp->consecutive_retries /= 2;")
    assert retry_end < ai.index("if (ailp->player_awareness_type < PA_WEAPON_ROBOT_COLLISION-1)")
    replay="""
static void create_path_to_player(object *o,int d,int safety) { CHECK(safety==1);action(200+d);Ai_local_info[o-Objects].mode=2; }
static void create_n_segment_path(object *o,int d,int avoid) { CHECK(avoid==-1);action(300+d);Ai_local_info[o-Objects].mode=2; }
static void create_n_segment_path_to_door(object *o,int d,int avoid) { CHECK(avoid==-1);action(400+d);Ai_local_info[o-Objects].mode=2; }
static void resume_stub(object *o) { (void)o;action(2); }
#define attempt_to_resume_path resume_stub
static void retry_gate(object *obj,ai_local *ailp) { ai_static *aip=&obj->ctype.ai_info; RETRY }
#undef attempt_to_resume_path
static void phys_feedback(object *obj,int count) { int objnum=(int)(obj-Objects); FEEDBACK }
static void init(int n) {
    int i,j; memset(Objects,0,sizeof(Objects));memset(Ai_local_info,0,sizeof(Ai_local_info));
    memset(Walls,0,sizeof(Walls));memset(Point_segs,0,sizeof(Point_segs));
    Highest_segment_index=n-1;draws=resets=opens=n_actions=0;opened_side=-1;
    for(i=0;i<n;++i)for(j=0;j<6;++j){Segments[i].children[j]=-1;Segments[i].sides[j].wall_num=-1;}
    Objects[0].type=OBJ_ROBOT;Objects[0].ctype.ai_info.behavior=AIB_NORMAL;
    Objects[1].type=OBJ_PLAYER;
}
void door(int role,int child,int kind,int key,int flags,int state,int trans,int *out) {
    object *o;vms_vector hit;init(2);o=role==3?ConsoleObject:Objects;
    o->id=role==1?ROBOT_BRAIN:0;if(role==2)o->ctype.ai_info.behavior=AIB_RUN_FROM;
    Segments[0].children[3]=(short)child;Segments[0].sides[3].wall_num=kind<0?-1:0;
    Walls[0].type=(unsigned char)kind;Walls[0].keys=(unsigned char)key;Walls[0].flags=(unsigned char)flags;Walls[0].state=(unsigned char)state;
    transparency=trans;
    out[0]=WALL_IS_DOORWAY(&Segments[0],3);
    out[1]=ai_door_is_openable(o,&Segments[0],3);
    out[2]=openable_doors_in_segment(o);
    if(role!=3)collide_robot_and_wall(o,0,0,3,&hit);
    out[3]=opens;out[4]=opened_side;
}
void door_path(int role,int key,int flags,int state,int *out) {
    short n=0;int ret;init(3);
    Objects[0].id=role==1?ROBOT_BRAIN:0;
    if(role==2)Objects[0].ctype.ai_info.behavior=AIB_RUN_FROM;
    Objects[1].segnum=0;
    Segments[0].children[0]=1;Segments[1].children[0]=0;
    Segments[0].children[1]=2;Segments[2].children[0]=0;
    Segments[0].sides[0].wall_num=Segments[1].sides[0].wall_num=0;
    Walls[0].type=WALL_DOOR;Walls[0].keys=(unsigned char)key;
    Walls[0].flags=(unsigned char)flags;Walls[0].state=(unsigned char)state;
    transparency=0;
    ret=create_path_points(Objects,0,1,Point_segs,&n,30,0,0,-1);
    out[0]=ret;out[1]=n;out[2]=Point_segs[1].segnum;out[3]=draws;
}
int first_door(void) {
    init(2);Segments[0].sides[5].wall_num=Segments[0].sides[2].wall_num=0;
    Walls[0].type=WALL_DOOR;Walls[0].keys=KEY_NONE;
    return openable_doors_in_segment(Objects);
}
void shuffle(const int *r,int *out) {
    byte a[6];int i;draws=0;memcpy(draw_values,r,6*sizeof(int));create_random_xlate(a);
    CHECK(draws==6);for(i=0;i<6;++i)out[i]=a[i];
}
void path_run(int n,const int *edges,int start,int target,int depth,int random_flag,int safety,int avoid,
              int flee,int player,const int *r,int offset,int *out) {
    int i,j,ret;short num=0;init(n);memcpy(draw_values,r,6*sizeof(int));
    for(i=0;i<n;++i)for(j=0;j<6;++j)Segments[i].children[j]=(short)edges[i*6+j];
    Objects[0].segnum=start;Objects[1].segnum=player;
    if(flee)Objects[0].ctype.ai_info.behavior=AIB_RUN_FROM;
    ret=create_path_points(&Objects[0],start,target,Point_segs+offset,&num,depth,random_flag,safety,avoid);
    out[0]=ret;out[1]=num;out[2]=draws;out[3]=resets;
    CHECK(num>=0 && num<=2*MAX_SEGMENTS && offset+num<=MAX_POINT_SEGS);
    for(i=0;i<num;++i){
        point_seg *p=&Point_segs[offset+i];
        out[4+3*i]=p->segnum;out[5+3*i]=p->point.x;out[6+3*i]=p->point.y;
    }
}
void retry(int mode,int behavior,int count,int acc,int game,int ag,int diff,int *out) {
    object *o=Objects;ai_local *l=Ai_local_info;init(2);Game_mode=game;Overall_agitation=ag;Difficulty_level=diff;
    o->ctype.ai_info.behavior=behavior;o->mtype.phys_info.velocity.x=7;
    l->mode=mode;l->retry_count=(byte)count;l->consecutive_retries=(byte)acc;
    retry_gate(o,l);out[0]=l->retry_count;out[1]=l->consecutive_retries;out[2]=l->mode;
    out[3]=o->mtype.phys_info.velocity.x;out[4]=n_actions;
    memcpy(out+5,actions,n_actions*sizeof(int));
}
void feedback(int is_ai,int old,int count,int *out) {
    init(2);Objects[0].control_type=is_ai?CT_AI:0;
    Ai_local_info[0].retry_count=(byte)old;Total_sims=Total_retries=0;
    phys_feedback(Objects,count);out[0]=Ai_local_info[0].retry_count;
    out[1]=Total_retries;out[2]=Total_sims;
}
void resume(int station,int cursor,int dir,int len,int r,int *out) {
    ai_static *a;init(2);a=&Objects[0].ctype.ai_info;
    a->behavior=station?AIB_STATION:AIB_NORMAL;a->cur_path_index=cursor;a->dir=dir;
    a->path_length=len;a->hide_segment=1;a->hide_index=10;Objects[0].segnum=0;
    Ai_local_info[0].mode=AIM_FOLLOW_PATH;draw_values[0]=r;
    attempt_to_resume_path(Objects);
    out[0]=a->cur_path_index;out[1]=a->hide_segment;out[2]=Ai_local_info[0].mode;out[3]=draws;
    out[4]=n_actions;memcpy(out+5,actions,n_actions*sizeof(int));
}
int main(int argc,char **argv) {
    int c=atoi(argv[1]);short n=0;init(2);(void)argc;
    if(c==1)create_path_points(Objects,0,0,Point_segs,&n,30,0,0,-1);
    if(c==2)create_path_points(Objects,0,1,Point_segs,&n,30,0,0,-1);
    if(c==3)ai_door_is_openable(ConsoleObject,Segments,0);
    if(c==4)create_path_points(ConsoleObject,0,1,Point_segs,&n,30,0,0,-1);
    return 0;
}
"""
    replay = replay.replace("RETRY", ai[retry_start:retry_end]).replace("FEEDBACK",block(phys[phys.index("if (obj->control_type == CT_AI) {",phys.index("} while ( try_again );")):],"if (obj->control_type == CT_AI)"))
    cfile=d/"probe.c"
    cfile.write_text("\n".join(macros)+"\n"+header+"\n"+"\n".join(fragments)+"\n"+replay)
    flags=[cc,"-std=c89","-pedantic-errors","-g","-O0","-fsanitize=undefined,bounds","-fno-sanitize-recover=all"]
    exe=d/"probe"
    subprocess.run(flags+[str(cfile),"-o",str(exe)],check=True)
    lib=d/"probe.so"
    subprocess.run(flags+["-shared","-fPIC",str(cfile),"-o",str(lib)],check=True)
    dll=C.CDLL(str(lib))
    for name in ("door","door_path","shuffle","path_run","retry","feedback","resume"):
        getattr(dll,name).restype=None
    return dll,exe


def intarr(values):
    return (C.c_int*len(values))(*values)


def call(fn,args,n):
    out=(C.c_int*n)()
    fn(*args,out)
    return list(out)


def doors(lib):
    cases=0
    for role,child,kind,key,flags,state,tr in product(range(4),(-2,-1,1),range(-1,6),(1,2,4,8,3),range(64),range(4),range(2)):
        if role==3 and kind==-1:
            continue  # invalid direct console-helper read tested in isolated subprocess
        if child==-1: doorway=2
        elif child==-2: doorway=8
        elif kind<0 or kind==4 or (kind==3 and flags&32): doorway=5
        elif kind==3: doorway=7 if tr else 3
        elif kind==1: doorway=7 if flags&1 else (6 if tr else 2)
        elif flags&2: doorway=7
        elif kind==2 and state==1: doorway=6
        else: doorway=6 if tr else 2
        eligible=kind==2 and key==1 and not flags&8
        permission=(role==3 and kind==2) or (role in (1,2) and eligible)
        local=eligible and state==0
        opens=role in (1,2) and local
        got=call(lib.door,(role,child,kind,key,flags,state,tr),5)
        assert got==[doorway,int(permission),3 if local else -1,int(opens),3 if opens else -1], (role,child,kind,key,flags,state,tr,got)
        cases+=1
    print(f"{cases:,} doorway flags / planning / local scan / robot collision policy cases")
    integrated=0
    for role,key,flags,state in product(range(3),(1,2),(0,2,8,10),range(4)):
        passable=bool(flags&2) or (role in (1,2) and key==1 and not flags&8)
        assert call(lib.door_path,(role,key,flags,state),4)==[0,2,1 if passable else 2,6 if role==2 else 0]
        integrated+=1
    assert lib.first_door()==2
    print(f"{integrated} integrated BFS door cases; lowest eligible side selected")


def permutation(draws):
    a=list(range(6))
    for i,r in enumerate(draws):
        j=r*6//R
        a[i],a[j]=a[j],a[i]
    return a


def shuffles(lib):
    buckets=[(j*R+5)//6 for j in range(7)]
    weights=[buckets[j+1]-buckets[j] for j in range(6)]
    assert sum(weights)==R
    counts=Counter()
    for js in product(range(6),repeat=6):
        rs=[buckets[j] for j in js]
        a=permutation(rs)
        assert call(lib.shuffle,(intarr(rs),),6)==a
        weight=1
        for j in js: weight*=weights[j]
        counts[tuple(a)]+=weight
    for i,j in product(range(6),range(6)):
        rs=[0]*6;rs[i]=buckets[j+1]-1
        assert call(lib.shuffle,(intarr(rs),),6)==permutation(rs)
    assert len(counts)==720 and sum(counts.values())==R**6
    print(f"46,656 shuffle traces + 36 bucket upper edges; 720 permutations, weighted min/max {min(counts.values())}/{R**6}, {max(counts.values())}/{R**6}")
    print(f"identity weight {counts[tuple(range(6))]}/{R**6}; uniform would be 1/720")
    return counts


def path_model(g,start,target,limit,random_flag,avoid,flee,player,draws):
    if flee: random_flag,avoid=1,player
    order=permutation(draws) if random_flag else list(range(6))
    hidden={avoid} if avoid not in (-1,start,target) else set()
    seen={start}|hidden
    parents={}
    pending=deque()
    cur,d=start,0
    last=None
    # A depth hit replaces the target and restarts the same current segment;
    # previously marked children prevent repeat enqueue. Only the outer while
    # condition, queue exhaustion or subsequent dequeue actually ends the search.
    while cur!=target:
        restart=False
        for s in order:
            nxt=g[cur][s]
            if nxt<0 or nxt in seen: continue
            seen.add(nxt);parents[nxt]=cur
            pending.append((nxt,d+1));last=nxt
            if d+1==(30 if limit==-1 else limit):
                target=nxt
                restart=True
                break
        if restart: continue
        if not pending:
            target=last
            break
        cur,d=pending.popleft()
    last=target
    if last is None or start==target: return None
    route=[last]
    while route[-1]!=start: route.append(parents[route[-1]])
    return list(reversed(route)),6 if random_flag else 0


def trunc16(n):
    return (abs(n)//16)*(-1 if n<0 else 1)


def point_model(route,safety):
    points=[]
    for i,s in enumerate(route):
        center=(1200*s,-160*s)
        if safety and i:
            a=(1200*route[i-1],-160*route[i-1])
            mid=tuple((u+v)//2 for u,v in zip(a,center))
            points.extend((s,*(m-trunc16(u-m) for u,m in zip(a,mid))))
        points.extend((s,*center))
    return points


def path_case(lib,g,start,target,depth,rnd,safety,avoid,flee,player,draws,offset=0):
    model=path_model(g,start,target,depth,rnd,avoid,flee,player,draws)
    if model is None:return False
    route,used=model
    reset=safety and offset+2*len(route)+2>2500
    points=point_model(route,safety and not reset)
    args=(len(g),intarr([v for row in g for v in row]),start,target,depth,rnd,safety,avoid,flee,player,intarr(draws),offset)
    got=call(lib.path_run,args,4+3*1600)
    assert got[:4]==[-1 if reset else 0,len(points)//3,used,int(reset)], (args[2:10],got[:4])
    assert got[4:4+len(points)]==points,(route,got[4:4+len(points)],points)
    return True


def graph(n,links):
    g=[[] for _ in range(n)]
    for a,b in links:g[a].append(b);g[b].append(a)
    for row in g:row.extend([-1]*(6-len(row)))
    return g


def paths(lib):
    # A shorter requested target is already queued, but a deeper discovery wins.
    g=graph(4,[(0,1),(0,2),(1,3)])
    r=[0]*6
    assert path_model(g,0,2,2,0,-1,0,0,r)[0]==[0,1,3]
    assert path_case(lib,g,0,2,2,0,0,-1,0,0,r)
    assert path_case(lib,g,0,2,3,0,1,-1,0,0,r)
    assert path_case(lib,g,0,2,3,0,1,-1,0,0,r,2494)
    # Exact pool safety check equality accepted, one above rejected.
    assert path_case(lib,g,0,2,3,0,1,-1,0,0,r,2495)
    assert path_case(lib,g,0,2,3,0,1,-1,0,0,r,2496)
    chain=graph(41,[(i,i+1) for i in range(40)])
    assert path_model(chain,0,40,-1,0,-1,0,0,r)[0]==list(range(31))
    assert path_case(lib,chain,0,40,-1,0,1,-1,0,0,r)
    assert path_case(lib,chain,0,-2,30,0,0,-1,0,0,r)
    rng=random.Random(274275)
    count=0;skips=0
    for _ in range(6000):
        n=rng.randrange(2,25)
        links={(a,a+1) for a in range(n-1) if rng.random()<.85}
        deg=Counter(v for pair in links for v in pair)
        for _ in range(n*2):
            a,b=sorted(rng.sample(range(n),2))
            if (a,b) not in links and deg[a]<6 and deg[b]<6:
                links.add((a,b));deg[a]+=1;deg[b]+=1
        g=graph(n,sorted(links))
        for row in g:rng.shuffle(row)
        start=rng.randrange(n);target=rng.choice([-2]+[i for i in range(n) if i!=start])
        ok=path_case(lib,g,start,target,rng.choice([-1,1,2,3,5,12,30]),rng.randrange(2),rng.randrange(2),
            rng.randrange(-1,n),rng.randrange(2),rng.randrange(n),[rng.randrange(R) for _ in range(6)])
        count+=ok;skips+=not ok
    print(f"{count:,} seeded reciprocal-graph cases + 7 explicit depth/pool witnesses; {skips} empty-queue cases excluded")
    print("depth witness: requested 0->2, limit 2, actual 0->1->3; limit 3 reaches 2")


def retries(lib):
    cases=0
    for mode,behavior,count,acc,game,ag,diff in product(range(8),range(128,134),range(4),range(4),(0,1,2,8,32),(30,34,50,51,70,100),range(5)):
        actions=[];v=7;new_mode=mode;r=count;c=acc
        if count and not game&38:
            r=0;c+=count
            if c>3:
                c=0
                if mode==3:actions=[204+ag//8+diff];new_mode=2
                elif mode==0 and behavior not in (STILL,STATION) or mode==2:actions=[2]
                elif mode==4:actions=[1,305];v=0;new_mode=4
                elif mode==5:
                    actions=[1,204+ag//8 if ag>50-4*diff else 305];v=0;new_mode=2
                elif mode==7:actions=[405];new_mode=2
        else:c//=2
        expect=[r,c,new_mode,v,len(actions)]+actions
        got=call(lib.retry,(mode,behavior,count,acc,game,ag,diff),13)
        assert got[:len(expect)]==expect,(mode,behavior,count,acc,game,ag,diff,got,expect)
        cases+=1
    fb=0
    for ai,old,c in product(range(2),range(4),range(5)):
        expected=[c-1,c-1,1] if ai and c else [old,0,0]
        assert call(lib.feedback,(ai,old,c),3)==expected
        fb+=1
    print(f"{cases:,} bounded reached retry dispatch cases; {fb} physics feedback cases")
    n=0
    for station,i,d,l,r in product(range(2),range(5),(-1,1),(1,5),(0,8192,8193,32767)):
        if i>=l:continue
        lost=station and r>8192;new=i-d;actions=[] if 0<=new<l else [1,115]
        expected=[i if actions else new,0 if lost else 1,0 if lost else 2,station,len(actions)]+actions
        assert call(lib.resume,(station,i,d,l,r),13)[:len(expected)]==expected
        n+=1
    # All station RNG inputs in an in-range cursor step.
    lost=sum(call(lib.resume,(1,1,1,5,r),13)[1]==0 for r in range(R))
    assert lost==24575
    print(f"{n} resume boundaries; {R:,} station draws, {lost:,} station relocations")
    print("No-retry counter 3 -> 1 -> 0 in two reached visits (before distance slicing)")


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--source",type=Path,required=True);p.add_argument("--cc",default="gcc")
    a=p.parse_args();src=load(a.source);print(f"{len(BLOBS)} pinned source blobs and working file hashes",flush=True)
    with tempfile.TemporaryDirectory() as temp:
        lib,exe=compile_probe(src,Path(temp),a.cc)
        doors(lib);shuffles(lib);paths(lib);retries(lib)
        for i in (1,2,3,4):
            run=subprocess.run([str(exe),str(i)],capture_output=True,text=True)
            assert run.returncode!=0 and "index -1 out of bounds" in run.stderr, (i,run.returncode,run.stderr)
            print(f"isolated UB witness {i}: {run.stderr.splitlines()[0]}")
    print("PASS")


if __name__=="__main__":
    main()
