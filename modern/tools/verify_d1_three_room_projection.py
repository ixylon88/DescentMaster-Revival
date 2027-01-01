#!/usr/bin/env python3
"""Independent, fail-closed logical validation of the synthetic A and P projections.

No native headers, executable, checkpoint validator or serialized-byte comparison
is used. The output is a research projection, not a savegame codec.
"""
import argparse
import re
from pathlib import Path

ONE = 65536
BOUNDS = {f"{s}{n}": (-(1 << (n - 1)), (1 << (n - 1)) - 1)
          if s == "i" else (0, (1 << n) - 1)
          for s in ("i", "u") for n in (8, 16, 32, 64)}
ANCHORS = ["first", "buffered"] + [f"tick{n}" for n in range(2, 41)]
EXPECTED = {("base", "unplayed"), ("outgoing", "unrelated"),
            ("untouched", "tick40"), ("reused", "first")}
EXPECTED |= {(lane, a) for lane in ("control", "cold", "warm", "repeat")
             for a in ANCHORS}
EXPECTED |= {("reload", a) for a in ANCHORS[2:]}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def itinerary(profile):
    anchors = ANCHORS if profile == "A" else ["first", "cue-consumed", *ANCHORS[1:]]
    keys = EXPECTED if profile == "A" else EXPECTED | {
        (lane, "cue-consumed") for lane in ("control","cold","warm","repeat","reload")}
    return anchors, keys


def read_fields(stream):
    """Read one bounded snapshot body; shared by the independent readback checker."""
    rows = {}
    while True:
        line = stream.readline()
        if line == "END\n":
            break
        parts = line.rstrip("\n").split("\t")
        require(len(parts) == 4 and parts[0] == "F" and line.endswith("\n"), "field row")
        _, field, typ, val = parts
        require(re.fullmatch(r"[a-zA-Z0-9_]+(?:\.[a-zA-Z0-9_]+)*", field)
                and field not in rows and len(rows) < 4096, f"invalid/duplicate field {field}")
        if typ in BOUNDS:
            require(re.fullmatch(r"0|-?[1-9][0-9]{0,19}", val), f"{field}: integer syntax")
            val = int(val)
            require(BOUNDS[typ][0] <= val <= BOUNDS[typ][1], f"{field}: width")
        elif typ == "bool":
            require(val in ("true", "false"), f"{field}: boolean syntax")
            val = val == "true"
        else:
            require(typ in ("enum", "robot-ref", "owner") and re.fullmatch(r"[A-Za-z0-9:]+", val), f"{field}: type")
        rows[field] = (typ, val)
    return rows


def parse(path, profile="A"):
    _, expected = itinerary(profile)
    require(path.stat().st_size <= 64 * 1024 * 1024, "projection too large")
    result = {}
    with path.open(encoding="ascii", newline="") as stream:
        require(stream.readline() == "D1-NATIVE-PROJECTION\t1\n", "header")
        while True:
            line = stream.readline()
            if line == "DONE\n":
                require(not stream.read(1), "data after DONE")
                break
            parts = line.rstrip("\n").split("\t")
            require(len(parts) == 3 and parts[0] == "SNAP" and line.endswith("\n"), "snapshot header")
            key = tuple(parts[1:])
            require(key in expected and key not in result, f"unexpected or duplicate snapshot {key}")
            rows = read_fields(stream)
            result[key] = rows
    require(result.keys() == expected, "missing snapshot")
    return result


class Fields:
    def __init__(self, rows):
        self.rows = dict(rows)

    def get(self, p, typ, lo=None, hi=None, eq=None):
        require(p in self.rows, f"missing {p}")
        t, v = self.rows.pop(p)
        require(t == typ, f"{p}: expected {typ}, got {t}")
        if lo is not None:
            require(lo <= v <= hi, f"{p}: range {v} not in [{lo}, {hi}]")
        if eq is not None:
            require(v == eq, f"{p}: expected {eq}, got {v}")
        return v

    def n(self, p, typ="i32", lo=None, hi=None, eq=None):
        return self.get(p, typ, lo, hi, eq)

    def b(self, p, eq=None):
        return self.get(p, "bool", eq=eq)

    def e(self, p, vals, typ="enum"):
        v = self.get(p, typ)
        require(v in vals.split(), f"{p}: invalid {v}")
        return v

    def c(self, p, maximum, eq=None):
        return self.n(p + ".count", "u32", 0, maximum, eq)

    def arr(self, p, size, typ="i32", lo=None, hi=None):
        return [self.n(f"{p}.{i}", typ, lo, hi) for i in range(size)]

    def mat(self, p, size=3, width=3, typ="i32", lo=None, hi=None):
        return [self.arr(f"{p}.{i}", width, typ, lo, hi) for i in range(size)]

    def orientation(self, p):
        m = self.mat(p, lo=-2*ONE, hi=2*ONE)
        for col in m:
            require(9*ONE*ONE <= 10*sum(x*x for x in col) <= 11*ONE*ONE, f"{p}: basis length")
        for i in range(3):
            for j in range(i):
                require(abs(sum(a*b for a, b in zip(m[i], m[j]))) <= ONE*ONE//10, f"{p}: orthogonality")
        return m

    def motion(self, p):
        pos = self.arr(p+".position", 3)
        self.arr(p+".velocity", 3)
        self.arr(p+".rotational_velocity", 3)
        self.orientation(p+".orientation")
        self.n(p+".turnroll", "i16")
        seg = self.n(p+".segment", "i32", 0, 2)
        contained(pos, seg, p)
        return pos, seg

    def player(self, p, entry=False, flags=0):
        for k in ("energy", "shields"):
            self.n(p+"."+k, lo=0, hi=100*ONE, eq=100*ONE if entry else None)
        for k, t, v in (("flags","u32",flags),("lives","u8",3),("signature","u32",0),
                        ("total_kills","u32",0),("score","i32",0),("hostages_on_board","u8",0),
                        ("cloak_time","i64",0),("invulnerable_time","i64",0)):
            self.n(p+"."+k, t, eq=v)
        for k in ("dead", "ghost", "endlevel"):
            self.b(p+"."+k, False)
        q=p+".inventory"
        for k,v in (("primary_flags",1),("secondary_flags",3),("laser_level",0),("primary",0)):
            self.n(q+"."+k,"u8",eq=v)
        require(self.arr(q+".primary_ammo",5,"u16")==[0]*5, "primary ammo")
        a=self.arr(q+".secondary_ammo",5,"u16")
        require(a[0]==6 and a[1] in (0,1,2) and a[2:]==[0]*3, "secondary ammo")
        selection=self.n(q+".secondary","u8",0,1,1 if entry else None)
        require(not entry or a[1]==2, "entry ammunition")
        return selection

    def finish(self):
        require(not self.rows, f"unrecognized fields: {list(self.rows)[:8]}")


def contained(pos, seg, p):
    require(abs(pos[0]) <= 20*ONE and abs(pos[1]) <= 20*ONE
            and (40*seg-20)*ONE <= pos[2] <= (40*seg+20)*ONE, f"{p}: point outside room")


def validate(rows, n, profile="A"):
    f = Fields(rows)
    f.e("recipe.profile", profile)
    f.n("recipe.radius", eq=ONE)
    start, segment = f.motion("recipe.start")
    require(start == [0,0,0] and segment == 0, "recipe start")
    for k in ("velocity", "rotational_velocity"):
        require(all(rows[f"recipe.start.{k}.{i}"][1] == 0 for i in range(3)), "recipe start velocity")
    require(rows["recipe.start.turnroll"][1] == 0 and
            all(rows[f"recipe.start.orientation.{i}.{j}"][1] == (ONE if i == j else 0)
                for i in range(3) for j in range(3)), "recipe start orientation")
    for p,v in (("mass",3*ONE),("drag",ONE//16),("max_thrust",12*ONE),
                ("max_rotthrust",ONE//4),("wiggle",ONE//32)):
        f.n("recipe.ship."+p,eq=v)
    f.n("recipe.appearance_duration",eq=ONE)
    f.n("recipe.appearance_sound",eq=73)
    require(f.mat("recipe.guns",8,3) == [
        [-ONE,0,ONE],[ONE,0,ONE],[-2*ONE,0,ONE],[2*ONE,0,ONE],
        [-ONE,-ONE//2,ONE],[ONE,-ONE//2,ONE],[ONE//2,-(ONE//3),2*ONE],[0,0,0]], "gun recipe")
    for p in [f"recipe.laser.{i}" for i in range(4)]+["recipe.concussion","recipe.homing","recipe.flare"]:
        values = dict(energy=2*ONE,wait=ONE//4,radius=ONE//4,length=2*ONE,lifetime=2*ONE,
                      impact_size=ONE,damage_radius=0,drag=0,mass=ONE,flash_sound=-1,
                      wall_sound=-1,light=0,impact_clip=0)
        level=int(p[-1]) if p.startswith("recipe.laser.") else 0
        speed=[(40+10*level)*ONE]*5; strength=[(10+level)*ONE]*5; ammo=0
        if p in ("recipe.concussion","recipe.homing"):
            values.update(energy=0,wait=ONE//2,lifetime=4*ONE,impact_size=2*ONE,
                          damage_radius=26*ONE,impact_clip=2)
            speed=[(48+4*i)*ONE for i in range(5)]; strength=[(12+i)*ONE for i in range(5)]; ammo=1
        elif p=="recipe.flare":
            values.update(energy=ONE,light=3*ONE)
        for k, val in values.items():
            f.n(p+"."+k,eq=val)
        require(f.arr(p+".speed",5)==speed and f.arr(p+".strength",5)==strength, f"{p}: recipe")
        f.n(p+".fire_count","u32",eq=1); f.n(p+".ammo_usage","u32",eq=ammo)
    for p in ("other_weapons","wall_adapter","death_active","finished","failed_escape"):
        f.b("gate."+p,False)
    require(f.arr("gate.exit_motion",3)==[0]*3,"exit motion")
    f.b("gate.robot_ai",True)
    for p in ("pending_births","pending_item_drops","pending_kills","matcen_pending","ship_debris","ship_flashes"):
        f.c("gate."+p,0)
    f.n("gate.lava_random","u32",eq=1); f.n("gate.last_lava_hiss","i64",eq=0)
    f.n("flight.segments","u32",eq=3); f.n("flight.difficulty","u32",eq=2)
    f.b("flight.auto_level",False); f.motion("flight.ship")
    f.n("flight.ticks","u64",eq=n); f.n("flight.remainder","u64",0,999999999)
    f.n("flight.pitch",lo=-546,hi=546); f.n("flight.heading",lo=-1093,hi=1093)
    f.n("flight.cruise",lo=0,hi=100)
    for p in ("fire","secondary","flare"):
        f.b("flight."+p)
    f.n("flight.drops","u32",eq=0)
    f.player("flight.entry",True); secondary=f.player("flight.pilot",flags=2 if profile=="P" and n else 0)
    for p in ("doors","triggers","effects"):
        f.b("flight."+p+".present",False)
    f.n("flight.debris_limit","u32",eq=15); f.b("flight.animated_pickups",False)
    f.arr("palette.palette",3,lo=-30,hi=30)
    if f.b("palette.mixed.present"):
        f.arr("palette.mixed",3,lo=-30,hi=30)
    f.n("palette.pickup_random","u32"); f.b("palette.pending_fusion_draw",False)
    f.n("feedback.added"); f.n("feedback.score_time",lo=0,hi=4*ONE)
    f.n("feedback.message_time",lo=0,hi=3*ONE)
    for i in range(f.c("feedback.messages",3)):
        p=f"feedback.messages.{i}"
        f.n(p+".id","u32"); f.b(p+".used"); f.n(p+".value")
        f.e(p+".kind","Powerup Hostage PrimarySelection SecondarySelection NoAmmo NoPrimary CockpitHint")
    f.arr("feedback.sounds",f.c("feedback.sounds",350),lo=0,hi=2**31-1)
    for i in range(f.c("feedback.selections",350)):
        p=f"feedback.selections.{i}"; f.n(p+".id",lo=153,hi=156); f.b(p+".restart")
    if profile=="P":
        f.n("items.placed","u32",eq=2)
        f.c("items.removed",2,eq=int(n>0))
        if n:
            f.n("items.removed.0.slot","u32",eq=0)
            f.n("items.removed.0.id","u32",eq=4)
            f.e("items.removed.0.kind","Powerup")
        for i in range(2):
            q=f"recipe.pickups.{i}"; r=f"derived.pickups.{i}"
            pos=[0,0,i*80*ONE]; present=i==1 or not n
            f.n(q+".id","u32",eq=4+i); f.e(q+".kind","Powerup")
            f.n(q+".count",eq=1); require(f.arr(q+".position",3)==pos,"fixed pickup position")
            f.n(q+".segment",eq=2*i); f.n(q+".radius",eq=ONE); f.b(q+".active",True)
            f.n(q+".sound",eq=74+i)
            f.b(r+".present",present); f.b(r+".active",present)
            require(f.arr(r+".position",3)==pos,"pickup position changed")
            f.n(r+".segment",eq=2*i); f.n(r+".radius",eq=ONE); f.n(r+".id","u32",eq=4+i)
    else:
        f.n("items.placed","u32",eq=0); f.c("items.removed",0)
    f.b("items.last_rescue.present",False)
    f.n("items.slots","u32",eq=0); f.n("items.equipment_random","u32"); f.c("items.live",0)
    p="launcher"
    f.n(p+".level_slots","u32",eq=2)
    for k in ("clock.next","clock.last","next_flare","next_missile"):
        f.n(p+"."+k,"i64")
    f.n(p+".offset"); f.n(p+".primary","u32",eq=0); f.n(p+".secondary","u32",eq=secondary)
    f.n(p+".side_port","u32"); f.n(p+".frame","u32")
    for k in ("spread_horizontal","proximity","smart","mega"):
        f.b(p+"."+k,False)
    frontier=f.n(p+".shot_sequence","u64"); f.n(p+".pending_warning","u64",0,frontier)
    for k in ("weapon","pursuit","item","offspring","path","robot","claw","alert"):
        f.n(p+"."+k+"_random","u32")
    f.n(p+".cloak.random","u32"); f.b(p+".cloak.active.present",False)
    f.n(p+".agitation","u32",0,100); f.b(p+".robot_fire",True)
    pending=f.n(p+".pending_alerts","u32",0,64)
    rooms=[]
    for i in range(f.c(p+".alerts",3)):
        q=f"{p}.alerts.{i}"; rooms.append(f.n(q+".room","u32",0,2)); f.e(q+".strength","Shot Wall Contact Hit")
    require(rooms==sorted(set(rooms)) and bool(pending)==bool(rooms),"alert order/count")
    for i in range(8):
        q=f"{p}.muzzle_lights.{i}"; pos=f.arr(q+".position",3)
        seg=f.n(q+".segment",lo=-1,hi=2); remaining=f.n(q+".remaining",lo=0,hi=ONE//3)
        if remaining:
            require(seg>=0,"active light without room"); contained(pos,seg,q)
    f.n(p+".next_muzzle_light","u32",0,7)
    used=[]; shots=[]
    bolt_count=f.c(p+".bolts",128)
    for i in range(bolt_count):
        q=f"{p}.bolts.{i}"; pos=f.arr(q+".position",3); f.arr(q+".velocity",3); f.orientation(q+".orientation")
        life=f.n(q+".life",lo=0,hi=10*ONE); f.n(q+".radius",lo=0,hi=20*ONE)
        seg=f.n(q+".segment",lo=0,hi=2); contained(pos,seg,q)
        f.n(q+".level","u32",eq=0); weapon=f.e(q+".weapon","Laser Concussion Homing Flare")
        f.n(q+".damage_multiplier"); used.append(f.n(q+".slot","u32",0,255))
        for k in ("goal","tracking","last_hit"):
            f.e(q+"."+k,"none placed:1","robot-ref")
        f.n(q+".age",lo=0,hi=10*ONE); f.b(q+".bouncing")
        f.n(q+".shields"); f.e(q+".owner_robot","pilot","owner")
        f.n(q+".pilot_distance",eq=-1); f.b(q+".silent")
        room=f.n(q+".stuck_segment",lo=-1,hi=2); side=f.n(q+".stuck_side",lo=-1,hi=5)
        if side==-1:
            require(room==-1,"unattached bolt names a wall")
        else:
            require(weapon=="Flare" and (room>=0 or life<=ONE//4),"invalid attachment")
            if room>=0:
                require((side!=4 or room==2) and (side!=5 or room==0),"portal cannot be attachment")
        shots.append(f.n(q+".pilot_shot","u64",1,frontier))
    require(shots==sorted(set(shots)) and len(used)==len(set(used)),"projectile identity")
    f.c(p+".impacts",0); f.b(p+".fusion.present",False); f.b(p+".reactor.present",False)
    free=f.arr(p+".free_slots",f.c(p+".free_slots",256,256-bolt_count),"u32",0,255)
    require(len(set(free+used))==256,"pool partition")
    f.c(p+".targets",1,1)
    q=p+".targets.1"; f.n(q+".slot","u32",eq=1); f.n(q+".segment",eq=2)
    require(f.arr(q+".position",3)==[6*ONE,0,79*ONE],"placed target position")
    for k in ("type","mounts","weapon"):
        f.n(q+"."+k,"u32",eq=0)
    f.e(q+".behavior","None"); f.b(q+".animated",False); f.b(q+".movable",False)
    f.n(q+".shields",lo=0,hi=1000*ONE)
    robotpos,robotseg=f.motion(q+".motion")
    q+=".awareness"; f.e(q+".intent","Idle Watch Approach Circle Retreat Search Flee FollowPath Evade")
    r=q+".path"; count=f.n(r+".count",lo=0,hi=31)
    f.n(r+".index",lo=0,hi=max(0,count-1)); require(f.n(r+".direction") in (-1,1),"path direction")
    require(f.n(r+".submode") in (-1,0,255),"path submode")
    segments=f.arr(r+".segments",31); points=f.mat(r+".points",31,3)
    for seg,pos in zip(segments[:count],points[:count]):
        require(0<=seg<=2,"active path room"); contained(pos,seg,r)
    f.e(q+".pursuit","Direct Follow Still OpenDoor")
    f.n(q+".goal_side",lo=-1,hi=5)
    for k in ("visibility","previous_visibility"):
        f.n(q+"."+k,lo=0,hi=2)
    f.n(q+".since_check",lo=-1639,hi=2*ONE); f.n(q+".memory",lo=0,hi=8*ONE)
    f.n(q+".alert",lo=0,hi=3*ONE); f.arr(q+".last_seen",3)
    f.n(q+".skip","u32",0,2); f.b(q+".pursuing"); f.n(q+".danger_shot","u64",0,frontier)
    f.n(q+".next_fire",lo=-9*ONE,hi=5*ONE); f.n(q+".gun","u32",eq=0); f.n(q+".rapid","u32",eq=0)
    f.e(q+".stimulus","None Shot Wall Contact Hit")
    q=p+".targets.1.joints"
    for k in ("angles","goals","rates"):
        f.mat(q+"."+k,10,3,"i16")
    for k in ("current","goal"):
        f.e(q+"."+k,"Rest Search Lock Flinch Fire Recoil")
    for k in ("bosses","generated","deaths","factories.changed","debris.pieces"):
        f.c(p+"."+k,0)
    f.n(p+".factories.count","u32",eq=0); f.n(p+".factories.duration",eq=0)
    f.n(p+".factories.random","u32"); f.n(p+".debris.random","u32",eq=1)
    drawn=[f.e(f"{p}.rendered.drawn.{i}","placed:1","robot-ref") for i in range(f.c(p+".rendered.drawn",1))]
    candidates=[f.e(f"{p}.rendered.candidates.{i}","placed:1","robot-ref") for i in range(f.c(p+".rendered.candidates",1))]
    require(drawn[:len(candidates)]==candidates,"rendered prefix")
    f.n(p+".warning.distance",eq=-1); f.n(p+".warning.elapsed",lo=0,hi=ONE); f.b(p+".warning.pending",False)
    q=p+".appearance"; f.arr(q+".position",3); f.n(q+".remaining",lo=0,hi=ONE)
    for k in ("left","right"):
        f.n(q+"."+k,lo=0,hi=ONE)
    f.n(q+".segment",lo=-1,hi=2); f.b(p+".appearance_sound_pending")
    for i in range(f.c(p+".sounds",128)):
        q=f"{p}.sounds.{i}"; f.n(q+".id",lo=0,hi=2**31-1); f.n(q+".segment",lo=-1,hi=2)
        f.arr(q+".position",3)
        for k in ("left","right"):
            f.n(q+"."+k,lo=0,hi=ONE)
        f.e(q+".cue","Weapon RobotHit RobotDeath PilotHit Contact Claw Wall DoorOpen DoorClose Monitor Lava ShipExplosion ShipFireball")
    f.c(p+".wall_sounds",0)
    for k in ("flight_time","pickup_time"):
        f.n("derived."+k,"i64",eq=n*ONE//60)
    f.n("derived.used_slots","u32",eq=bolt_count); f.c("derived.hulls",2,2)
    f.b("derived.hulls.0.active",False); f.b("derived.hulls.1.active",True)
    require(f.arr("derived.hulls.1.position",3)==robotpos,"derived hull position")
    f.n("derived.hulls.1.segment",eq=robotseg); f.n("derived.hulls.1.radius",eq=ONE//16)
    require(f.n("observation.pilot_radius") in (0,ONE),"pilot radius cache")
    f.finish()


def value(rows, key):
    return rows[key][1]


def logical(rows):
    # Derived projections are validated separately; the inventory owns selections.
    # Recipe/gates remain basis assertions, not delta operations.
    return {k:v for k,v in rows.items()
            if not k.startswith(("derived.","observation.","recipe.","gate."))
            and k not in ("launcher.primary","launcher.secondary")}


SEQUENCES = ("launcher.bolts", "launcher.free_slots", "launcher.alerts",
             "launcher.rendered.candidates", "launcher.rendered.drawn", "launcher.sounds",
             "feedback.messages", "feedback.sounds", "feedback.selections", "palette.mixed", "items.removed")


def group(rows, prefix):
    return {k:v for k,v in rows.items() if k.startswith(prefix+".")}


def anchors(rows):
    return {k for k in rows if k.startswith("flight.entry.") or k.endswith("_random") or k in (
        "flight.ticks","flight.remainder","launcher.frame","launcher.side_port",
        "launcher.shot_sequence","launcher.pending_warning","launcher.cloak.random",
        "launcher.factories.random","launcher.debris.random")}


def make_delta(base, state):
    base, state=logical(base),logical(state)
    collections={p:group(state,p) for p in SEQUENCES if group(state,p)!=group(base,p)}
    a=anchors(state)
    scalars={k:v for k,v in state.items() if (k in a or base.get(k)!=v)
             and not any(k.startswith(p+".") for p in SEQUENCES)}
    return scalars, collections


def rebuild(base, delta):
    """Abstract typed replacements only; no native construction or wire codec."""
    rows=logical(base)
    scalars,collections=delta
    require(anchors(rows) <= scalars.keys(),"missing explicit anchor")
    for k,v in scalars.items():
        require(k in rows and rows[k][0]==v[0] and not any(k.startswith(p+".") for p in SEQUENCES),
                "unknown, mistyped or illegally split replacement")
        rows[k]=v
    for p,new in collections.items():
        require(p in SEQUENCES and all(k.startswith(p+".") for k in new),"unknown sequence")
        require(p+".count" in new or p=="palette.mixed" and p+".present" in new,"incomplete sequence header")
        rows={k:v for k,v in rows.items() if not k.startswith(p+".")}
        rows.update(new)
    return rows


def tick_for(key):
    lane, anchor=key
    if lane=="base":
        return 0
    if lane=="outgoing":
        return 4
    return 1 if anchor in ("first","cue-consumed","buffered") else int(anchor[4:])


def validate_anchors(snapshots, profile="A"):
    def at(a, p, expected):
        require(value(snapshots["control",a],p)==expected,f"{a}: anchor {p}")
    for a in itinerary(profile)[0]:
        n=tick_for(("control",a))
        # Integer nanoseconds crossing tick boundary, with exact accumulated residue.
        remainder=200000000 if a in ("first","cue-consumed") else 999999980 if a=="buffered" else ((n*1000000000+59)//60)*60-n*1000000000
        at(a,"flight.remainder",remainder)
        at(a,"launcher.frame",n)
        at(a,"launcher.appearance_sound_pending",a=="first")
    for a, fields in {
        "first":{"flight.pilot.energy":98*ONE,"launcher.bolts.count":2,"launcher.rendered.candidates.count":1},
        "buffered":{"flight.secondary":True,"launcher.bolts.count":2},
        "tick2":{"flight.secondary":False,"flight.pilot.inventory.secondary_ammo.1":1,"launcher.bolts.count":3,
                 "launcher.bolts.2.weapon":"Homing","launcher.bolts.2.goal":"placed:1","launcher.side_port":1},
        "tick12":{"launcher.bolts.2.tracking":"placed:1"},
        "tick14":{"launcher.bolts.count":4,"launcher.bolts.3.weapon":"Flare"},
        "tick31":{"launcher.side_port":1},
        "tick40":{"flight.pilot.energy":94*ONE,"flight.pilot.inventory.secondary_ammo.1":0,
                  "launcher.bolts.count":8,"launcher.side_port":2}}.items():
        for p,v in fields.items():
            at(a,p,v)


def self_test(base, final, profile="A"):
    # Mutations are made to actual values, not separate toy fixtures.
    def reject(fun, name):
        try:
            fun()
        except ValueError:
            return
        raise ValueError(f"negative control accepted: {name}")
    def change(p,v):
        copy=dict(final); copy[p]=v; return copy
    def missing(p):
        copy=dict(final); del copy[p]; return copy
    for p,v in (
        ("unknown",("u32",0)), ("flight.ticks",("i32",40)),
        ("flight.remainder",("u64",1000000000)), ("launcher.bolts.2.goal",("robot-ref","placed:0")),
        ("launcher.bolts.0.owner_robot",("owner","placed:1")), ("launcher.free_slots.0",final["launcher.free_slots.1"]),
        ("derived.flight_time",("i64",0)), ("gate.lava_random",("u32",2)),
        ("recipe.laser.0.energy",("i32",0)), ("flight.secondary",("u8",0))):
        reject(lambda:validate(change(p,v),40,profile),p)
    reject(lambda:validate(missing("launcher.warning.elapsed"),40,profile),"missing quiet warning timer")
    # These are legal states in isolation, not continuations of the same state.
    swapped=dict(final)
    a,b="launcher.free_slots.0","launcher.free_slots.1"
    swapped[a],swapped[b]=swapped[b],swapped[a]
    validate(swapped,40,profile)
    require(logical(swapped)!=logical(final) and rebuild(base,make_delta(base,swapped))==logical(swapped),
            "free order not preserved")
    quiet=change("launcher.warning.elapsed",("i32",0))
    validate(quiet,40,profile)
    require(logical(quiet)!=logical(final) and rebuild(base,make_delta(base,quiet))==logical(quiet),
            "quiet timer not preserved")
    scalars,seq=make_delta(base,final)
    scalars=dict(scalars); del scalars["flight.ticks"]
    reject(lambda:rebuild(base,(scalars,seq)),"missing mandatory anchor")
    print("NEGATIVE/SENSITIVITY PASS: 12 rejected mutations; 2 legal but unequal states")


def pickup_membership(base, authority):
    """Derive membership from immutable placed definitions + canonical tombstones.
    Never collect an item during reconstruction or renumber an untouched placement.
    Strictly limited to the P recipe, not general save admission.
    """
    require(authority.get("items.placed")==("u32",2),"P placement extent")
    count=authority.get("items.removed.count")
    require(count in (("u32",0),("u32",1)),"P tombstone count")
    n=count[1]
    expected={"items.removed.count"}
    removed=set()
    for i in range(n):
        p=f"items.removed.{i}"
        slot=authority.get(p+".slot")
        require(slot==("u32",0),"non-blue or invalid tombstone slot in P")
        q=f"recipe.pickups.{slot[1]}"
        require(authority.get(p+".id")==base[q+".id"] and
                authority.get(p+".kind")==base[q+".kind"],"tombstone identity differs from basis")
        removed.add(slot[1])
        expected.update(p+"."+x for x in ("slot","id","kind"))
    require(set(group(authority,"items.removed"))==expected,"missing or extra tombstone leaf")
    require(authority.get("flight.pilot.flags")==("u32",2 if removed else 0),
            "P key ownership and tombstone disagree")
    derived={}
    for i in range(2):
        p=f"recipe.pickups.{i}"; q=f"derived.pickups.{i}"
        present=base[p+".active"][1] and i not in removed
        derived[q+".present"]=("bool",present)
        derived[q+".active"]=("bool",present)
        for k in ("id","segment","radius","position.0","position.1","position.2"):
            derived[q+"."+k]=base[p+"."+k]
    return derived


def pickup_phase(rows, key):
    """Independent 16.16 timing and private pickup RNG oracle for this flight."""
    n=tick_for(key); lane,anchor=key
    def at(p,v):
        require(value(rows,p)==v,f"{key}: {p} != {v}")
    def time(t):
        return t*ONE//60
    # In this no-combat-tint profile the underlying palette is always zero.
    for i in range(3):
        at(f"palette.palette.{i}",0)
    color=15 if n else 0
    mixed=bool(n); random=1
    for tick in range(2,n+1):
        if not mixed:
            break
        if color==0:
            mixed=False
        else:
            random=(1103515245*random+12345)%2**32
            dt=time(tick)-time(tick-1)
            color-=int((random//65536)%32768 < 8*dt)
    at("palette.pickup_random",random)
    at("palette.mixed.present",mixed)
    if mixed:
        for i,v in enumerate((0,0,color)):
            at(f"palette.mixed.{i}",v)
    pending=anchor=="first" # reused first has pending cue again
    at("feedback.sounds.count",int(pending))
    if pending:
        at("feedback.sounds.0",74)
    at("feedback.added",0)
    at("feedback.score_time",2*ONE if n else 0)
    # A key posts its HUD line after the first tick's message advance.
    # The later weapon selection posts before advance on tick 32.
    auto_switch=n>=32
    at("feedback.messages.count",int(n>0)+int(auto_switch))
    if n:
        at("feedback.messages.0.id",4); at("feedback.messages.0.kind","Powerup")
        at("feedback.messages.0.used",True); at("feedback.messages.0.value",0)
    if auto_switch:
        at("feedback.messages.1.id",0); at("feedback.messages.1.kind","SecondarySelection")
        at("feedback.messages.1.used",True); at("feedback.messages.1.value",0)
        at("feedback.selections.count",1); at("feedback.selections.0.id",154)
        at("feedback.selections.0.restart",True)
    else:
        at("feedback.selections.count",0)
    at("feedback.message_time",3*ONE-(time(n)-time(31 if auto_switch else 1)) if n else 0)


def pickup_controls(base, first, final):
    """Mutate actual P rows and abstract overlays; reject, never repair."""
    def reject(fun, name):
        try:
            fun()
        except ValueError:
            return
        raise ValueError(f"P negative accepted: {name}")
    def changed(rows,p,v):
        bad=dict(rows); bad[p]=v; return bad
    for p,v in (
        ("items.removed.0.slot",("u32",1)),("items.removed.0.slot",("u32",2)),
        ("items.removed.0.kind",("enum","Hostage")),("items.removed.0.id",("u32",5)),
        ("items.removed.count",("u32",2)),("items.placed",("u32",1)),
        ("flight.pilot.flags",("u32",0)),("derived.pickups.0.present",("bool",True)),
        ("derived.pickups.1.active",("bool",False)),("recipe.pickups.1.position.2",("i32",0)),
        ("recipe.pickups.0.sound",("i32",75)),("recipe.profile",("enum","A"))):
        reject(lambda:validate(changed(final,p,v),40,"P"),p)
    for p,v in (
        ("feedback.sounds.0",("i32",75)),("feedback.sounds.count",("u32",0)),
        ("palette.mixed.2",("i32",14)),("palette.pickup_random",("u32",2)),
        ("feedback.messages.0.id",("u32",5))):
        reject(lambda:pickup_phase(changed(first,p,v),("control","first")),p)
    def bad_overlay(change):
        scalars,seq=make_delta(base,final)
        change(scalars,seq)
        authority=rebuild(base,(scalars,seq))
        pickup_membership(base,authority)
    reject(lambda:bad_overlay(lambda s,q:q.pop("items.removed")),"missing removal operation")
    reject(lambda:bad_overlay(lambda s,q:q["items.removed"].pop("items.removed.0.kind")),"incomplete tombstone")
    reject(lambda:bad_overlay(lambda s,q:q["items.removed"].update({"items.removed.0.slot":("u32",1)})),"wrong placed identity")
    reject(lambda:bad_overlay(lambda s,q:s.update({"derived.pickups.0.active":("bool",True)})),"derived edit")
    reject(lambda:bad_overlay(lambda s,q:s.update({"recipe.pickups.0.id":("u32",5)})),"basis edit")
    reject(lambda:bad_overlay(lambda s,q:s.update({"flight.pilot.flags":("u32",0)})),"missing key flag")
    print("P NEGATIVE PASS: 17 field/phase mutations; 6 overlay mutations")


def paired_control(a, p):
    # Both profiles use identical inputs and compare all non-pickup owners.
    # Permit differences only in explicitly qualified pickup-specific fields.
    extras=("recipe.pickups.","derived.pickups.","items.removed.","feedback.","palette.mixed.")
    exceptions={"recipe.profile","items.placed","flight.pilot.flags","palette.pickup_random"}
    count=0
    for key,rows in a.items():
        other=p[key]
        different={k for k in rows.keys()|other.keys() if rows.get(k)!=other.get(k)}
        unexpected={k for k in different if k not in exceptions and not k.startswith(extras)}
        require(not unexpected,f"A/P unrelated state changed at {key}: {sorted(unexpected)}")
        count+=1
    print(f"A/P ISOLATION PASS: {count} paired snapshots, all non-pickup fields equal")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("projection",type=Path)
    parser.add_argument("--profile",choices=("A","P"),default="A")
    parser.add_argument("--control-a",type=Path,help="paired A trace, required for P")
    parser.add_argument("--previous-a",type=Path,help="optional exact previous A trace")
    args=parser.parse_args()
    require(args.profile=="A" or args.control_a is not None,"P requires paired A")
    require(not args.previous_a or args.profile=="A","previous A only valid for A")
    snapshots=parse(args.projection,args.profile)
    if args.previous_a:
        require(args.projection.read_bytes()==args.previous_a.read_bytes(),"previous A projection differs")
        print("PREVIOUS A PASS: byte-identical projection")
    rows_count=sum(map(len,snapshots.values()))
    base=snapshots["base","unplayed"]
    basis={k:v for k,v in base.items() if k.startswith(("recipe.","gate.","flight.entry."))}
    compared=cache_diffs=0
    for key,rows in snapshots.items():
        try:
            validate(rows,tick_for(key),args.profile)
            if args.profile=="P":
                pickup_phase(rows,key)
                require(pickup_membership(base,logical(rows))==group(rows,"derived.pickups"),"pickup membership")
            require(all(rows.get(k)==v for k,v in basis.items()),"basis changed")
            lane,a=key
            if lane not in ("base","outgoing","control"):
                control=snapshots["control",a]
                different={k for k in rows.keys()|control.keys() if rows.get(k)!=control.get(k)}
                require(not different-{"observation.pilot_radius"},f"continuation mismatch: {sorted(different)}")
                # Cold/warm/repeated restores reset the cache until first MoveRobots.
                restored=(lane in ("reload","reused") or a in ("first","cue-consumed","buffered")
                          )
                require(value(rows,"observation.pilot_radius")==(0 if restored else ONE),
                        "unexpected cache phase")
                cache_diffs+=bool(different); compared+=1
        except ValueError as exc:
            raise ValueError(f"{key}: {exc}") from exc
    validate_anchors(snapshots,args.profile)
    reconstructed=0
    delta_sizes=[]
    for a in itinerary(args.profile)[0]:
        state=snapshots["control",a]
        delta=make_delta(base,state)
        expected=logical(state)
        require(rebuild(base,delta)==expected and rebuild(base,delta)==expected,f"{a}: logical delta round trip")
        if args.profile=="P":
            require(pickup_membership(base,rebuild(base,delta))==group(state,"derived.pickups"),f"{a}: reconstructed membership")
        reconstructed+=1
        delta_sizes.append(len(delta[0])+sum(map(len,delta[1].values())))
    self_test(base,snapshots["control","tick40"],args.profile)
    if args.profile=="P":
        pickup_controls(base,snapshots["control","first"],snapshots["control","tick40"])
        control=parse(args.control_a)
        for key,rows in control.items():
            validate(rows,tick_for(key))
        paired_control(control,snapshots)
        print(f"P MEMBERSHIP/PALETTE/CUE PASS: {len(snapshots)} snapshots; {reconstructed} reconstructed placed-identity views")
    print(f"NATIVE FIELD VALIDATION PASS: {len(snapshots)} snapshots, {rows_count} typed field rows")
    print(f"CONTINUATION PASS: {compared} comparisons; {cache_diffs} pilot-radius cache-only differences")
    print(f"LOGICAL DIFF MODEL PASS: {reconstructed} control anchors; {min(delta_sizes)}..{max(delta_sizes)} explicit field rows per overlay")
    print("No native restore from overlay, disk codec, editor write path, or actual game assets tested.")


if __name__=="__main__":
    main()
