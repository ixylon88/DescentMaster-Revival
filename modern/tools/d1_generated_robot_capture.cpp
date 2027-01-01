// Independent research adapter: only the pinned project fixtures and public
// simulation/checkpoint interfaces. No commercial mine or game data.
#include "core/flight_checkpoint.h"
#include "core/flight_simulation.h"
#include "core/d1_robot_offspring.h"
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

void Check(bool ok,const char* why)
{
    if (!ok) throw std::runtime_error(why);
}
template<class T,class Emit>
void Arr(std::ostream& out,const T& list,Emit emit)
{
    out<<'[';
    bool first=true;
    for (const auto& x:list) {
        if (!first) out<<',';
        first=false;
        emit(out,x);
    }
    out<<']';
}
template<class T>
void Num(std::ostream& out,const T& x) { out<<+x; }
void Vec(std::ostream& out,const math::FixedVector& x) { Arr(out,x,Num<math::Fixed>); }
void Motion(std::ostream& out,const physics::FlightState& x)
{
    out<<"{\"segment\":"<<x.segment<<",\"position\":";
    Vec(out,x.position);
    out<<",\"velocity\":"; Vec(out,x.velocity);
    out<<",\"rotational_velocity\":"; Vec(out,x.rotational_velocity);
    out<<",\"orientation\":"; Arr(out,x.orientation,Vec);
    out<<",\"turnroll\":"<<x.turnroll<<'}';
}
void AI(std::ostream& out,const RobotAwareness& x)
{
    out<<"{\"intent\":"<<static_cast<int>(x.intent)<<",\"pursuit\":"<<static_cast<int>(x.pursuit)
       <<",\"goal_side\":"<<x.goal_side<<",\"visibility\":"<<x.visibility
       <<",\"previous_visibility\":"<<x.previous_visibility<<",\"since_check\":"<<x.since_check
       <<",\"memory\":"<<x.memory<<",\"alert\":"<<x.alert<<",\"last_seen\":";
    Vec(out,x.last_seen);
    out<<",\"skip\":"<<x.skip<<",\"pursuing\":"<<(x.pursuing?"true":"false")
       <<",\"danger_shot\":"<<x.danger_shot<<",\"next_fire\":"<<x.next_fire
       <<",\"gun\":"<<x.gun<<",\"rapid\":"<<x.rapid<<",\"stimulus\":"<<static_cast<int>(x.stimulus)
       <<",\"path\":{\"index\":"<<x.path.index<<",\"direction\":"<<x.path.direction
       <<",\"submode\":"<<x.path.submode<<",\"points\":[";
    for (int i=0;i<x.path.count;++i) {
        if (i) out<<',';
        out<<'['<<x.path.segments[i]<<',';
        Vec(out,x.path.points[i]);
        out<<']';
    }
    out<<"]}}";
}
void Joints(std::ostream& out,const RobotJoints& x)
{
    const auto model=[](auto& o,const auto& angles) {
        Arr(o,angles,[](auto& a,const auto& b){ Arr(a,b,Num<std::int16_t>); });
    };
    out<<"{\"current\":"<<static_cast<int>(x.current)<<",\"goal\":"<<static_cast<int>(x.goal)
       <<",\"angles\":"; model(out,x.angles);
    out<<",\"goals\":"; model(out,x.goals);
    out<<",\"rates\":"; model(out,x.rates);
    out<<'}';
}
struct Lane {
    const char* name;
    std::size_t prefix;
    bool fixed;
    std::uint8_t count, probability;
};
constexpr Lane lanes[]={{"fixed",2,true,2,0},{"none",2,false,8,0},
    {"random",2,false,8,16},{"partial",347,true,2,0},{"pressure",348,true,2,0}};

struct Run {
    Lane lane;
    std::shared_ptr<const physics::D1Collision> world=collision_fixture::Corridor(1).Build();
    static PlayerResources Entry() {
        PlayerResources p;
        p.total_kills=7;
        p.score=1200;
        return p;
    }
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},Entry(),2);
    std::shared_ptr<D1Laser> gun=std::make_shared<D1Laser>(
        laser_fixture::Definitions(),laser_fixture::Guns(),world,items,nullptr,2,nullptr,
        std::nullopt,std::nullopt,std::nullopt,std::nullopt,laser_fixture::Concussion());
    physics::FlightSimulation flight{{},trigger_runtime_fixture::ship,world,one,false,{},{},{},{},items,gun};
    explicit Run(Lane l):lane(l)
    {
        auto parent=laser_fixture::GuidanceTarget({0,0,10*one},0);
        parent.radius=3*one;
        parent.strength=one;
        parent.score_value=500;
        parent.sounds.explosion=11;
        parent.contents={2,1,l.count,l.probability,l.fixed};
        auto child=laser_fixture::GuidanceTarget({0,0,10*one},0);
        child.type_id=1;
        child.radius=one/2;
        child.strength=4*one;
        child.movable=true;
        child.drag=one/16;
        child.score_value=200;
        HomingTargets prefix(l.prefix);
        prefix[1]=parent;
        gun->BindRobots(std::move(prefix),{}, {std::nullopt,child});
        gun->BindAppearance(one,73);
    }
    void Step(bool fire=false) {
        physics::FlightAxes axes{};
        axes.fire=fire;
        flight.Advance(axes,16666667);
    }
    std::string Read() const
    {
        const auto f=flight.CaptureCheckpoint();
        const auto& a=f.launcher;
        std::ostringstream s;
        s<<"{\"tick\":"<<f.ticks<<",\"remainder\":"<<f.remainder<<",\"time\":"<<flight.GameTime()
         <<",\"score\":"<<f.pilot.score<<",\"kills\":"<<f.pilot.total_kills
         <<",\"energy\":"<<f.pilot.energy<<",\"shields\":"<<f.pilot.shields
         <<",\"prefix\":"<<a.level_slots<<",\"offspring_random\":"<<a.offspring_random
         <<",\"item_random\":"<<a.item_random<<",\"factory_random\":"<<a.factories.random
         <<",\"shot_sequence\":"<<a.shot_sequence<<",\"bolts\":"<<a.bolts.size()
         <<",\"impacts\":"<<a.impacts.size()<<",\"parent\":{\"shields\":"<<a.targets.at(0).shields
         <<",\"motion\":"; Motion(s,a.targets.at(0).motion);
        s<<",\"ai\":"; AI(s,a.targets.at(0).awareness);
        s<<",\"joints\":"; Joints(s,a.targets.at(0).joints);
        s<<"},\"generated\":[";
        for (std::size_t i=0;i<a.generated.size();++i) {
            if (i) s<<',';
            const auto& g=a.generated[i];
            const auto& child=std::get<GeneratedRobot::Child>(g.source);
            s<<"{\"slot\":"<<a.level_slots+i<<",\"type\":"<<g.type
             <<",\"parent\":"<<child.parent<<",\"origin_segment\":"<<child.segment
             <<",\"origin\":"; Vec(s,child.position);
            s<<",\"shields\":"<<g.shields<<",\"motion\":"; Motion(s,g.motion);
            s<<",\"ai\":"; AI(s,g.awareness);
            s<<",\"joints\":"; Joints(s,g.joints);
            s<<'}';
        }
        s<<"],\"deaths\":";
        Arr(s,a.deaths,[](auto& o,const auto& d){
            Check(!d.boss,"unexpected boss");
            o<<'['<<d.slot<<',';
            if (d.elapsed) o<<*d.elapsed; else o<<"null";
            o<<']';
        });
        s<<",\"blasts\":[";
        bool first=true;
        for (const auto& impact:a.impacts) {
            const auto* blast=std::get_if<ImpactCheckpoint::RobotBlast>(&impact.source);
            if (!blast) continue;
            if (!first) s<<',';
            first=false;
            s<<'['<<impact.slot<<','<<blast->robot<<','<<impact.age<<']';
        }
        s<<"]}";
        return s.str();
    }
};

void State(Run& a,const char* phase) {
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"phase\":\""<<phase<<"\",\"state\":"<<a.Read()<<"}\n";
}
void Pair(Run& a,Run& b,const char* phase) {
    Check(a.Read()==b.Read(),"selected native robot state diverged");
    State(a,phase);
}
template<class Mutate>
void Reject(Run& outgoing,const physics::FlightCheckpoint& good,Mutate mutate,const char* label)
{
    Run r(outgoing.lane);
    auto bad=good;
    mutate(bad);
    const auto before=r.gun->CaptureLauncher();
    const auto source=outgoing.Read();
    const auto pilot=r.items->Player();
    bool rejected=false;
    try { r.flight.RestoreCheckpoint(bad); } catch (const std::invalid_argument&) { rejected=true; }
    const auto after=r.gun->CaptureLauncher();
    Check(rejected && !r.flight.Ticks() && !r.gun->ChildrenCreated() && !r.gun->RobotKills() &&
          before.offspring_random==after.offspring_random && before.free_slots==after.free_slots &&
          before.targets[0].shields==after.targets[0].shields && after.deaths.empty() &&
          r.items->Player().score==pilot.score && r.items->Player().total_kills==pilot.total_kills &&
          source==outgoing.Read(),"bad candidate mutated or accepted");
    r.flight.RestoreCheckpoint(good);
    Check(r.Read()==source,"valid retry differs");
    std::cout<<"{\"lane\":\""<<outgoing.lane.name<<"\",\"reject\":\""<<label<<"\"}\n";
}

void Test(Lane lane)
{
    Run a(lane);
    a.Step();
    State(a,"before");
    for (unsigned i=0;i<60 && a.gun->RobotKills()==0;++i) a.Step(true);
    Check(a.gun->RobotKills()==1,"parent not killed");
    const auto killed=a.flight.CaptureCheckpoint();
    Check(killed.launcher.generated.empty() && killed.launcher.deaths.size()==1,"premature release");
    Run b(lane);
    b.flight.RestoreCheckpoint(killed);
    Pair(a,b,"killed");
    bool released=false;
    for (unsigned i=0;i<90;++i) {
        a.Step(); b.Step();
        Check(a.Read()==b.Read(),"pre-release suffix mismatch");
        const auto now=a.flight.CaptureCheckpoint();
        if (now.launcher.deaths[0].elapsed && *now.launcher.deaths[0].elapsed>=robot_death_delay) {
            released=true;
            break;
        }
    }
    Check(released,"no breakup");
    Pair(a,b,"release");
    const auto births=a.gun->TakeRobotBirths(),other=b.gun->TakeRobotBirths();
    Check(births.size()==1 && other.size()==1,"one birth attempt expected");
    const auto r=births[0],q=other[0];
    Check(r.parent==1 && r.first_slot==static_cast<int>(lane.prefix) &&
          r.created==a.gun->ChildrenCreated() && r.requested==q.requested && r.created==q.created &&
          r.parent==q.parent && r.first_slot==q.first_slot,"birth report mismatch");
    std::cout<<"{\"lane\":\""<<lane.name<<"\",\"report\":["<<r.parent<<','<<r.requested<<','
             <<r.created<<','<<r.first_slot<<"]}\n";
    const auto saved=a.flight.CaptureCheckpoint();
    Run c(lane);
    c.flight.RestoreCheckpoint(saved);
    Check(c.gun->TakeRobotBirths().empty(),"restore replayed birth notification");
    Pair(a,c,"reload");
    if (std::string(lane.name)=="fixed") {
        Check(saved.launcher.generated.size()==2,"fixed pair expected");
        Reject(a,saved,[](auto& f){std::get<GeneratedRobot::Child>(f.launcher.generated[0].source).parent=2;},"self_parent");
        Reject(a,saved,[](auto& f){std::get<GeneratedRobot::Child>(f.launcher.generated[0].source).parent=0;},"nonrobot_parent");
        Reject(a,saved,[](auto& f){std::get<GeneratedRobot::Child>(f.launcher.generated[0].source).segment=99;},"origin_room");
        Reject(a,saved,[](auto& f){f.launcher.generated[0].type=2;},"type");
        Reject(a,saved,[](auto& f){++std::get<GeneratedRobot::Child>(f.launcher.generated[1].source).position[0];},"sibling_origin");
        Reject(a,saved,[](auto& f){f.launcher.generated.push_back(f.launcher.generated.back());},"too_many_children");
        Reject(a,saved,[](auto& f){f.launcher.generated[0].shields=4*one+1;},"shields");
        Reject(a,saved,[](auto& f){f.launcher.generated[0].awareness.path.index=1;},"path");
        Reject(a,saved,[](auto& f){f.launcher.deaths.clear();},"missing_parent_death");
    }
    bool removed=false;
    for (unsigned i=0;i<90;++i) {
        a.Step(); c.Step();
        Check(a.Read()==c.Read(),"post-release suffix mismatch");
        Check(a.gun->TakeRobotBirths().empty() && c.gun->TakeRobotBirths().empty(),"repeated birth");
        if (!removed && !a.flight.CaptureCheckpoint().launcher.deaths[0].elapsed) {
            removed=true;
            Pair(a,c,"removed");
        }
        if (removed && i>=44) break;
    }
    Check(removed,"parent hull still present");
    Pair(a,c,"suffix");
    Run d(lane);
    d.flight.RestoreCheckpoint(a.flight.CaptureCheckpoint());
    Pair(a,d,"suffix_reload");
    Check(d.gun->TakeRobotBirths().empty() && a.items->Player().score==1700 &&
          a.items->Player().total_kills==8,"duplicate credit or event");
}

// Direct allocation probes, explicitly separate from flight scenarios.
// Use the exact native helper but independent fixture counts/stream.
void Allocation()
{
    auto t=laser_fixture::GuidanceTarget({0,0,10*one},0);
    t.type_id=1;
    const HomingTargets types{std::nullopt,t};
    for (unsigned capacity=0;capacity<=3;++capacity) {
        std::uint32_t random=1;
        const auto result=CreateRobotOffspring(RobotContents{2,1,3,0,true},types,{0,0,10*one},0,{},capacity,random);
        std::cout<<"{\"allocation\":["<<capacity<<','<<result.requested<<','<<result.children.size()<<','<<random<<"]}\n";
        Check(result.requested==3 && result.children.size()==capacity,"capacity probe");
    }
}
}
int main()
{
    try {
        for (const auto& lane:lanes) Test(lane);
        Allocation();
        std::cout<<"{\"status\":\"PASS\"}\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"GENERATED CAPTURE FAIL: "<<e.what()<<'\n';
        return 1;
    }
}
