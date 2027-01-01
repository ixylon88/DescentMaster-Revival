// Synthetic factory/morph witnesses, on the pinned native flight interfaces.
#include "core/flight_checkpoint.h"
#include "core/flight_simulation.h"
#include "tests/laser_fixtures.h"
#include "tests/trigger_runtime_fixtures.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
using namespace descent;
using namespace gameplay;
using math::one;
struct Lane { const char* name; unsigned rooms, prefix, stations; bool occupied, quota; };
constexpr Lane free_lane{"free",2,2,1,false,false};
constexpr Lane pressure{"pressure",2,348,1,false,false};
constexpr Lane occupied{"occupied",1,2,1,true,false};
constexpr Lane quota{"quota",17,2,16,false,true};

void Check(bool ok,const char* why) { if (!ok) throw std::runtime_error(why); }
void Vec(std::ostream& out,const math::FixedVector& x) { out<<'['<<x[0]<<','<<x[1]<<','<<x[2]<<']'; }
void Matrix(std::ostream& out,const math::FixedMatrix& x) {
    out<<'['; for (unsigned i=0;i<3;++i) { if (i) out<<','; Vec(out,x[i]); } out<<']';
}
struct Observer:MatcenObserver {
    std::vector<std::array<int,3>> events;
    void OnMatcenActivated(std::size_t s) noexcept override { events.push_back({0,static_cast<int>(s),-1}); }
    void OnMatcenGrid(std::size_t s) noexcept override { events.push_back({1,static_cast<int>(s),-1}); }
    void OnMatcenBlocked(std::size_t s) noexcept override { events.push_back({2,static_cast<int>(s),-1}); }
    void OnMatcenCreated(std::size_t s,int slot) noexcept override { events.push_back({3,static_cast<int>(s),slot}); }
    void OnMatcensReset() noexcept override { events.clear(); }
};
struct Run {
    Lane lane;
    std::shared_ptr<const physics::D1Collision> world;
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<D1Laser> gun;
    physics::FlightSimulation flight;
    std::shared_ptr<Observer> observer=std::make_shared<Observer>();
    explicit Run(Lane l):lane(l),world(collision_fixture::Corridor(l.rooms).Build()),
        items(std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},PlayerResources{},2)),
        gun(std::make_shared<D1Laser>(laser_fixture::Definitions(),laser_fixture::Guns(),world,items,nullptr,2,nullptr,
            std::nullopt,std::nullopt,std::nullopt,std::nullopt,laser_fixture::Concussion())),
        flight({},trigger_runtime_fixture::ship,world,one,false,{},{},{},{},items,gun)
    {
        auto model=std::make_shared<RobotMorph>();
        model->radius=3*one;
        RobotMorph::Part root,child;
        RobotMorph::Point x,y,z;
        x.target={2*one,0,0}; y.target={-2*one,0,0}; z.target={0,2*one,0};
        root.points={x,y}; child.parent=0; child.points={z};
        model->parts={root,child}; model->Prepare();
        auto type=laser_fixture::GuidanceTarget({0,0,10*one},0);
        type.radius=3*one; type.strength=1000*one; type.drag=one; type.type_id=1; type.factory_model=model;
        auto second=type; second.type_id=2;
        HomingTargets prefix(l.prefix);
        if (l.quota) {
            auto target=laser_fixture::GuidanceTarget({0,0,10*one},0);
            target.radius=3*one; target.strength=one; target.score_value=500; target.sounds.explosion=11;
            prefix[1]=target;
        }
        gun->BindRobots(std::move(prefix),{}, {std::nullopt,type,second});
        std::vector<Matcen> sites;
        for (unsigned i=0;i<l.stations;++i) sites.push_back({l.occupied?0:static_cast<int>(i+1),l.quota?2u:6u});
        gun->BindMatcens(std::move(sites),one);
        gun->BindAppearance(one,73);
        gun->SetMatcenObserver(observer);
    }
    void Step(bool fire=false) {
        physics::FlightAxes axes{}; axes.fire=fire;
        flight.Advance(axes,16666667);
    }
    const Matcen& Site(unsigned i=0) const { return gun->Matcens().at(i); }
    std::string Read() const
    {
        const auto f=flight.CaptureCheckpoint();
        const auto& a=f.launcher;
        std::ostringstream s;
        s<<"{\"tick\":"<<f.ticks<<",\"remainder\":"<<f.remainder<<",\"time\":"<<flight.GameTime()
         <<",\"prefix\":"<<a.level_slots<<",\"score\":"<<f.pilot.score<<",\"kills\":"<<f.pilot.total_kills
         <<",\"level_kills\":"<<gun->RobotKills()<<",\"energy\":"<<f.pilot.energy<<",\"shields\":"<<f.pilot.shields
         <<",\"factory_random\":"<<a.factories.random<<",\"offspring_random\":"<<a.offspring_random
         <<",\"path_random\":"<<a.path_random<<",\"ship\":"; Vec(s,f.ship.position);
        s<<",\"stations\":[";
        for (std::size_t i=0;i<gun->Matcens().size();++i) {
            if (i) s<<',';
            const auto& m=gun->Matcens()[i];
            s<<'['<<m.segment<<','<<m.types<<','<<(m.enabled?"true":"false")<<','<<(m.forming?"true":"false")
             <<','<<m.lives<<','<<m.capacity<<','<<m.remaining<<','<<m.timer<<']';
        }
        s<<"],\"changes\":[";
        for (std::size_t i=0;i<a.factories.changed.size();++i) { if (i) s<<','; s<<a.factories.changed[i].station; }
        s<<"],\"generated\":[";
        for (std::size_t i=0;i<a.generated.size();++i) {
            if (i) s<<',';
            const auto& g=a.generated[i]; const auto& origin=std::get<GeneratedRobot::Factory>(g.source);
            s<<"{\"slot\":"<<a.level_slots+i<<",\"type\":"<<g.type<<",\"station\":"<<origin.station
             <<",\"initial_orientation\":"; Matrix(s,origin.initial_orientation);
            s<<",\"shields\":"<<g.shields<<",\"segment\":"<<g.motion.segment<<",\"position\":"; Vec(s,g.motion.position);
            s<<",\"velocity\":"; Vec(s,g.motion.velocity);
            s<<",\"orientation\":"; Matrix(s,g.motion.orientation);
            s<<",\"spin\":"; Vec(s,g.motion.rotational_velocity);
            s<<",\"path_count\":"<<g.awareness.path.count<<",\"pursuit\":"<<static_cast<int>(g.awareness.pursuit)
             <<",\"memory\":"<<g.awareness.memory<<",\"parts\":[";
            for (std::size_t j=0;j<origin.parts.size();++j) {
                if (j) s<<',';
                const auto& p=origin.parts[j]; s<<'['<<static_cast<int>(p.phase)<<",[";
                for (std::size_t k=0;k<p.points.size();++k) {
                    if (k) s<<',';
                    s<<'['; Vec(s,p.points[k].position); s<<','<<p.points[k].remaining<<']';
                } s<<"]]";
            } s<<"]}";
        }
        s<<"],\"effects\":[";
        for (std::size_t i=0;i<a.impacts.size();++i) {
            if (i) s<<',';
            const auto& e=a.impacts[i];
            s<<'['<<e.slot<<','<<e.age<<',';
            if (const auto* grid=std::get_if<std::size_t>(&e.source)) s<<"\"grid\","<<*grid;
            else if (const auto* hit=std::get_if<ImpactCheckpoint::PilotRepel>(&e.source)) s<<"\"pilot\","<<hit->station;
            else if (const auto* blast=std::get_if<ImpactCheckpoint::RobotBlast>(&e.source)) s<<"\"death\","<<blast->robot;
            else s<<"\"other\",-1";
            s<<']';
        }
        s<<"],\"deaths\":[";
        for (std::size_t i=0;i<a.deaths.size();++i) {
            if (i) s<<',';
            const auto& d=a.deaths[i]; s<<'['<<d.slot<<',';
            if (d.elapsed) s<<*d.elapsed; else s<<"null"; s<<']';
        }
        s<<"]}";
        return s.str();
    }
    unsigned Audio() {
        unsigned n=0; gun->PlayMatcenSounds([&](std::size_t,math::Fixed,math::Fixed){++n;}); return n;
    }
};
void State(Run& a,const char* phase) {
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"phase\":\""<<phase<<"\",\"state\":"<<a.Read()<<"}\n";
}
void Equal(Run& a,Run& b) { Check(a.Read()==b.Read(),"selected factory state diverged"); }
void Fresh(Run& a,std::unique_ptr<Run>& peer,const char* phase)
{
    peer=std::make_unique<Run>(a.lane); peer->flight.RestoreCheckpoint(a.flight.CaptureCheckpoint());
    Equal(a,*peer); Check(peer->observer->events.empty(),"replayed factory report");
    State(a,phase);
}
void Step(Run& a,Run& b,bool fire=false) {
    a.observer->events.clear(); b.observer->events.clear();
    a.Step(fire); b.Step(fire); Equal(a,b);
    Check(a.observer->events==b.observer->events,"future factory event mismatch");
}
template<class Mutate>
void Reject(Run& a,Mutate mutate,const char* label)
{
    Run r(a.lane); auto good=a.flight.CaptureCheckpoint(),bad=good;
    mutate(bad);
    const auto source=a.Read();
    const auto before=r.gun->CaptureLauncher();
    bool rejected=false;
    try { r.flight.RestoreCheckpoint(bad); } catch(const std::invalid_argument&) { rejected=true; }
    const auto after=r.gun->CaptureLauncher();
    Check(rejected && !r.flight.Ticks() && !r.gun->ChildrenCreated() && !r.gun->RobotKills() &&
          after.factories.changed.empty() && before.factories.random==after.factories.random &&
          before.free_slots==after.free_slots && source==a.Read(),"factory rejection not transactional");
    r.flight.RestoreCheckpoint(good);
    Check(r.Read()==source,"factory retry differs");
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"reject\":\""<<label<<"\"}\n";
}
void Activate(Run& a,std::unique_ptr<Run>& peer)
{
    a.Step(); Fresh(a,peer,"entry");
    for (unsigned i=0;i<a.lane.stations;++i) a.gun->TriggerMatcen(a.Site(i).segment);
    Check(a.observer->events.size()==a.lane.stations,"activation count");
    Fresh(a,peer,"activated");
}
void Grid(Run& a,std::unique_ptr<Run>& peer)
{
    Step(a,*peer); Check(a.Site().forming,"grid not started");
    Fresh(a,peer,"grid");
    // Deliberate, previously documented presentation queue policy.
    unsigned n=a.Audio(),m=peer->Audio();
    Check(n==a.lane.stations && m==0 && !a.Audio() && !peer->Audio(),"grid sound policy");
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"grid_audio\":["<<n<<','<<m<<"]}\n";
}
void Small(Lane l)
{
    Run a(l); std::unique_ptr<Run> peer;
    Activate(a,peer);
    if (l.occupied) {
        Step(a,*peer); Check(a.items->Player().shields==96*one && !a.Site().forming,"pilot repel");
        Fresh(a,peer,"repelled");
        for (unsigned i=0;i<240 && a.items->Player().shields==96*one;++i) Step(a,*peer);
        Check(a.items->Player().shields==92*one && !a.gun->ChildrenCreated(),"second repel");
        Fresh(a,peer,"repelled_again");
        return;
    }
    Grid(a,peer);
    for (unsigned i=0;i<10;++i) Step(a,*peer);
    Fresh(a,peer,"waiting");
    if (l.prefix==2) {
        Reject(a,[](auto& f){f.launcher.factories.changed[0].state.capacity=6;},"capacity");
        Reject(a,[](auto& f){f.launcher.factories.changed[0].state.lives=3;},"lives");
        Reject(a,[](auto& f){f.launcher.factories.changed[0].state.types=2;},"types");
        Reject(a,[](auto& f){f.launcher.factories.changed[0].state.forming=false; f.launcher.factories.changed[0].state.enabled=false;},"deadline");
        Reject(a,[](auto& f){f.launcher.factories.changed[0].state.timer=one;},"pending_timer");
        Reject(a,[](auto& f){f.launcher.impacts[0].age+=1;},"grid_age");
    }
    for (unsigned i=0;i<60 && a.Site().forming;++i) Step(a,*peer);
    Check(!a.Site().forming && a.Site().capacity==4,"station charge not spent");
    Fresh(a,peer,"attempt");
    if (l.prefix>2) {
        Check(!a.gun->ChildrenCreated(),"capacity block incorrectly produced");
        for (unsigned i=0;i<20;++i) Step(a,*peer);
        Fresh(a,peer,"suffix");
        return;
    }
    Check(a.gun->ChildrenCreated()==1 && a.gun->Morph(2),"missing growing robot");
    Reject(a,[](auto& f){std::get<GeneratedRobot::Factory>(f.launcher.generated[0].source).station=99;},"source_station");
    Reject(a,[](auto& f){auto& p=std::get<GeneratedRobot::Factory>(f.launcher.generated[0].source).parts;p[1].phase=RobotMorph::Part::Growing;},"hidden_child");
    Reject(a,[](auto& f){auto& p=std::get<GeneratedRobot::Factory>(f.launcher.generated[0].source).parts;p[0].points[0].remaining=one;},"point_time");
    Reject(a,[](auto& f){auto& p=std::get<GeneratedRobot::Factory>(f.launcher.generated[0].source).parts;p[0].points.pop_back();},"point_count");
    bool child=false,done=false;
    for (unsigned i=0;i<100;++i) {
        Step(a,*peer);
        const auto* morph=a.gun->Morph(2);
        if (morph && !child && morph->parts[1].phase==RobotMorph::Part::Growing) {
            child=true; Fresh(a,peer,"child_growing");
        }
        if (!morph) { done=true; Fresh(a,peer,"mature"); break; }
    }
    Check(child && done,"hierarchy not completed");
}
void Quota()
{
    Run a(quota); std::unique_ptr<Run> peer;
    Activate(a,peer); Grid(a,peer);
    for (unsigned i=0;i<60 && a.gun->ChildrenCreated()<15;++i) Step(a,*peer);
    Check(a.gun->ChildrenCreated()==15 && a.Site(15).forming && a.Site(15).capacity==5,"quota not saturated");
    unsigned morphs=0;
    for (int i=2;i<17;++i) morphs+=a.gun->Morph(i)!=nullptr;
    Check(morphs==5,"morph limit");
    Fresh(a,peer,"quota_full");
    const auto frozen=a.Site(15).timer;
    for (unsigned i=0;i<1800 && a.Site(15).enabled;++i) Step(a,*peer);
    Check(!a.Site(15).enabled && a.Site(15).timer==frozen && a.Site(15).forming,"quota freeze/lifetime");
    Fresh(a,peer,"expired");
    a.gun->TriggerMatcen(a.Site(15).segment);
    Check(a.Site(15).enabled && a.Site(15).forming && a.Site(15).lives==1,"reactivation");
    Fresh(a,peer,"reactivated");
    for (unsigned i=0;i<12;++i) Step(a,*peer);
    Check(a.Site(15).timer==Matcen::activation_timer && a.gun->ChildrenCreated()==15,"reactivation frozen");
    Fresh(a,peer,"frozen");
    for (unsigned i=0;i<60 && a.gun->RobotKills()==0;++i) Step(a,*peer,true);
    Check(a.gun->RobotKills()==1 && a.gun->ChildrenCreated()==16 && a.Site(15).capacity==4 && !a.Site(15).forming,
          "kill did not free same-tick quota");
    Fresh(a,peer,"quota_released");
    for (unsigned i=0;i<60;++i) Step(a,*peer);
    Fresh(a,peer,"suffix");
}
}
int main()
{
    try {
        Small(free_lane); Small(pressure); Small(occupied); Quota();
        std::cout<<"{\"status\":\"PASS\"}\n";
        return 0;
    } catch(const std::exception& e) { std::cerr<<"FACTORY CAPTURE FAIL: "<<e.what()<<'\n'; return 1; }
}
