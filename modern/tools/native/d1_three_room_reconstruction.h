// Role = Diagnostic tool
// Origin = Project. Explicit inverse of the reviewed A/P logical field contract.
// Included only by the isolated research probe. Not a game file reader or
// production restore path. All recipient owners originate in a new recipe.
#pragma once
#include <charconv>
#include <filesystem>
#include <fstream>
#include <utility>
#include <string_view>

namespace reconstruction {
using namespace descent;
using namespace gameplay;
using namespace physics;
using namespace math;
using projection::Rows;

[[noreturn]] inline void invalid(const std::string& why) {
    throw std::invalid_argument("reconstruction: "+why);
}
inline void check(bool valid,const std::string& why) {
    if (!valid) invalid(why);
}

struct In {
    Rows fields;
    std::string take(const std::string& key,const char* type) {
        const auto it=fields.find(key);
        if (it==fields.end() || it->second.first!=type) invalid("missing or mistyped "+key);
        auto val=std::move(it->second.second);
        fields.erase(it);
        return val;
    }
    template<class T> void num(const std::string& key,const char* type,T& target) {
        static_assert(std::is_integral_v<T> && !std::is_same_v<T,bool>);
        const auto v=take(key,type);
        const std::string_view tag(type);
        if (tag=="i16" || tag=="i32" || tag=="i64") {
            std::int64_t n=0;
            const auto result=std::from_chars(v.data(),v.data()+v.size(),n);
            check(result.ec==std::errc{} && result.ptr==v.data()+v.size() && std::to_string(n)==v,key+" integer syntax");
            const auto min=tag=="i16" ? INT16_MIN : tag=="i32" ? INT32_MIN : INT64_MIN;
            const auto max=tag=="i16" ? INT16_MAX : tag=="i32" ? INT32_MAX : INT64_MAX;
            check(n>=min && n<=max && std::in_range<T>(n),key+" signed width");
            target=static_cast<T>(n);
        } else {
            check(tag=="u8" || tag=="u16" || tag=="u32" || tag=="u64",key+" numeric tag");
            std::uint64_t n=0;
            const auto result=std::from_chars(v.data(),v.data()+v.size(),n);
            check(result.ec==std::errc{} && result.ptr==v.data()+v.size() && std::to_string(n)==v,key+" integer syntax");
            const std::uint64_t max=tag=="u8" ? UINT8_MAX : tag=="u16" ? UINT16_MAX : tag=="u32" ? UINT32_MAX : UINT64_MAX;
            check(n<=max && std::in_range<T>(n),key+" unsigned width");
            target=static_cast<T>(n);
        }
    }
    template<class T> void expect(const std::string& key,const char* tag,T expected) {
        T val{}; num(key,tag,val); check(val==expected,"fixed "+key);
    }
    void boolean(const std::string& key,bool& out) {
        const auto val=take(key,"bool");
        check(val=="true" || val=="false",key+" boolean syntax");
        out=val=="true";
    }
    void fixed_bool(const std::string& key,bool expected) {
        bool val=false; boolean(key,val); check(val==expected,"fixed "+key);
    }
    template<class T> void symbol(const std::string& key,T& out,
                                  std::initializer_list<std::pair<std::string_view,T>> choices) {
        auto val=take(key,"enum");
        for (const auto& [name,code]:choices) if (name==val) { out=code; return; }
        invalid("unknown "+key+" symbol");
    }
    void ref(const std::string& key,int& out) {
        auto val=take(key,"robot-ref");
        if (val=="none") out=-1;
        else if (val=="placed:1") out=1;
        else invalid("invalid robot identity "+key);
    }
    unsigned count(const std::string& p,unsigned max) {
        unsigned n=0; num(p+".count","u32",n); check(n<=max,p+" count"); return n;
    }
    void empty(const std::string& key) { check(count(key,0)==0,key); }
    template<class A> void array(const std::string& p,const char* type,A& x) {
        for (std::size_t i=0;i<x.size();++i) num(p+"."+std::to_string(i),type,x[i]);
    }
    template<class A> void matrix(const std::string& p,const char* type,A& x) {
        for (std::size_t i=0;i<x.size();++i) array(p+"."+std::to_string(i),type,x[i]);
    }
    void vec(const std::string& p,FixedVector& x) { array(p,"i32",x); }
    void mat(const std::string& p,FixedMatrix& x) { matrix(p,"i32",x); }
    void finish() const { if (!fields.empty()) invalid("unexpected field "+fields.begin()->first); }
};

#define N(member,type) in.num(p+"." #member,type,x.member)
#define B(member) in.boolean(p+"." #member,x.member)
#define V(member) in.vec(p+"." #member,x.member)
#define M(member) in.mat(p+"." #member,x.member)
void motion(In& in,const std::string& p,FlightState& x) {
    V(position);V(velocity);V(rotational_velocity);M(orientation);N(turnroll,"i16");N(segment,"i32");
}
void inventory(In& in,const std::string& p,WeaponInventory& x) {
    N(primary_flags,"u8");N(secondary_flags,"u8");N(laser_level,"u8");
    in.array(p+".primary_ammo","u16",x.primary_ammo);
    in.array(p+".secondary_ammo","u16",x.secondary_ammo);
    N(primary,"u8");N(secondary,"u8");
}
void player(In& in,const std::string& p,PlayerResources& x) {
    N(energy,"i32");N(shields,"i32");N(flags,"u32");N(lives,"u8");
    B(dead);B(ghost);B(endlevel);inventory(in,p+".inventory",x.inventory);
    N(cloak_time,"i64");N(invulnerable_time,"i64");N(signature,"u32");
    N(total_kills,"u32");N(score,"i32");N(hostages_on_board,"u8");
}
void route(In& in,const std::string& p,RobotPath& x) {
    N(count,"i32");N(index,"i32");N(direction,"i32");N(submode,"i32");
    in.array(p+".segments","i32",x.segments);in.matrix(p+".points","i32",x.points);
}
void alert(In& in,const std::string& p,RobotAlert& a) {
    in.symbol(p,a,{{"None",RobotAlert::None},{"Shot",RobotAlert::Shot},{"Wall",RobotAlert::Wall},
                   {"Contact",RobotAlert::Contact},{"Hit",RobotAlert::Hit}});
}
void pickup(In& in,const std::string& p,PickupKind& a) {
    in.symbol(p,a,{{"Powerup",PickupKind::Powerup},{"SecondarySelection",PickupKind::SecondarySelection}});
}
void awareness(In& in,const std::string& p,RobotAwareness& x) {
    in.symbol(p+".intent",x.intent,{{"Idle",RobotIntent::Idle},{"Watch",RobotIntent::Watch},
        {"Approach",RobotIntent::Approach},{"Circle",RobotIntent::Circle},{"Retreat",RobotIntent::Retreat},
        {"Search",RobotIntent::Search},{"Flee",RobotIntent::Flee},{"FollowPath",RobotIntent::FollowPath},{"Evade",RobotIntent::Evade}});
    route(in,p+".path",x.path);
    in.symbol(p+".pursuit",x.pursuit,{{"Direct",PursuitMode::Direct},{"Follow",PursuitMode::Follow},
                                    {"Still",PursuitMode::Still},{"OpenDoor",PursuitMode::OpenDoor}});
    N(goal_side,"i32");N(visibility,"i32");N(previous_visibility,"i32");
    N(since_check,"i32");N(memory,"i32");N(alert,"i32");V(last_seen);N(skip,"u32");
    B(pursuing);N(danger_shot,"u64");N(next_fire,"i32");N(gun,"u32");N(rapid,"u32");
    alert(in,p+".stimulus",x.stimulus);
}
void action(In& in,const std::string& p,RobotAction& x) {
    in.symbol(p,x,{{"Rest",RobotAction::Rest},{"Search",RobotAction::Search},{"Lock",RobotAction::Lock},
                  {"Flinch",RobotAction::Flinch},{"Fire",RobotAction::Fire},{"Recoil",RobotAction::Recoil}});
}
void joints(In& in,const std::string& p,RobotJoints& x) {
    in.matrix(p+".angles","i16",x.angles);in.matrix(p+".goals","i16",x.goals);
    in.matrix(p+".rates","i16",x.rates);action(in,p+".current",x.current);action(in,p+".goal",x.goal);
}
void robot(In& in,const std::string& p,LevelRobot& x) {
    // All placement metadata belongs to the registered fresh fixture.
    in.expect(p+".slot","u32",x.slot);in.expect(p+".segment","i32",x.segment);
    FixedVector placement{};in.vec(p+".position",placement);check(placement==x.position,"robot placement");
    in.expect(p+".type","u32",x.type);
    check(in.take(p+".behavior","enum")=="None" && x.behavior==RobotBehavior::None,"robot behavior");
    in.expect(p+".mounts","u32",x.mounts);in.expect(p+".weapon","u32",x.weapon);
    in.fixed_bool(p+".animated",x.animated);in.fixed_bool(p+".movable",x.movable);
    N(shields,"i32");motion(in,p+".motion",x.motion);awareness(in,p+".awareness",x.awareness);
    joints(in,p+".joints",x.joints);
}
void bolt(In& in,const std::string& p,LaserBolt& x) {
    V(position);V(velocity);M(orientation);N(life,"i32");N(radius,"i32");N(segment,"i32");
    N(level,"u32");
    in.symbol(p+".weapon",x.weapon,{{"Laser",WeaponKind::Laser},{"Homing",WeaponKind::Homing},
                                    {"Concussion",WeaponKind::Concussion},{"Flare",WeaponKind::Flare}});
    N(damage_multiplier,"i32");N(slot,"u32");in.ref(p+".goal",x.goal);in.ref(p+".tracking",x.tracking);
    N(age,"i32");B(bouncing);in.ref(p+".last_hit",x.last_hit);N(shields,"i32");
    check(in.take(p+".owner_robot","owner")=="pilot","projectile owner");x.owner_robot=-1;
    N(pilot_distance,"i32");B(silent);N(stuck_segment,"i32");N(stuck_side,"i32");N(pilot_shot,"u64");
}
void light(In& in,const std::string& p,MuzzleLight& x) { V(position);N(segment,"i32");N(remaining,"i32"); }
void sound(In& in,const std::string& p,CombatSound& x) {
    N(id,"i32");N(segment,"i32");V(position);N(left,"i32");N(right,"i32");
    in.symbol(p+".cue",x.cue,{{"Weapon",CombatCue::Weapon},{"RobotHit",CombatCue::RobotHit},
        {"RobotDeath",CombatCue::RobotDeath},{"PilotHit",CombatCue::PilotHit},{"Contact",CombatCue::Contact},
        {"Claw",CombatCue::Claw},{"Wall",CombatCue::Wall},{"DoorOpen",CombatCue::DoorOpen},
        {"DoorClose",CombatCue::DoorClose},{"Monitor",CombatCue::Monitor},{"Lava",CombatCue::Lava},
        {"ShipExplosion",CombatCue::ShipExplosion},{"ShipFireball",CombatCue::ShipFireball}});
}
void appearance(In& in,const std::string& p,PlayerAppearance& x) {
    V(position);N(remaining,"i32");N(left,"i32");N(right,"i32");N(segment,"i32");
}
void feedback(In& in,const std::string& p,FeedbackCheckpoint& x) {
    N(added,"i32");N(score_time,"i32");N(message_time,"i32");
    x.messages.resize(in.count(p+".messages",3));
    for (std::size_t i=0;i<x.messages.size();++i) {
        auto& m=x.messages[i];const auto q=p+".messages."+std::to_string(i);
        in.num(q+".id","u32",m.id);in.boolean(q+".used",m.used);in.num(q+".value","i32",m.value);pickup(in,q+".kind",m.kind);
    }
    x.sounds.resize(in.count(p+".sounds",350));in.array(p+".sounds","i32",x.sounds);
    x.selections.resize(in.count(p+".selections",350));
    for (std::size_t i=0;i<x.selections.size();++i) {
        auto& m=x.selections[i];const auto q=p+".selections."+std::to_string(i);
        in.num(q+".id","i32",m.id);in.boolean(q+".restart",m.restart);
    }
}
#undef N
#undef B
#undef V
#undef M

// Read an exact bounded research interchange. Every record must subsequently
// exhaust its fields in the typed adapter. Duplicate keys are rejected here.
using Record=std::pair<std::string,Rows>;
std::vector<std::string> phases(bool p) {
    std::vector<std::string> result{"first"};
    if (p) result.push_back("cue-consumed");
    result.push_back("buffered");
    for (unsigned n=2;n<=40;++n) result.push_back("tick"+std::to_string(n));
    return result;
}
std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> parts;std::size_t start=0;
    for (;;) {
        const auto end=line.find('\t',start);
        parts.push_back(line.substr(start,end==std::string::npos ? end : end-start));
        if (end==std::string::npos) return parts;
        start=end+1;
    }
}
std::vector<Record> read(std::istream& f,bool p) {
    std::string line;
    const auto get=[&] {
        check(bool(std::getline(f,line)) && line.size()<=256,"missing/oversized line");
        return line;
    };
    check(get()==std::string("D1-RECONSTRUCT\t1\t")+(p?"P":"A"),"wrong profile or version");
    std::vector<Record> result;
    for (const auto& phase:phases(p)) {
        check(get()=="SNAP\t"+phase,"missing or reordered anchor");
        Rows rows;
        while (get()!="END") {
            const auto v=split(line);
            check(v.size()==4 && v[0]=="F" && !v[1].empty() && rows.size()<4096,"invalid field row");
            check(rows.emplace(v[1],projection::Field(v[2],v[3])).second,"duplicate field "+v[1]);
        }
        result.emplace_back(phase,std::move(rows));
    }
    check(get()=="DONE" && f.peek()==std::char_traits<char>::eof(),"extra records");
    return result;
}

Rows authority(Rows rows) {
    for (auto it=rows.begin();it!=rows.end();) {
        const auto& k=it->first;
        if (k.starts_with("recipe.") || k.starts_with("gate.") || k.starts_with("derived.") ||
            k.starts_with("observation.") || k=="launcher.primary" || k=="launcher.secondary") it=rows.erase(it);
        else ++it;
    }
    return rows;
}
} // namespace reconstruction

// This member alone writes the private checkpoint value members. It never
// writes a running owner. Construction starts with a registered recipe's
// unplayed checkpoint-shaped value, not with a capture of any played flight.
D1ResearchProjection::FlightCheckpoint D1ResearchProjection::decode(const Run& recipient, const projection::Rows& input) {
    using namespace reconstruction;
    auto s=fresh(recipient);
    In in{input};
    #define N(prefix,obj,member,type) in.num(prefix "." #member,type,obj.member)
    #define B(prefix,obj,member) in.boolean(prefix "." #member,obj.member)
    #define X(prefix,obj,member,type) in.expect(prefix "." #member,type,obj.member)
    X("flight",s,segments,"u32");X("flight",s,difficulty,"u32");in.fixed_bool("flight.auto_level",s.auto_level);
    X("flight",s,debris_limit,"u32");in.fixed_bool("flight.animated_pickups",s.animated_pickups);
    N("flight",s,ticks,"u64");check(s.ticks>=1 && s.ticks<=40,"unsupported completed tick");
    N("flight",s,remainder,"u64");N("flight",s,pitch,"i32");N("flight",s,heading,"i32");
    N("flight",s,cruise,"i32");B("flight",s,fire);B("flight",s,secondary);B("flight",s,flare);
    X("flight",s,drops,"u32");motion(in,"flight.ship",s.ship);
    // Mine-entry anchors are assertions against the actual recipient.
    projection::Out entry;projection::player(entry,"flight.entry",s.entry);
    for (const auto& [k,v]:entry.rows) check(in.take(k,v.first.c_str())==v.second,"entry anchor "+k);
    player(in,"flight.pilot",s.pilot);
    for (const auto* key:{"flight.doors.present","flight.triggers.present","flight.effects.present"}) in.fixed_bool(key,false);
    auto& palette=s.palette;
    in.array("palette.palette","i32",palette.palette_);
    bool mixed=false;in.boolean("palette.mixed.present",mixed);
    if (mixed) { palette.mixed_.emplace();in.array("palette.mixed","i32",*palette.mixed_); }
    else palette.mixed_.reset();
    in.num("palette.pickup_random","u32",palette.pickup_random_);
    in.fixed_bool("palette.pending_fusion_draw",false);
    feedback(in,"feedback",s.feedback);
    auto& it=s.items;
    X("items",it,placed,"u32");X("items",it,slots,"u32");
    N("items",it,equipment_random,"u32");in.empty("items.live");in.fixed_bool("items.last_rescue.present",false);
    it.removed.resize(in.count("items.removed",1));
    check(it.removed.size()==(it.placed==2 ? 1u : 0u),"P collection extent");
    for (std::size_t i=0;i<it.removed.size();++i) {
        auto& tomb=it.removed[i];const auto p="items.removed."+std::to_string(i);
        in.num(p+".slot","u32",tomb.slot);in.num(p+".id","u32",tomb.id);
        pickup(in,p+".kind",tomb.kind);
        check(tomb.slot==0 && tomb.id==4 && tomb.kind==PickupKind::Powerup,"P tombstone identity");
    }
    check(s.pilot.flags==(it.placed==2 ? 2u : 0u),"P/A flags");
    auto& l=s.launcher;
    X("launcher",l,level_slots,"u32");N("launcher.clock",l.clock,next,"i64");N("launcher.clock",l.clock,last,"i64");
    N("launcher",l,next_flare,"i64");N("launcher",l,next_missile,"i64");N("launcher",l,offset,"i32");
    l.primary=s.pilot.inventory.primary;l.secondary=s.pilot.inventory.secondary;
    N("launcher",l,side_port,"u32");N("launcher",l,frame,"u32");B("launcher",l,spread_horizontal);
    in.fixed_bool("launcher.proximity",false);in.fixed_bool("launcher.smart",false);in.fixed_bool("launcher.mega",false);
    N("launcher",l,shot_sequence,"u64");N("launcher",l,pending_warning,"u64");
    N("launcher",l,weapon_random,"u32");N("launcher",l,pursuit_random,"u32");N("launcher",l,item_random,"u32");
    N("launcher",l,offspring_random,"u32");N("launcher",l,path_random,"u32");N("launcher",l,robot_random,"u32");
    N("launcher",l,claw_random,"u32");N("launcher",l,alert_random,"u32");
    // No material adapter in A/P: fresh checkpoint supplies the required lava
    // seed/hiss values. No derived radius or runtime cache is imported.
    N("launcher.cloak",l.cloak,random,"u32");in.fixed_bool("launcher.cloak.active.present",false);
    N("launcher",l,agitation,"u32");B("launcher",l,robot_fire);N("launcher",l,pending_alerts,"u32");
    l.alerts.resize(in.count("launcher.alerts",3));
    for (std::size_t i=0;i<l.alerts.size();++i) {
        auto& a=l.alerts[i];const auto p="launcher.alerts."+std::to_string(i);
        in.num(p+".room","u32",a.room);alert(in,p+".strength",a.strength);
    }
    for (std::size_t i=0;i<l.muzzle_lights.size();++i) light(in,"launcher.muzzle_lights."+std::to_string(i),l.muzzle_lights[i]);
    N("launcher",l,next_muzzle_light,"u32");l.bolts.resize(in.count("launcher.bolts",128));
    for (std::size_t i=0;i<l.bolts.size();++i) bolt(in,"launcher.bolts."+std::to_string(i),l.bolts[i]);
    in.empty("launcher.impacts");in.fixed_bool("launcher.fusion.present",false);in.fixed_bool("launcher.reactor.present",false);
    l.free_slots.resize(in.count("launcher.free_slots",256));in.array("launcher.free_slots","u32",l.free_slots);
    check(in.count("launcher.targets",1)==l.targets.size(),"target extent");
    for (auto& t:l.targets) robot(in,"launcher.targets."+std::to_string(t.slot),t);
    for (const auto* key:{"launcher.bosses","launcher.generated","launcher.deaths","launcher.factories.changed","launcher.debris.pieces"})
        in.empty(key);
    X("launcher.factories",l.factories,count,"u32");X("launcher.factories",l.factories,duration,"i32");
    N("launcher.factories",l.factories,random,"u32");in.num("launcher.debris.random","u32",l.debris.random_);
    // The A/P draw set and candidate sequence have at most one element.
    // Rebuild using Record, then independently compare both projections.
    l.rendered.Clear();
    const auto count=in.count("launcher.rendered.candidates",1);
    std::vector<int> candidates(count);
    for (unsigned i=0;i<count;++i) in.ref("launcher.rendered.candidates."+std::to_string(i),candidates[i]);
    const auto drawn=in.count("launcher.rendered.drawn",1);
    for (unsigned i=0;i<drawn;++i) {
        int slot=-1;in.ref("launcher.rendered.drawn."+std::to_string(i),slot);
        check(slot==1,"drawn target");l.rendered.Record(slot);
    }
    check(l.rendered.Count()==count,"draw projection count");
    for (unsigned i=0;i<count;++i) check(l.rendered.Slot(i)==candidates[i],"draw projection identity");
    in.num("launcher.warning.distance","i32",l.warning.distance_);
    in.num("launcher.warning.elapsed","i32",l.warning.elapsed_);in.boolean("launcher.warning.pending",l.warning.pending_);
    appearance(in,"launcher.appearance",l.appearance);B("launcher",l,appearance_sound_pending);
    l.sounds.resize(in.count("launcher.sounds",128));
    for (std::size_t i=0;i<l.sounds.size();++i) sound(in,"launcher.sounds."+std::to_string(i),l.sounds[i]);
    in.empty("launcher.wall_sounds");
    in.finish();
    #undef N
    #undef B
    #undef X
    return s;
}

namespace reconstruction {
// Dispatch exactly the same normal flight actions as in the measurement,
// not an artificial write of input latches, clocks, collection or firing.
void consume(Run& r,bool p) {
    Require(r.gun->TakeAppearanceSound()==73 && r.gun->TakeAppearanceSound()==-1,"pending appearance cue");
    if (p) { check_keys(r,true); consume_pickup_cue(r); }
}
void advance(Run& r,unsigned tick,bool p) {
    auto axes=Turn();axes.pitch=tick<=5 ? 1:0;axes.fire=tick==15||tick==16;
    axes.fire_flare=tick==13||tick==14||tick==28;axes.fire_secondary=tick==31||tick==32;
    const auto ns=tick==2 ? 1 : TickEnd(tick)-TickEnd(tick-1);
    Require(OneOrdinaryTick(r.flight,axes,ns) && r.flight.Ticks()==tick,"wrong continuation tick");
    if (p) {
        check_keys(r,true);
        r.items->PlaySounds([&](int){throw std::logic_error("pickup cue replayed on continuation");});
    }
}
void phase_step(Run& r,bool p,const std::string& prev,const std::string& phase) {
    if (prev=="first") { consume(r,p); if (p) {Require(phase=="cue-consumed","wrong cue phase");return;} }
    if (phase=="buffered") {ArmMissile(r);return;}
    Require(phase.starts_with("tick"),"wrong step");
    advance(r,static_cast<unsigned>(std::stoul(phase.substr(4))),p);
}
void compare(Rows actual,Rows expected,bool fresh_cache,const std::string& at) {
    const auto p="observation.pilot_radius";
    if (fresh_cache) {
        Require(actual.at(p)==projection::Field{"i32","0"} && expected.at(p)==projection::Field{"i32","65536"},"wrong post-load cache phase");
        actual.erase(p);expected.erase(p);
    }
    if (actual!=expected) {
        for (const auto& [k,v]:actual)
            if (!expected.contains(k)||expected.at(k)!=v) throw std::runtime_error(at+": different "+k);
        throw std::runtime_error(at+": missing projected field");
    }
}
void transactional(std::unique_ptr<Run>& current,const Rows& input,bool p) {
    auto candidate=make_run(p);
    const auto pristine=D1ResearchProjection::capture(*candidate,true).rows;
    try {
        const auto s=D1ResearchProjection::decode(*candidate,input);
        candidate->flight.RestoreCheckpoint(s);
    } catch (const std::invalid_argument&) {
        Require(pristine==D1ResearchProjection::capture(*candidate,true).rows,"rejected construction changed candidate");
        throw;
    }
    // Read back the candidate before committing; compare authority only here,
    // with the independent oracle and future continuation checked separately.
    check(authority(D1ResearchProjection::capture(*candidate).rows)==input,"candidate authority readback");
    current.swap(candidate);
}
void rejected(std::unique_ptr<Run>& active,const Rows& good,bool p) {
    const auto before=D1ResearchProjection::capture(*active).rows;
    const auto* original=active.get();
    using Field=projection::Field;
    auto mutate=[&](const std::string& key,const Field& v) {auto bad=good;bad[key]=v;return bad;};
    std::vector<Rows> invalids;
    auto missing=good;missing.erase("launcher.warning.elapsed");invalids.push_back(std::move(missing));
    invalids.push_back(mutate("observation.pilot_radius",{"i32","32768"}));
    invalids.push_back(mutate("flight.ticks",{"u64","0"}));
    invalids.push_back(mutate("flight.remainder",{"u64","1000000000"}));
    invalids.push_back(mutate("flight.pilot.energy",{"i32","2147483648"}));
    invalids.push_back(mutate("flight.fire",{"bool","1"}));
    invalids.push_back(mutate("flight.entry.energy",{"i32","0"}));
    invalids.push_back(mutate("launcher.bolts.0.owner_robot",{"owner","placed:1"}));
    invalids.push_back(mutate("launcher.free_slots.0",good.at("launcher.free_slots.1")));
    invalids.push_back(mutate("launcher.bolts.0.goal",{"robot-ref","placed:0"}));
    invalids.push_back(mutate("launcher.rendered.drawn.count",{"u32","2"}));
    invalids.push_back(mutate("launcher.primary",{"u32","0"}));
    if (p) {
        invalids.push_back(mutate("items.removed.0.id",{"u32","5"}));
        invalids.push_back(mutate("items.removed.0.slot",{"u32","1"}));
        invalids.push_back(mutate("flight.pilot.flags",{"u32","0"}));
    }
    for (const auto& bad:invalids) {
        Reject([&]{transactional(active,bad,p);});
        Require(active.get()==original && D1ResearchProjection::capture(*active).rows==before,"rejection changed active recipient");
    }
    Reject([&]{transactional(active,good,!p);});
    Require(active.get()==original && D1ResearchProjection::capture(*active).rows==before,"wrong profile changed active recipient");
    std::cerr<<"NATIVE TRANSACTION NEGATIVE PASS: "<<invalids.size()+1<<" rejected reconstructed states; active identity and fields unchanged\n";
}
void run(const std::string& path,bool p) {
    check(std::filesystem::file_size(path)<=64*1024*1024,"interchange size");
    std::ifstream input(path);
    check(bool(input),"input unavailable");
    const auto records=read(input,p);const auto names=phases(p);
    // The reference is regrown by real flight dispatch. No played checkpoint
    // from it is ever passed to the reverse adapter or to RestoreCheckpoint.
    auto control=make_run(p);FirstTick(*control);
    std::vector<Rows> oracle;
    oracle.push_back(D1ResearchProjection::capture(*control).rows);
    for (std::size_t i=1;i<names.size();++i) {
        phase_step(*control,p,names[i-1],names[i]);
        oracle.push_back(D1ResearchProjection::capture(*control).rows);
    }
    std::cout<<"D1-NATIVE-RECONSTRUCTION\t1\t"<<(p?"P":"A")<<"\n";
    std::size_t suffixes=0,comparisons=0;
    for (std::size_t i=0;i<records.size();++i) {
        auto active=make_run(p);
        FlightAxes other;other.fire_secondary=other.fire_flare=true;
        active->flight.Advance(other,74'000'000);
        if (p) consume_pickup_cue(*active);
        if (i==0) rejected(active,records[i].second,p);
        transactional(active,records[i].second,p);
        auto rows=D1ResearchProjection::capture(*active);
        compare(rows.rows,oracle[i],true,names[i]);
        rows.write("restored",names[i]);++comparisons;
        bool fresh_cache=true;
        for (std::size_t j=i+1;j<names.size();++j) {
            phase_step(*active,p,names[j-1],names[j]);
            if (names[j].starts_with("tick")) fresh_cache=false;
            compare(D1ResearchProjection::capture(*active).rows,oracle[j],fresh_cache,names[i]+" -> "+names[j]);
            ++comparisons;
        }
        D1ResearchProjection::capture(*active).write("end",names[i]);++suffixes;
    }
    std::cout<<"DONE\n";
    std::cerr<<"NATIVE OVERLAY RESTORE PASS: "<<records.size()<<" anchors, "<<suffixes<<" complete suffixes, "
             <<comparisons<<" actual field comparisons\n";
}
} // namespace reconstruction
