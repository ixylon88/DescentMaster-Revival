#!/usr/bin/env python3
"""Read-only pinned D1 brain/boss controller, teleport-list and timing probes."""
import argparse
import ctypes as C
from itertools import product
from pathlib import Path
import random
import re
import subprocess
import tempfile
from collections import deque
from verify_d1_robot_modes import REV, block, strip

BLOBS = {
    "MAIN/AI.C":"85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/AI.H":"30a83719971fb9d778b126e0336b6e14640c4825",
    "MAIN/AISTRUCT.H":"e21563cfd7e3e5839e3c2672674fed3ff620916b",
    "MAIN/COLLIDE.C":"a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/GAME.C":"a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/GAME.H":"1007a8648b8c7b3a0b1c7a73af07629632cf2602",
    "MAIN/STATE.C":"49acde87f394f336ab9167b3970d701ad7494204",
    "MAIN/ROBOT.H":"348df42c7122178906a5cd9ca2f56ad3f080a4d8",
    "MAIN/OBJECT.H":"8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/SEGMENT.H":"9633bb7e7126795d6759d87bd241d204ccf155a5",
    "MAIN/WALL.H":"a2520988bda01a011d64565356276f25c4c0969e",
    "MAIN/PLAYER.H":"a5c8dd4d9a9d9036637b49c754f66189bec873dd",
    "MAIN/FIREBALL.C":"8dcc41ebacbeb04e8ae41509917326d725779b84",
    "MAIN/GAMESEQ.C":"5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f",
    "MAIN/OBJECT.C":"abecf7abceb472073d56a69375a301185520a731",
    "FIX/FIX.INC":"3a3517d114e8f76c163c2bf08857df04e57abf3d",
}
# All signed arithmetic exercised below is restricted to representable 32-bit intermediates.
Q=65536
R=32768
TH=7*Q//3
DEATH=6*Q
SOUND=0x2ae14

def source(root):
    def git(*args):
        return subprocess.check_output(["git","-C",str(root),*args],text=True).strip()
    assert git("rev-parse","HEAD")==REV
    for p,s in BLOBS.items():
        assert git("rev-parse","HEAD:"+p)==git("hash-object",p)==s, p
    raw={p:(root/p).read_text(encoding="latin1") for p in BLOBS}
    assert "rand() is in 0..32767" in raw["MAIN/GAME.C"]
    src={p:strip(t) for p,t in raw.items()}
    ai=src["MAIN/AI.C"]
    assert ai.index("switch (Robot_info[obj->id].boss_flag)") < ai.index("if (ailp->player_awareness_type < PA_WEAPON_ROBOT_COLLISION-1)") < ai.index("switch (obj->id)")
    assert ai.index("if (aip->SKIP_AI_COUNT)") < ai.index("switch (Robot_info[obj->id].boss_flag)")
    assert src["MAIN/STATE.C"].index("StartNewLevelSub(current_level, 0)") < src["MAIN/STATE.C"].index("ai_restore_state( fp );")
    assert re.search(r"#define\s+MAX_BOSS_TELEPORT_SEGS\s+100",src["MAIN/AI.H"])
    assert re.search(r"#define\s+ROBOT_BRAIN\s+7",src["MAIN/AI.H"])
    assert re.search(r"#define\s+GM_MULTI\s+38",src["MAIN/GAME.H"])
    assert "init_ai_objects();" in block(src["MAIN/GAMESEQ.C"],"StartNewLevelSub(int level_num, int page_in_textures)")
    persist=block(ai,"int ai_save_state(")
    assert "Boss_teleport_segs" not in persist and "Boss_gate_segs" not in persist
    assert "Boss_hit_this_frame" in persist and "Boss_been_hit" in persist
    assert "hitobj->control_type = CT_NONE;" in block(src["MAIN/FIREBALL.C"],"void explode_object(")
    print(f"{len(BLOBS)} pinned source blobs and working file hashes",flush=True)
    return src

def compile_probe(src,d,cc):
    ai=src["MAIN/AI.C"]
    macros=[]
    for p,names in [
      ("MAIN/AI.H","MAX_BOSS_TELEPORT_SEGS ROBOT_BRAIN BOSS_ECLIP_NUM"),
      ("MAIN/AISTRUCT.H","AIS_FIRE AIS_FLIN AIM_STILL AIM_FOLLOW_PATH AIM_OPEN_DOOR"),
      ("MAIN/GAME.H","GM_MULTI"),
      ("MAIN/PLAYER.H","PLAYER_FLAGS_CLOAKED"),
      ("MAIN/OBJECT.H","OBJ_ROBOT OBJ_PLAYER"),
      ("MAIN/SEGMENT.H","MAX_GAME_SEGMENTS MAX_SIDES_PER_SEGMENT"),
      ("MAIN/WALL.H","WID_FLY_FLAG"),
      ("MAIN/AI.C","BOSS_CLOAK_DURATION BOSS_DEATH_DURATION BOSS_DEATH_SOUND_DURATION QUEUE_SIZE BOSS_TO_PLAYER_GATE_DISTANCE"),
    ]:
        for name in names.split():
            macros.append(re.search(r"^\s*#define\s+"+name+r"\s+[^\n]*",src[p],re.M)[0].strip())
    head="""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NDEBUG
#define NETWORK
#define F1_0 65536
#define F2_0 131072
#define MAX_SEGMENTS MAX_GAME_SEGMENTS
#define Assert(x) ((void)0)
#define CHECK(x) do {if(!(x)) abort();} while(0)
#define Int3() (++traps)
#define mprintf(x) ((void)0)
#define CLOAKED cloak
#define GOAL_STATE goal
#define CURRENT_STATE current
#define GOALSIDE side
#define WALL_IS_DOORWAY(s,i) ((s)->children[i]>=0 ? WID_FLY_FLAG : 0)
#define VCLIP_MORPHING_ROBOT 10
#define SOUND_BOSS_SHARE_SEE 183
#define SOUND_BOSS_SHARE_DIE 185
#define SOUND_BADASS_EXPLOSION 11
typedef int fix;
typedef signed char byte;
typedef struct {fix x,y,z;} vms_vector;
typedef struct {vms_vector rotvel,velocity;} physics;
typedef struct {int cloak,goal,current,side;} ai_static;
typedef struct {int next_fire,mode;} ai_local;
typedef struct {int boss_flag;fix turn_time[5];} robot_info;
typedef struct {int type,id,segnum,size; vms_vector pos,orient;
    struct {ai_static ai_info;} ctype; struct {physics phys_info;} mtype;
} object;
typedef struct {short children[6];short verts[8];} segment;
typedef struct {int objnum,flags;} player;
typedef struct {int sound_num;} vclip;
static object Objects[2],*ConsoleObject=&Objects[1];
static robot_info Robot_info[24];
static ai_local Ai_local_info[2];
static player Players[1];
static vclip Vclip[11];
static int Player_num,Highest_segment_index,Highest_object_index,N_robot_types=24;
static segment Segments[MAX_SEGMENTS];
static vms_vector Vertices[8];
static byte visited[MAX_SEGMENTS];
static short Boss_teleport_segs[100],Boss_gate_segs[100];
static int Num_boss_teleport_segs,Num_boss_gate_segs;
static fix GameTime,FrameTime,Boss_cloak_start_time,Boss_cloak_end_time,Last_teleport_time,
    Boss_teleport_interval,Boss_cloak_interval,Boss_cloak_duration,Last_gate_time,Gate_interval,Boss_dying_start_time;
static int Boss_dying,Boss_dying_sound_playing,Boss_hit_this_frame,Boss_been_hit,Game_mode,Difficulty_level;
static int traps,draws,draw_values[4],allow,master,gate_ok,vis,real_distance,local_door;
static int acts[128],na,fit_index[MAX_SEGMENTS],fit_calls,relinks,fit_size;
static int Net_create_objnums[1];
static void action(int n) {CHECK(na<128);acts[na++]=n;}
static int supplied_rand(void){CHECK(draws<4);return draw_values[draws++];}
#define rand() supplied_rand()
static fix fixmul(fix a,fix b){ return (fix)(((long)a*b)>>16); }
static fix fixdiv(fix a,fix b){return (fix)((long)a*F1_0/b);}
static void fix_sincos(fix a,fix *s,fix *c){(void)a;*s=123;*c=456;}
static void compute_segment_center(vms_vector *v,segment *s){v->x=(int)(s-Segments)*1000;v->y=v->z=0;}
static void obj_relink(int n,int s){CHECK(n==0);Objects[n].segnum=s;++relinks;}
static void vm_vec_avg(vms_vector *o,vms_vector *a,vms_vector *b){o->x=(a->x+b->x)/2;o->y=(a->y+b->y)/2;o->z=(a->z+b->z)/2;}
static void vm_vec_sub(vms_vector *o,vms_vector *a,vms_vector *b){o->x=a->x-b->x;o->y=a->y-b->y;o->z=a->z-b->z;}
static int object_intersects_wall(object *o){++fit_calls;fit_size=o->size;return o->pos.y!=fit_index[o->segnum];}
static void vm_vector_2_matrix(vms_vector *o,vms_vector *f,void *u,void *r){(void)u;(void)r;*o=*f;}
static void digi_link_sound_to_pos(int a,int b,int c,vms_vector *p,int e,int f){(void)a;(void)b;(void)c;(void)p;(void)e;(void)f;}
static void digi_kill_sound_linked_to_object(int n){(void)n;}
static void digi_link_sound_to_object2(int s,int n,int loop,int v,int d){(void)n;(void)loop;(void)v;(void)d;if(s==SOUND_BOSS_SHARE_DIE)action(30);if(s==SOUND_BADASS_EXPLOSION)action(34);}
static void create_small_fireball_on_object(object *o,fix size,int sound){(void)o;action(sound?31:32);action(size);}
static void do_controlcen_destroyed_stuff(object *o){CHECK(o==NULL);action(33);}
static void explode_object(object *o,fix delay){(void)o;CHECK(delay==F1_0/4);action(35);}
static int ai_multiplayer_awareness(object *o,int n){(void)o;action(n);return !(Game_mode&GM_MULTI)||allow;}
static void multi_send_boss_actions(int a,int b,int c,int d){(void)a;(void)b;(void)c;(void)d;}
static int network_i_am_master(void){return master;}
static void restart_effect(int n){CHECK(n==BOSS_ECLIP_NUM);action(40);}
static void stop_effect(int n){CHECK(n==BOSS_ECLIP_NUM);action(41);}
static int gate_in_robot(int t,int s){CHECK(s==-1);action(42);action(t);if(gate_ok)Last_gate_time=GameTime;return gate_ok;}
static void map_objnum_local_to_local(int n){(void)n;}
static void compute_vis_and_vec(object *o,vms_vector *p,ai_local *l,vms_vector *v,int *pv,robot_info *r,int *done){
  (void)o;(void)p;(void)l;(void)r;v->x=1;v->y=v->z=0;*pv=vis;*done=1;action(43);
}
static int vm_vec_dist_quick(vms_vector *a,vms_vector *b){(void)a;(void)b;return real_distance;}
static void move_away_from_player(object *o,vms_vector *v,int n){(void)o;(void)v;CHECK(n==0);action(44);}
static void ai_multi_send_robot_position(int n,int f){CHECK(n==0&&f==-1);action(45);}
static int openable_doors_in_segment(object *o){(void)o;action(46);return local_door;}
static void create_n_segment_path_to_door(object *o,int n,int avoid){CHECK(avoid==-1);Ai_local_info[o-Objects].mode=AIM_FOLLOW_PATH;action(47);action(n);}
"""
    gate_list=re.search(r"byte\s+Super_boss_gate_list\[\]\s*=\s*\{[^}]+\};",ai)[0]
    gl=gate_list+"\n#define MAX_GATE_INDEX (sizeof(Super_boss_gate_list)/sizeof(Super_boss_gate_list[0]))"
    fragments=[block(ai,m) for m in ["int boss_fits_in_seg(","void init_boss_segments(","void teleport_boss(","void start_boss_death_sequence(","void do_boss_dying_frame(","void do_boss_stuff(","void do_super_boss_stuff("]]
    glue="""
static void init(int n) {
 int i,j; memset(Objects,0,sizeof(Objects));memset(Ai_local_info,0,sizeof(Ai_local_info));
 Highest_segment_index=n-1;Highest_object_index=1;Objects[0].type=OBJ_ROBOT;Objects[0].id=17;Robot_info[17].boss_flag=1;Objects[1].type=OBJ_PLAYER;
 Objects[0].size=80*F1_0;Objects[0].pos.x=17;Objects[0].pos.y=-3;Objects[1].segnum=1;Players[0].objnum=1;
 for(i=0;i<n;++i){fit_index[i]=0;for(j=0;j<6;++j)Segments[i].children[j]=-1;for(j=0;j<8;++j)Segments[i].verts[j]=j;}
 for(j=0;j<8;++j){Vertices[j].x=0;Vertices[j].y=2*(j+1);Vertices[j].z=0;}
 draws=na=traps=fit_calls=relinks=fit_size=0;memset(draw_values,0,sizeof(draw_values));
 Game_mode=0;allow=master=1;gate_ok=1;vis=0;local_door=-1;Difficulty_level=0;Players[0].flags=0;
 GameTime=20*F1_0;FrameTime=1092;Boss_cloak_start_time=0;Boss_cloak_end_time=0;Boss_dying_start_time=0;
 Last_teleport_time=Last_gate_time=0;Boss_teleport_interval=8*F1_0;Boss_cloak_interval=10*F1_0;Boss_cloak_duration=7*F1_0;Gate_interval=5*F1_0;
 Boss_dying=Boss_hit_this_frame=Boss_dying_sound_playing=Boss_been_hit=0;
 Num_boss_teleport_segs=1;Boss_teleport_segs[0]=1;Num_boss_gate_segs=1;Boss_gate_segs[0]=1;
}
static void trace(int *out){out[0]=na;memcpy(out+1,acts,na*sizeof(int));}
static void brain_body(void) {
 object *obj=Objects;ai_static *aip=&obj->ctype.ai_info;ai_local *ailp=Ai_local_info;robot_info *robptr=&Robot_info[obj->id];
 int objnum=0,player_visibility=-1,visibility_and_vec_computed=0;vms_vector vis_vec_pos,vec_to_player;
 BRAIN
 action(48);
}
void brain(int id,int same,int mode,int door,int visibility,int game,int auth,int diff,int *out) {
 init(3);Objects[0].id=id;ConsoleObject->segnum=same?0:1;Ai_local_info[0].mode=mode;Objects[0].ctype.ai_info.GOALSIDE=5;
 local_door=door;vis=visibility;Game_mode=game;allow=auth;Difficulty_level=diff;
 brain_body();out[0]=Ai_local_info[0].mode;out[1]=Objects[0].ctype.ai_info.GOALSIDE;trace(out+2);
}
static void boss_stub(object *o){(void)o;action(50);}
static void super_stub(object *o,fix d,int v){(void)o;action(51);action(d);action(v);}
#define do_boss_stuff boss_stub
#define do_super_boss_stuff super_stub
void dispatch(int flag,int goal,int current,int dist,int cloak,int actual,int visibility,int *out) {
 object *obj;ai_static *aip;ai_local *ailp;robot_info *robptr;
 int player_visibility=-1,visibility_and_vec_computed=0;fix dist_to_player=dist;vms_vector vis_vec_pos,vec_to_player;
 init(3);obj=Objects;aip=&obj->ctype.ai_info;ailp=Ai_local_info;robptr=&Robot_info[obj->id];
 robptr->boss_flag=flag;aip->GOAL_STATE=goal;aip->CURRENT_STATE=current;Players[0].flags=cloak?PLAYER_FLAGS_CLOAKED:0;real_distance=actual;vis=visibility;
 DISPATCH
 out[0]=aip->GOAL_STATE;out[1]=aip->CURRENT_STATE;out[2]=dist_to_player;out[3]=traps;trace(out+4);
}
#undef do_boss_stuff
#undef do_super_boss_stuff
void timing(const int *in,int *out) {
 object *o;init(3);o=Objects;
 GameTime=in[0];o->ctype.ai_info.CLOAKED=in[1];Boss_cloak_start_time=in[2];Boss_cloak_end_time=in[3];Last_teleport_time=in[4];Last_gate_time=in[5];
 Boss_teleport_interval=in[6];Boss_cloak_duration=in[7];Boss_hit_this_frame=in[8];Boss_dying=in[9];Boss_dying_sound_playing=in[10];
 Boss_dying_start_time=in[11];FrameTime=in[12];draw_values[0]=in[13];draw_values[1]=in[14];Game_mode=in[15];allow=in[16];master=in[17];
 Gate_interval=in[18];gate_ok=in[19];Ai_local_info[0].next_fire=77;
 if(in[20])do_super_boss_stuff(o,in[21],in[22]);else do_boss_stuff(o);
 out[0]=o->ctype.ai_info.CLOAKED;out[1]=Boss_cloak_start_time;out[2]=Boss_cloak_end_time;out[3]=Last_teleport_time;out[4]=Last_gate_time;
 out[5]=Boss_hit_this_frame;out[6]=Boss_dying_sound_playing;out[7]=o->segnum;out[8]=Ai_local_info[0].next_fire;out[9]=draws;
 out[10]=o->mtype.phys_info.rotvel.x;out[11]=o->mtype.phys_info.rotvel.y;out[12]=o->mtype.phys_info.rotvel.z;
 trace(out+13);
}
void lists(int n,const int *edges,const int *fits,int check_size,int present,int *out) {
 short result[106];int i,j,num;init(n);if(!present)Objects[0].type=0;
 for(i=0;i<n;i++){fit_index[i]=fits[i];for(j=0;j<6;j++)Segments[i].children[j]=(short)edges[i*6+j];}
 for(i=0;i<106;i++)result[i]=-77;
 init_boss_segments(result,&num,check_size);
 CHECK(num<=106);out[0]=num;out[1]=Objects[0].segnum;out[2]=Objects[0].pos.x;out[3]=Objects[0].pos.y;
 out[4]=Objects[0].size;out[5]=fit_calls;out[6]=fit_size;out[7]=traps;
 for(i=0;i<106;i++)out[8+i]=result[i];
}
void fit_and_jump(int k,int *out) {
 init(2);fit_index[1]=k;out[0]=boss_fits_in_seg(Objects,1);out[1]=Objects[0].pos.y;out[2]=fit_calls;
 teleport_boss(Objects);out[3]=Objects[0].pos.x;out[4]=Objects[0].pos.y;out[5]=Objects[0].size;
 out[6]=object_intersects_wall(Objects);out[7]=Ai_local_info[0].next_fire;out[8]=Last_teleport_time;
}
void death_start(int flag,int sound,int *out) {
 init(2);Robot_info[17].boss_flag=flag;Boss_dying_sound_playing=sound;
 start_boss_death_sequence(Objects);
 out[0]=Boss_dying;out[1]=Boss_dying_start_time;out[2]=Boss_dying_sound_playing;
}
void select_seg(int count,int raw,int *out) {
 int j;init(100);Num_boss_teleport_segs=count;for(j=0;j<count;++j)Boss_teleport_segs[j]=(short)j;
 draw_values[0]=raw;teleport_boss(Objects);out[0]=Objects[0].segnum;out[1]=draws;
}
"""
    glue=glue.replace("BRAIN",block(ai,"switch (obj->id)")).replace("DISPATCH",block(ai,"switch (Robot_info[obj->id].boss_flag)"))
    # Replace call to do_super_boss_stuff's random-index gate with a stub; creation itself is next research package.
    path=d/"probe.c";path.write_text("\n".join(macros)+"\n"+head+"\n"+gl+"\n"+"\n".join(fragments)+"\n"+glue)
    lib=d/"probe.so"
    subprocess.run([cc,"-std=c89","-pedantic-errors","-g","-O0","-shared","-fPIC","-fsanitize=undefined,bounds","-fno-sanitize-recover=all",str(path),"-o",str(lib)],check=True)
    dll=C.CDLL(str(lib))
    for f in ("brain","dispatch","timing","lists","fit_and_jump","select_seg","death_start"):getattr(dll,f).restype=None
    return dll

def array(x):return (C.c_int*len(x))(*x)
def call(f,args,n):
    out=(C.c_int*n)();f(*args,out);return list(out)
def brain(lib):
    n=0
    for id,same,mode,door,vis,game,auth,diff in product((7,8),range(2),(0,2,3,7),(-1,0,5),range(3),(0,2),range(2),range(5)):
        acts=[];side=5;m=mode
        allowed=lambda: not game&38 or auth
        if id==7:
            if same:
                acts=[97]
                if allowed():acts += [43,44,45,48]
            elif mode!=0:
                acts=[46]
                if door>=0:m=7;side=door;acts+=[48]
                elif mode!=2:
                    acts += [50]
                    if allowed():m=2;acts += [47,8+diff,45,48]
                else:acts+=[48]
            else:
                acts=[43]
                if vis:
                    acts+=[50]
                    if allowed():m=2;acts += [47,8+diff,45,48]
                else:acts+=[48]
        else:acts=[48]
        assert call(lib.brain,(id,same,mode,door,vis,game,auth,diff),32)[:3+len(acts)]==[m,side,len(acts)]+acts
        n+=1
    print(f"{n} Brain special-dispatch cases")

def dispatch(lib):
    n=0
    for flag,goal,current,d,cl,actual,v in product(range(4),(0,4,5),(0,4,5),(0,1,3,4,600*Q-1,600*Q,600*Q+1),range(2),(599*Q,600*Q,600*Q+4),range(3)):
        g=5 if flag in (1,2) and goal==4 else goal
        c=5 if flag in (1,2) and current==4 else current
        acts=[] if flag in (0,3) else ([50] if flag==1 else [43,51,(actual if cl else d)//4,0 if cl else v])
        exp=[g,c,d//4*4 if flag==1 else d,int(flag==3),len(acts),*acts]
        assert call(lib.dispatch,(flag,goal,current,d,cl,actual,v),20)[:len(exp)]==exp
        n+=1
    print(f"{n} resource boss dispatch / flinch / cloak-distance cases")

def graph(n,links):
    g=[[] for _ in range(n)]
    for a,b in links:g[a].append(b);g[b].append(a)
    for row in g:row.extend([-1]*(6-len(row)))
    return g
def list_oracle(g,fits,check,present):
    if not present:return [],0
    out=[0];seen=set();q=deque([0]);fc=0
    while q:
        s=q.popleft()
        for v in g[s]:
            if v<0 or v in seen:continue
            seen.add(v);q.append(v)
            if check:fc+=fits[v]+1 if fits[v]>=0 else 9
            if not check or fits[v]>=0:
                out.append(v)
                if len(out)>=100:q.clear()
        # At capacity the actual loop sets tail=head repeatedly; all-fit witness safe to model here.
    return out,fc
def list_case(lib,g,fits,check,present):
    result,fc=list_oracle(g,fits,check,present)
    got=call(lib.lists,(len(g),array([v for row in g for v in row]),array(fits),check,present),114)
    assert got[:8]==[len(result),0,17,-3,80*Q,fc,60*Q if fc else 0,0],(got[:8],result,fc)
    assert got[8:8+len(result)]==result
    assert all(v==-77 for v in got[8+len(result):])
    return result
def lists(lib):
    rng=random.Random(276);n=0
    for _ in range(1500):
        size=rng.randrange(1,65);links={(i,i+1) for i in range(size-1) if rng.random()<.9}
        deg=[0]*size
        for a,b in links:deg[a]+=1;deg[b]+=1
        for j in range(size):
            if size>1:
                a,b=sorted(rng.sample(range(size),2))
                if (a,b) not in links and deg[a]<6 and deg[b]<6:
                    links.add((a,b));deg[a]+=1;deg[b]+=1
        g=graph(size,sorted(links))
        for row in g:rng.shuffle(row)
        fits=[rng.choice((-1,0,1,8)) for i in range(size)]
        for check in (0,1):
            list_case(lib,g,fits,check,1);n+=1
    assert list_case(lib,graph(3,[(0,1),(1,2)]),[0,-1,1],1,1)==[0,0,2]
    assert list_case(lib,graph(2,[(0,1)]),[0,0],0,0)==[]
    wide=graph(100,[(i,i+1) for i in range(97)]+[(97,98),(97,99)])
    r=list_case(lib,wide,[0]*100,0,1)
    assert len(r)==101 and r.count(0)==2 and r[100]==99
    withfit=list_case(lib,wide,[0]*100,1,1)
    assert withfit==r
    for k in range(-1,9):
        got=call(lib.fit_and_jump,(k,),9)
        assert got==[int(k>=0),k if k>=0 else 8,k+1 if k>=0 else 9,1000,0,80*Q,int(k!=0),0,20*Q],got
    nsel=0
    for count in (1,2,3,21,99,100):
        for r in range(R):
            assert call(lib.select_seg,(count,r),2)==[r*count//R,1]
            nsel+=1
    print(f"{n} bounded list graphs + 4 explicit witnesses; capacity 100 -> {len(withfit)} entries (guarded extra physical storage)")
    print(f"10 fit/jump cases; {nsel} supplied-draw teleport index cases")
    print("origin twice; far side of unfit intermediate reached; midpoint fit does not imply center fit")

def trunc(x,y):return abs(x)//y*(-1 if x<0 else 1)
GATE=[0,1,8,9,10,11,12,15,16,18,19,20,22,0,8,11,19,20,8,20,8]
def model(a):
    t,cl,s,e,lt,lg,I,D,hit,dying,sound,ds,F,r0,r1,game,auth,master,G,ok,superboss,dist,vis=a
    lt=min(t,lt);lg=min(t,lg);seg=0;fire=77;draws=0;rot=[0,0,0];acts=[];rs=[r0,r1,0,0]
    def rng():
        nonlocal draws
        r=rs[draws];draws+=1;return r
    def owned(level):
        acts.append(level);return not game&38 or auth
    if dying:
        delta=t-ds;rot=[trunc(delta,i) for i in (9,5,7)]
        if t>ds+DEATH-SOUND:
            if not sound:sound=1;acts.append(30)
            elif rng()<16*F:acts.extend([32,(Q+rng())*8])
        elif rng()<8*F:acts.extend([31,(Q//2+rng())*8])
        if t>ds+DEATH:acts.extend([33,35,34])
    elif cl==1:
        if t-s>TH and e-t>TH and t-lt>I:
            if owned(98):
                rng();seg=1;lt=t;fire=0
        elif hit:hit=0;lt-=I//4
        if t>e:cl=0
    elif t-e>10*Q or hit:
        if owned(95):hit=0;s=t;e=t+D;cl=1
    if superboss and (not game&38 or master) and (dist<150*Q or vis or game&38):
        acts.append(40 if t-lg>G//2 else 41)
        if t-lg>G and owned(99):
            acts.extend([42,GATE[rng()*21//R]])
            if ok:lg=t
    return [cl,s,e,lt,lg,hit,sound,seg,fire,draws,*rot,len(acts),*acts]

def case(lib,a):
    exp=model(a);got=call(lib.timing,(array(a),),128)
    assert got[:len(exp)]==exp,(a,got[:len(exp)],exp)
def timing(lib):
    n=0;t=20*Q
    for cl,ds,de,dt,hit,auth,game,D in product((0,1,2),(TH-1,TH,TH+1),(TH-1,TH,TH+1,0,-1,-10*Q-1,-10*Q,-10*Q+1),(8*Q-1,8*Q,8*Q+1,-1),range(2),range(2),(0,2),(4*Q,7*Q)):
        # cl=0/2 uses elapsed from end with explicit normal interval via selected de.
        a=[t,cl,t-ds,t+de,t-dt,t+1,8*Q,D,hit,0,0,0,1092,123,456,game,auth,1,5*Q,1,0,0,0]
        case(lib,a);n+=1
    for elapsed,sound,F,r,game,auth,master,age,dist,vis,ok in product((0,DEATH-SOUND,DEATH-SOUND+1,DEATH,DEATH+1),range(2),(546,1092,2184),(0,8192,32767),(0,2),range(2),range(2),(5*Q//2,5*Q//2+1,5*Q,5*Q+1),(150*Q-1,150*Q),range(2),range(2)):
        a=[t,0,0,0,t,t-age,8*Q,7*Q,1,1,sound,t-elapsed,F,r,32767-r,game,auth,master,5*Q,ok,1,dist,vis]
        case(lib,a);n+=1
    # Pure alive super-boss gate, strict time/distance and master/ownership cases.
    for age,dist,vis,game,auth,master,ok in product((0,5*Q//2,5*Q//2+1,5*Q,5*Q+1),(150*Q-1,150*Q),range(2),(0,2),range(2),range(2),range(2)):
        a=[t,0,0,t,t,t-age,8*Q,7*Q,0,0,0,0,1092,32767,0,game,auth,master,5*Q,ok,1,dist,vis]
        case(lib,a);n+=1
    for flag,sound in product(range(3),range(2)):
        assert call(lib.death_start,(flag,sound),3)==[int(flag!=0),t if flag else 0,sound]
    print(f"{n} cloak/teleport/death/gate dispatch comparisons with strict raw time edges; 6 death-start cases")
    for F,late in product((2184,1092,546),range(2)):
        for r in range(R):
            a=[t,0,0,t,t,t,8*Q,7*Q,0,1,1,t-(DEATH-SOUND+late),F,r,R-1-r,0,1,1,5*Q,1,0,0,0]
            case(lib,a)
    print(f"{6*R} exhaustive early/late explosion draw cases at three tick sizes")
    for F in (2184,1092,546):
        print(f"F={F}: early {min(R,8*F)}/{R}, late {min(R,16*F)}/{R}; rates {min(R,8*F)*Q/(R*F):.6f}, {min(R,16*F)*Q/(R*F):.6f} per second")

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--source",type=Path,required=True);p.add_argument("--cc",default="gcc")
    a=p.parse_args();src=source(a.source)
    with tempfile.TemporaryDirectory() as temp:
        lib=compile_probe(src,Path(temp),a.cc);brain(lib);dispatch(lib);lists(lib);timing(lib)
    print("PASS")
if __name__=="__main__":main()
