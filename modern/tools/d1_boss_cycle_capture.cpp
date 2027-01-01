// Controlled research observer. Fixture parameters follow the project's
// pinned robot_continuation_tests.cpp and reactor_continuation_tests.cpp.
#include "collision_fixtures.h"
#include "continuation_fixture.h"
#include "core/flight_checkpoint.h"
#include "core/flight_simulation.h"
#include "laser_fixtures.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
using namespace descent;
using namespace gameplay;
using namespace physics;
using namespace math;
struct Lane { const char* name; bool live,super; unsigned shot,end; };
constexpr Lane lanes[]={{"live",true,false,0,1195},{"live_super",true,true,0,1195},
    {"early_roll",false,true,1,540},{"late_roll",false,true,300,732},
    {"terminal",false,true,171,603}};
void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
void Vec(std::ostream& out,const FixedVector& x) { out<<'['<<x[0]<<','<<x[1]<<','<<x[2]<<']'; }
void Matrix(std::ostream& out,const FixedMatrix& a) {
    out<<'['; for(unsigned i=0;i<3;++i) { if(i) out<<','; Vec(out,a[i]); } out<<']';
}
std::shared_ptr<D1Collision> Mine(Lane l) {
    collision_fixture::Corridor corridor(l.live?5:3);
    if (!l.live) for(unsigned i=0;i<2;++i) corridor.segments[i].walls[4]=corridor.segments[i+1].walls[5]=true;
    return corridor.Build();
}
std::shared_ptr<D1Doors> Doors(Lane l,const D1Collision& mine) {
    if(l.live) return {};
    DoorDefinition front{{{{0,4,8,1},{1,5,8,1}}},one,6};
    DoorDefinition back{{{{1,4,8,1},{2,5,8,1}}},2*one,8};
    front.open_sound=15; back.open_sound=16;
    return std::make_shared<D1Doors>(std::vector<DoorDefinition>{front,back},mine);
}
std::shared_ptr<D1Triggers> Triggers(Lane l,const D1Collision& mine) {
    if(l.live) return {};
    return std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{{16,2*one,{}}},
        std::vector<TriggerWall>{{0,4,1,-1,D1WallType::Door},{1,5,0,-1,D1WallType::Door},
                                 {1,4,3,-1,D1WallType::Door},{2,5,2,-1,D1WallType::Door}},
        mine,std::vector<TriggerLink>{{2,5},{0,4}},0);
}
std::shared_ptr<animation::D1Effects> Warning(Lane l) {
    if(!l.super) return {};
    std::vector<animation::EffectDefinition> clips(BossGate::effect+1);
    auto& clip=clips.back(); clip.frame_time=one/8; clip.bitmaps={2,3,4}; clip.wall_texture=0;
    return std::make_shared<animation::D1Effects>(std::move(clips),std::vector<std::uint16_t>{1});
}
FlightState Start(Lane l) { FlightState s; if(l.live) s.position[2]=-12*one; return s; }
auto Lasers(Lane l) {
    auto defs=laser_fixture::Definitions();
    if(!l.live) defs[0].strength.fill(125*one);
    return defs;
}
unsigned Slot(Lane l) { return l.live?3:2; }
void Bind(D1Laser& gun,Lane l) {
    HomingRobot boss;
    std::map<unsigned,RobotWeapon> weapons;
    if(l.live) {
        boss=HomingRobot{{0,0,14*one},false,0,2*one,100*one,0,1,false,one/2};
        boss.type_id=5; boss.mass=6*one; boss.drag=1024; boss.behavior=RobotBehavior::Still;
        boss.orientation[0][0]=boss.orientation[2][2]=-one;
        boss.skills.fill({one/4,one/2,0,0,3*one,1});
        auto guns=std::make_shared<RobotGuns>();
        guns->count=2; guns->weapon=13; guns->points[0]={0,0,2*one}; guns->points[1]={0,0,4*one};
        boss.guns=guns;
        RobotWeapon shot{laser_fixture::Definitions()[0],6,one/2};
        auto& d=shot.projectile; d.length=0; d.flash_sound=77; d.mass=one/32;
        d.strength.fill(one); d.speed.fill(72*one); d.lifetime=one/16;
        weapons.emplace(13,shot);
    } else {
        boss.position={0,0,14*one}; boss.segment=0; boss.radius=3*one; boss.strength=std::string(l.name)=="cloaked_roll"?375*one:125*one;
        boss.score_value=5000; boss.death_clip=3; boss.death_time=one/2; boss.mass=4096*one;
        boss.behavior=RobotBehavior::Normal;
        RobotSkill skill; skill.turn_time=one; skill.field_of_view=-one; boss.skills.fill(skill);
    }
    HomingTargets level(6),types;
    if(l.super) {
        auto model=std::make_shared<RobotMorph>();
        model->radius=one; model->parts.resize(1);
        model->parts[0].points={{{2*one,0,0}},{{-2*one,0,0}},{{0,0,0}}};
        model->Prepare();
        types.resize(23);
        auto helper=boss; helper.movable=false; helper.radius=one; helper.factory_model=model; helper.guns.reset();
        for(auto id:BossGate::types) { helper.type_id=id; types[id]=helper; }
    }
    boss.boss=l.super?2:1;
    level[Slot(l)]=boss;
    gun.BindRobots(std::move(level),std::move(weapons),std::move(types));
    gun.SetRobotFire(l.live);
}
struct Observer:BossObserver {
    int jump=-1,created=-1;
    unsigned shots=0,flashes=0,attempt=0;
    void OnBossTeleport(std::size_t,int dest) noexcept override { jump=dest; }
    void OnBossShot(std::size_t) noexcept override { ++shots; }
    void OnBossDeathFlash(std::size_t) noexcept override { ++flashes; }
    void OnGateAttempt(std::size_t) noexcept override { ++attempt; }
    void OnGateCreated(std::size_t,int id) noexcept override { created=id; }
    void OnBossesReset() noexcept override { Clear(); }
    void Clear() noexcept { jump=created=-1; shots=flashes=attempt=0; }
    auto Values() const { return std::tie(jump,created,shots,flashes,attempt); }
    bool Empty() const { return jump<0 && created<0 && !shots && !flashes && !attempt; }
};
struct DoorObserver:DoorActionObserver {
    unsigned count=0;
    void OnDoorOpening() noexcept override { ++count; }
    void OnDoorsReset() noexcept override { count=0; }
};
struct Run {
    Lane lane;
    std::shared_ptr<D1Collision> mine;
    std::shared_ptr<D1Doors> doors;
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<animation::D1Effects> effects;
    std::shared_ptr<D1Pickups> pilot;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<Observer> observer=std::make_shared<Observer>();
    std::shared_ptr<DoorObserver> opening=std::make_shared<DoorObserver>();
    explicit Run(Lane l):lane(l),mine(Mine(l)),doors(Doors(l,*mine)),triggers(Triggers(l,*mine)),effects(Warning(l)),
        pilot(std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},PlayerResources{},4)),
        gun(std::make_shared<D1Laser>(Lasers(l),laser_fixture::Guns(),mine,pilot,doors,4)),
        flight(Start(l),{4*one,one/16,12*one,one/4,0},mine,one,false,doors,effects,triggers,{},pilot,gun) {
        Bind(*gun,l); gun->SetBossObserver(observer);
        if(doors) doors->SetObserver(opening);
    }
    const RobotBoss& Boss() const { return gun->Bosses().at(Slot(lane)); }
    const BossCycle& Cycle() const { return Boss().cycle; }
    void Tick(unsigned t) {
        observer->Clear(); opening->count=0;
        FlightAxes axes;
        axes.fire=lane.live?(t==1 || t==31 || t==140):(t==lane.shot || (std::string(lane.name)=="cloaked_roll" && t==90));
        flight.Advance(axes,16'666'667);
        Check(flight.Ticks()==t && !flight.Death().Active(),"lost tick");
    }
    auto Cues() {
        std::vector<std::tuple<int,Fixed,Fixed>> cue;
        gun->PlayBossDeathSounds(Slot(lane),[&](int id,Fixed left,Fixed right){cue.emplace_back(id,left,right);});
        return cue;
    }
    std::string Core() const {
        const auto& c=Cycle(); const auto id=static_cast<int>(Slot(lane));
        std::ostringstream s;
        s<<'['<<c.time<<','<<c.start<<','<<c.end<<','<<c.last_teleport<<','<<c.random<<','
         <<(c.hit?"true":"false")<<','<<(c.cloaked?"true":"false")<<','<<c.death.elapsed<<','<<c.death.random
         <<','<<c.gate.last<<','<<c.gate.random<<','<<static_cast<int>(c.gate.signal)
         <<','<<gun->RobotShields(id)<<','<<gun->RobotMotion(id).segment<<','<<(gun->RobotVisible(id)?"true":"false")
         <<','<<(gun->RobotExploding(id)?"true":"false")<<','<<gun->Awareness(id).next_fire<<']';
        return s.str();
    }
    std::string Read() const {
        const auto f=flight.CaptureCheckpoint(); const auto& l=f.launcher;
        const auto id=Slot(lane); const auto& b=l.bosses.at(0); const auto& motion=gun->RobotMotion(static_cast<int>(id));
        std::ostringstream s;
        s<<"{\"tick\":"<<f.ticks<<",\"time\":"<<flight.GameTime()<<",\"remainder\":"<<f.remainder
         <<",\"slot\":"<<b.slot<<",\"kind\":"<<static_cast<int>(b.kind)<<",\"core\":"<<Core()
         <<",\"target_cloaked\":"<<(gun->RobotTarget(static_cast<int>(id)).cloaked?"true":"false")
         <<",\"rooms\":[";
        for(std::size_t i=0;i<Boss().rooms.size();++i) { if(i) s<<','; s<<Boss().rooms[i]; }
        s<<"],\"gate_rooms\":[";
        for(std::size_t i=0;i<Boss().gate_rooms.size();++i) { if(i) s<<','; s<<Boss().gate_rooms[i]; }
        s<<"],\"position\":"; Vec(s,motion.position); s<<",\"velocity\":"; Vec(s,motion.velocity);
        s<<",\"orientation\":"; Matrix(s,motion.orientation); s<<",\"spin\":"; Vec(s,motion.rotational_velocity);
        s<<",\"ship\":"; Vec(s,f.ship.position);
        s<<",\"score\":"<<f.pilot.score<<",\"kills\":"<<gun->RobotKills()<<",\"total_kills\":"<<f.pilot.total_kills
         <<",\"energy\":"<<f.pilot.energy<<",\"shields\":"<<f.pilot.shields<<",\"deaths\":[";
        for(std::size_t i=0;i<l.deaths.size();++i) {
            if(i) s<<',';
            const auto& d=l.deaths[i]; s<<'['<<d.slot<<','; if(d.elapsed) s<<*d.elapsed; else s<<"null";
            s<<','; if(d.boss) s<<'['<<d.boss->elapsed<<','<<d.boss->random<<']'; else s<<"null"; s<<']';
        }
        s<<"],\"generated\":[";
        for(std::size_t i=0;i<l.generated.size();++i) {
            if(i) s<<',';
            const auto& g=l.generated[i]; const auto& origin=std::get<GeneratedRobot::Gate>(g.source);
            s<<'['<<l.level_slots+i<<','<<g.type<<','<<origin.segment<<','; Vec(s,origin.position);
            s<<','<<g.shields<<','<<(gun->RobotVisible(static_cast<int>(l.level_slots+i))?"true":"false")<<','<<g.motion.segment<<',';
            Vec(s,g.motion.position); s<<",[";
            for(std::size_t j=0;j<origin.parts.size();++j) {
                if(j) s<<',';
                const auto& p=origin.parts[j]; s<<'['<<static_cast<int>(p.phase)<<",[";
                for(std::size_t k=0;k<p.points.size();++k) {
                    if(k) s<<',';
                    s<<'['; Vec(s,p.points[k].position); s<<','<<p.points[k].remaining<<']';
                } s<<"]]";
            } s<<"]]";
        }
        s<<"],\"effects\":[";
        for(std::size_t i=0;i<gun->Impacts().size();++i) {
            if(i) s<<',';
            const auto& e=gun->Impacts()[i];
            s<<'['<<e.slot<<','<<e.age<<','<<e.clip<<','<<e.size<<','<<e.segment<<','; Vec(s,e.position);
            s<<','<<e.attached_to<<','<<e.destroyed_robot<<']';
        }
        s<<"],\"warning\":";
        if(effects) { const auto& w=effects->State(BossGate::effect); s<<'['<<(w.stopped?"true":"false")<<','<<w.frame<<','<<w.time_left<<','<<effects->Bitmap(0)<<']'; }
        else s<<"null";
        s<<",\"countdown\":";
        if(triggers) {
            const auto& c=triggers->Reactor();
            s<<'['<<(c.destroyed?"true":"false")<<','<<c.timer<<','<<c.seconds<<','<<c.white<<','<<c.random
             <<','<<c.audio.voice<<','<<c.audio.sirens<<','<<(c.audio.detonated?"true":"false")<<']';
        } else s<<"null";
        s<<",\"doors\":[";
        if(doors) for(unsigned i=0;i<2;++i) {
            if(i) s<<',';
            const auto& d=doors->Status(i);
            s<<'['<<static_cast<int>(d.phase[0])<<','<<static_cast<int>(d.phase[1])<<','<<d.time<<','<<d.frame
             <<','<<d.front<<']';
        }
        s<<"],\"bolts\":"<<gun->Bolts().size()<<",\"path_random\":"<<l.path_random<<'}';
        return s.str();
    }
};
void Equal(const Run& a,const Run& b) {
    const auto id=Slot(a.lane); const auto& p=a.pilot->Player(); const auto& q=b.pilot->Player();
    const auto check=[&](bool ok,const char* why) { if(!ok) throw std::runtime_error(std::string(a.lane.name)+" tick "+std::to_string(a.flight.Ticks())+" "+why); };
    check(a.Core()==b.Core() && a.flight.Ticks()==b.flight.Ticks() &&
          continuation_fixture::Motion(a.gun->RobotMotion(static_cast<int>(id)))==continuation_fixture::Motion(b.gun->RobotMotion(static_cast<int>(id))) &&
          continuation_fixture::Decision(a.gun->Awareness(static_cast<int>(id)))==continuation_fixture::Decision(b.gun->Awareness(static_cast<int>(id))) &&
          continuation_fixture::Motion(a.flight.State())==continuation_fixture::Motion(b.flight.State()) &&
          p.score==q.score && p.total_kills==q.total_kills && p.energy==q.energy && p.shields==q.shields,"boss/pilot state");
    continuation_fixture::CompareProduction(*a.gun,*b.gun,check);
    if(a.triggers) {
        const auto& x=a.triggers->Reactor(); const auto& y=b.triggers->Reactor();
        check(std::tie(x.destroyed,x.timer,x.seconds,x.white,x.random,x.audio.voice,x.audio.sirens,x.audio.detonated)
              ==std::tie(y.destroyed,y.timer,y.seconds,y.white,y.random,y.audio.voice,y.audio.sirens,y.audio.detonated),"countdown");
        for(unsigned i=0;i<2;++i) {
            const auto& u=a.doors->Status(i); const auto& v=b.doors->Status(i);
            check(std::tie(u.phase,u.flags,u.time,u.frame,u.front)==std::tie(v.phase,v.flags,v.time,v.frame,v.front),"door");
        }
    }
    if(a.effects) {
        const auto& x=a.effects->State(BossGate::effect); const auto& y=b.effects->State(BossGate::effect);
        check(std::tie(x.stopped,x.frame,x.time_left)==std::tie(y.stopped,y.frame,y.time_left),"gate warning");
    }
}
void Fresh(Run& a,std::unique_ptr<Run>& peer,const char* phase) {
    const auto saved=a.flight.CaptureCheckpoint(); const auto measured=a.Read();
    peer=std::make_unique<Run>(a.lane); peer->flight.RestoreCheckpoint(saved); Equal(a,*peer);
    Check(peer->Read()==measured && peer->observer->Empty() && !peer->opening->count &&
          peer->Cues().empty() && !peer->gun->TakeGateSound(Slot(a.lane)) && peer->gun->TakeRobotKills().empty(),
          "restore replayed old events or selected state differed");
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"phase\":\""<<phase<<"\",\"state\":"<<measured<<"}\n";
}
void Reject(Run& a) {
    const auto good=a.flight.CaptureCheckpoint();
    const auto test=[&](const char* label,auto change) {
        Run fresh(a.lane); auto bad=good; change(bad);
        bool rejected=false;
        try { fresh.flight.RestoreCheckpoint(bad); } catch(const std::invalid_argument&) { rejected=true; }
        if(!rejected) throw std::runtime_error(std::string("accepted negative: ")+label);
        Check(rejected && !fresh.flight.Ticks() && !fresh.Cycle().time && !fresh.Cycle().death.Started() &&
              !fresh.gun->ChildrenCreated() && !fresh.gun->RobotKills() && fresh.gun->Impacts().empty() &&
              (!fresh.triggers || !fresh.triggers->Reactor().destroyed) && !fresh.opening->count,
              "bad checkpoint changed target");
        fresh.flight.RestoreCheckpoint(good); Equal(a,fresh);
        std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"reject\":\""<<label<<"\"}\n";
    };
    if(a.lane.live) {
        test("future_cloak",[](auto& c){ c.launcher.bosses[0].start=c.launcher.bosses[0].time+1; });
        test("future_teleport",[](auto& c){ c.launcher.bosses[0].last_teleport=c.launcher.bosses[0].time+1; });
        test("missing_boss",[](auto& c){ c.launcher.bosses.clear(); });
        test("wrong_gate",[](auto& c){ c.launcher.bosses[0].gate=BossGate{}; });
    } else if(a.Cycle().death.elapsed==0) {
        test("roll_rng_at_start",[](auto& c){ ++c.launcher.deaths[0].boss->random; });
    } else {
        test("missing_roll",[](auto& c){ c.launcher.deaths[0].boss.reset(); });
        test("roll_elapsed",[](auto& c){ ++c.launcher.deaths[0].boss->elapsed; });
        test("removed_while_rolling",[](auto& c){ c.launcher.deaths[0].elapsed.reset(); });
        test("early_countdown",[](auto& c){ c.triggers->countdown=CountdownCheckpoint{0,{{2,5},{0,4}},one-1,{}}; });
        test("flash_owner",[](auto& c){
            const auto spark=std::find_if(c.launcher.impacts.begin(),c.launcher.impacts.end(),[](const auto& e){
                return std::holds_alternative<ImpactCheckpoint::BossFlash>(e.source);
            });
            Check(spark!=c.launcher.impacts.end(),"no spark for negative");
            std::get<ImpactCheckpoint::BossFlash>(spark->source).boss=0;
        });
    }
}
void Explore(Lane l) {
    Run a(l); auto peer=std::make_unique<Run>(l);
    Fixed prior=a.gun->RobotShields(static_cast<int>(Slot(l)));
    for(unsigned t=1;t<=l.end;++t) {
        a.Tick(t); peer->Tick(t); Equal(a,*peer);
        Check(a.observer->Values()==peer->observer->Values() && a.opening->count==peer->opening->count,"event mismatch");
        const auto& c=a.Cycle();
        const auto cue=a.Cues(),other=peer->Cues();
        const auto gate=a.gun->TakeGateSound(Slot(l)),other_gate=peer->gun->TakeGateSound(Slot(l));
        Check(cue==other && bool(gate)==bool(other_gate) &&
              (!gate || (gate->left==other_gate->left && gate->right==other_gate->right)) &&
              bool(gate)==(a.observer->created>=0),"cue mismatch");
        const auto shield=a.gun->RobotShields(static_cast<int>(Slot(l)));
        const bool damaged=shield<prior;
        prior=shield;
        std::cout<<"{\"lane\":\""<<l.name<<"\",\"step\":"<<t<<",\"core\":"<<a.Core()
                 <<",\"events\":["<<a.observer->jump<<','<<a.observer->shots<<','<<a.observer->flashes<<','
                 <<a.observer->attempt<<','<<a.observer->created<<','<<a.opening->count<<"],\"damaged\":"
                 <<(damaged?"true":"false")<<",\"cue\":[";
        for(std::size_t i=0;i<cue.size();++i) { if(i)std::cout<<','; std::cout<<std::get<0>(cue[i]); }
        std::cout<<"]}\n";
        // Cut transition neighbours and representative stable phases.
        const bool cut=t==1 || t==l.end || damaged || a.observer->jump>=0 || a.observer->shots ||
            a.observer->attempt || !cue.empty() || (l.live && (t==32 || t==33 || t==62 || t==63 ||
                t==172 || t==174 || t==293 || t==453 || t==454 || t==600 || t==601)) ||
            (!l.live && (c.death.elapsed==6*one || t==600 || t==601 || t==211 || t==212 ||
                (c.death.Started() && (t==l.shot+11 || t==l.shot+11+199 || t==l.shot+11+360 ||
                t==l.shot+11+361+13 || t==l.shot+11+361+14 || t==l.shot+11+361+29))));
        if(std::string(l.name)=="terminal" && t==543) {
            Check(c.death.Finished() && c.gate.last==FlightSimulation::TimeAt(362) &&
                  !a.observer->attempt && a.triggers->Reactor().destroyed,
                  "terminal gate was not isolated");
            Check(FlightSimulation::TimeAt(t)-c.gate.last>BossGate::Interval(4),
                  "terminal gate would not have been due");
        }
        if(std::string(l.name)=="late_roll" && t==601)
            Check(c.death.Started() && !c.death.Finished() && !c.start && c.time>10*one,
                  "late cloak deadline not isolated");
        if(cut) Fresh(a,peer,"cut");
        if(std::string(l.name)=="live" && t==173) Reject(a);
        if(std::string(l.name)=="early_roll" && (t==12 || t==211)) Reject(a);
    }
}
void CloakedRoll() {
    const Lane l{"cloaked_roll",false,true,1,520};
    Run a(l); std::unique_ptr<Run> peer;
    bool witnessed=false;
    for(unsigned t=1;t<=l.end;++t) {
        a.Tick(t);
        const auto& c=a.Cycle();
        if(t==12) Check(a.gun->RobotShields(2)==125*one && c.hit,"first shot did not wound");
        if(t==101) Check(c.death.Started() && c.cloaked,"lethal hit did not occur while cloaked");
        if(!witnessed && c.death.Started() && c.cloaked && c.time>c.end) {
            Check(t==434,"unexpected cloak boundary");
            const auto saved=a.flight.CaptureCheckpoint();
            peer=std::make_unique<Run>(l); peer->flight.RestoreCheckpoint(saved);
            Check(a.gun->RobotTarget(2).cloaked && !peer->gun->RobotTarget(2).cloaked &&
                  !peer->Cycle().cloaked && peer->Cycle().death.elapsed==c.death.elapsed,
                  "cloaked-roll restore discrepancy not reproduced");
            std::cout<<"{\"audit\":\"cloak_deadline\",\"source\":"<<a.Read()<<",\"restored\":"<<peer->Read()<<"}\n";
            witnessed=true;
        } else if(witnessed) {
            peer->Tick(t);
            if(t==435 || t==462 || t==491) {
                std::cout<<"{\"audit\":\"continuation\",\"source\":"<<a.Read()<<",\"restored\":"<<peer->Read()<<"}\n";
            }
        } else if(t==101 || t==433) {
            auto fresh=std::make_unique<Run>(l); fresh->flight.RestoreCheckpoint(a.flight.CaptureCheckpoint()); Equal(a,*fresh);
            std::cout<<"{\"audit\":\"before\",\"source\":"<<a.Read()<<",\"restored\":"<<fresh->Read()<<"}\n";
        }
        (void)a.Cues(); (void)a.gun->TakeGateSound(2);
        if(peer) { (void)peer->Cues(); (void)peer->gun->TakeGateSound(2); }
    }
    Check(witnessed,"no observed cloaked roll deadline");
}
void Pending() {
    Run a(lanes[2]); std::unique_ptr<Run> peer;
    for(unsigned t=1;t<=373;++t) {
        a.Tick(t);
        if(t==212 || t==373) {
            Fresh(a,peer,t==212?"pending_voice":"pending_blast");
            const auto cues=a.Cues();
            Check(cues.size()==1 && std::get<0>(cues[0])==(t==212?BossDeath::dying_sound:BossDeath::explosion_sound),
                  "source cue consumed by checkpoint");
            std::cout<<"{\"pending\":["<<t<<','<<std::get<0>(cues[0])<<",0]}\n";
        } else (void)a.Cues();
        (void)a.gun->TakeGateSound(Slot(a.lane));
    }
}
}
int main() {
    try { for(const auto& l:lanes) Explore(l); Pending(); CloakedRoll(); std::cout<<"{\"status\":\"PASS\"}\n"; }
    catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
