#!/usr/bin/env python3
"""Verify pinned D1 path lifecycle fragments; optionally inventory private saves read-only."""
import argparse
from collections import Counter
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from inspect_d1_layout import AI_BYTES, MAP_BYTES, FOOTER_BYTES, FIXED_END, Cursor, probe, position_records
from verify_d1_robot_modes import block, strip, REV, SOURCE_BLOBS

BLOBS = {**{p: SOURCE_BLOBS[p] for p in ("MAIN/AI.C", "MAIN/AIPATH.C", "MAIN/STATE.C",
                                         "MAIN/AISTRUCT.H", "MAIN/OBJECT.H")},
         "MAIN/GAMESEQ.C": "5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f"}


def source(root):
    def git(*args):
        return subprocess.check_output(["git", "-C", str(root), *args], text=True).strip()
    assert git("rev-parse", "HEAD") == REV
    for p, sha in BLOBS.items():
        assert git("rev-parse", "HEAD:"+p) == git("hash-object", p) == sha
    src = {p: strip((root/p).read_text(encoding="latin1")) for p in BLOBS}
    ai, gs, state = (src["MAIN/"+p+".C"] for p in ("AI", "GAMESEQ", "STATE"))
    init = block(ai, "void init_ai_objects(void)")
    assert "Point_segs_free_ptr = Point_segs;" in init
    new = block(gs, "StartNewLevelSub(int level_num")
    assert new.index("init_ai_objects();") < new.index("StartLevel(0);")
    assert "ai_reset_all_paths();" in block(gs, "StartLevel(int random")
    restore = block(state, "int state_restore_all_sub(")
    assert restore.index("StartNewLevelSub(") < restore.index("fread( Objects") < restore.index("ai_restore_state(")
    assert "Point_segs_free_ptr" not in restore
    for name in ("ai_save_state", "ai_restore_state"):
        fn = block(ai, "int "+name+"(")
        assert not any(key in fn for key in ("Point_segs_free_ptr", "Last_frame_garbage_collected"))
    print(f"{len(BLOBS)} pinned source blobs; initialization, restore ordering and omitted allocator fields verified")
    return src


def fragments(src, cc):
    ai, path = src["MAIN/AI.C"], src["MAIN/AIPATH.C"]
    follow = block(path, "void ai_follow_path(")
    read = follow[follow.index("goal_point = Point_segs"):follow.index("if (Player_is_dead)")]
    clamp_start = follow.index("if (aip->cur_path_index < 0)")
    clamp_end = follow.index("forced_break = 0;", clamp_start)
    clamp = follow[clamp_start:clamp_end]
    while_condition = re.search(r"while\s*\((\(dist_to_goal < threshold_distance\) && !forced_break)\)", follow)[1]
    guard = block(follow, "if ((aip->hide_index + aip->path_length >")
    far = block(path, "void move_object_to_goal(")
    advance = far[far.index("aip->cur_path_index +="):far.index("objp->pos = *goal_point;")]
    far_case = block(follow, "if ((dist_to_player > F1_0*200)")
    assert follow.index(far_case) < clamp_start
    dispatcher = ai.rsplit("case AIM_FOLLOW_PATH:", 1)[1]
    assert dispatcher.index("Point_segs[aip->hide_index + aip->path_length - 1]") < dispatcher.index("ai_follow_path(")
    assert "aip->hide_index+aip->path_length-1" in follow  # also after station regeneration
    save = block(ai, "int ai_save_state(")
    restore = block(ai, "int ai_restore_state(")
    tail = re.findall(r"fwrite\(\s*&(\w+)\s*,\s*sizeof\((?:int|fix)\)", save)
    harness = """
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"failed at %d: %s\\n",__LINE__,#x); exit(1); } } while (0)
#define MAX_OBJECTS 350
#define MAX_POINT_SEGS 2500
#define MAX_AI_CLOAK_INFO 8
#define CT_AI 1
#define OBJ_ROBOT 2
#define AIB_STATION 133
#define AIM_RUN_FROM_OBJECT 4
#define AVOID_SEG_LENGTH 7
#define PATH_DIR dir
#define F1_0 65536
#define mprintf(x) ((void)0)
typedef int fix;
typedef struct { int x,y,z; } vms_vector;
typedef struct { int segnum; vms_vector point; } point_seg;
typedef struct { short hide_index,path_length,cur_path_index; signed char dir; unsigned char behavior; } ai_static;
typedef struct { signed char bytes[3],mode; unsigned char rest[180]; } ai_local;
typedef struct { unsigned char bytes[16]; } ai_cloak_info;
typedef struct { int type,control_type,segnum; struct { ai_static ai_info; } ctype; vms_vector pos; } object;
typedef struct { short path_start,objnum; } obj_path;
static object Objects[MAX_OBJECTS], *ConsoleObject=Objects;
static ai_local Ai_local_info[MAX_OBJECTS];
static ai_cloak_info Ai_cloak_info[MAX_AI_CLOAK_INFO];
static point_seg Point_segs[MAX_POINT_SEGS], *Point_segs_free_ptr=Point_segs;
static int Highest_object_index=1, FrameCount=100, Last_frame_garbage_collected=0;
static int station_calls;
static void create_path_to_station(object *o, int n) { (void)o; (void)n; ++station_calls; }
static void create_n_segment_path(object *o,int n,int s) { (void)o; (void)n; (void)s; CHECK(0); }
static fix vm_vec_dist_quick(vms_vector *a,vms_vector *b) { return abs(a->x-b->x); }
"""
    harness += "\n".join("static int "+n+";" for n in tail)+"\n"
    compare = block(path, "int path_index_compare(")
    harness += compare+"""
static int compare_adapter(const void *p,const void *q) {
    return path_index_compare((obj_path *)p,(obj_path *)q);
}
#define qsort(p,n,s,c) qsort(p,n,s,compare_adapter)
"""
    harness += block(path, "void ai_path_garbage_collect(void)")+"\n"+block(path, "void ai_reset_all_paths(void)")+"\n"+save+"\n"+restore
    harness += """
static void check_guard(object *objp) {
    ai_static *aip=&objp->ctype.ai_info;
    GUARD
}
static void far_advance(object *objp) {
    ai_static *aip=&objp->ctype.ai_info;
    ADVANCE
}
static void near_read(int cursor,int dir,int foreign,int endpoint) {
    object *objp=Objects;
    ai_static *aip=&objp->ctype.ai_info;
    ai_local *ailp=Ai_local_info;
    vms_vector goal_point;
    fix dist_to_goal,threshold_distance=2*F1_0;
    int goal_seg, forced_break=0, raw, expected, actual;
    aip->hide_index=10; aip->path_length=4; aip->cur_path_index=(short)cursor; aip->dir=(signed char)dir;
    ailp->mode=2; objp->pos.x=0;
    raw=aip->hide_index+cursor;
    expected=cursor<0?10:13;
    CHECK(raw>=0 && raw<MAX_POINT_SEGS && raw!=expected);
    Point_segs[raw].point.x=foreign*F1_0; Point_segs[raw].segnum=99;
    Point_segs[expected].point.x=endpoint*F1_0; Point_segs[expected].segnum=7;
    READ
    CLAMP
    CHECK(aip->hide_index+aip->cur_path_index==expected);
    CHECK(goal_point.x==endpoint*F1_0 && goal_seg==99 && dist_to_goal==foreign*F1_0);
    actual=(CONDITION);
    CHECK(actual==(foreign<2) && actual!=(endpoint<2));
}
int main(void) {
    int i, l, d, b, j, expected, expected_dir, boundary, cases=0;
    unsigned char pool_copy[sizeof(Point_segs)], locals_copy[sizeof(Ai_local_info)];
    object saved[2];
    ai_static *aip=&Objects[0].ctype.ai_info, *other=&Objects[1].ctype.ai_info;
    FILE *f=tmpfile();
    CHECK(f && sizeof(int)==4 && sizeof(point_seg)==16 && sizeof(ai_local)==184);
    Objects[0].type=Objects[1].type=OBJ_ROBOT;
    Objects[0].control_type=Objects[1].control_type=CT_AI;
    aip->hide_index=10; aip->path_length=4; aip->cur_path_index=4; aip->dir=-1; aip->behavior=AIB_STATION;
    other->hide_index=30; other->path_length=2; other->cur_path_index=1; other->dir=1;
    Ai_local_info[0].mode=Ai_local_info[1].mode=2;
    for (i=0;i<MAX_POINT_SEGS;i++) { Point_segs[i].segnum=i; Point_segs[i].point.x=i; }
    Point_segs_free_ptr=Point_segs+50;
    memcpy(pool_copy,Point_segs,sizeof(Point_segs)); memcpy(locals_copy,Ai_local_info,sizeof(Ai_local_info));
    memcpy(saved,Objects,sizeof(saved));
    CHECK(ai_save_state(f)==1 && ftell(f)==AI_SIZE);
    rewind(f);
    Point_segs_free_ptr=Point_segs;
    ai_reset_all_paths();
    memset(Point_segs,0,sizeof(Point_segs)); memset(Ai_local_info,0,sizeof(Ai_local_info));
    memcpy(Objects,saved,sizeof(saved));
    CHECK(ai_restore_state(f)==1 && ftell(f)==AI_SIZE && fclose(f)==0);
    CHECK(!memcmp(pool_copy,Point_segs,sizeof(Point_segs)) && !memcmp(locals_copy,Ai_local_info,sizeof(Ai_local_info)));
    CHECK(Point_segs_free_ptr==Point_segs && aip->cur_path_index==4 && other->path_length==2);
    check_guard(Objects);
    CHECK(aip->hide_index==-1 && aip->path_length==0 && other->hide_index==-1 && other->path_length==0);
    CHECK(aip->cur_path_index==4 && aip->dir==-1 && Ai_local_info[0].mode==2);
    CHECK(aip->hide_index+aip->path_length-1==-2);
    CHECK(!memcmp(pool_copy,Point_segs,sizeof(Point_segs)) && Point_segs_free_ptr==Point_segs);
    CHECK(Last_frame_garbage_collected==FrameCount);
    memcpy(Objects,saved,sizeof(saved)); Point_segs_free_ptr=Point_segs+14;
    check_guard(Objects);
    CHECK(aip->cur_path_index==4 && aip->path_length==4); /* end guard does not validate cursor */
    ai_path_garbage_collect();
    CHECK(aip->hide_index==0 && other->hide_index==4 && Point_segs_free_ptr==Point_segs+6);
    CHECK(aip->cur_path_index==4 && aip->dir==-1 && other->cur_path_index==1);
    CHECK(Point_segs[0].segnum==10 && Point_segs[3].segnum==13 && Point_segs[4].segnum==30 && Point_segs[5].segnum==31);
    CHECK(Point_segs[30].segnum==30); /* old capacity not cleared */
    puts("AI byte roundtrip; frontier omission, global reset, end guard and compaction: PASS");
    near_read(-1,1,1,10); near_read(-1,1,10,1);
    near_read(4,-1,1,10); near_read(4,-1,10,1);
    puts("4 physically in-bounds foreign reads: clamp reloads point but not distance or segment");
    for(l=2;l<=30;l++) for(i=0;i<l;i++) for(d=-1;d<=1;d+=2) for(b=0;b<=1;b++) {
        station_calls=0; aip->behavior=(unsigned char)(b?AIB_STATION:132);
        aip->path_length=(short)l; aip->cur_path_index=(short)i; aip->dir=(signed char)d;
        j=i+d; boundary=(j<=0 || j>=l);
        expected=(b && boundary)?j:(j<=0?0:(j>=l?l-1:j));
        expected_dir=(!b && boundary)?-d:d;
        far_advance(Objects);
        CHECK(aip->cur_path_index==expected && aip->dir==expected_dir && station_calls==(b && boundary));
        ++cases;
    }
    printf("%d far cursor cases (station replan stub): PASS\\n",cases);
    return 0;
}
""".replace("GUARD",guard).replace("ADVANCE",advance).replace("READ",read).replace("CLAMP",clamp).replace("CONDITION",while_condition).replace("AI_SIZE",str(AI_BYTES))
    with tempfile.TemporaryDirectory() as tmp:
        cfile, exe = Path(tmp)/"fragments.c", Path(tmp)/"fragments"
        cfile.write_text(harness)
        subprocess.run([cc,"-std=c89","-pedantic","-Wall","-Wextra","-Werror","-Wno-dangling-else","-DNDEBUG",
                        "-fsanitize=undefined","-fno-sanitize-recover=all",str(cfile),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)


def inventory(paths):
    totals=Counter()
    for n, file in enumerate(paths,1):
        data=file.read_bytes()
        candidates=probe(data)
        assert len(candidates)==1 and candidates[0] is not None, "ambiguous in-level layout"
        segments=candidates[0]
        list(position_records(data,segments))
        count,start=Cursor(data,FIXED_END).counted(350,264)
        local=len(data)-FOOTER_BYTES-MAP_BYTES-AI_BYTES+8
        values=Counter()
        used=set()
        high=0
        for i in range(count):
            r=data[start+i*264:start+(i+1)*264]
            if r[4]==255 or r[10]!=1:
                continue
            values["AI"]+=1
            if r[4]!=2:
                values["nonrobot_AI"]+=1
            first,length,cursor=struct.unpack_from("<hhh",r,172)
            mode=data[local+i*184+3]
            direction=struct.unpack_from("<b",r,162)[0]
            if r[158]==133 and mode==2 and (first==-1 or length==0):
                values["station_pathless"]+=1
            if first==-1 or length==0:
                values["pathless"]+=1
                continue
            assert 0<=first<first+length<=2500
            values["owned"]+=1
            values["cursor_out"]+=not 0<=cursor<length
            values["dir_invalid"]+=direction not in (-1,1)
            values["overlap_points"]+=len(used.intersection(range(first,first+length)))
            used.update(range(first,first+length))
            high=max(high,first+length)
        assert file.read_bytes()==data
        values["points"]=len(used)
        values["minimum_frontier"]=high
        values["holes"]=high-len(used)
        print(f"sample {n}, layout segments={segments}: "+", ".join(f"{k}={v}" for k,v in sorted(values.items())))
        totals.update(values)
    keys=("AI","nonrobot_AI","pathless","owned","cursor_out","dir_invalid","station_pathless","overlap_points","points","holes")
    print(f"{len(paths)} read-only layouts; aggregate: "+", ".join(f"{k}={totals[k]}" for k in keys))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path,required=True)
    parser.add_argument("--cc",default="cc")
    parser.add_argument("--saves",nargs="+",type=Path)
    args=parser.parse_args()
    fragments(source(args.source),args.cc)
    if args.saves:
        inventory(args.saves)


if __name__=="__main__":
    main()
