// External data-free observer: direct RNG/allocation oracle and native
// completed-tick continuation. No proprietary assets or engine edits.
#include "core/d1_robot_offspring.h"
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
#include "collision_fixtures.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace {
using namespace descent::math;
using namespace descent::physics;
using namespace descent::gameplay;
using U32=std::uint32_t;
void require(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
constexpr std::uint64_t elapsed(unsigned tick) {return (std::uint64_t(tick)*1000000000+59)/60;}
constexpr Fixed time(unsigned tick) {return Fixed(std::uint64_t(tick)*one/60);}
unsigned draw(U32& state) {
    // Explicit 64-bit calculation and truncation, independent of engine helper.
    state=static_cast<U32>(std::uint64_t(state)*1103515245+12345);
    return (state/65536)%32768;
}
unsigned count_oracle(const RobotContents& c,U32& state) {
    if(c.fixed || !c.count) return c.count;
    const unsigned r=draw(state);
    if(r>=2048u*c.probability) return 0;
    return 1+draw(state)*unsigned(c.count)/32768;
}
unsigned scatter_oracle(unsigned request,unsigned available,U32& state) {
    const unsigned created=std::min(request,available);
    const unsigned attempted=created+(created<request?1:0);
    for(unsigned i=0;i<3*attempted;++i) draw(state);
    return created;
}
auto motion(const FlightState& s) {
    return std::tie(s.position,s.velocity,s.rotational_velocity,s.orientation,s.turnroll,s.segment);
}
auto awareness(const RobotAwareness& a) {
    return std::tie(a.intent,a.path.segments,a.path.points,a.path.count,a.path.index,a.path.direction,
        a.path.submode,a.pursuit,a.goal_side,a.visibility,a.previous_visibility,a.since_check,a.memory,
        a.alert,a.last_seen,a.skip,a.pursuing,a.danger_shot,a.next_fire,a.gun,a.rapid,a.stimulus);
}
auto joints(const RobotJoints& j) {return std::tie(j.angles,j.goals,j.rates,j.goal,j.current);}
auto impact(const LaserImpact& i) {
    return std::tie(i.position,i.age,i.size,i.segment,i.clip,i.slot,i.velocity,i.drag,i.move_time,
        i.attached_to,i.pilot_hit_station,i.destroyed_robot);
}
auto bolt(const LaserBolt& b) {
    return std::tie(b.position,b.velocity,b.orientation,b.life,b.radius,b.segment,b.level,b.weapon,
        b.damage_multiplier,b.slot,b.goal,b.tracking,b.age,b.bouncing,b.last_hit,b.shields,
        b.owner_robot,b.pilot_distance,b.silent,b.stuck_segment,b.stuck_side,b.pilot_shot);
}
template<class V,class F> bool same_list(const V& a,const V& b,F key) {
    return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),
        [&](const auto& x,const auto& y){return key(x)==key(y);});
}
void roll_matrix() {
    unsigned cases=0;
    // 0xeeb9eb65 is the inverse of 1103515245 modulo 2^32.
    // Force each possible first 15-bit result and check all thresholds.
    for(unsigned r=0;r<32768;++r) for(unsigned probability=0;probability<=16;++probability)
        for(unsigned maximum:{1u,3u,12u,127u}) {
            const U32 first=(r<<16)|0x73a5u;
            U32 actual=(first-12345u)*0xeeb9eb65u, expected=actual;
            const RobotContents c{2,3,static_cast<std::uint8_t>(maximum),static_cast<std::uint8_t>(probability),false};
            const auto outcome=count_oracle(c,expected);
            require(c.RollCount(actual)==outcome && actual==expected,"15-bit probability/count oracle differs");
            ++cases;
        }
    for(unsigned m:{0u,1u,127u}) for(bool fixed:{false,true}) {
        if(m && !fixed) continue;
        U32 s=0xefe9ab12u;
        const RobotContents c{2,3,static_cast<std::uint8_t>(m),16,fixed};
        require(c.RollCount(s)==m && s==0xefe9ab12u,"fixed or empty count consumed random");
        ++cases;
    }
    std::cout<<"count oracle "<<cases<<" cases\n";
}
void scatter_matrix() {
    HomingTargets types(4);
    HomingRobot t; t.type_id=3;t.position={9*one,8*one,7*one};t.segment=1;t.radius=one;
    t.strength=12*one;t.behavior=RobotBehavior::RunFrom;types[3]=t;
    const FixedVector origin{one,2*one,3*one}, velocity{2*one,-3*one,one};
    unsigned cases=0,miss=0,empty=0,partial=0,full=0;
    for(U32 seed=1;seed<=64;++seed) for(bool fixed:{false,true})
        for(unsigned p:{0u,8u,9u,16u}) for(unsigned m:{0u,1u,3u,12u,127u}) {
            const RobotContents c{2,3,static_cast<std::uint8_t>(m),static_cast<std::uint8_t>(p),fixed};
            U32 refseed=seed, unlimited=seed;
            const unsigned requested=count_oracle(c,refseed);
            const auto baseline=CreateRobotOffspring(c,types,origin,2,velocity,127,unlimited);
            require(baseline.requested==requested && baseline.children.size()==requested,"unlimited count differs");
            for(unsigned cap:{0u,1u,2u,7u,127u}) {
                U32 actual=seed, expected=refseed;
                const unsigned created=scatter_oracle(requested,cap,expected);
                const auto batch=CreateRobotOffspring(c,types,origin,2,velocity,cap,actual);
                require(batch.requested==requested && batch.children.size()==created && actual==expected,
                    "capacity and failed draw oracle differs");
                for(unsigned i=0;i<created;++i) {
                    const auto& child=batch.children[i];
                    require(child.target.type_id==3 && child.target.position==origin && child.target.segment==2 &&
                        child.target.radius==one && child.target.orientation==identity &&
                        child.target.behavior==RobotBehavior::Normal && child.velocity==baseline.children[i].velocity &&
                        child.awareness.stimulus==RobotAlert::Hit && child.awareness.pursuit==PursuitMode::Direct &&
                        !child.awareness.path.count && !child.awareness.next_fire &&
                        child.joints.current==RobotAction::Lock && child.joints.goal==RobotAction::Lock,
                        "release identity, fresh AI or successful prefix differs");
                }
                ++cases;
                if(!requested) ++miss;
                else if(!created) ++empty;
                else if(created<requested) ++partial;
                else ++full;
            }
        }
    require(miss && empty && partial && full,"missing scatter class");
    std::cout<<"scatter oracle "<<cases<<" batches: no request "<<miss<<" zero allocation "<<empty
        <<" partial "<<partial<<" complete "<<full<<"\n";
}
struct Case {
    const char* name;
    unsigned prefix,maximum,probability;
    bool chain;
    unsigned created;
};
constexpr Case cases[]={
    {"empty-contents",6,0,16,false,0},
    {"threshold-miss",6,12,8,false,0},
    {"complete",345,12,9,false,3},
    {"partial-two",346,12,9,false,2},
    {"partial-one",347,12,9,false,1},
    {"zero-allocation",348,12,9,false,0},
    {"lineage",6,3,9,true,3}
};
struct Run {
    const Case& c;
    std::shared_ptr<D1Collision> world=collision_fixture::Corridor(7).Build();
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},PlayerResources{},2);
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    static FlightState start() {FlightState s;s.position={0,0,15*one};return s;}
    static auto launcher(const Case& c,const std::shared_ptr<D1Collision>& w,const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition d;d.wait=one/8;d.energy=one;d.radius=one/4;d.length=one;
        d.lifetime=one/6;d.speed.fill(240*one);d.strength.fill(one);d.flash_sound=83;
        std::array<LaserDefinition,4> levels;levels.fill(d);
        auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},w,items,nullptr,2);
        HomingRobot robot;robot.segment=1;robot.position=w->Center(1);robot.radius=one;
        robot.strength=0;robot.death_time=one/2;robot.death_clip=3;robot.hit_clip=-1;
        robot.movable=false;robot.mass=4096*one;robot.drag=one/3;robot.score_value=123;
        robot.sounds.explosion=11;robot.type_id=2;robot.behavior=RobotBehavior::Normal;
        robot.contents={2,3,static_cast<std::uint8_t>(c.maximum),static_cast<std::uint8_t>(c.probability),false};
        HomingTargets placed(c.prefix),types(6);placed[0]=robot;
        robot.radius=c.chain?7*one:one/2;
        robot.strength=c.chain?0:100*one;
        for(unsigned i=3;i<=5;++i){
            robot.type_id=i;robot.contents={};
            if(c.chain) robot.contents={2,static_cast<std::uint8_t>(i==5?5:i+1),1,
                static_cast<std::uint8_t>(i==3?3:i==4?2:8),false};
            types[i]=robot;
        }
        gun->BindRobots(std::move(placed),{},std::move(types));
        gun->SetRobotControls({true,false,nullptr});
        return gun;
    }
    explicit Run(const Case& c):c(c),gun(launcher(c,world,items)),
        flight(start(),{3*one,one/16,6*one,one/4,0},world,one,false,
            nullptr,nullptr,nullptr,nullptr,items,gun){}
    void tick(unsigned n) {
        FlightAxes axes{};axes.fire=n==1 || (c.chain && (n==45 || n==89 || n==133));
        flight.Advance(axes,elapsed(n)-elapsed(n-1));
        require(flight.Ticks()==n && !flight.Finished() && !flight.Death().Active(),"unexpected flight transition");
    }
};
auto kills(D1Laser& g) {
    std::vector<std::tuple<int,RobotKillCause,int,bool,int,int,int>> r;
    for(const auto& k:g.TakeRobotKills()) r.emplace_back(k.slot,k.cause,k.source_robot,k.credited,k.points,k.score,k.extra_lives);
    return r;
}
auto births(D1Laser& g) {
    std::vector<std::tuple<int,unsigned,unsigned,int>> r;
    for(const auto& b:g.TakeRobotBirths()) r.emplace_back(b.parent,b.requested,b.created,b.first_slot);
    return r;
}
auto audio(Run& r) {
    std::vector<std::tuple<int,int,FixedVector,Fixed,Fixed,CombatCue>> cues;
    for(const auto& s:r.gun->TakeCombatSounds(r.flight.State())) cues.emplace_back(s.id,s.segment,s.position,s.left,s.right,s.cue);
    return cues;
}
void compare(const Run& a,const Run& b) {
    const auto& x=*a.gun;const auto& y=*b.gun;
    const auto& p=a.items->Player();const auto& q=b.items->Player();
    require(a.flight.Ticks()==b.flight.Ticks() && a.flight.GameTime()==b.flight.GameTime() &&
        motion(a.flight.State())==motion(b.flight.State()) &&
        std::tie(p.energy,p.shields,p.score,p.total_kills)==std::tie(q.energy,q.shields,q.score,q.total_kills) &&
        x.RobotSlots()==y.RobotSlots() && x.RobotKills()==y.RobotKills() && x.ChildrenCreated()==y.ChildrenCreated(),
        "pilot or object count differs");
    require(same_list(x.Bolts(),y.Bolts(),bolt) && same_list(x.Impacts(),y.Impacts(),impact),"projectile or effect differs");
    for(unsigned i=0;i<x.RobotSlots();++i) {
        require(x.RobotVisible(i)==y.RobotVisible(i),"hull visibility differs");
        if(i && i<a.c.prefix) continue;
        const auto& r=x.RobotTarget(i);const auto& s=y.RobotTarget(i);
        require(std::tie(r.type_id,r.segment,r.position,r.radius,r.orientation,r.behavior)==
            std::tie(s.type_id,s.segment,s.position,s.radius,s.orientation,s.behavior) &&
            x.RobotShields(i)==y.RobotShields(i) && x.RobotExploding(i)==y.RobotExploding(i),"robot identity or health differs");
        if(x.RobotVisible(i)) require(motion(x.RobotMotion(i))==motion(y.RobotMotion(i)) &&
            awareness(x.Awareness(i))==awareness(y.Awareness(i)) && joints(x.Joints(i))==joints(y.Joints(i)),
            "live robot motion, AI or pose differs");
    }
}
void native(const Case& c) {
    Run control(c);auto repeated=std::make_unique<Run>(c);
    unsigned end=c.chain?300:160,loads=0,comparisons=0,broken=0,created=0,negative=0,kill_count=0;
    U32 rng=1;
    struct Dead {unsigned slot,tick;bool released;};
    std::vector<Dead> dead;
    std::vector<std::tuple<unsigned,unsigned,int,FixedVector>> origins;
    for(unsigned n=1;n<=end;++n) {
        control.tick(n);repeated->tick(n);compare(control,*repeated);++comparisons;
        require(audio(control)==audio(*repeated),"audio differs");
        const auto cp=repeated->flight.CaptureCheckpoint();
        const auto k=kills(*control.gun);const auto b=births(*control.gun);
        require(k==kills(*repeated->gun) && b==births(*repeated->gun),"report differs");
        for(const auto& event:k) {
            const unsigned slot=std::get<0>(event);
            require(slot==(kill_count?c.prefix+kill_count-1:0u) &&
                event==std::make_tuple(int(slot),RobotKillCause::Direct,-1,true,123,int(123*(kill_count+1)),0),
                "unexpected kill");
            dead.push_back({slot,n,false});++kill_count;
        }
        std::vector<std::tuple<int,unsigned,unsigned,int>> expected;
        for(auto& d:dead) if(!d.released && time(n)-time(d.tick-1)>=one/4) {
            auto& g=*control.gun;
            require(time(n-1)-time(d.tick-1)<one/4 && g.RobotExploding(d.slot) && g.RobotVisible(d.slot),
                "breakup boundary differs");
            d.released=true;++broken;
            const auto& r=g.RobotTarget(d.slot);
            if(!r.contents.Robots()) continue;
            const auto before=rng;
            const unsigned request=count_oracle(r.contents,rng);
            // The chosen fixture has no debris, drops, or other pending deaths.
            // At release the new blast is allocated and the old delay is no longer counted.
            // There are no in-flight projectiles at the completed breakup boundary.
            require(g.Bolts().empty(),"nonempty projectile pool at release");
            const unsigned occupied=c.prefix+created+1+g.Impacts().size();
            const unsigned available=occupied<350?350-occupied:0;
            const unsigned admitted=scatter_oracle(request,available,rng);
            expected.emplace_back(int(d.slot),request,admitted,int(c.prefix+created));
            for(unsigned i=0;i<admitted;++i) {
                unsigned slot=c.prefix+created+i;
                const auto& child=g.RobotTarget(slot);
                require(child.type_id==r.contents.id && child.position==g.RobotMotion(d.slot).position &&
                    child.segment==g.RobotMotion(d.slot).segment && !g.Morph(slot) &&
                    g.Awareness(slot).stimulus==RobotAlert::Hit && g.Awareness(slot).pursuit==PursuitMode::Direct &&
                    !g.Awareness(slot).path.count && !g.Awareness(slot).next_fire &&
                    !g.Awareness(slot).previous_visibility && g.Joints(slot).current==RobotAction::Lock &&
                    g.Joints(slot).goal==RobotAction::Lock,"child origin or fresh local state differs");
                origins.emplace_back(d.slot,child.type_id,child.segment,child.position);
            }
            std::cout<<c.name<<" kill "<<d.tick<<" breakup "<<n<<" parent "<<d.slot
                <<" available "<<available<<" requested "<<request<<" created "<<admitted
                <<" RNG "<<before<<" -> "<<rng<<"\n";
            created+=admitted;
        }
        require(b==expected && control.gun->ChildrenCreated()==created && cp.launcher.generated.size()==created,
            "actual release exceeds or falls short of independent oracle");
        require(cp.launcher.offspring_random==rng && cp.launcher.item_random==1,"offspring stream differs or leaked");
        for(unsigned i=0;i<created;++i){
            const auto& g=cp.launcher.generated[i];const auto& source=std::get<GeneratedRobot::Child>(g.source);
            require(std::make_tuple(source.parent,g.type,source.segment,source.position)==origins[i],
                "retained generation provenance differs");
        }
        auto fresh=std::make_unique<Run>(c);
        fresh->flight.RestoreCheckpoint(cp);++loads;compare(control,*fresh);++comparisons;
        require(kills(*fresh->gun).empty() && births(*fresh->gun).empty() && audio(*fresh).empty(),"report replay");
        // After the second descendant is born, refer it to itself or an
        // earlier ancestor of a different type, or omit its real parent's death.
        if(c.chain && created>=2 && !negative) {
            for(unsigned which=0;which<3;++which) {
                auto bad=cp;
                auto& source=std::get<GeneratedRobot::Child>(bad.launcher.generated[1].source);
                if(which==0) source.parent=c.prefix+1;
                if(which==1) source.parent=0;
                if(which==2) {
                    auto& ds=bad.launcher.deaths;
                    ds.erase(std::find_if(ds.begin(),ds.end(),[&](const auto& d){return d.slot==c.prefix;}));
                }
                Run candidate(c),blank(c);bool invalid=false;
                try {candidate.flight.RestoreCheckpoint(bad);}catch(const std::invalid_argument&){invalid=true;}
                require(invalid,"malformed generation accepted");compare(candidate,blank);
                require(kills(*candidate.gun).empty() && births(*candidate.gun).empty(),"failed restore published reports");
                candidate.flight.RestoreCheckpoint(cp);compare(control,candidate);
                require(kills(*candidate.gun).empty() && births(*candidate.gun).empty(),"retry replayed reports");
                ++negative;
            }
        }
        repeated=std::move(fresh);
    }
    require(created==c.created && broken==(c.chain?4u:1u) && kill_count==broken &&
        control.gun->RobotSlots()==c.prefix+created && control.gun->Impacts().empty(),"missing expected completed generation or effect expiry");
    for(const auto& d:dead) require(!control.gun->RobotVisible(d.slot),"dead hull still visible");
    std::cout<<c.name<<" loads "<<loads<<" comparisons "<<comparisons<<" generations "<<broken
        <<" appended "<<created<<" negative/retry "<<negative<<"\n";
}
}
int main() {
    try {
        roll_matrix();scatter_matrix();
        for(const auto& c:cases) native(c);
        std::cout<<"OFFSPRING OBSERVER PASS\n";
    } catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}
