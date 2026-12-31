#!/usr/bin/env python3
"""Read-only I5 nested sight and movement audit; no guest execution."""
import argparse
from collections import Counter
from copy import deepcopy
import json
from math import sqrt
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

from inspect_d1_layout import Cursor, FIXED_END
from verify_d1_controlled_clocks import advances, match, rows
from verify_d1_retail_bonus_pair import PLAYER, require
from verify_d1_retail_normal_handoff import archive_members
from verify_d1_runtime_evidence import blob, manifest, sha

PROGRAM = "bcac1725cc9b20a6e78b1fbbdebad795c7a0c335ba225a5fe66322e261d2cf66"
HISTORICAL = "f6fb1c30a06725b403dfa7db4b251ecea1c3efc1"
WIN = "fe8e160bbc416aae6fde9be4f58695a506a4d31d"
PINS = {
    "src/core/d1_acos_table.h": "33f290432ca90ae994f83d4fa9e25a5b5ece474d",
    "src/core/d1_bonus.cpp": "44b45a3fc59b2af304f0f35dca73a37196a4f0e1",
    "src/core/d1_bonus.h": "6887f743fc762fb8a3b6f4feb10d3b54f6435ede",
    "src/core/d1_collision.cpp": "98c8033c6906f5e5f02b2b11d3760aca21d0a050",
    "src/core/d1_collision.h": "64397873cc7af149bce00c53ac884d6e5db8d907",
    "src/core/d1_death.cpp": "e730643e67fce314808799b05141cd7d299c36a5",
    "src/core/d1_death.h": "580b5fcecdd560a0e6e56a16ac68323f404789df",
    "src/core/d1_death_effects.cpp": "668e1caf000ea829973aab86b7f09d080d96ff6d",
    "src/core/d1_death_effects.h": "7ca8d487f68c0ba960963fda1336e60ac19da16e",
    "src/core/d1_doors.cpp": "129bb8b04c2ab4f22855420169781cc23e83d73b",
    "src/core/d1_doors.h": "dd76bb356e5fc5af679c53deae72c2f9c1f1723e",
    "src/core/d1_doorway.cpp": "6f288343912c869a5a3f49929292a1cd08c2dc78",
    "src/core/d1_doorway.h": "c5d178cd8ab392003e39166066657a2309fffcb2",
    "src/core/d1_drops.cpp": "d7f57b87197f49977784525b572f7d421a2085c2",
    "src/core/d1_effects.cpp": "04831fcc06be810c70b4d2da62f135f23c19e1cc",
    "src/core/d1_effects.h": "f5e3c42aaedaf811feadf4b38773e5a1be24fa78",
    "src/core/d1_endlevel.cpp": "1b221fd2a35964e20e719b2541092967708f5f45",
    "src/core/d1_endlevel.h": "c0aecc2bdaa19a987888be6eebe3748598d22b6d",
    "src/core/d1_explosion.cpp": "b279f1cdb44f49d06a12f5078475729a32d29179",
    "src/core/d1_explosion.h": "503ab8a0cfaafc7a226578d2980ebdc87597001d",
    "src/core/d1_flash.h": "41b8148a716b3b452faf2275c9ad312f1c8d6e2c",
    "src/core/d1_fusion.cpp": "b973b51273124f99b829cbbad6c195c8ee27584a",
    "src/core/d1_fusion.h": "89312afd3b52cb9039a3b628693164130fa08922",
    "src/core/d1_homing.cpp": "ed597bfae13f918387524f09ee2bb453603d8ece",
    "src/core/d1_homing.h": "28df91c35f9278b70b71fca9c69f2d7e27cbe08b",
    "src/core/d1_inventory.cpp": "a6200703b495e04b627491635db446781cc23535",
    "src/core/d1_inventory.h": "f32c07da2251976ba6d43afd64ed3399bde3dfd1",
    "src/core/d1_laser.cpp": "065ab1529eca2857cc22391471805d26a78ed1ec",
    "src/core/d1_laser.h": "65a7966b3176edcb306b4ada07c6644feb70534b",
    "src/core/d1_matcen.cpp": "62f9f3aea3227132362453759247fd71ab85bbb8",
    "src/core/d1_matcen.h": "d3011ac1340e9fbc0c8c7dfa8da6fdef89ad26ef",
    "src/core/d1_pickup_feedback.cpp": "8b6e912b1a8e00ef8642b0180362a0107191dc65",
    "src/core/d1_pickups.cpp": "b58f2bea60862dd1932161c7c4a72509866232d0",
    "src/core/d1_pickups.h": "30216faf2aa62cdc820016ccbe0d1e8412ff296a",
    "src/core/d1_powerup_animation.cpp": "92e4d094568da16c8a8a1ac08660a01040ccdd54",
    "src/core/d1_powerup_animation.h": "416085367ea53be63ddd8c279b5d5eccec1dfe19",
    "src/core/d1_progression.cpp": "71d15301f07cbc6dbd20be5f8af8210eca6b04e9",
    "src/core/d1_progression.h": "dc5db0afaf32118e861fa71d50952a9bafa09006",
    "src/core/d1_proximity.cpp": "ed76936fe53233400b7eefcf2f5172f118c639d7",
    "src/core/d1_random.h": "4e90ff9055b0da77512b0d8283ba208e0198855c",
    "src/core/d1_reactor.cpp": "7e4369717366a47a9a0ea0c365ca4e546f31a5b9",
    "src/core/d1_reactor.h": "7039d59134b286056c57819bde58e36358aa9a15",
    "src/core/d1_robot_ai.cpp": "05a4ed3946698500074959565217ebfd84c1212d",
    "src/core/d1_robot_ai.h": "187147ac3875cb62adfbba66ce75845e11d81d59",
    "src/core/d1_robot_boss.cpp": "2dcff46fa5636a4ad2ed51bf742e7b5ed660b58e",
    "src/core/d1_robot_boss.h": "65896ec2222753f53e4a0999ee96a061e1640650",
    "src/core/d1_robot_cloak.cpp": "626fa7fa4db8646586e499e0dbed9cde4ec0da96",
    "src/core/d1_robot_contact.cpp": "7b4d49d1594d478b97906e4754514a7190fcff82",
    "src/core/d1_robot_evasion.cpp": "908fc75e638ce83b53fb1428f5e4178dbb5fdf22",
    "src/core/d1_robot_factory.cpp": "4dd02c799b279d9a3a6e3be94bf5c0eb7acb735d",
    "src/core/d1_robot_fire.cpp": "adb33b11f3c17be6a5173b8e9abc91aa19048d0b",
    "src/core/d1_robot_flee.cpp": "b3c7d2d325faa49496ccdce370e4672536d2ce70",
    "src/core/d1_robot_hits.cpp": "aac82596499b4218acd58194bc229096ba63f8bd",
    "src/core/d1_robot_joints.cpp": "fb0938dde1ca790ed77831d2230aa5f867961bab",
    "src/core/d1_robot_joints.h": "bb1b27c71dda9799df5fd1b9c0811039cd71fb83",
    "src/core/d1_robot_offspring.cpp": "f17670af9b809f7bf896e2a113c6e4f66b60646f",
    "src/core/d1_robot_offspring.h": "00617693c30a4d44155536b15871882388e97e74",
    "src/core/d1_robot_path.cpp": "4f51aa7e6dc3d5fe170d5a06d80d692cf1dfa668",
    "src/core/d1_sine_table.h": "631db762bacf6e826ea372e556d750cc47969740",
    "src/core/d1_smart.cpp": "42f56e716b47b171618da8c687caf9d20297ff86",
    "src/core/d1_triggers.cpp": "0500c528692997380f1ea5f55ee6a21e8a4b85d3",
    "src/core/d1_triggers.h": "b085c3727da1affe43cb820aa00aaeb4cdb25521",
    "src/core/door_checkpoint.cpp": "c945d03c8c2986466b9e5e3d3ddcb7d07e455c3a",
    "src/core/drop_checkpoint.cpp": "6bc07000fa7c75378ae2d6006ad98f6ae646d5dc",
    "src/core/effect_checkpoint.cpp": "75df5a1799f239a2a2d2f5909c793bb11b9606e6",
    "src/core/fixed_math.cpp": "00554fa155416c9183ba90adc075ea83abeb18e7",
    "src/core/fixed_math.h": "7cc4cddd17197cab171267545ed0aa797bb7c921",
    "src/core/fixed_vector.cpp": "7aed203e8d97da058c2d2cb9e6201fe5bf5b8060",
    "src/core/fixed_vector.h": "0ef4ef819289c8c82c0eb41999b8d9986dba3376",
    "src/core/flight_alignment.cpp": "78bd29b87bcb92172db456bf5fbc176c11452a4d",
    "src/core/flight_alignment.h": "75bac4290e3867e6ab97e27dc951df6ed6ecd1a4",
    "src/core/flight_checkpoint.cpp": "142c2bb32676731fd84d97ac3a86ffaa7058bfe7",
    "src/core/flight_checkpoint.h": "0dae5a7ada1c5ed5226931e8c2362bf242996587",
    "src/core/flight_physics.cpp": "d42ef7c248dd72f27e46a524b41cf15ce9ad3f33",
    "src/core/flight_physics.h": "5d6a1e653c3d2c3c49a1e658195061fc5e8c0762",
    "src/core/flight_simulation.cpp": "01e398b57636632aac3a0e1758a11ea93083fbd8",
    "src/core/flight_simulation.h": "8c99a2d3c37c32df1a443b39552db5a5604f9d43",
    "src/core/matcen_checkpoint.cpp": "4219beac6d4576fed56a29c37e11428d23704248",
    "src/core/menu_commands.h": "5114805ffcf49efb7bcf78b3e194a526eb6aded1",
    "src/core/menu_input.h": "807fb25e336a82deadb4b16c5dd9c3aa8eb5fa3b",
    "src/core/pilot_controls.cpp": "47e3c357dc2526a050af317381987c5534286f8f",
    "src/core/pilot_controls.h": "8f555b7b35b12d8159105be79229e0ac279a8b5b",
    "src/core/reactor_checkpoint.cpp": "e515f80fc741b3255ff97462d6c4dfc3edcc4c35",
    "src/core/robot_checkpoint.cpp": "f9021ae6da62e6231514213ea6fe556cce257d83",
    "src/core/ship_movement.cpp": "3804d041a273b08ecbccad7e1d948950039ac927",
    "src/core/ship_movement.h": "9ecae8a2c8da88f0e03526934a514c379b240b3c",
    "src/core/trigger_checkpoint.cpp": "cd66cbca358a6d1a9230e107754047eba4f8e437",
    "tools/diagnostics/dosbox/bonus_pair.py": "46d69eac4e44236a265b4091b9770c2b818a6657",
    "tools/diagnostics/dosbox/checkpoint.py": "401d5f44790eeaf043e88c968712f68f2d49c04c",
    "tools/diagnostics/dosbox/clock_checks.py": "3937942dba1eaff3209a12ce324f8d381a47dff2",
    "tools/diagnostics/dosbox/clock_trials.py": "34f2c7e64b387ad872421730bd28a4f7e2f68fd7",
    "tools/diagnostics/dosbox/flight_report.py": "889ef7bbcc8c45e1c7a6404b5b4ecb4ca9903c5a",
    "tools/diagnostics/dosbox/i1_alignment.py": "964651d201e9d0e0a601e5987e7f381080edce23",
    "tools/diagnostics/dosbox/i1_links.py": "bdd9d831052020d1d825dc19c7f8a90e0ae36d3e",
    "tools/diagnostics/dosbox/i1_timing.py": "e4c27f9d3a940632680ac0a5cc7936bd68dac55d",
    "tools/diagnostics/dosbox/i3_motion.py": "798603de5d5a3940750845a7b2a055ca9ec5cbc0",
    "tools/diagnostics/dosbox/i3_motion_checks.py": "814b65495aac4d6ccce5224f09ad9e40b2b05919",
    "tools/diagnostics/dosbox/i3_observations.py": "307c1d72a4b79800257838cdc31df1fd23305cbd",
    "tools/diagnostics/dosbox/i3_view.py": "6417c6b0a31740a756cb538d7084b7faf5de1e45",
    "tools/diagnostics/dosbox/i4_boss.py": "f5672b906ef8186aa08db6e1b31cededa63c5d3d",
    "tools/diagnostics/dosbox/i4_boss_checks.py": "fc8f1266fc8c66eb49cabde2fede21d35579ccb0",
    "tools/diagnostics/dosbox/i4_door.py": "40a7c6a6588d8f86d1814407b38745b28516ee73",
    "tools/diagnostics/dosbox/i4_door_checks.py": "645c6c04aad8ff5e4acc7e56a55b37fe29f8fd78",
    "tools/diagnostics/dosbox/i4_explosion.py": "ed2b362ac349d88b5c11ca725a250d679aac1b1d",
    "tools/diagnostics/dosbox/i4_explosion_checks.py": "e5a54d975f19a53d6fbb047b1242d7d68a8fdf9b",
    "tools/diagnostics/dosbox/i4_factory.py": "63edf69d96d98241b86c4a789a0ed362d531bf38",
    "tools/diagnostics/dosbox/i4_factory_checks.py": "afdb29d6db5ecf2cd29ae68f663dc28825f5b225",
    "tools/diagnostics/dosbox/i4_reactor.py": "385d70fd71bfcb021fe11da279130b446ce042a1",
    "tools/diagnostics/dosbox/i4_reactor_checks.py": "e5b56de3059f18df91adb57634259a3039044b9d",
    "tools/diagnostics/dosbox/i5_bundle.py": "59e4e27b14bbe6dbec68bc743eac0ad3ef7f1ed4",
    "tools/diagnostics/dosbox/i5_checks.py": "68f66ae7515342beab31472924e6fff6b6a31435",
    "tools/diagnostics/dosbox/i5_geometry.py": "d8d28cd397d0c7c7f5ef0ad83867d7b772aa888a",
    "tools/diagnostics/dosbox/i5_path.py": "764f3423f260a5f31c0be8a3a5ec34b355f574a6",
    "tools/diagnostics/dosbox/i5_path_checks.py": "d1f5e003590cf251b6b8c517af26896d01aac62e",
    "tools/diagnostics/dosbox/i5_path_replay.cpp": "4484112a80636e84142b6de5bdfb16892095c5a5",
    "tools/diagnostics/dosbox/i5_replay.cpp": "39ad288e358ab6218a938d6e45861b0150727fc8",
    "tools/diagnostics/dosbox/i5_replay.h": "f3b1b896dc55b161fc3899c8654449dd1bcf4c62",
    "tools/diagnostics/dosbox/i5_sight.py": "fdbad0572b9ef0e69218c28574400a27ec36567c",
    "tools/diagnostics/dosbox/map_variants.py": "8fc61055596ac9de5d6191121bc0974b850858ce",
    "tools/diagnostics/dosbox/mine_handoff.py": "f412bd589643e592f2222265b9ac9e1262e23fb1",
    "tools/diagnostics/dosbox/route.py": "ebe5a6978d58d6ceeb3a74b88d44bb4444105884",
    "tools/diagnostics/dosbox/witness_report.py": "c191e3d704a134816d8515465fd12edf970b4bd0",
    "tools/tests/test_dosbox_tools.py": "01c993be5d9b9d5d5ab8d4664324a3c48ee3d628",
    "tools/tests/test_i5_path.py": "af7ea5b00160f26602df63b11e85dabf00923140",
    "tools/tests/test_i5_sight.py": "af8e3e3a7615a1080469f248ca31f776855763ee",
}
SIGHT = {"idle":"COMPARE.SG0", "intact":"BEFORE.SG2", "after":"AFTER.SG2",
         "easy":"EASY.SG9", "cloak":"TURN.SG0", "sham":"TURN.SG0"}
PLAYER_ROUTES = {"view":"COMPARE.SG0", "coast":"TURN.SG0", "bump":"TURN.SG0",
                 "bend":"TURN.SG0", "idle":"FACTORY.SG0", "through":"FACTORY.SG0"}


def sub(a,b):
    return [x-y for x,y in zip(a,b)]


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def norm2(a):
    return dot(a,a)


def finite_sphere(a,b,c,r):
    """Sign of squared distance from finite segment to centre minus r².

    Interior comparison uses exact integer cross-multiplication. No
    floating-point/fixed-rounding assumption at a tangent.
    """
    u,w = sub(b,a),sub(c,a)
    length,t = norm2(u),dot(u,w)
    if t<=0 or not length:
        return norm2(w)-r*r
    if t>=length:
        return norm2(sub(c,b))-r*r
    return (norm2(w)-r*r)*length-t*t


def packed(data, fmt, offset):
    v=struct.unpack_from("<"+fmt,data,offset)
    return list(v) if len(v)>1 else v[0]


def save_projection(data):
    require(data[:4]==b"DGSS" and packed(data,"i",4)==7 and
            packed(data,"i",PLAYER+16)==0,"unexpected DGSS header/player")
    n, start=Cursor(data,FIXED_END).counted(350,264)
    require(n>0 and data[start+4]==4,"player type")
    sig=packed(data,"i",start)
    bolts=[]
    for slot in range(1,n):
        o=start+slot*264
        if data[o+4:o+6]==bytes((5,0)) and data[o+10]==9 and packed(data,"hhi",o+158)==[4,0,sig]:
            bolts.append([slot,packed(data,"i",o),packed(data,"i",o+166)])
    return dict(level=packed(data,"i",5041),skill=packed(data,"i",5171),
                game=packed(data,"i",5049),shields=packed(data,"i",5089),
                energy=packed(data,"i",5085),entry=packed(data,"i",5121),
                score=packed(data,"i",5125),local=packed(data,"i",5129),
                total=packed(data,"i",5133),primary=data[5169],
                segment=packed(data,"h",start+14),xyz=packed(data,"3i",start+18),
                bolts=bolts)


def run_members(m,lane,trial):
    prefix=f"{lane}/{trial}/"
    return {k[len(prefix):]:v for k,v in m.items() if k.startswith(prefix)}


def verify_runs(m, routes, trace_name):
    anchors=steps=0
    inputs={}
    for lane,seed in routes.items():
        a,b,c=(run_members(m,lane,n) for n in ("1","2","blind"))
        require(a==b and a.keys()-c.keys()=={"symbols.json","samples.json",trace_name} and
                all(a[k]==v for k,v in c.items()),"sampled or blind mismatch")
        require(manifest(a["start.sha256"])["COMPARE.SG0"]==sha(m[seed]) and
                manifest(a["start.sha256"])["DESCREF.EXE"]==PROGRAM,"start digest")
        # Independently reconcile declared waits, including right mouse modifiers.
        waits=json.loads(a["schedule.json"])
        delays=[]
        for _,group in json.loads(a["inputs.json"]):
            for word in group.split():
                if word.isdigit(): delays.append(int(word))
                elif word not in ("read","+alt","-alt","+right","-right"):
                    _,hold,gap=word.split(":")
                    delays.extend((int(hold),int(gap)))
        require(delays==[x[0] for x in waits] and all(x[0]>0 and x[2]>0 for x in waits) and
                all(y[1]-x[1]==y[0] for x,y in zip(waits,waits[1:])),"input boundaries")
        data=rows(a)
        positive,_=advances(data)
        require(match(data[0],save_projection(m[seed])),"initial DGSS projection")
        anchors+=1
        if "COMPARE.SG1" in a:
            p=save_projection(a["COMPARE.SG1"])
            require(any(match(r,p) for r in data if r["game"]==p["game"]),"endpoint DGSS projection")
            anchors+=1
        steps+=len(positive)
        inputs[lane]=(json.loads(a[trace_name]),data,positive)
    return inputs,anchors,steps


def sight_query(q,rooms,frames):
    ray,w=q["ray"],q["wrapper"]
    require((q["frame"],q["time"],q["dt"]) in frames and ray["flags"]==3 and
            ray["radius"]==16384 and ray["p0"]==q["requested"] and ray["p1"]==q["belief"] and
            ray["source"]==q["caller"]["slot"] and q["player"]["slot"]==0 and not q["fallback"],"AI call")
    visits=q["visits"]
    require(w["visited"]==[v["room"] for v in visits] and len(visits)==w["count"] and
            len(set(w["visited"]))==len(visits),"visit list")
    last_wall=None
    order=[]
    stats=Counter()
    special=bool(q.get("unqualified"))
    def walk(k,parent,depth):
        nonlocal last_wall
        v=visits[k]
        require(k==len(order) and v["index"]==v["counter"]==k and v["parent"]==parent and
                v["depth"]==depth and v["stackBytes"]==992*depth and v["pass"]==1 and
                v["radius"]==ray["radius"],"nested visit coordinate")
        order.append(k)
        choice=(0,ray["p1"],None)
        for eidx,e in enumerate(v["events"]):
            if "child" in e:
                child=visits[e["child"]]
                require(eidx>0 and "side" in v["events"][eidx-1] and
                        rooms[str(v["room"])]["sides"][v["events"][eidx-1]["side"]][1]==child["room"],
                        "recursive portal linkage")
                picked=walk(e["child"],k,depth+1)
                decision=child["decision"]
                stats[decision]+=1
                require(decision in ("clear","nearer","restore"),"invalid child disposition")
                require((decision=="clear")== (picked[0]==0),"child clear mismatch")
                if not special and choice[0] and picked[0]:
                    closer=norm2(sub(picked[1],ray["p0"]))<norm2(sub(choice[1],ray["p0"]))
                    require(closer==(decision=="nearer"),"child distance ordering")
                if decision=="nearer":
                    choice=picked
                elif decision=="restore":
                    require(e["restored"]==e["saved"],"object rollback")
            elif "target" in e:
                target=e["target"]
                require(target["room"]==v["room"] and e["combined"]==target["size"]+ray["radius"],
                        "sphere identity/radius")
                if not special:
                    sign=finite_sphere(ray["p0"],ray["p1"],target["center"],e["combined"])
                    require(sign!=0 and (sign<0)==bool(e["distance"]),"sight sphere contrast")
                    stats["sphere"]+=1
                if e.get("chosen"):choice=(2,e.get("point"),target["slot"])
            elif e.get("chosen"):
                last_wall=[v["room"],e["side"]]
                choice=(1,e.get("point"),last_wall)
        require(v["type"]==choice[0],"visit result type")
        if not special:require(v["point"]==choice[1],"no selected point")
        return choice
    selected=walk(0,None,0)
    require(len(order)==len(visits) and w["type"]==w["published"]==selected[0],"root result")
    stats.update(queries=1,visits=len(visits),special=int(special),
                 siblings=int(any(sum("child" in e for e in v["events"])>1 for v in visits)),
                 goal_diff=int(ray["p1"]!=q["player"]["center"]))
    stats["visibility"+str(q["visibility"])]+=1
    mixed=None
    if special:
        require(not ({"point","segment","object","wall"}&w.keys()),"unqualified field exposed")
    else:
        require(w["point"]==selected[1] and ("wall" in w)==(selected[0]==1) and
                ("object" in w)==(selected[0]==2),"wrapper fields")
        clear=selected[0]==0 or w.get("object")==0
        if selected[0]==1:
            require(w["wall"]==last_wall,"wrong last write")
            if w["wall"]!=selected[2]:
                mixed=(selected[2],w["wall"])
                stats["mixed"]+=1
        if selected[0]==2:require(w["object"]==selected[2],"object identity")
        if clear:
            value=dot(q["forward"],q["toPlayer"])>>16
            threshold=q["fov"]-(q["agitation"]<<9)
            require(q["cone"]==[value,threshold] and q["visibility"]==1+int(value>threshold),"cone")
        else:require(q["visibility"]==0 and "cone" not in q,"blocked sight")
    return stats,mixed


def sight_check(inputs):
    total=Counter()
    sample=None
    maxdepth=0
    for lane,(trace,data,_) in inputs.items():
        frames={(r["frame"],r["game"],r["dt"]) for r in data}
        local=Counter()
        for i,q in enumerate(trace["queries"]):
            stats,mixed=sight_query(q,trace["rooms"],frames)
            local.update(stats)
            maxdepth=max(maxdepth,*(v["depth"] for v in q["visits"]))
            if mixed and sample is None:
                sample=(lane,i,mixed)
                near=sqrt(norm2(sub(q["wrapper"]["point"],q["ray"]["p0"])))/65536
                lost=next(v for v in q["visits"] if v.get("decision")=="restore" and v["type"]==1)
                far=sqrt(norm2(sub(lost["point"],q["ray"]["p0"])))/65536
                print("mixed-wall witness distances",near,far)
        print("sight",lane,dict(local))
        total.update(local)
    require(total["queries"]==1414 and total["visits"]==3132 and total["mixed"]==18 and
            total["sphere"]==3371 and total["visibility0"]==889 and total["visibility2"]==525 and
            total["special"]==6 and total["siblings"]==6 and total["goal_diff"]==304,"sight totals")
    print("first mixed wall",sample,"maximum depth",maxdepth,"restores",total["restore"])
    return total


def check_move(m,rooms):
    a,b=m["start"],m["end"]
    require(a["slot"]==b["slot"]==0 and a["signature"]==b["signature"] and a["size"]==b["size"],"ship identity")
    path=[]
    center=a["center"]
    room=a["room"]
    stats=Counter(frames=1)
    false_hits=[]
    for i,q in enumerate(m["attempts"]):
        v=q["visits"]
        require(q["p0"]==center and q["room"]==room and q["radius"]==a["size"] and
                q["flags"]==9 and 0<q["stepsLeft"]<=m["dt"] and
                q["visited"]==[x["room"] for x in v],"sweep scope")
        require(q["p1"]==[x+((y*q["stepsLeft"])>>16) for x,y in zip(q["p0"],q["velocity"])],"attempt displacement")
        for j,x in enumerate(v):
            require(x["index"]==x["depth"]==j and x["pass"]==1,"unexpected pass")
        raw=v[0]["path"]
        require(raw==q["beforeAppend"],"raw list")
        if q["gates"]:
            require(q["gates"]==[[0,1,1,0]] and len(v)==2 and raw==[q["room"]] and
                    v[1]["path"]==[v[1]["room"]],"not the bounded skipped-copy case")
            stats["copy_skips"]+=1
        appended=raw.copy()
        if appended[-1]!=q["end"] and len(appended)<99:appended.append(q["end"])
        final=appended[:appended.index(q["end"])+1]
        require(appended==q["beforeTrim"] and final==q["path"],"membership repair")
        stats["appends"]+=int(appended!=raw)
        stats["search_differs"]+=int(q["visited"]!=final)
        if path and path[-1]==final[0]:path.pop()
        path=(path+final)[:99]
        require(q["joined"]==path,"path join")
        back=q["type"]==1 and dot(sub(q["point"],center),sub(q["p1"],center))<0
        require(bool(q.get("rollback"))==back,"rollback")
        if not back:center,room=q["point"],q["end"]
        stats["rollback"]+=int(back)
        stats["sweeps"]+=1
        stats["visits"]+=len(v)
        stats["contact"]+=int(q["type"]==2)
        for e in q["candidates"]:
            c=e["target"]
            r=e["combined"]
            require(r==a["size"]+c["size"] and c["room"]==v[e["visit"]]["room"],"candidate room/radius")
            sign=finite_sphere(q["p0"],q["p1"],c["center"],r)
            stats["sphere"]+=1
            if (sign<0)!=bool(e["distance"]):
                u,w=sub(q["p1"],q["p0"]),sub(c["center"],q["p0"])
                length,t=norm2(u),dot(u,w)
                disc=t*t-length*(norm2(w)-r*r)
                require(sign>0 and t>length>0 and 0<disc<(t-length)**2 and
                        e["distance"]==1 and q["type"]==2 and q["object"]==c["slot"] and
                        q["point"]==q["p0"],"not FVI-02 beyond endpoint")
                entry=(t-sqrt(disc))/sqrt(length)
                false_hits.append((i,c["slot"],c["signature"],sqrt(length)/65536,
                                   entry/65536,sqrt(norm2(sub(c["center"],q["p1"])))/65536,r/65536))
                stats["beyond"]+=1
    if "nudge" in m:
        n=m["nudge"]
        require(n["from"]==center and n["distance"]==a["size"]//5,"nudge")
        center=[x+((y*n["distance"])>>16) for x,y in zip(center,n["direction"])]
        stats["nudges"]+=1
    require(center==b["center"] and room==b["room"] and path==m["path"] and
            path[0]==a["room"] and path[-1]==b["room"],"movement endpoint")
    pairs=list(zip(path,path[1:])) if a["room"]!=b["room"] else []
    require(len(pairs)==len(m["checks"]),"trigger checks without movement")
    for (src,dst),c in zip(pairs,m["checks"]):
        require((src,dst)==(c["from"],c["to"]) and c["call"]==[src,c["side"],0] and
                rooms[str(src)]["sides"][c["side"]][1]==dst,"trigger connecting side")
        stats["crossings"]+=1
        if "action" in c:
            t=c["action"]
            require((src,dst,c["side"],c["trigger"])==(320,319,5,0) and
                    t["flags"]==64 and t["links"]==t["factories"]==[213,214] and
                    t["before"]==[[213,0,3,-1],[214,0,3,-1]] and
                    t["after"]==[[213,1,2,65536000],[214,1,2,65536000]],"factory dispatch/charge")
            stats["factories"]+=2
    stats["retries"]+=len(m["attempts"])-1
    return stats,false_hits


def player_check(inputs):
    total=Counter()
    for lane,(trace,data,positive) in inputs.items():
        local=Counter()
        moves=trace["moves"]
        endpoints={(r["frame"],r["game"],r["dt"],r["segment"],tuple(r["xyz"])) for r in data}
        require([m["time"] for m in moves]==[r["game"] for r in positive],"missing movement")
        require(moves[0]["start"]["center"]==data[0]["xyz"] and
                moves[0]["start"]["room"]==data[0]["segment"],"initial pose")
        for i,m in enumerate(moves):
            b=m["end"]
            require((m["frame"],m["time"],m["dt"],b["room"],tuple(b["center"])) in endpoints and
                    (not i or moves[i-1]["end"]==m["start"]),"movement pose anchor")
            stats,false_hits=check_move(m,trace["rooms"])
            if false_hits:print("FVI-02 witness",lane,m["frame"],false_hits)
            if stats["factories"]:print("factory crossing",lane,m["frame"],m["time"])
            local.update(stats)
        print("player",lane,dict(local))
        total.update(local)
    expected=dict(frames=725,sweeps=826,visits=1026,sphere=338,contact=4,rollback=33,
                  copy_skips=4,appends=1,search_differs=182,crossings=18,factories=2,
                  retries=101,beyond=1,nudges=1)
    require(all(total[k]==v for k,v in expected.items()),"player totals")
    return total


def negative_controls(sight,player):
    def reject(label,fn):
        try:fn()
        except ValueError:print("negative PASS",label)
        else:raise ValueError("missed "+label)
    trace,data,_=sight["sham"]
    q=deepcopy(next(q for q in trace["queries"] if not q.get("unqualified") and
                    any(v.get("decision")=="restore" for v in q["visits"])))
    frames={(r["frame"],r["game"],r["dt"]) for r in data}
    q["visits"][-1]["stackBytes"]+=1
    reject("visit depth",lambda:sight_query(q,trace["rooms"],frames))
    trace,_,_=player["bend"]
    m=deepcopy(next(m for m in trace["moves"] if any(q["gates"] for q in m["attempts"])))
    next(q for q in m["attempts"] if q["gates"])["gates"][0][-1]=1
    reject("child copy",lambda:check_move(m,trace["rooms"]))
    trace,_,_=player["through"]
    m=deepcopy(next(m for m in trace["moves"] if any("action" in c for c in m["checks"])))
    m["checks"][0]["action"]["factories"].reverse()
    reject("trigger order",lambda:check_move(m,trace["rooms"]))
    require(finite_sphere([0,0,0],[2,0,0],[6,4,0],5)>0 and
            finite_sphere([0,0,0],[6,0,0],[6,4,0],5)<0,"finite segment control")


def producer(win,args,archives,native):
    for p,digest in PINS.items():
        require(blob((win/p).read_bytes())==digest,"pinned Win64 file: "+p)
    tools=win/"tools/diagnostics/dosbox"
    tests=win/"tools/tests"
    for script,zipfile,previous in (("i5_sight",args.sight,[args.reactor,args.motion]),
                                    ("i5_path",args.player,[args.view,args.motion,args.factory])):
        subprocess.run([sys.executable,"-B",str(tools/(script+".py")),str(zipfile),"--previous",
                        *map(str,previous)],check=True)
        test=tests/("test_"+script+".py")
        subprocess.run([sys.executable,"-B",str(test),"--archive",str(zipfile)],check=True)
        subprocess.run([sys.executable,"-B",str(test)],check=True)
    if not native:return
    with TemporaryDirectory(prefix="i5-private-") as tmp:
        tmp=Path(tmp)
        core=win/"src/core"
        common=["g++","-std=c++17","-Wall","-Wextra","-Wpedantic","-Werror","-I",str(win/"src")]
        for script,srcs,opts in (("i5_replay",[core/(n+".cpp") for n in
                                              ("fixed_math","fixed_vector","d1_collision")],["-O2"]),
                                 ("i5_path_replay",sorted(win/p for p in PINS if p.startswith("src/core/")
                                                           and p.endswith(".cpp")),[])):
            exe=tmp/script
            subprocess.run([*common,*opts,str(tools/(script+".cpp")),*map(str,srcs),"-o",str(exe)],check=True)
            test=tests/("test_i5_sight.py" if script=="i5_replay" else "test_i5_path.py")
            subprocess.run([sys.executable,"-B",str(test),"--probe",str(exe)],check=True)
            payload=archives[0 if script=="i5_replay" else 1]["replay.txt"]
            r=subprocess.run([str(exe)],input=payload,capture_output=True)
            print(r.stdout.decode(),end="")
            require(r.returncode==(1 if script=="i5_replay" else 0),"unexpected strict native return")
            if script=="i5_replay":
                require(b"LOS 0 hit 18 point 0 room 2 sphere 0" in r.stdout,"strict native counts")
                r=subprocess.run([str(exe),"--lineage"],input=payload,capture_output=True)
                print(r.stdout.decode(),end="")
                require(r.returncode==0 and b"I5 PORT LINEAGE PASS" in r.stdout,"native lineage")
            else:require(b"I5 PLAYER PORT PASS" in r.stdout,"native player")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("sight","player","view","motion","factory","reactor","win-checkout"):
        parser.add_argument("--"+name,type=Path,required=True)
    parser.add_argument("--native",action="store_true")
    args=parser.parse_args()
    s,p,v,m,f,r=(archive_members(getattr(args,name),max_members=512) for name in
                 ("sight","player","view","motion","factory","reactor"))
    require(all(x["runtime.json"]==s["runtime.json"] and x["I0/RESULT.json"]==s["I0/RESULT.json"]
                for x in (p,v,m,f,r)),"I0 environment changed")
    result=json.loads(s["I0/RESULT.json"])
    require(result["historical_commit"]==HISTORICAL and result["baseline_sha256"]==PROGRAM,"I0 pin")
    require(all(s[k]==r[k] for k in ("COMPARE.SG0","BEFORE.SG2","AFTER.SG2","EASY.SG9")) and
            s["TURN.SG0"]==p["TURN.SG0"]==m["TURN.SG0"] and p["COMPARE.SG0"]==v["COMPARE.SG0"] and
            p["FACTORY.SG0"]==f["COMPARE.SG0"],"prior seed bytes")
    sight,sa,ss=verify_runs(s,SIGHT,"sight.json")
    player,pa,ps=verify_runs(p,PLAYER_ROUTES,"path.json")
    sight_check(sight)
    player_check(player)
    negative_controls(sight,player)
    print("I5 INDEPENDENT PASS",len(s)+len(p),"manifest payloads",36,"captures",
          sa+pa,"DGSS anchors",ss+ps,"positive steps",len(PINS),"Win64 files to verify",flush=True)
    producer(args.win_checkout.resolve(),args,(s,p),args.native)
    print("I5 ALL PASS")


if __name__=="__main__":
    main()
