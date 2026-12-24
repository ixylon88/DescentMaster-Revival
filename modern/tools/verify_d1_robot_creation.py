#!/usr/bin/env python3
"""Pinned historical robot creation and center scheduler probes (no game or save changes)."""
import argparse
import ctypes as C
from itertools import product
from pathlib import Path
import random
import re
import subprocess
import tempfile
from verify_d1_robot_modes import REV, block, strip

Q, R = 65536, 32768
BLOBS = {
    'FIX/FIX.H': '3cca4c8960b76939d38432c3f37b9b36dadb03eb',
    'FIX/FIX.INC': '3a3517d114e8f76c163c2bf08857df04e57abf3d',
    'VECMAT/VECMAT.ASM': '7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4',
    'INCLUDES/TYPES.H': '199eee1cbe8e84537dfed07fa6077fe330fb2611',
    'MAIN/AI.C': '85a092e4844ff0f3ff17405438052a91883ce876',
    'MAIN/AI.H': '30a83719971fb9d778b126e0336b6e14640c4825',
    'MAIN/AISTRUCT.H': 'e21563cfd7e3e5839e3c2672674fed3ff620916b',
    'MAIN/COLLIDE.C': 'a1f69c859ffda308c8f0b5a688f857d7c70c600c',
    'MAIN/FUELCEN.C': '8af10e2644805f1dd41a73df71b24198d386c0bd',
    'MAIN/FUELCEN.H': '16a7bb4c771d740c2b8c4f6ee27f3d93444d7c2e',
    'MAIN/GAME.C': 'a8b96b8c0dab275761f8e181b8dd225f85a4e19d',
    'MAIN/GAME.H': '1007a8648b8c7b3a0b1c7a73af07629632cf2602',
    'MAIN/GAMESAVE.C': '60653fc8a80c4f41a5e799bbba13be31b3180f64',
    'MAIN/GAMESEG.C': '8d58e7ec4decb4ea60e936fcca00799379361b96',
    'MAIN/GAMESEQ.C': '5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f',
    'MAIN/MORPH.C': '6c4d7b123bd0a4749e3c0486300e01de2240564c',
    'MAIN/MORPH.H': '0ba61af1dc06e659b2b4bf78ee91f338641a475d',
    'MAIN/MULTIBOT.C': 'bb9ff32f666d6fa76dc0291c140409427b46903d',
    'MAIN/OBJECT.C': 'abecf7abceb472073d56a69375a301185520a731',
    'MAIN/OBJECT.H': '8eba158be8a009a3813251c8ef04caabeb542788',
    'MAIN/PLAYER.H': 'a5c8dd4d9a9d9036637b49c754f66189bec873dd',
    'MAIN/POLYOBJ.H': '7bd62b7bb5126dea7f483be3a94c0147fcf10114',
    'MAIN/SEGMENT.H': '9633bb7e7126795d6759d87bd241d204ccf155a5',
    'MAIN/STATE.C': '49acde87f394f336ab9167b3970d701ad7494204',
    'MAIN/VCLIP.H': 'df1a468729f6179f07e87dc8578d070899e183e0',
}


def load(root):
    def git(*args):
        return subprocess.check_output(['git', '-C', str(root), *args], text=True).strip()
    assert git('rev-parse', 'HEAD') == REV
    for p, sha in BLOBS.items():
        assert git('rev-parse', 'HEAD:'+p) == git('hash-object', p) == sha, p
    src = {p: strip((root/p).read_text(encoding='latin1')) for p in BLOBS}
    assert 'typedef signed char byte;' in src['INCLUDES/TYPES.H']
    assert re.search(r'byte\s+matcen_creator;', src['MAIN/OBJECT.H'])
    assert re.search(r'\bshort\s+num_robots_level;', src['MAIN/PLAYER.H'])
    save = src['MAIN/STATE.C']
    assert save.index('md = find_morph_data(&Objects[i]);') < save.index('fwrite( Objects, sizeof(object)*i, 1, fp );')
    assert 'fwrite( Station, sizeof(FuelCenter)*Num_fuelcenters, 1, fp );' in save
    assert 'fread( Station, sizeof(FuelCenter)*Num_fuelcenters, 1, fp );' in save
    assert 'morph_objects' not in save
    game = src['MAIN/GAME.C']
    assert game.index('object_move_all();') < game.index('fuelcen_update_all();') < game.index('do_ai_frame_all();')
    assert re.search(r'case CT_MORPH:\s*do_morph_frame\(obj\);\s*case CT_AI:', src['MAIN/OBJECT.C'])
    assert re.search(r'if \(obj->control_type == CT_MORPH\)\s*return;', src['MAIN/AI.C'])
    print(len(BLOBS), 'pinned source blobs and working file hashes')
    return src

# Small host types preserve logic-relevant signedness and promoted arithmetic,
# not historical ABI, layouts or geometry. All source functions are extracted
# to temporary storage from the independently supplied tree.
HEAD = r'''
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#define NDEBUG
#define NETWORK
#define F1_0 65536
#define i2f(x) ((x)*F1_0)
#define Assert(x) ((void)0)
#define CHECK(x) do { if (!(x)) abort(); } while(0)
#define Int3() (++traps)
#define mprintf(x) ((void)0)
#define max(a,b) ((a)>(b)?(a):(b))
typedef int fix;
typedef signed char byte;
typedef unsigned char ubyte;
typedef unsigned int uint;
typedef struct {fix x,y,z;} vms_vector;
typedef struct {vms_vector uvec;} vms_matrix;
typedef struct {fix mass,drag;int flags;vms_vector rotvel,velocity;} physics_info;
typedef struct {ubyte type,id,control_type,movement_type,render_type,flags; short next; int segnum,signature; byte matcen_creator; vms_vector pos; vms_matrix orient; fix size,shields,lifeleft; struct {physics_info phys_info;} mtype; struct {struct {int model_num,subobj_flags;} pobj_info;} rtype; struct {struct {fix intensity;} light_info;} ctype;} object;
typedef struct {int objects,matcen_num,special,verts[8]; vms_vector center;} segment;
typedef struct {int model_num;fix strength,mass,drag;} robot_info;
typedef struct {fix rad;int n_models,submodel_parents[MAX_SUBMODELS];} polymodel;
typedef struct {int Type,segnum;byte Flag,Enabled,Lives;fix Capacity,MaxCapacity,Timer,Disable_time;vms_vector Center;} FuelCenter;
typedef struct {int robot_flags;fix hit_points,interval;short segnum,fuelcen_num;} matcen_info;
typedef struct {object *obj;int Morph_sig,morph_save_control_type,morph_save_movement_type,n_submodels_active,submodel_active[MAX_SUBMODELS],n_morphing_points[MAX_SUBMODELS];physics_info morph_save_phys_info;fix morph_times[MAX_VECS];} morph_data;
object Objects[MAX_OBJECTS],effect_obj, *ConsoleObject=&Objects[0];
segment Segments[3]; vms_vector Vertices[8]; vms_matrix vmd_identity_matrix;
robot_info Robot_info[32]; polymodel Polygon_models[32];
FuelCenter Station[MAX_NUM_FUELCENS]; matcen_info RobotCenters[MAX_ROBOT_CENTERS];
morph_data morph_objects[MAX_MORPH_OBJECTS];
struct {short num_robots_level,num_kills_level,num_robots_total;} Players[1];
struct {int mode;} Ai_local_info[MAX_OBJECTS];
struct {fix play_time;int sound_num;} Vclip[32];
int Highest_object_index,Highest_segment_index=2,Num_robot_centers,Num_fuelcenters;
int Num_boss_gate_segs=3,Boss_gate_segs[3]={0,1,2},Net_create_objnums[1],Difficulty_level,Player_num,Game_mode,Gamesave_num_org_robots=10;
int Num_extry_robots=15;
fix GameTime=20*F1_0,FrameTime,Gate_interval,Last_gate_time,EnergyToCreateOneRobot=F1_0;
int master,alloc_ok,fx_ok,dist_input,draws,rs[8],traps,allocs,effects,sounds,hits,path_depth,behavior,net,orient_calls,new_id,new_seg,new_index;
int duration[MAX_SUBMODELS],point_updates[MAX_SUBMODELS];
static int probe_rand(void){CHECK(draws<8);return rs[draws++];}
#define rand probe_rand
static fix fixmul(fix a,fix b){ long p=(long)a*b;return (fix)(p>=0?p/F1_0:-((-p+F1_0-1)/F1_0)); }
static void vm_vec_sub(vms_vector *a,vms_vector *b,vms_vector *c){a->x=b->x-c->x;a->y=b->y-c->y;a->z=b->z-c->z;}
static void vm_vec_add2(vms_vector *a,vms_vector *b){a->x+=b->x;a->y+=b->y;a->z+=b->z;}
static void vm_vec_scale(vms_vector *a,fix f){a->x=fixmul(a->x,f);a->y=fixmul(a->y,f);a->z=fixmul(a->z,f);}
static void vm_vec_scale_add2(vms_vector *a,vms_vector *b,fix f){vms_vector t=*b;vm_vec_scale(&t,f);vm_vec_add2(a,&t);}
static fix vm_vec_dist_quick(vms_vector *a,vms_vector *b){(void)a;(void)b;return dist_input;}
static void compute_segment_center(vms_vector *p,segment *s){*p=s->center;}
static int obj_create(ubyte t,ubyte id,int seg,vms_vector *p,vms_matrix *o,fix size,ubyte ct,ubyte mt,ubyte rt){object *x;allocs++;new_id=id;new_seg=seg;if(!alloc_ok)return -1;new_index=++Highest_object_index;CHECK(new_index<MAX_OBJECTS);x=&Objects[new_index];memset(x,0,sizeof(*x));x->type=t;x->id=id;x->segnum=seg;x->pos=*p;x->size=size;x->control_type=ct;x->movement_type=mt;x->render_type=rt;x->signature=new_index+20;if(o)x->orient=*o;return new_index;}
static object *object_create_explosion(int seg,vms_vector *p,fix size,int clip){(void)seg;(void)p;CHECK(size==10*F1_0 && clip==VCLIP_MORPHING_ROBOT);effects++;return fx_ok?&effect_obj:NULL;}
static void digi_link_sound_to_pos(int s,int seg,int side,vms_vector *p,int loop,fix vol){(void)s;(void)seg;(void)side;(void)p;(void)loop;(void)vol;sounds++;}
static void extract_orient_from_segment(vms_matrix *o,segment *s){(void)o;(void)s;}
static void vm_vector_2_matrix(vms_matrix *o,vms_vector *d,vms_vector *u,void *r){(void)o;(void)d;(void)u;(void)r;orient_calls++;}
static void collide_player_and_materialization_center(object *o){(void)o;hits=4;}
static void collide_robot_and_materialization_center(object *o){(void)o;hits=2;}
static void init_ai_object(int o,int b,int hide){(void)o;CHECK(hide==-1);behavior=b;}
static void create_n_segment_path(object *o,int n,int avoid){(void)o;CHECK(avoid==-1);path_depth=n;}
static void multi_send_create_robot(int s,int o,int t){(void)s;(void)o;(void)t;net++;}
static int network_i_am_master(void){return master;}
static void find_min_max(polymodel *p,int s,vms_vector *a,vms_vector *b){(void)p;(void)s;memset(a,0,sizeof(*a));*b=*a;}
static void init_points(polymodel *p,vms_vector *b,int i,morph_data *m){(void)p;(void)b;m->n_morphing_points[i]=duration[i];}
static void update_points(polymodel *p,int i,morph_data *m){(void)p;point_updates[i]++;if(m->n_morphing_points[i]>0)m->n_morphing_points[i]--;}
static void morph_start(object *o);
'''

WRAPPERS = r'''
static void reset(void){int i,j;CHECK(CHAR_BIT==8 && sizeof(int)==4 && sizeof(long)>=8 && (byte)128==-128);memset(Objects,0,sizeof(Objects));memset(Station,0,sizeof(Station));memset(RobotCenters,0,sizeof(RobotCenters));memset(Players,0,sizeof(Players));memset(Ai_local_info,0,sizeof(Ai_local_info));memset(morph_objects,0,sizeof(morph_objects));memset(Polygon_models,0,sizeof(Polygon_models));memset(point_updates,0,sizeof(point_updates));memset(duration,0,sizeof(duration));for(i=0;i<MAX_OBJECTS;i++)Objects[i].type=OBJ_NONE;Objects[0].type=OBJ_PLAYER;Highest_object_index=0;for(i=0;i<3;i++){Segments[i].objects=-1;Segments[i].matcen_num=0;Segments[i].special=SEGMENT_IS_ROBOTMAKER;Segments[i].center.x=i*20*F1_0;for(j=0;j<8;j++)Segments[i].verts[j]=j;}for(i=0;i<8;i++){Vertices[i].x=(i+1)*F1_0+(i%2?17:-19);Vertices[i].y=2*F1_0;} for(i=0;i<32;i++){Robot_info[i].model_num=i;Robot_info[i].mass=2*F1_0;Robot_info[i].strength=3*F1_0;Robot_info[i].drag=111;Polygon_models[i].rad=F1_0;Polygon_models[i].n_models=1;Polygon_models[i].submodel_parents[0]=-1;} draws=traps=allocs=effects=sounds=hits=path_depth=behavior=net=orient_calls=0;new_id=new_seg=new_index=-1;Net_create_objnums[0]=-1;alloc_ok=fx_ok=master=1;Num_robot_centers=1;Num_fuelcenters=MAX_NUM_FUELCENS;Game_mode=0;GameTime=20*F1_0;Last_gate_time=7*F1_0;Vclip[VCLIP_MORPHING_ROBOT].sound_num=1;Vclip[VCLIP_MORPHING_ROBOT].play_time=2*F1_0;}
static void make_old(int i,int type,int creator){Objects[i].type=type;Objects[i].matcen_creator=(byte)creator;Objects[i].size=F1_0;Objects[i].next=-1;Objects[i].flags=OF_SHOULD_BE_DEAD;Highest_object_index=i;}
static void observe(int *o){object *x=new_index<0?NULL:&Objects[new_index];o[0]=draws;o[1]=allocs;o[2]=effects;o[3]=sounds;o[4]=hits;o[5]=path_depth;o[6]=behavior;o[7]=net;o[8]=orient_calls;o[9]=Players[0].num_robots_level;o[10]=Players[0].num_robots_total;o[11]=new_id;o[12]=new_seg;o[13]=x?x->matcen_creator:0;o[14]=x?x->control_type:0;o[15]=x?x->render_type:0;o[16]=x?x->pos.x:0;o[17]=x?x->pos.y:0;o[18]=x?Ai_local_info[new_index].mode:0;o[19]=traps;}
void gate(const int *a,int *o){int i,ok;reset();Difficulty_level=a[0];for(i=1;i<=a[1];i++)make_old(i,OBJ_ROBOT,255);Gate_interval=a[2];Game_mode=a[3];alloc_ok=a[4];fx_ok=a[5];dist_input=a[7];for(i=0;i<3;i++)rs[i]=a[10+i];if(a[6]!=OBJ_NONE){make_old(Highest_object_index+1,a[6],0);for(i=0;i<3;i++)Segments[i].objects=Highest_object_index;}ok=gate_in_robot(a[8],a[9]);observe(o);o[20]=ok;o[21]=Last_gate_time;o[22]=Net_create_objnums[0]!=-1;}
void center(const int *a,int *o){int i,idx=a[0];FuelCenter *c;reset();c=Station+idx;c->Type=SEGMENT_IS_ROBOTMAKER;c->segnum=0;c->Enabled=a[1];c->Disable_time=a[2];c->Capacity=a[3];c->Flag=a[4];c->Timer=a[5];FrameTime=a[6];Difficulty_level=a[7];Game_mode=a[8];master=a[9];RobotCenters[0].robot_flags=a[10];dist_input=a[11];rs[0]=a[12];rs[1]=a[13];for(i=1;i<=a[14];i++)make_old(i,OBJ_ROBOT,0x80|idx);Players[0].num_robots_level=a[15];Players[0].num_kills_level=0;if(a[16]!=OBJ_NONE){make_old(Highest_object_index+1,a[16],0);Segments[0].objects=Highest_object_index;}alloc_ok=a[17];fx_ok=a[18];Vclip[VCLIP_MORPHING_ROBOT].sound_num=a[19];Vclip[VCLIP_MORPHING_ROBOT].play_time=a[20];Segments[0].matcen_num=a[21];robotmaker_proc(c);observe(o);o[20]=c->Enabled;o[21]=c->Disable_time;o[22]=c->Capacity;o[23]=c->Flag;o[24]=c->Timer;}
void activation(const int *a,int *o){int i;FuelCenter *c;reset();Num_fuelcenters=5;Num_robot_centers=2;Station[1].Type=Station[4].Type=SEGMENT_IS_ROBOTMAKER;Station[0].Type=Station[2].Type=Station[3].Type=1;RobotCenters[0].fuelcen_num=4;RobotCenters[1].fuelcen_num=1;for(i=0;i<5;i++){Station[i].Enabled=1;Station[i].Disable_time=123;Station[i].Lives=7;}if(a[0]==0){init_all_matcens();}else if(a[0]==1){disable_matcens();}else{c=&Station[4];c->Enabled=a[1];c->Lives=a[2];c->Flag=a[3];c->Timer=7;c->Capacity=17;Difficulty_level=a[4];alloc_ok=a[5];trigger_matcen(0);o[15]=c->Flag;o[16]=c->Timer;o[17]=c->Capacity;o[18]=allocs;o[19]=new_index<0?0:Objects[new_index].lifeleft;o[20]=new_index<0?0:Objects[new_index].ctype.light_info.intensity;}for(i=0;i<5;i++){o[i]=Station[i].Enabled;o[5+i]=Station[i].Disable_time;o[10+i]=Station[i].Lives;}}
void sequence(int kind,int *o){FuelCenter *c;reset();c=Station;c->Type=SEGMENT_IS_ROBOTMAKER;c->segnum=0;RobotCenters[0].robot_flags=1;RobotCenters[0].fuelcen_num=0;c->Enabled=1;c->Lives=2;c->Disable_time=1092;c->Capacity=3*F1_0;c->Flag=1;c->Timer=F1_0;FrameTime=1092;alloc_ok=1;if(kind==0){robotmaker_proc(c);o[0]=c->Enabled;o[1]=c->Flag;o[2]=c->Capacity;o[3]=allocs;robotmaker_proc(c);o[4]=allocs;}else if(kind==1){c->Timer=0;robotmaker_proc(c);o[0]=c->Enabled;o[1]=c->Flag;o[2]=c->Timer;trigger_matcen(0);o[3]=c->Flag;o[4]=c->Timer;robotmaker_proc(c);o[5]=allocs;o[6]=effects;o[7]=Players[0].num_robots_level;}else if(kind==2){c->Disable_time=20*F1_0;c->Capacity=5*F1_0;alloc_ok=0;Players[0].num_robots_level=24;robotmaker_proc(c);o[0]=Players[0].num_robots_level;o[1]=c->Capacity;o[2]=allocs;c->Flag=1;c->Timer=F1_0;alloc_ok=1;robotmaker_proc(c);o[3]=Players[0].num_robots_level;o[4]=allocs;o[5]=c->Timer;}else{c->Disable_time=20*F1_0;c->Flag=0;c->Timer=6*F1_0;c->Capacity=3*F1_0;robotmaker_proc(c);o[0]=c->Flag;o[1]=effects;make_old(Highest_object_index+1,OBJ_PLAYER,0);Segments[0].objects=Highest_object_index;c->Timer=F1_0;robotmaker_proc(c);o[2]=hits;o[3]=allocs;o[4]=Players[0].num_robots_level;}}
void morph_test(const int *a,int *o){int i,step;object *x;polymodel *p;reset();for(i=1;i<=6;i++){make_old(i,OBJ_ROBOT,0);Objects[i].signature=i;Objects[i].control_type=CT_AI;Objects[i].movement_type=MT_PHYSICS;Objects[i].render_type=RT_POLYOBJ;Objects[i].mtype.phys_info.rotvel.x=99;Objects[i].mtype.phys_info.velocity.x=123;}for(i=0;i<a[0];i++){morph_objects[i].obj=&Objects[i+1];morph_objects[i].Morph_sig=i+1;}if(a[1]==1)morph_objects[0].obj->type=OBJ_NONE;else if(a[1]==2)morph_objects[0].Morph_sig=-1;x=&Objects[6];p=&Polygon_models[0];p->n_models=3;p->submodel_parents[0]=-1;p->submodel_parents[1]=a[2]?2:0;p->submodel_parents[2]=a[2]?0:1;for(i=0;i<3;i++)duration[i]=a[3+i];morph_start(x);o[0]=x->control_type;o[1]=x->render_type;o[2]=x->mtype.phys_info.rotvel.x;for(step=0;step<a[6] && x->control_type==CT_MORPH;step++){x->mtype.phys_info.velocity.x=456;do_morph_frame(x);}o[3]=step;o[4]=x->control_type;o[5]=x->render_type;o[6]=x->mtype.phys_info.rotvel.x;o[7]=x->mtype.phys_info.velocity.x;for(i=0;i<3;i++)o[8+i]=point_updates[i];}
'''


def compile_probe(src, dest, cc):
    macros = []
    for path, names in (
        ('MAIN/OBJECT.H', 'MAX_OBJECTS OBJ_NONE OBJ_PLAYER OBJ_ROBOT OBJ_CNTRLCEN OBJ_LIGHT CT_AI CT_MORPH CT_LIGHT MT_NONE MT_PHYSICS RT_NONE RT_POLYOBJ RT_MORPH PF_LEVELLING OF_SHOULD_BE_DEAD'),
        ('MAIN/AI.H', 'BOSS_GATE_MATCEN_NUM'), ('MAIN/AISTRUCT.H', 'AIB_NORMAL AIB_RUN_FROM AIM_RUN_FROM_OBJECT'),
        ('MAIN/FUELCEN.H', 'MAX_NUM_FUELCENS MAX_ROBOT_CENTERS SEGMENT_IS_ROBOTMAKER'),
        ('MAIN/FUELCEN.C', 'MATCEN_LIFE ROBOT_GEN_TIME'), ('MAIN/GAME.H', 'GM_MULTI GM_MULTI_ROBOTS'),
        ('MAIN/SEGMENT.H', 'MAX_VERTICES_PER_SEGMENT'), ('MAIN/VCLIP.H', 'VCLIP_MORPHING_ROBOT'),
        ('MAIN/MORPH.H', 'MAX_MORPH_OBJECTS MAX_VECS'), ('MAIN/POLYOBJ.H', 'MAX_SUBMODELS'),
    ):
        for name in names.split():
            # Function-style i2f/F1_0 are declared later but expand at use.
            macros.append(re.search(r'^\s*#define\s+'+name+r'\s+[^\n]*', src[path], re.M)[0].strip())
    fragments = []
    for path, markers in (
        ('MAIN/MORPH.C', ('morph_data *find_morph_data(', 'do_morph_frame(object *obj)', 'void morph_start(')),
        ('MAIN/GAMESEG.C', ('void pick_random_point_in_seg(',)),
        ('MAIN/AI.C', ('int check_object_object_intersection(', 'int create_gated_robot(', 'int gate_in_robot(')),
        ('MAIN/FUELCEN.C', ('void trigger_matcen(', 'object * create_morph_robot(', 'void robotmaker_proc(', 'void disable_matcens(', 'void init_all_matcens(')),
    ):
        for m in markers:
            part = block(src[path], m)
            if m.startswith('do_morph_frame'):
                part = 'void ' + part  # original implicit int result unused
            fragments.append(part)
    code = '\n'.join(macros) + '\n' + HEAD + '\nvms_vector morph_rotvel={0x4000,0x2000,0x1000};\n' + '\n'.join(fragments) + WRAPPERS
    cfile = dest/'probe.c'; so = dest/'probe.so'; cfile.write_text(code)
    subprocess.run([cc, '-std=c89', '-pedantic-errors', '-Wall', '-Wextra', '-Wno-unused-variable', '-fPIC', '-shared', '-fsanitize=undefined,bounds', '-fno-sanitize-recover=all', str(cfile), '-o', str(so)], check=True)
    return C.CDLL(str(so))


def invoke(lib, name, values, n):
    output = (C.c_int*n)()
    getattr(lib, name)((C.c_int*len(values))(*values), output)
    return list(output)


def gate_model(a):
    d,count,I,game,alloc,fx,occ,dist,typ,seg,r0,r1,r2 = a
    draws = int(seg<0)
    if seg<0: seg = r0*3//R
    result = [0]*23
    result[11:13] = [-1,-1]
    result[21] = 20*Q-3*I//4
    if count<=2*d+3:
        rs=[r0,r1,r2][draws:]
        v,scale=rs[0]*8//R,rs[1]
        draws+=2
        if occ not in (2,4,9) or dist>=2*Q:
            result[1]=1;result[11:13]=[typ,seg]
            if alloc:
                result[2:4]=[1,1]
                result[6]=131 if typ==10 else 129
                result[9:11]=[1,1]
                result[13:18]=[-1,11,6,seg*20*Q+(((v+1)*Q+(17 if v%2 else -19)-seg*20*Q)*scale)//Q,2*scale]
                result[20:23]=[1,20*Q,1]
    result[0]=draws
    return result


def center_model(a):
    idx,en,disable,cap,flag,timer,F,d,game,master,mask,dist,r0,r1,count,level,occ,alloc,fx,sound,play,mnum=a
    o=[0]*25;o[9]=level;o[11:13]=[-1,-1]
    if en:
        if disable>0:
            disable-=F
            if disable<=0: en=0
        if not (game&38 and (not game&8 or not master)) and cap>0 and mnum!=-1 and mask and level<25:
            timer+=F
            if flag==0:
                if game&38: top=5*Q
                else:
                    o[0]=1;top=dist//64+2*r0+2*Q
                    if top>5*Q: top=5*Q+r1;o[0]+=1
                if timer>top:
                    # Signed char promotes to negative; XOR does not recover station.
                    if occ in (2,4):o[4]=occ;timer=top//2
                    else:o[2]=1;o[3]=int(sound>-1);flag=1;timer=0
            elif flag==1:
                if timer>play//2:
                    cap-=Q;flag=0;timer=0
                    ids=[i for i in range(32) if mask&(1<<i)]
                    if len(ids)>1:o[0]=1
                    typ=ids[r0*len(ids)//R]
                    o[1]=1;o[11:13]=[typ,0];o[9]+=1;o[10]+=1
                    if alloc:
                        o[5]=6;o[6]=131 if typ==10 else 129;o[7]=int(bool(game&38));o[8]=1;o[13]=idx-128;o[14:16]=[11,6];o[18]=4 if typ==10 else 0
                    else:o[19]=1
            else:flag=timer=0
    o[20:25]=[en,disable,cap,flag,timer]
    return o


def compare(lib, name, a, expected):
    got=invoke(lib,name,a,len(expected))
    assert got==expected,(name,a,got,expected)


def verify(lib):
    rng=random.Random(277)
    n=0
    for d,offset,I,alloc,occ,dist,typ,seg,r in product(range(5),(-1,0,1),(3*Q+1,5*Q),(0,1),(2,4,9,13,255),(2*Q-1,2*Q,2*Q+1),(0,10),(-1,1),(0,R-1)):
        a=[d,2*d+3+offset,I,0,alloc,0,occ,dist,typ,seg,r,R-1-r,r]
        compare(lib,'gate',a,gate_model(a));n+=1
    print(n,'gate creation/cooldown and placement cases')
    n=0
    for d,idx,en,disable,cap,flag,timer,game,master,occ,alloc in product(range(5),(0,49),(0,1),(0,1091,1092,1093),(0,Q),(0,1,2),(Q-1092,Q-1091,5*Q),(0,4,12),(0,1),(2,4,9,255),(0,1)):
        a=[idx,en,disable,cap,flag,timer,1092,d,game,master,1025,128*Q,12345,R-1,d+5,10,occ,alloc,0,-1,2*Q,0]
        compare(lib,'center',a,center_model(a));n+=1
    # Randomized reserved-but-safe masks, timers, counts, flags and distances.
    for _ in range(5000):
        a=[rng.randrange(50),rng.choice((0,1,2)),rng.choice((-1,0,1,Q)),rng.choice((0,1,Q,3*Q)),rng.randrange(3),rng.randrange(7*Q),rng.choice((546,1092,2184)),rng.randrange(5),rng.choice((0,4,12)),rng.randrange(2),rng.choice((0,1,1024,1025,1<<29,0x3fffffff)),rng.randrange(500*Q),rng.randrange(R),rng.randrange(R),rng.randrange(12),rng.choice((0,24,25,26)),rng.choice((2,4,9,13,255)),rng.randrange(2),rng.randrange(2),rng.choice((-1,0)),rng.choice((2*Q,2*Q+1)),rng.choice((-1,0))]
        compare(lib,'center',a,center_model(a));n+=1
    print(n,'materializer dispatch/state comparisons')
    for idx in range(50):
        # A reachable wait-phase with more than the intended local cap: the
        # creator comparison fails even for exact matching encoded station.
        a=[idx,1,0,3*Q,0,6*Q,1092,0,0,1,1,0,0,0,9,10,255,1,1,1,2*Q,0]
        compare(lib,'center',a,center_model(a));assert invoke(lib,'center',a,25)[23]==1
    print('50 signed creator-tag witnesses (all station indices)')
    for k in (0,1):
        got=invoke(lib,'activation',[k,0,0,0,0,0],21)
        exp=([1,0,1,1,0]+[123,0,123,123,0]+[7,3,7,7,3]) if k==0 else ([0,0,1,1,1]+[0,0,123,123,123]+[7]*5)
        assert got[:15]==exp,(k,got,exp)
    n=0
    for en,lives,flag,d,alloc in product((0,1,2),(0,1,3),(0,1),range(5),(0,1)):
        got=invoke(lib,'activation',[2,en,lives,flag,d,alloc],21)
        active=en!=1 and lives>0
        assert (got[4],got[9],got[14],*got[15:])==(1 if active else en,(30-2*d)*Q if active else 123,lives-int(active),flag,1000*Q if active else 7,(d+3)*Q if active else 17,int(active),(30-2*d)*Q if active and alloc else 0,8*Q if active and alloc else 0),got
        n+=1
    print(n,'activation cases; two station-namespace init/disable witnesses')
    # Full pool versus reclaimed slot, then hierarchy ordering with unit-duration
    # update callbacks. Child whose index is later can update in same visit.
    n=0
    for full,stale,reverse,d0,d1,d2,ticks in product((0,1,4,5),(0,1,2),(0,1),(0,1,2),(0,1,2),(0,1,2),range(5)):
        if not full and stale:continue
        a=[full,stale,reverse,d0,d1,d2,ticks]
        if full==5 and not stale: exp=[1,1,99,0,1,1,99,123,0,0,0]
        else:
            state=[1,0,0];remaining=[d0,d1,d2];parents=[-1,2,0] if reverse else [-1,0,1];updates=[0]*3
            steps=0
            while steps<ticks and 1 in state:
                steps+=1
                for i in range(3):
                    if state[i]==1:
                        updates[i]+=1;remaining[i]=max(0,remaining[i]-1)
                        if not remaining[i]:
                            state[i]=2
                            for j,p in enumerate(parents):
                                if p==i:state[j]=1
            done=1 not in state
            exp=[11,6,0x4000,steps,1 if done else 11,1 if done else 6,99 if done else 0x4000,123 if done or not steps else 456,*updates]
        compare(lib,'morph_test',a,exp);n+=1
    print(n,'morph slot and parent/child scheduling cases')
    # Exact per-draw type selection with one/multiple allowed ids (no low-overflow cases).
    for r in range(R):
        a=[0,1,Q,3*Q,1,2*Q,1092,2,0,1,1025,0,r,0,0,10,255,1,1,1,2*Q,0]
        compare(lib,'center',a,center_model(a))
    print(R,'exhaustive supplied two-type draws')
    # At zero supplied distance, strict comparison against a redraw in [2Q,3Q).
    # Exhaust all 15-bit draws for one reached visit at three raw-time edges.
    for t in (2*Q, 2*Q+1, 5*Q//2, 3*Q-2, 3*Q-1):
        successes=0
        for r in range(R):
            a=[0,1,0,3*Q,0,t-1092,1092,0,0,1,1,0,r,0,0,10,255,1,1,1,2*Q,0]
            got=invoke(lib,'center',a,25);successes+=int(got[23]==1)
        assert successes == max(0,min(R,(t-2*Q+1)//2)),(t,successes)
    print(5*R,'exhaustive per-visit threshold draws')
    sequence_expected=([0,0,2*Q,1,1,0,0,0], [0,1,1092,1,1000*Q,2,0,1], [25,4*Q,1,25,1,Q,0,0], [1,1,0,1,1,0,0,0])
    for k,exp in enumerate(sequence_expected):
        o=(C.c_int*8)();lib.sequence(k,o)
        assert list(o)==exp,(k,list(o),exp)
    print('4 continuous state-sequence witnesses: expiry, retrigger, failed allocation/quota, intervening occupant')
    # Independent-uniform-draw model, not an observed CRT distribution or a
    # whole-game timing measurement. Each visit uses a fresh draw.
    for F in (2184,1092,546):
        survival=1.0;mean=0.0;k=0
        while survival>0:
            mean+=F/Q*survival;k+=1
            p=max(0,min(R,(k*F-2*Q+1)//2))/R
            survival*=1-p
        # First visit strictly past the maximum threshold is guaranteed.
        print(f'F={F}: near-center waiting-model expected first effect time {mean:.9f} s')


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path,required=True);p.add_argument('--cc',default='gcc');a=p.parse_args()
    with tempfile.TemporaryDirectory() as d:
        lib=compile_probe(load(a.source),Path(d),a.cc);verify(lib)
    print('PASS')

if __name__=='__main__':main()
