// Role = Diagnostic tool
// Origin = Project. Read-only research projection of the pinned synthetic Win64 fixture.
// Compiled exclusively in the isolated research copy by run_d1_three_room_native.py.
// The included fixture is the authorized native source, never copied into this repository.
#include "flight_continuation_tests.cpp"
#include <map>
#include <limits>
#include <sstream>
#include <type_traits>

namespace projection {
using namespace descent;
using namespace gameplay;
using namespace physics;
using namespace math;

using Field = std::pair<std::string,std::string>;
using Rows = std::map<std::string,Field>;

struct Out {
    Rows rows;
    void put(const std::string& path, const char* type, std::string value) {
        if (!rows.emplace(path,Field{type,std::move(value)}).second)
            throw std::logic_error("duplicate projection field: "+path);
    }
    template<typename T> void num(const std::string& p,const char* t,T value) {
        if constexpr (std::is_signed_v<T>) put(p,t,std::to_string(static_cast<std::int64_t>(value)));
        else put(p,t,std::to_string(static_cast<std::uint64_t>(value)));
    }
    void boolean(const std::string& p,bool value) { put(p,"bool",value?"true":"false"); }
    void symbol(const std::string& p,const char* value) { put(p,"enum",value); }
    void ref(const std::string& p,int slot) {
        if (slot==-1) put(p,"robot-ref","none");
        else if (slot==1) put(p,"robot-ref","placed:1");
        else throw std::logic_error("unsupported A target reference");
    }
    void count(const std::string& p,std::size_t n) { num(p+".count","u32",n); }
    template<typename A> void array(const std::string& p,const char* t,const A& a) {
        for (std::size_t i=0;i<a.size();++i) num(p+"."+std::to_string(i),t,a[i]);
    }
    template<typename A> void matrix(const std::string& p,const char* t,const A& a) {
        for (std::size_t i=0;i<a.size();++i) array(p+"."+std::to_string(i),t,a[i]);
    }
    void vec(const std::string& p,const FixedVector& v) { array(p,"i32",v); }
    void mat(const std::string& p,const FixedMatrix& v) { matrix(p,"i32",v); }
    void write(const char* lane,const std::string& anchor) const {
        std::cout<<"SNAP\t"<<lane<<"\t"<<anchor<<"\n";
        for (const auto& [key,v]:rows) std::cout<<"F\t"<<key<<"\t"<<v.first<<"\t"<<v.second<<"\n";
        std::cout<<"END\n";
    }
};
template<typename E,std::size_t N> const char* label(E value,const char* const (&names)[N],int first=0) {
    auto i=static_cast<int>(value)-first;
    if (i<0 || static_cast<std::size_t>(i)>=N) throw std::logic_error("unknown enum");
    return names[i];
}
const char* weapon(WeaponKind kind) {
    static const char* const names[]={"Laser","Vulcan","Spreadfire","Plasma","Fusion","Concussion","Homing","Smart","SmartChild","Mega","Proximity","Robot","Flare"};
    return label(kind,names);
}
const char* behavior(RobotBehavior b) {
    if (b==RobotBehavior::None) return "None";
    static const char* const names[]={"Still","Normal","Hide","RunFrom","FollowPath","Station"};
    return label(b,names,128);
}
const char* alert(RobotAlert a) {
    static const char* const names[]={"None","Shot","Wall","Contact","Hit"}; return label(a,names);
}
const char* pickup(PickupKind a) {
    static const char* const names[]={"Powerup","Hostage","PrimarySelection","SecondarySelection","NoAmmo","NoPrimary","CockpitHint"}; return label(a,names);
}
const char* cue(CombatCue a) {
    static const char* const names[]={"Weapon","RobotHit","RobotDeath","PilotHit","Contact","Claw","Wall","DoorOpen","DoorClose","Monitor","Lava","ShipExplosion","ShipFireball"}; return label(a,names);
}
const char* intent(RobotIntent a) {
    static const char* const names[]={"Idle","Watch","Approach","Circle","Retreat","Search","Flee","FollowPath","Evade"}; return label(a,names);
}
const char* pursuit(PursuitMode a) {
    static const char* const names[]={"Direct","Follow","Still","OpenDoor"}; return label(a,names);
}
const char* action(RobotAction a) {
    static const char* const names[]={"Rest","Search","Lock","Flinch","Fire","Recoil"}; return label(a,names,1);
}

// Projection names refer to reviewed native members, not a save-wire schema.
#define N(member,type) o.num(p+"." #member,type,x.member)
#define B(member) o.boolean(p+"." #member,x.member)
#define V(member) o.vec(p+"." #member,x.member)
#define M(member) o.mat(p+"." #member,x.member)
#define E(member,fn) o.symbol(p+"." #member,fn(x.member))

void motion(Out& o,const std::string& p,const FlightState& x) {
    V(position); V(velocity); V(rotational_velocity); M(orientation); N(turnroll,"i16"); N(segment,"i32");
}
void inventory(Out& o,const std::string& p,const WeaponInventory& x) {
    N(primary_flags,"u8"); N(secondary_flags,"u8"); N(laser_level,"u8");
    o.array(p+".primary_ammo","u16",x.primary_ammo); o.array(p+".secondary_ammo","u16",x.secondary_ammo);
    N(primary,"u8"); N(secondary,"u8");
}
void player(Out& o,const std::string& p,const PlayerResources& x) {
    N(energy,"i32"); N(shields,"i32"); N(flags,"u32"); N(lives,"u8");
    B(dead); B(ghost); B(endlevel); inventory(o,p+".inventory",x.inventory);
    N(cloak_time,"i64"); N(invulnerable_time,"i64"); N(signature,"u32");
    N(total_kills,"u32"); N(score,"i32"); N(hostages_on_board,"u8");
}
void route(Out& o,const std::string& p,const RobotPath& x) {
    N(count,"i32"); N(index,"i32"); N(direction,"i32"); N(submode,"i32");
    o.array(p+".segments","i32",x.segments); o.matrix(p+".points","i32",x.points);
}
void awareness(Out& o,const std::string& p,const RobotAwareness& x) {
    E(intent,intent); route(o,p+".path",x.path); E(pursuit,pursuit);
    N(goal_side,"i32"); N(visibility,"i32"); N(previous_visibility,"i32");
    N(since_check,"i32"); N(memory,"i32"); N(alert,"i32"); V(last_seen); N(skip,"u32");
    B(pursuing); N(danger_shot,"u64"); N(next_fire,"i32"); N(gun,"u32"); N(rapid,"u32");
    E(stimulus,alert);
}
void joints(Out& o,const std::string& p,const RobotJoints& x) {
    o.matrix(p+".angles","i16",x.angles); o.matrix(p+".goals","i16",x.goals); o.matrix(p+".rates","i16",x.rates);
    E(current,action); E(goal,action);
}
void robot(Out& o,const std::string& p,const LevelRobot& x) {
    N(slot,"u32"); N(segment,"i32"); V(position); N(type,"u32"); E(behavior,behavior);
    N(mounts,"u32"); N(weapon,"u32"); B(animated); B(movable); N(shields,"i32");
    motion(o,p+".motion",x.motion); awareness(o,p+".awareness",x.awareness); joints(o,p+".joints",x.joints);
}
void bolt(Out& o,const std::string& p,const LaserBolt& x) {
    V(position); V(velocity); M(orientation); N(life,"i32"); N(radius,"i32"); N(segment,"i32");
    N(level,"u32"); E(weapon,weapon); N(damage_multiplier,"i32"); N(slot,"u32");
    o.ref(p+".goal",x.goal); o.ref(p+".tracking",x.tracking); N(age,"i32"); B(bouncing);
    o.ref(p+".last_hit",x.last_hit); N(shields,"i32");
    if (x.owner_robot!=-1) throw std::logic_error("non-pilot projectile in A");
    o.put(p+".owner_robot","owner","pilot"); N(pilot_distance,"i32"); B(silent);
    N(stuck_segment,"i32"); N(stuck_side,"i32"); N(pilot_shot,"u64");
}
void light(Out& o,const std::string& p,const MuzzleLight& x) { V(position); N(segment,"i32"); N(remaining,"i32"); }
void sound(Out& o,const std::string& p,const CombatSound& x) {
    N(id,"i32"); N(segment,"i32"); V(position); N(left,"i32"); N(right,"i32"); E(cue,cue);
}
void appearance(Out& o,const std::string& p,const PlayerAppearance& x) {
    V(position); N(remaining,"i32"); N(left,"i32"); N(right,"i32"); N(segment,"i32");
}
void feedback(Out& o,const std::string& p,const FeedbackCheckpoint& x) {
    N(added,"i32"); N(score_time,"i32"); N(message_time,"i32");
    o.count(p+".messages",x.messages.size());
    for (std::size_t i=0;i<x.messages.size();++i) {
        const auto& m=x.messages[i]; const std::string q=p+".messages."+std::to_string(i);
        o.num(q+".id","u32",m.id); o.boolean(q+".used",m.used); o.num(q+".value","i32",m.value); o.symbol(q+".kind",pickup(m.kind));
    }
    o.count(p+".sounds",x.sounds.size()); o.array(p+".sounds","i32",x.sounds);
    o.count(p+".selections",x.selections.size());
    for (std::size_t i=0;i<x.selections.size();++i) {
        const auto& m=x.selections[i]; const std::string q=p+".selections."+std::to_string(i);
        o.num(q+".id","i32",m.id); o.boolean(q+".restart",m.restart);
    }
}
void definition(Out& o,const std::string& p,const LaserDefinition& x) {
    N(energy,"i32"); N(wait,"i32"); N(radius,"i32"); N(length,"i32"); N(lifetime,"i32"); N(impact_size,"i32");
    o.array(p+".speed","i32",x.speed); o.array(p+".strength","i32",x.strength);
    N(fire_count,"u32"); N(impact_clip,"i32"); N(ammo_usage,"u32"); N(damage_radius,"i32");
    N(drag,"i32"); N(mass,"i32"); N(flash_sound,"i32"); N(wall_sound,"i32"); N(light,"i32");
}
#undef N
#undef B
#undef V
#undef M
#undef E
} // namespace projection

// The runner adds only friend declarations for this class in hash-verified
// temporary headers. No macro replaces 'private', no runtime observer or
// measurement state is inserted into the simulation.
struct D1ResearchProjection {
    using Out=projection::Out;
    using FlightCheckpoint=descent::physics::FlightCheckpoint;

    static FlightCheckpoint decode(const Run& recipient, const projection::Rows& input);

    static FlightCheckpoint fresh(const Run& r) {
        const auto& f=r.flight;
        Require(!f.ticks_ && !f.pending_ && !f.Finished() && !f.death_.Active(),
                "fresh baseline must be unplayed");
        f.CheckCheckpointOwners();
        // Native CaptureCheckpoint rightly refuses tick zero. Read the
        // actual unplayed owners; this record is NEVER passed to Restore.
        FlightCheckpoint s{};
        s.segments=f.world_->SegmentCount(); s.difficulty=f.pickups_->Difficulty();
        s.auto_level=f.auto_level_; s.ship=f.state_; s.ticks=f.ticks_; s.remainder=f.pending_;
        s.pitch=f.pitch_; s.heading=f.heading_; s.cruise=f.cruise_percent_;
        s.fire=f.pending_fire_; s.secondary=f.pending_secondary_; s.flare=f.pending_flare_; s.drops=f.pending_drops_;
        s.entry=f.pickups_->EntryPilot(); s.pilot=f.pickups_->Player();
        s.palette=f.pickups_->Palette(); s.launcher=f.laser_->CaptureLauncher();
        s.feedback=f.pickups_->CaptureFeedback(); s.debris_limit=f.death_effects_.debris_limit;
        s.items=f.pickups_->CaptureItems(*f.world_); s.animated_pickups=bool(f.powerups_);
        return s;
    }
    static void gates_and_recipe(Out& o,const Run& r) {
        const auto& f=r.flight; const auto& g=*r.gun;
        o.symbol("recipe.profile",r.items->FirstDrop() ? "P" : "A"); o.num("recipe.radius","i32",f.radius_);
        projection::motion(o,"recipe.start",f.start_);
        o.num("recipe.ship.mass","i32",f.ship_.mass); o.num("recipe.ship.drag","i32",f.ship_.drag);
        o.num("recipe.ship.max_thrust","i32",f.ship_.max_thrust);
        o.num("recipe.ship.max_rotthrust","i32",f.ship_.max_rotthrust);
        o.num("recipe.ship.wiggle","i32",f.ship_.wiggle);
        o.num("recipe.appearance_duration","i32",g.appearance_duration_);
        o.num("recipe.appearance_sound","i32",g.appearance_sound_);
        o.matrix("recipe.guns","i32",g.guns_);
        for (unsigned i=0;i<g.definitions_.size();++i)
            projection::definition(o,"recipe.laser."+std::to_string(i),g.definitions_[i]);
        Require(g.concussion_ && g.homing_ && g.flare_,"missing fixture definitions");
        projection::definition(o,"recipe.concussion",*g.concussion_);
        projection::definition(o,"recipe.homing",*g.homing_);
        projection::definition(o,"recipe.flare",*g.flare_);
        o.boolean("gate.other_weapons",bool(g.vulcan_||g.spreadfire_||g.plasma_||g.fusion_definition_||g.smart_||g.mega_||g.proximity_));
        o.boolean("gate.wall_adapter",bool(g.wall_pixels_));
        o.boolean("gate.death_active",f.death_.Active());
        o.boolean("gate.finished",f.Finished()); o.boolean("gate.failed_escape",f.failed_escape_);
        o.vec("gate.exit_motion",f.exit_motion_);
        o.boolean("gate.robot_ai",g.robot_controls_.UsesAI());
        o.count("gate.pending_births",g.pending_births_.size());
        o.count("gate.pending_item_drops",g.pending_item_drops_.size());
        o.count("gate.pending_kills",g.pending_kills_.size());
        o.count("gate.matcen_pending",std::count_if(g.matcen_audio_.begin(),g.matcen_audio_.end(),[](const auto& a){return a.pending;}));
        o.num("gate.lava_random","u32",g.lava_random_); o.num("gate.last_lava_hiss","i64",g.last_lava_hiss_);
        o.count("gate.ship_debris",f.death_.Effects().Debris().size());
        o.count("gate.ship_flashes",f.death_.Effects().Flashes().size());
        o.num("derived.flight_time","i64",f.GameTime());
        o.num("derived.pickup_time","i64",r.items->GameTime());
        o.num("derived.used_slots","u32",g.used_slots_);
        o.count("derived.hulls",g.bodies_.size());
        for (std::size_t i=0;i<g.bodies_.size();++i) {
            const auto& h=g.bodies_[i]; std::string p="derived.hulls."+std::to_string(i);
            o.boolean(p+".active",h.active);
            if (h.active) { o.vec(p+".position",h.position); o.num(p+".segment","i32",h.segment); o.num(p+".radius","i32",h.radius); }
        }
        // This cache is not present in the native checkpoint and is set by
        // MoveRobots before its later consumers. Observe, not a delta field.
        o.num("observation.pilot_radius","i32",g.pilot_radius_);
    }
    static Out capture(const Run& r,bool baseline=false) {
        using namespace projection;
        const FlightCheckpoint s=baseline ? fresh(r) : r.flight.CaptureCheckpoint();
        Out o; gates_and_recipe(o,r);
        #define NUM(prefix,obj,member,type) o.num(prefix "." #member,type,obj.member)
        #define BOOL(prefix,obj,member) o.boolean(prefix "." #member,obj.member)
        NUM("flight",s,segments,"u32"); NUM("flight",s,difficulty,"u32");
        BOOL("flight",s,auto_level); motion(o,"flight.ship",s.ship);
        NUM("flight",s,ticks,"u64"); NUM("flight",s,remainder,"u64");
        NUM("flight",s,pitch,"i32"); NUM("flight",s,heading,"i32"); NUM("flight",s,cruise,"i32");
        BOOL("flight",s,fire); BOOL("flight",s,secondary); BOOL("flight",s,flare); NUM("flight",s,drops,"u32");
        player(o,"flight.entry",s.entry); player(o,"flight.pilot",s.pilot);
        o.boolean("flight.doors.present",s.doors.has_value()); o.boolean("flight.triggers.present",s.triggers.has_value());
        o.boolean("flight.effects.present",s.effects.has_value());
        NUM("flight",s,debris_limit,"u32"); BOOL("flight",s,animated_pickups);
        const auto& palette=s.palette;
        o.array("palette.palette","i32",palette.palette_);
        o.boolean("palette.mixed.present",palette.mixed_.has_value());
        if (palette.mixed_) o.array("palette.mixed","i32",*palette.mixed_);
        o.num("palette.pickup_random","u32",palette.pickup_random_);
        o.boolean("palette.pending_fusion_draw",palette.pending_fusion_draw_);
        feedback(o,"feedback",s.feedback);
        const auto& it=s.items;
        NUM("items",it,placed,"u32"); o.count("items.removed",it.removed.size());
        for (std::size_t i=0;i<it.removed.size();++i) {
            const auto& tomb=it.removed[i]; const auto p="items.removed."+std::to_string(i);
            o.num(p+".slot","u32",tomb.slot); o.num(p+".id","u32",tomb.id);
            o.symbol(p+".kind",pickup(tomb.kind));
        }
        o.boolean("items.last_rescue.present",it.last_rescue.has_value());
        NUM("items",it,slots,"u32"); NUM("items",it,equipment_random,"u32"); o.count("items.live",it.live.size());
        Require(it.live.empty() && !it.last_rescue && (it.placed==0 || it.placed==2),"non-profile pickup record");
        if (it.placed) {
            // Fixed basis definitions are read from their actual owner;
            // current live membership is a separate derived observation.
            const auto& owner=*r.items;
            Require(owner.definitions_.size()==2 && owner.Objects().size()==2,"unexpected pickup extent");
            for (std::size_t i=0;i<it.placed;++i) {
                const auto& d=owner.definitions_[i]; const auto& body=owner.Objects()[i];
                const auto p="recipe.pickups."+std::to_string(i), q="derived.pickups."+std::to_string(i);
                o.num(p+".id","u32",d.id); o.symbol(p+".kind",pickup(d.kind));
                o.num(p+".count","i32",d.count); o.vec(p+".position",d.sphere.position);
                o.num(p+".segment","i32",d.sphere.segment); o.num(p+".radius","i32",d.sphere.radius);
                o.boolean(p+".active",d.sphere.active); o.num(p+".sound","i32",owner.Sound(d.id));
                o.boolean(q+".present",owner.Present(i)); o.boolean(q+".active",body.active);
                o.vec(q+".position",body.position); o.num(q+".segment","i32",body.segment);
                o.num(q+".radius","i32",body.radius); o.num(q+".id","u32",owner.PowerupId(i));
            }
        }
        const auto& l=s.launcher;
        Require(l.lava_random==r.gun->lava_random_ && l.last_lava_hiss==r.gun->last_lava_hiss_,
                "lava checkpoint differs from live owner");
        NUM("launcher",l,level_slots,"u32"); NUM("launcher.clock",l.clock,next,"i64"); NUM("launcher.clock",l.clock,last,"i64");
        NUM("launcher",l,next_flare,"i64"); NUM("launcher",l,next_missile,"i64"); NUM("launcher",l,offset,"i32");
        NUM("launcher",l,primary,"u32"); NUM("launcher",l,secondary,"u32"); NUM("launcher",l,side_port,"u32");
        NUM("launcher",l,frame,"u32"); BOOL("launcher",l,spread_horizontal); BOOL("launcher",l,proximity);
        BOOL("launcher",l,smart); BOOL("launcher",l,mega); NUM("launcher",l,shot_sequence,"u64"); NUM("launcher",l,pending_warning,"u64");
        NUM("launcher",l,weapon_random,"u32"); NUM("launcher",l,pursuit_random,"u32"); NUM("launcher",l,item_random,"u32");
        NUM("launcher",l,offspring_random,"u32"); NUM("launcher",l,path_random,"u32"); NUM("launcher",l,robot_random,"u32");
        NUM("launcher",l,claw_random,"u32"); NUM("launcher",l,alert_random,"u32");
        NUM("launcher.cloak",l.cloak,random,"u32"); o.boolean("launcher.cloak.active.present",l.cloak.active.has_value());
        NUM("launcher",l,agitation,"u32"); BOOL("launcher",l,robot_fire); NUM("launcher",l,pending_alerts,"u32");
        o.count("launcher.alerts",l.alerts.size());
        for (std::size_t i=0;i<l.alerts.size();++i) {
            auto p="launcher.alerts."+std::to_string(i); o.num(p+".room","u32",l.alerts[i].room); o.symbol(p+".strength",alert(l.alerts[i].strength));
        }
        for (std::size_t i=0;i<l.muzzle_lights.size();++i) light(o,"launcher.muzzle_lights."+std::to_string(i),l.muzzle_lights[i]);
        NUM("launcher",l,next_muzzle_light,"u32");
        o.count("launcher.bolts",l.bolts.size());
        for (std::size_t i=0;i<l.bolts.size();++i) bolt(o,"launcher.bolts."+std::to_string(i),l.bolts[i]);
        o.count("launcher.impacts",l.impacts.size()); o.boolean("launcher.fusion.present",l.fusion.has_value());
        o.boolean("launcher.reactor.present",l.reactor.has_value());
        o.count("launcher.free_slots",l.free_slots.size()); o.array("launcher.free_slots","u32",l.free_slots);
        o.count("launcher.targets",l.targets.size());
        for (const auto& t:l.targets) robot(o,"launcher.targets."+std::to_string(t.slot),t);
        o.count("launcher.bosses",l.bosses.size()); o.count("launcher.generated",l.generated.size()); o.count("launcher.deaths",l.deaths.size());
        NUM("launcher.factories",l.factories,count,"u32"); NUM("launcher.factories",l.factories,duration,"i32");
        NUM("launcher.factories",l.factories,random,"u32"); o.count("launcher.factories.changed",l.factories.changed.size());
        o.count("launcher.debris.pieces",l.debris.debris_.size()); o.num("launcher.debris.random","u32",l.debris.random_);
        o.count("launcher.rendered.candidates",l.rendered.Count());
        for (unsigned i=0;i<l.rendered.Count();++i) o.ref("launcher.rendered.candidates."+std::to_string(i),l.rendered.Slot(i));
        o.count("launcher.rendered.drawn",l.rendered.Drawn().size());
        for (std::size_t i=0;i<l.rendered.Drawn().size();++i) o.ref("launcher.rendered.drawn."+std::to_string(i),static_cast<int>(l.rendered.Drawn()[i]));
        o.num("launcher.warning.distance","i32",l.warning.distance_); o.num("launcher.warning.elapsed","i32",l.warning.elapsed_);
        o.boolean("launcher.warning.pending",l.warning.pending_);
        appearance(o,"launcher.appearance",l.appearance); BOOL("launcher",l,appearance_sound_pending);
        o.count("launcher.sounds",l.sounds.size());
        for (std::size_t i=0;i<l.sounds.size();++i) sound(o,"launcher.sounds."+std::to_string(i),l.sounds[i]);
        o.count("launcher.wall_sounds",l.wall_sounds.size());
        // Declared exclusions are not serialized into plausible empty objects.
        Require(!s.doors && !s.triggers && !s.effects && !l.cloak.active && !l.fusion && !l.reactor &&
                l.impacts.empty() && l.bosses.empty() && l.generated.empty() && l.deaths.empty() &&
                l.factories.changed.empty() && l.debris.debris_.empty() && l.wall_sounds.empty(),"non-A checkpoint owner");
        #undef NUM
        #undef BOOL
        return o;
    }
};

namespace {
void snapshot(const Run& r,const char* lane,const std::string& anchor) {
    const auto a=D1ResearchProjection::capture(r);
    const auto b=D1ResearchProjection::capture(r);
    Require(a.rows==b.rows,"read-only extraction changed the projected state");
    a.write(lane,anchor);
}
std::unique_ptr<Run> make_run(bool p) {
    if (!p) return std::make_unique<Run>();
    // Invented placement and sample recipe; no stock resources are loaded.
    std::vector<PickupDefinition> placements{
        {{{0,0,0},one,0,true},4,1,PickupKind::Powerup},
        {{{0,0,80*one},one,2,true},5,1,PickupKind::Powerup}};
    DropTypes types{};
    types[4].sound=74; types[5].sound=75;
    return std::make_unique<Run>(6*one,std::move(placements),types);
}
void load(std::unique_ptr<Run>& current,const FlightCheckpoint& saved,bool p) {
    auto candidate=make_run(p);
    Require(!candidate->flight.Ticks(),"recipient was preplayed");
    candidate->flight.RestoreCheckpoint(saved);
    current.swap(candidate);
}
void check_keys(const Run& r,bool collected) {
    Require(r.items->FirstDrop()==2 && r.items->Objects().size()==2 &&
            r.items->PowerupId(0)==4 && r.items->PowerupId(1)==5 &&
            r.items->Present(0)==!collected && r.items->Objects()[0].active==!collected &&
            r.items->Present(1) && r.items->Objects()[1].active &&
            r.items->Player().flags==(collected ? 2u : 0u),"pickup identities or flags changed");
}
void consume_pickup_cue(Run& r) {
    std::vector<int> sounds;
    r.items->PlaySounds([&](int sound){ sounds.push_back(sound); });
    Require(sounds==std::vector<int>{74},"pickup cue missing or duplicated");
    r.items->PlaySounds([&](int){ throw std::logic_error("pickup cue replayed"); });
}
void p_rejections(const FlightCheckpoint& saved,const Run& good) {
    const auto pristine=D1ResearchProjection::capture(good).rows;
    for (unsigned i=0;i<5;++i) {
        auto wrong=saved;
        auto& removed=wrong.items.removed;
        switch(i) {
        case 0: removed.push_back(removed.front()); break;
        case 1: removed[0].slot=2; break;
        case 2: removed[0].id=5; break;
        case 3: removed[0].kind=PickupKind::Hostage; break;
        case 4: wrong.items.placed=1; break;
        }
        auto candidate=make_run(true);
        const auto before=D1ResearchProjection::capture(*candidate,true).rows;
        Reject([&]{candidate->flight.RestoreCheckpoint(wrong);});
        Require(before==D1ResearchProjection::capture(*candidate,true).rows,
                "failed restore changed fresh recipient");
    }
    auto wrong_profile=make_run(false);
    Reject([&]{wrong_profile->flight.RestoreCheckpoint(saved);});
    Require(pristine==D1ResearchProjection::capture(good).rows,"invalid candidates changed active flight");
    std::cerr<<"P NATIVE NEGATIVE PASS: five malformed tombstones/extents and incompatible A recipe\n";
}
void native_projection(bool p) {
    std::cout<<"D1-NATIVE-PROJECTION\t1\n";
    auto base=make_run(p);
    D1ResearchProjection::capture(*base,true).write("base","unplayed");
    if (p) {
        // At zero completed ticks the actual overlapping key is still present.
        check_keys(*base,false);
        FlightAxes tap; tap.fire=true;
        Require(!OneOrdinaryTick(base->flight,tap,8'000'000) && !base->flight.Ticks(),"early tick");
        check_keys(*base,false);
        Reject([&]{base->flight.CaptureCheckpoint();});
        std::cerr<<"P CONTACT GATE PASS: zero ticks, both keys present; capture refused\n";
    }
    auto ctrl=make_run(p), un=make_run(p), source=make_run(p);
    auto& control=*ctrl; auto& untouched=*un;
    FirstTick(control); FirstTick(untouched); FirstTick(*source);
    const auto saved=source->flight.CaptureCheckpoint();
    if (p) {
        check_keys(*source,true);
        Require(saved.items.removed.size()==1 && saved.items.removed[0].slot==0 &&
                saved.items.removed[0].id==4 && saved.items.removed[0].kind==PickupKind::Powerup,
                "missing actual blue pickup tombstone");
    }
    source->flight.Reset(); source.reset();
    std::unique_ptr<Run> cold,warm=make_run(p),repeat;
    FlightAxes other; other.fire_secondary=other.fire_flare=true;
    warm->flight.Advance(other,74'000'000);
    Require(warm->flight.Ticks()==4 && warm->gun->Bolts().size()==2,"missing outgoing history");
    if (p) consume_pickup_cue(*warm); // outgoing recipient has different delivery history
    snapshot(*warm,"outgoing","unrelated");
    load(cold,saved,p); load(warm,saved,p); load(repeat,saved,p);
    auto each=[&](const std::string& a) {
        snapshot(control,"control",a); snapshot(*cold,"cold",a); snapshot(*warm,"warm",a); snapshot(*repeat,"repeat",a);
    };
    each("first");
    if (p) p_rejections(saved,control);
    for (auto* r:{&control,&untouched,cold.get(),warm.get(),repeat.get()}) {
        Require(r->gun->TakeAppearanceSound()==73 && r->gun->TakeAppearanceSound()==-1,"appearance cue differs");
        if (p) { check_keys(*r,true); consume_pickup_cue(*r); }
    }
    if (p) {
        each("cue-consumed");
        const auto delivered=repeat->flight.CaptureCheckpoint(); load(repeat,delivered,p);
        repeat->items->PlaySounds([&](int){ throw std::logic_error("restored a delivered pickup cue"); });
        Require(repeat->gun->TakeAppearanceSound()==-1,"restored a delivered appearance cue");
        snapshot(*repeat,"reload","cue-consumed");
    }
    for (auto* r:{&control,&untouched,cold.get(),warm.get(),repeat.get()}) ArmMissile(*r);
    const auto buffered=repeat->flight.CaptureCheckpoint(); load(repeat,buffered,p);
    Require(repeat->gun->TakeAppearanceSound()==-1,"consumed cue replayed");
    each("buffered");
    for (unsigned n=2;n<=40;++n) {
        auto axes=Turn(); axes.pitch=n<=5 ? 1:0; axes.fire=n==15||n==16;
        axes.fire_flare=n==13||n==14||n==28; axes.fire_secondary=n==31||n==32;
        const auto ns=n==2 ? 1 : TickEnd(n)-TickEnd(n-1);
        for (auto* r:{&control,&untouched,cold.get(),warm.get(),repeat.get()}) {
            Require(OneOrdinaryTick(r->flight,axes,ns) && r->flight.Ticks()==n,"unexpected native dispatch");
            if (p) {
                check_keys(*r,true);
                r->items->PlaySounds([&](int){ throw std::logic_error("unexpected pickup cue after contact"); });
            }
        }
        each("tick"+std::to_string(n));
        auto cp=repeat->flight.CaptureCheckpoint();
        if (n==2) Require(repeat->gun->TakeSecondaryFire().count==1,"capture drained launch report");
        load(repeat,cp,p);
        if (n==2) Require(!repeat->gun->TakeSecondaryFire().count,"launch report replayed");
        snapshot(*repeat,"reload","tick"+std::to_string(n));
    }
    snapshot(untouched,"untouched","tick40");
    load(warm,saved,p); snapshot(*warm,"reused","first");
    if (p) {
        check_keys(*warm,true); consume_pickup_cue(*warm);
        std::cerr<<"P NATIVE CONTACT PASS: blue removed; red remained active through tick 40; cue phase restored\n";
    }
    std::cout<<"DONE\n";
}
} // namespace
#include "d1_three_room_reconstruction.h"
int main(int argc,char** argv) {
    try {
        if (argc==3 && (std::string(argv[1])=="--reconstruct-A" || std::string(argv[1])=="--reconstruct-P")) {
            reconstruction::run(argv[2],std::string(argv[1])=="--reconstruct-P"); return 0;
        }
        if (argc==2 && std::string(argv[1])=="--existing-test") { TestFlightContinuation(); return 0; }
        const bool p=argc==2 && std::string(argv[1])=="--pickup";
        if (argc!=1 && !p) throw std::invalid_argument("unexpected native probe argument");
        native_projection(p);
        return 0;
    } catch (const std::exception& e) { std::cerr<<e.what()<<"\n"; return 1; }
}
