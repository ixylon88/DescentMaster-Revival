// Research observer for an invented corridor. Fixture parameters follow the
// project's pinned tests/gate_continuation_tests.cpp (#253/#250).
#include "collision_fixtures.h"
#include "continuation_fixture.h"
#include "core/flight_checkpoint.h"
#include "core/flight_simulation.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
using namespace descent;
using namespace gameplay;
using namespace physics;
using namespace math;
constexpr int boss_id=2;
struct Lane { const char* name; unsigned prefix,rooms,end; bool blocked,shared; };
constexpr Lane lanes[]={{"free",6,12,1809,false,false},{"pilot_block",6,12,380,true,false},
    {"object_full",349,12,380,false,false},{"effect_pressure",345,12,1809,false,false},
    {"shared",6,19,362,false,true}};
void Check(bool ok,const char* why) { if (!ok) throw std::runtime_error(why); }
void Vec(std::ostream& out,const FixedVector& x) { out<<'['<<x[0]<<','<<x[1]<<','<<x[2]<<']'; }
void Matrix(std::ostream& out,const FixedMatrix& x) {
    out<<'['; for (unsigned i=0;i<3;++i) { if (i) out<<','; Vec(out,x[i]); } out<<']';
}
void Parts(std::ostream& out,const std::vector<FormingPart>& parts) {
    out<<'[';
    for (std::size_t i=0;i<parts.size();++i) {
        if (i) out<<',';
        out<<'['<<static_cast<int>(parts[i].phase)<<",[";
        for (std::size_t j=0;j<parts[i].points.size();++j) {
            if (j) out<<',';
            out<<'['; Vec(out,parts[i].points[j].position); out<<','<<parts[i].points[j].remaining<<']';
        }
        out<<"]]";
    }
    out<<']';
}
std::shared_ptr<animation::D1Effects> Warning() {
    std::vector<animation::EffectDefinition> clips(BossGate::effect+1);
    auto& clip=clips.back();
    clip.frame_time=one/8; clip.bitmaps={2,3,4}; clip.wall_texture=0;
    return std::make_shared<animation::D1Effects>(std::move(clips),std::vector<std::uint16_t>{1});
}
std::shared_ptr<D1Pickups> Items() {
    DropTypes drops{};
    for (unsigned id:{1u,2u,22u}) drops[id]={one/2,one/8,4,-1};
    return std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},PlayerResources{},0,drops);
}
FlightState Start(const D1Collision& mine,bool block) {
    const auto first=RobotBoss(mine,1,one,nullptr,true).PickArrival(mine,0,0).value();
    FlightState pilot;
    if (block) { pilot.segment=first.segment; pilot.position=first.position; }
    else { pilot.position={0,0,15*one}; pilot.orientation=DirectionMatrix(Subtract(first.position,pilot.position)); }
    return pilot;
}
std::shared_ptr<D1Laser> Launcher(const std::shared_ptr<D1Collision>& mine,
                                  const std::shared_ptr<D1Pickups>& items,Lane lane) {
    LaserDefinition shot;
    shot.wait=one/8; shot.energy=one; shot.radius=one/4; shot.length=one;
    shot.lifetime=one/6; shot.speed.fill(240*one); shot.strength.fill(one); shot.flash_sound=83;
    std::array<LaserDefinition,4> levels; levels.fill(shot);
    auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},mine,items,nullptr,0);
    auto model=std::make_shared<RobotMorph>();
    model->radius=one; model->parts.resize(2);
    model->parts[0].points={{{2*one,0,0}},{{-2*one,0,0}},{{0,0,0}}};
    model->parts[1].parent=0; model->parts[1].points={{{0,one,0}},{{0,0,0}}};
    model->Prepare();
    HomingRobot actor;
    actor.segment=0; actor.position=mine->Center(0); actor.radius=one; actor.strength=0;
    actor.mass=4096*one; actor.death_time=one/2; actor.death_clip=3; actor.movable=false;
    actor.factory_model=model; actor.score_value=123; actor.contents={7,1,1,0,true};
    actor.sounds.explosion=11;
    HomingTargets types(23),level(lane.prefix);
    for (unsigned id=0;id<types.size();++id) { actor.type_id=id; types[id]=actor; }
    types[2]->strength=100*one;
    actor.type_id=21; actor.boss=2; actor.movable=true; actor.behavior=RobotBehavior::Normal;
    actor.segment=1; actor.position=mine->Center(1); actor.strength=100*one;
    RobotSkill skill; skill.turn_time=one; skill.field_of_view=-one; actor.skills.fill(skill);
    level[boss_id]=actor;
    gun->BindRobots(std::move(level),{},std::move(types));
    gun->SetRobotControls({true,false,nullptr});
    if (lane.shared) {
        auto probe=gun->Bosses().at(boss_id);
        const auto room=probe.PickArrival(*mine,0,0)->segment;
        std::vector<Matcen> sites;
        for (int i=2;i<static_cast<int>(lane.rooms);++i) if (i!=room) sites.push_back({i,1u<<2});
        gun->BindMatcens(std::move(sites),one);
    }
    return gun;
}
struct Observer:BossObserver {
    unsigned attempts=0; int created=-1;
    void OnBossTeleport(std::size_t,int) noexcept override {}
    void OnBossShot(std::size_t) noexcept override {}
    void OnBossDeathFlash(std::size_t) noexcept override {}
    void OnGateAttempt(std::size_t) noexcept override { ++attempts; }
    void OnGateCreated(std::size_t,int id) noexcept override { created=id; }
    void OnBossesReset() noexcept override { Clear(); }
    void Clear() noexcept { attempts=0; created=-1; }
};
struct Run {
    Lane lane;
    std::shared_ptr<D1Collision> mine;
    std::shared_ptr<animation::D1Effects> effects=Warning();
    std::shared_ptr<D1Pickups> items=Items();
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<Observer> observer=std::make_shared<Observer>();
    explicit Run(Lane l):lane(l),mine(collision_fixture::Corridor(l.rooms).Build()),gun(Launcher(mine,items,lane)),
        flight(Start(*mine,l.blocked),{3*one,one/16,6*one,one/4,0},mine,one,false,
               nullptr,effects,nullptr,nullptr,items,gun) {
        gun->SetBossObserver(observer);
    }
    const RobotBoss& Boss() const { return gun->Bosses().at(boss_id); }
    const BossGate& Gate() const { return Boss().cycle.gate; }
    void Tick(unsigned tick,bool fire=false) {
        observer->Clear();
        FlightAxes axes; axes.fire=fire;
        flight.Advance(axes,16'666'667);
        Check(flight.Ticks()==tick && !flight.Death().Active(),"lost tick");
    }
    void Trigger(unsigned first,unsigned last) {
        for (unsigned i=first;i<last;++i) gun->TriggerMatcen(gun->Matcens()[i].segment);
    }
    std::string Read() const {
        const auto f=flight.CaptureCheckpoint(); const auto& l=f.launcher;
        const auto& b=l.bosses.at(0); const auto& g=b.gate.value();
        const auto& w=effects->State(BossGate::effect);
        std::ostringstream s;
        s<<"{\"tick\":"<<f.ticks<<",\"remainder\":"<<f.remainder<<",\"time\":"<<flight.GameTime()
         <<",\"prefix\":"<<l.level_slots<<",\"boss\":["<<b.slot<<','<<static_cast<int>(b.kind)<<','
         <<b.time<<','<<b.start<<','<<b.last_teleport<<','<<b.random<<','<<(b.hit?"true":"false")<<']'
         <<",\"gate\":["<<g.last<<','<<g.random<<','<<static_cast<int>(g.signal)<<']'
         <<",\"warning\":["<<(w.stopped?"true":"false")<<','<<w.frame<<','<<w.time_left<<','<<effects->Bitmap(0)<<']'
         <<",\"rooms\":[";
        for (std::size_t i=0;i<Boss().gate_rooms.size();++i) { if(i) s<<','; s<<Boss().gate_rooms[i]; }
        s<<"],\"boss_room\":"<<gun->RobotMotion(boss_id).segment<<",\"boss_position\":"; Vec(s,gun->RobotMotion(boss_id).position);
        s<<",\"ship_room\":"<<f.ship.segment<<",\"ship\":"; Vec(s,f.ship.position);
        s<<",\"score\":"<<f.pilot.score<<",\"kills\":"<<gun->RobotKills()<<",\"energy\":"<<f.pilot.energy
         <<",\"shields\":"<<f.pilot.shields<<",\"drops\":"<<items->Objects().size()
         <<",\"factory_random\":"<<l.factories.random<<",\"offspring_random\":"<<l.offspring_random
         <<",\"path_random\":"<<l.path_random<<",\"stations\":[";
        for (std::size_t i=0;i<gun->Matcens().size();++i) {
            if(i) s<<',';
            const auto& a=gun->Matcens()[i];
            s<<'['<<a.segment<<','<<a.types<<','<<(a.enabled?"true":"false")<<','<<(a.forming?"true":"false")
             <<','<<a.lives<<','<<a.capacity<<','<<a.remaining<<','<<a.timer<<']';
        }
        s<<"],\"generated\":[";
        for (std::size_t i=0;i<l.generated.size();++i) {
            if(i) s<<',';
            const auto& a=l.generated[i]; const auto slot=l.level_slots+i;
            s<<"{\"slot\":"<<slot<<",\"type\":"<<a.type<<",\"origin\":";
            if (const auto* gate=std::get_if<GeneratedRobot::Gate>(&a.source)) {
                s<<"[\"gate\","<<gate->segment<<','; Vec(s,gate->position); s<<"],\"parts\":"; Parts(s,gate->parts);
            } else {
                const auto& factory=std::get<GeneratedRobot::Factory>(a.source);
                s<<"[\"factory\","<<factory.station<<','; Matrix(s,factory.initial_orientation); s<<"],\"parts\":"; Parts(s,factory.parts);
            }
            s<<",\"alive\":"<<(gun->RobotVisible(static_cast<int>(slot))?"true":"false")
             <<",\"shields\":"<<a.shields<<",\"room\":"<<a.motion.segment<<",\"position\":"; Vec(s,a.motion.position);
            s<<",\"velocity\":"; Vec(s,a.motion.velocity); s<<",\"orientation\":"; Matrix(s,a.motion.orientation);
            s<<",\"spin\":"; Vec(s,a.motion.rotational_velocity);
            s<<",\"path_count\":"<<a.awareness.path.count<<",\"pursuit\":"<<static_cast<int>(a.awareness.pursuit)<<'}';
        }
        s<<"],\"deaths\":[";
        for (std::size_t i=0;i<l.deaths.size();++i) {
            if(i) s<<',';
            const auto& a=l.deaths[i]; s<<'['<<a.slot<<','; if(a.elapsed) s<<*a.elapsed; else s<<"null"; s<<']';
        }
        s<<"],\"effects\":[";
        for (std::size_t i=0;i<gun->Impacts().size();++i) {
            if(i) s<<',';
            const auto& a=gun->Impacts()[i];
            s<<'['<<a.slot<<','<<a.age<<','<<a.clip<<','<<a.size<<','<<a.segment<<','; Vec(s,a.position); s<<']';
        }
        s<<"],\"bolts\":"<<gun->Bolts().size()<<",\"debris\":"<<gun->RobotDebris().size()<<'}';
        return s.str();
    }
};
void Equal(const Run& a,const Run& b) {
    if(a.Read()!=b.Read()) throw std::runtime_error(std::string("selected restore difference ")+a.lane.name+
                                                   " "+std::to_string(a.flight.Ticks()));
    continuation_fixture::CompareProduction(*a.gun,*b.gun,Check);
}
void Reject(Run& a) {
    const auto good=a.flight.CaptureCheckpoint(); const auto source=a.Read();
    const auto try_change=[&](const char* label,auto change) {
        Run fresh(a.lane); const auto initial=fresh.gun->CaptureLauncher(); auto bad=good; change(bad.launcher);
        bool rejected=false;
        try { fresh.flight.RestoreCheckpoint(bad); } catch(const std::invalid_argument&) { rejected=true; }
        const auto after=fresh.gun->CaptureLauncher();
        Check(rejected && !fresh.flight.Ticks() && after.generated.empty() && after.deaths.empty() &&
              after.impacts.empty() && after.free_slots==initial.free_slots &&
              fresh.Gate().last==0 && fresh.Gate().random==1 && !fresh.gun->TakeGateSound(boss_id),
              "invalid candidate modified live state");
        fresh.flight.RestoreCheckpoint(good); Equal(a,fresh);
        std::cout<<"{\"lane\":\"free\",\"reject\":\""<<label<<"\"}\n";
    };
    try_change("missing_gate",[](auto& c){ c.bosses[0].gate.reset(); });
    try_change("future_gate",[](auto& c){ ++c.bosses[0].gate->last; });
    try_change("zero_gate",[](auto& c){ c.bosses[0].gate->last=0; });
    try_change("invalid_signal",[](auto& c){ c.bosses[0].gate->signal=static_cast<BossGate::Signal>(99); });
    try_change("lost_birth",[](auto& c){ c.generated.clear(); });
    try_change("duplicate_birth",[](auto& c){ c.generated.push_back(c.generated.front()); });
    try_change("wrong_type",[](auto& c){ c.generated[0].type=2; });
    try_change("wrong_room",[](auto& c){ std::get<GeneratedRobot::Gate>(c.generated[0].source).segment=-1; });
    try_change("outside_origin",[](auto& c){std::get<GeneratedRobot::Gate>(c.generated[0].source).position[1]=40*one;});
    try_change("missing_part",[](auto& c){ std::get<GeneratedRobot::Gate>(c.generated[0].source).parts.pop_back(); });
    Check(a.Read()==source,"source changed on reject");
}
void State(Run& a,std::unique_ptr<Run>& peer,const char* phase,bool pending) {
    const auto snapshot=a.flight.CaptureCheckpoint();
    peer=std::make_unique<Run>(a.lane);
    peer->flight.RestoreCheckpoint(snapshot); Equal(a,*peer);
    Check(!peer->observer->attempts && peer->observer->created==-1 && !peer->gun->TakeGateSound(boss_id),
          "replayed gate event or cue");
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"phase\":\""<<phase<<"\",\"attempt\":"
             <<a.observer->attempts<<",\"created\":"<<a.observer->created<<",\"pending_audio\":"
             <<(pending?"true":"false")<<",\"state\":"<<a.Read()<<"}\n";
}
void Explore(Lane lane) {
    Run a(lane); auto peer=std::make_unique<Run>(lane);
    if(lane.shared) { a.Trigger(0,15); peer->Trigger(0,15); }
    for (unsigned tick=1;tick<=lane.end;++tick) {
        const bool fire=!lane.shared && tick==1571;
        if(std::string(lane.name)=="effect_pressure" && (tick==1657 || tick==1733)) {
            auto probe=a.Boss(); const auto next=probe.PickArrival(*a.mine,0,3).value();
            const auto& pilot=a.flight.State();
            Check(a.gun->CanGateAt(next) && !next.Overlaps(pilot.segment,pilot.position,2*one)
                  && a.gun->Bolts().empty() && a.gun->RobotDebris().empty() &&
                  a.gun->Impacts().size()==(tick==1657 ? 1u : 0u),"non-budget obstacle masks gate probe");
        }
        a.Tick(tick,fire); peer->Tick(tick,fire); Equal(a,*peer);
        Check(a.observer->attempts==peer->observer->attempts && a.observer->created==peer->observer->created,
              "future gate events differ");
        const auto cue=a.gun->TakeGateSound(boss_id),other=peer->gun->TakeGateSound(boss_id);
        Check(bool(cue)==bool(other) && (!cue || (cue->left==other->left && cue->right==other->right))
              && bool(cue)==(a.observer->created>=0) && !a.gun->TakeGateSound(boss_id)
              && !peer->gun->TakeGateSound(boss_id),"gate cue mismatch");
        // A separate fresh restore before draining the first arrival is
        // performed in Pending below; ordinary cuts follow event delivery.
        const bool cut=tick==1 || tick==150 || tick==151 || tick==300 || tick==302 || tick==330 ||
          tick==376 || tick==1576 || tick==1590 || tick==1605 || tick==1656 || tick==lane.end ||
          a.observer->attempts || (lane.shared && (tick==32 || tick==33));
        if(cut) State(a,peer,"tick",false);
        if(tick==301 && std::string(lane.name)=="free") Reject(a);
        if(lane.shared && tick==301) {
            Check(a.gun->ChildrenCreated()==16 && a.gun->RobotKills()==0,"gate obeyed station quota");
            const auto saved=a.flight.CaptureCheckpoint(); auto bad=saved;
            std::swap(bad.launcher.generated.front(),bad.launcher.generated.back());
            Run trial(lane); bool rejected=false;
            try { trial.flight.RestoreCheckpoint(bad); } catch(const std::invalid_argument&) { rejected=true; }
            Check(rejected && !trial.flight.Ticks() && !trial.gun->ChildrenCreated(),"unordered production accepted");
            trial.flight.RestoreCheckpoint(saved); Equal(a,trial);
            std::cout<<"{\"lane\":\"shared\",\"reject\":\"factory_after_quota\"}\n";
            const auto last=a.gun->Matcens().size()-1;
            a.Trigger(static_cast<unsigned>(last),static_cast<unsigned>(last+1));
            peer->Trigger(static_cast<unsigned>(last),static_cast<unsigned>(last+1));
            a.observer->Clear(); State(a,peer,"activated_last",false);
        }
        if(lane.shared && tick==302)
            Check(a.gun->Matcens().back().timer==Matcen::activation_timer &&
                  !a.gun->Matcens().back().forming,"station escaped shared quota");
    }
}
void Pending() {
    Run a(lanes[0]); std::unique_ptr<Run> peer;
    for(unsigned t=1;t<=301;++t) a.Tick(t);
    State(a,peer,"pending",true);
    Check(a.gun->TakeGateSound(boss_id).has_value() && !a.gun->TakeGateSound(boss_id),"capture consumed pending cue");
    std::cout<<"{\"pending_audio\":[1,0]}\n";
}
void Boundaries() {
    for(const std::int64_t offset:{std::int64_t(0),std::int64_t(65536)*one}) {
        for(const auto elapsed:{5*one/2,5*one/2+1,5*one,5*one+1}) {
            BossGate g; g.last=offset;
            const auto due=g.Due(offset+elapsed,0,0,false);
            std::cout<<"{\"boundary\":["<<offset<<','<<elapsed<<','<<(due?"true":"false")<<','
                     <<g.last<<','<<static_cast<int>(g.signal)<<"]}\n";
        }
    }
    for(bool seen:{false,true}) {
        BossGate g; const auto due=g.Due(5*one+1,0,600*one,seen);
        std::cout<<"{\"visibility\":["<<(seen?"true":"false")<<','<<(due?"true":"false")<<','
                 <<g.last<<','<<static_cast<int>(g.signal)<<"]}\n";
    }
}
}
int main() {
    try { for(const auto& lane:lanes) Explore(lane); Pending(); Boundaries(); std::cout<<"{\"status\":\"PASS\"}\n"; }
    catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
