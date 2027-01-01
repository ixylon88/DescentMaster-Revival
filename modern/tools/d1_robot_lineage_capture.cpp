// Synthetic, stationary-target lineage experiment. The pinned project
// supplies the flight, projectile collision, breakup and checkpoint owners.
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
constexpr unsigned generations=6;
constexpr int step_ns=16666667;
struct Lane { const char* name; std::size_t prefix; unsigned births; };
constexpr Lane lanes[]={{"chain",346,generations},{"blocked",347,1}};

void Check(bool ok,const char* why)
{
    if (!ok) throw std::runtime_error(why);
}
void Vec(std::ostream& out,const math::FixedVector& x)
{
    out<<'['<<x[0]<<','<<x[1]<<','<<x[2]<<']';
}
void Motion(std::ostream& out,const physics::FlightState& x)
{
    out<<"{\"segment\":"<<x.segment<<",\"position\":";
    Vec(out,x.position);
    out<<",\"velocity\":"; Vec(out,x.velocity);
    out<<",\"rotational_velocity\":"; Vec(out,x.rotational_velocity);
    out<<",\"orientation\":[";
    for (unsigned i=0;i<3;++i) {
        if (i) out<<',';
        Vec(out,x.orientation[i]);
    }
    out<<"],\"turnroll\":"<<x.turnroll<<'}';
}
int Points(unsigned type) { return type ? 200+10*static_cast<int>(type) : 500; }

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
        const auto make=[](unsigned type) {
            auto robot=laser_fixture::GuidanceTarget({0,0,10*one},0);
            robot.type_id=type;
            robot.radius=3*one;
            robot.strength=one;
            robot.score_value=Points(type);
            robot.sounds.explosion=11;
            // Deliberately nonmoving aim targets. The native release velocity
            // is observed at birth, then this artificial drag stops it on the
            // next tick. No claim about stock robot movement/drag.
            robot.drag=one;
            if (type<generations)
                robot.contents={2,static_cast<std::uint8_t>(type+1),1,0,true};
            return robot;
        };
        HomingTargets prefix(l.prefix),types(generations+1);
        prefix[1]=make(0);
        for (unsigned i=1;i<=generations;++i) types[i]=make(i);
        gun->BindRobots(std::move(prefix),{},std::move(types));
        gun->BindAppearance(one,73);
    }
    void Step(bool fire=false) {
        physics::FlightAxes axes{};
        axes.fire=fire;
        flight.Advance(axes,step_ns);
    }
    std::string Read() const
    {
        const auto f=flight.CaptureCheckpoint();
        const auto& a=f.launcher;
        std::ostringstream s;
        s<<"{\"tick\":"<<f.ticks<<",\"remainder\":"<<f.remainder<<",\"time\":"<<flight.GameTime()
         <<",\"prefix\":"<<a.level_slots<<",\"robot_slots\":"<<gun->RobotSlots()
         <<",\"score\":"<<f.pilot.score<<",\"kills\":"<<f.pilot.total_kills
         <<",\"level_kills\":"<<gun->RobotKills()<<",\"energy\":"<<f.pilot.energy
         <<",\"shields\":"<<f.pilot.shields<<",\"lives\":"<<unsigned(f.pilot.lives)
         <<",\"offspring_random\":"<<a.offspring_random<<",\"item_random\":"<<a.item_random
         <<",\"factory_random\":"<<a.factories.random<<",\"bolts\":"<<a.bolts.size()
         <<",\"impacts\":"<<a.impacts.size()<<",\"shot_sequence\":"<<a.shot_sequence
         <<",\"root\":{\"shields\":"<<a.targets.at(0).shields<<",\"hull\":"
         <<(gun->RobotVisible(1)?"true":"false")<<",\"motion\":";
        Motion(s,a.targets.at(0).motion);
        s<<"},\"generated\":[";
        for (std::size_t i=0;i<a.generated.size();++i) {
            if (i) s<<',';
            const auto& g=a.generated[i];
            const auto& source=std::get<GeneratedRobot::Child>(g.source);
            const auto slot=a.level_slots+i;
            s<<"{\"slot\":"<<slot<<",\"type\":"<<g.type<<",\"parent\":"<<source.parent
             <<",\"origin_segment\":"<<source.segment<<",\"origin\":";
            Vec(s,source.position);
            s<<",\"shields\":"<<g.shields<<",\"hull\":"<<(gun->RobotVisible(static_cast<int>(slot))?"true":"false")
             <<",\"motion\":"; Motion(s,g.motion);
            // Narrow selected AI/pose observation, not the complete AI owner.
            s<<",\"awareness\":["<<static_cast<int>(g.awareness.intent)<<','<<static_cast<int>(g.awareness.stimulus)
             <<','<<g.awareness.alert<<"],\"pose\":["<<static_cast<int>(g.joints.current)<<','
             <<static_cast<int>(g.joints.goal)<<"]}";
        }
        s<<"],\"deaths\":[";
        for (std::size_t i=0;i<a.deaths.size();++i) {
            if (i) s<<',';
            const auto& d=a.deaths[i];
            Check(!d.boss,"ordinary lineage only");
            s<<'['<<d.slot<<',';
            if (d.elapsed) s<<*d.elapsed; else s<<"null";
            s<<']';
        }
        // Shared impact allocation order and association only, not full
        // spatial effect state. Parent blast can outlive its hull.
        s<<"],\"blasts\":[";
        bool first=true;
        for (const auto& effect:a.impacts) {
            const auto* blast=std::get_if<ImpactCheckpoint::RobotBlast>(&effect.source);
            if (!blast) continue;
            if (!first) s<<',';
            first=false;
            s<<'['<<effect.slot<<','<<blast->robot<<','<<effect.age<<']';
        }
        s<<"]}";
        return s.str();
    }
};

void State(Run& a,unsigned generation,const char* phase) {
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"generation\":"<<generation
             <<",\"phase\":\""<<phase<<"\",\"state\":"<<a.Read()<<"}\n";
}
void Equal(Run& a,Run& b) { Check(a.Read()==b.Read(),"lineage continuation diverged"); }

void Fresh(Run& a,std::unique_ptr<Run>& peer,unsigned generation,const char* phase)
{
    peer=std::make_unique<Run>(a.lane);
    peer->flight.RestoreCheckpoint(a.flight.CaptureCheckpoint());
    Equal(a,*peer);
    Check(peer->gun->TakeRobotBirths().empty() && peer->gun->TakeRobotKills().empty(),
          "restore replayed a notification");
    State(a,generation,phase);
}

template<class Mutate>
void Reject(Run& a,const physics::FlightCheckpoint& good,Mutate mutate,const char* label)
{
    Run r(a.lane);
    auto bad=good;
    mutate(bad);
    const auto source=a.Read();
    const auto before=r.gun->CaptureLauncher();
    bool rejected=false;
    try { r.flight.RestoreCheckpoint(bad); } catch(const std::invalid_argument&) { rejected=true; }
    const auto after=r.gun->CaptureLauncher();
    Check(rejected && !r.flight.Ticks() && !r.gun->ChildrenCreated() && !r.gun->RobotKills() &&
          before.offspring_random==after.offspring_random && before.free_slots==after.free_slots &&
          before.targets[0].shields==after.targets[0].shields && after.deaths.empty() &&
          r.items->Player().score==1200 && r.items->Player().total_kills==7 && source==a.Read(),
          "lineage rejection mutated state or accepted");
    r.flight.RestoreCheckpoint(good);
    Check(r.Read()==source,"lineage valid retry differs");
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"reject\":\""<<label<<"\"}\n";
}

void Test(Lane lane)
{
    Run a(lane);
    std::unique_ptr<Run> peer;
    a.Step();
    Fresh(a,peer,0,"entry");
    int expected_score=1200;
    for (unsigned gen=0;gen<=lane.births;++gen) {
        const int slot=gen ? static_cast<int>(lane.prefix+gen-1) : 1;
        Check(a.gun->RobotVisible(slot) && a.gun->RobotShields(slot)==one,"target not ready");
        Check(a.gun->RobotKills()==gen,"previous death count");
        for (unsigned i=0;i<120 && a.gun->RobotKills()==gen;++i) {
            a.Step(true); peer->Step(true);
            Equal(a,*peer);
        }
        Check(a.gun->RobotKills()==gen+1 && a.gun->RobotShields(slot)<0,"actual weapon did not kill expected generation");
        expected_score+=Points(gen);
        const auto kills=a.gun->TakeRobotKills(),other=peer->gun->TakeRobotKills();
        Check(kills.size()==1 && other.size()==1 && kills[0].slot==slot && other[0].slot==slot &&
              kills[0].credited && other[0].credited && kills[0].points==Points(gen) &&
              other[0].points==Points(gen) && kills[0].score==expected_score &&
              a.items->Player().score==expected_score && a.items->Player().total_kills==8+gen &&
              kills[0].cause==RobotKillCause::Direct && other[0].cause==RobotKillCause::Direct &&
              kills[0].source_robot==-1 && other[0].source_robot==-1,"kill ledger/report");
        std::cout<<"{\"lane\":\""<<lane.name<<"\",\"generation\":"<<gen<<",\"kill\":["
                 <<slot<<','<<kills[0].points<<','<<kills[0].score<<"]}\n";
        Fresh(a,peer,gen,"killed");
        bool released=false;
        for (unsigned i=0;i<60;++i) {
            a.Step(); peer->Step();
            Equal(a,*peer);
            const auto f=a.flight.CaptureCheckpoint();
            const auto& d=f.launcher.deaths.back();
            if (d.elapsed && *d.elapsed>=robot_death_delay) { released=true; break; }
        }
        Check(released && a.gun->RobotVisible(slot),"no active breakup");
        const auto births=a.gun->TakeRobotBirths(),other_births=peer->gun->TakeRobotBirths();
        const bool attempt=gen<generations;
        const unsigned created=gen<lane.births ? 1u : 0u;
        Check(births.size()==static_cast<unsigned>(attempt) && other_births.size()==births.size(),"birth report count");
        if (attempt) {
            const auto r=births[0],q=other_births[0];
            Check(r.parent==slot && q.parent==slot && r.requested==1 && q.requested==1 &&
                  r.created==created && q.created==created && r.first_slot==static_cast<int>(lane.prefix+gen) &&
                  r.first_slot==q.first_slot,"birth lineage report");
            std::cout<<"{\"lane\":\""<<lane.name<<"\",\"generation\":"<<gen<<",\"birth\":["
                     <<r.parent<<','<<r.requested<<','<<r.created<<','<<r.first_slot<<"]}\n";
        }
        else std::cout<<"{\"lane\":\""<<lane.name<<"\",\"generation\":"<<gen<<",\"birth\":null}\n";
        Check(a.gun->ChildrenCreated()==gen+created,"append ledger");
        Fresh(a,peer,gen,"breakup");
        if (gen==1 && std::string(lane.name)=="chain") {
            const auto good=a.flight.CaptureCheckpoint();
            Reject(a,good,[](auto& f){std::get<GeneratedRobot::Child>(f.launcher.generated[1].source).parent=1;},"wrong_generation_parent");
            Reject(a,good,[](auto& f){std::get<GeneratedRobot::Child>(f.launcher.generated[1].source).parent=346+1;},"self_parent");
            Reject(a,good,[](auto& f){f.launcher.deaths.pop_back();},"missing_generated_death");
            Reject(a,good,[](auto& f){f.launcher.deaths.back().elapsed=0;},"parent_before_breakup");
            Reject(a,good,[](auto& f){f.launcher.generated[0].shields=one;},"dead_marked_live");
            Reject(a,good,[](auto& f){f.launcher.generated.erase(f.launcher.generated.begin());},"discarded_ancestor");
            Reject(a,good,[](auto& f){std::swap(f.launcher.generated[0],f.launcher.generated[1]);},"reordered_ancestors");
            Reject(a,good,[](auto& f){f.launcher.impacts.back().source=ImpactCheckpoint::RobotBlast{1,0,{0,0,10*one},{}};},"blast_wrong_parent");
        }
        bool removed=false,quiet=false;
        for (unsigned i=0;i<180;++i) {
            a.Step(); peer->Step();
            Equal(a,*peer);
            Check(a.gun->TakeRobotBirths().empty() && peer->gun->TakeRobotBirths().empty() &&
                  a.gun->TakeRobotKills().empty() && peer->gun->TakeRobotKills().empty(),"duplicate event");
            if (!removed && !a.gun->RobotVisible(slot)) {
                removed=true;
                Fresh(a,peer,gen,"removed");
            }
            const auto f=a.flight.CaptureCheckpoint();
            if (removed && f.launcher.impacts.empty() && f.launcher.bolts.empty()) {
                quiet=true;
                Fresh(a,peer,gen,"quiet");
                break;
            }
        }
        Check(removed && quiet && a.gun->ChildrenCreated()==gen+created,"hull/effect did not complete");
    }
    Check(a.gun->RobotSlots()==lane.prefix+lane.births && a.gun->RobotKills()==lane.births+1 &&
          !a.gun->RobotVisible(static_cast<int>(lane.prefix+lane.births-1)),"final retained ledger");
    for (unsigned j=0;j<60;++j) { a.Step(); peer->Step(); Equal(a,*peer); }
    Fresh(a,peer,lane.births,"final");
}
}
int main()
{
    try {
        for (const auto lane:lanes) Test(lane);
        std::cout<<"{\"status\":\"PASS\"}\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"LINEAGE CAPTURE FAIL: "<<e.what()<<'\n';
        return 1;
    }
}
