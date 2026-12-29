// External data-free observer for the separate generated-robot evidence pin.
// Only public DescentCore interfaces; no engine mutation or save-file encoding.
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
#include "collision_fixtures.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace {
using namespace descent::math;
using namespace descent::physics;
using namespace descent::gameplay;
constexpr unsigned prefix=6, difficulty=2;
void require(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
constexpr std::uint64_t elapsed(unsigned tick) { return (std::uint64_t(tick)*1000000000+59)/60; }
constexpr Fixed time(unsigned tick) { return Fixed(std::uint64_t(tick)*one/60); }
auto motion(const FlightState& s) {
    return std::tie(s.position,s.velocity,s.rotational_velocity,s.orientation,s.turnroll,s.segment);
}
auto awareness(const RobotAwareness& a) {
    return std::tie(a.intent,a.path.segments,a.path.points,a.path.count,a.path.index,a.path.direction,
        a.path.submode,a.pursuit,a.goal_side,a.visibility,a.previous_visibility,a.since_check,a.memory,
        a.alert,a.last_seen,a.skip,a.pursuing,a.danger_shot,a.next_fire,a.gun,a.rapid,a.stimulus);
}
auto joints(const RobotJoints& j) { return std::tie(j.angles,j.goals,j.rates,j.goal,j.current); }
auto site(const Matcen& s) {
    return std::tie(s.segment,s.types,s.enabled,s.forming,s.lives,s.capacity,s.remaining,s.timer);
}
auto impact(const LaserImpact& i) {
    return std::tie(i.position,i.age,i.size,i.segment,i.clip,i.slot,i.velocity,i.drag,i.move_time,
        i.attached_to,i.pilot_hit_station,i.destroyed_robot);
}
auto bolt(const LaserBolt& b) {
    return std::tie(b.position,b.velocity,b.orientation,b.life,b.radius,b.segment,b.level,b.weapon,
        b.damage_multiplier,b.slot,b.goal,b.tracking,b.age,b.bouncing,b.last_hit,b.shields,
        b.owner_robot,b.pilot_distance,b.silent,b.stuck_segment,b.stuck_side,b.pilot_shot);
}
auto piece(const DebrisPiece& p) {
    return std::tie(p.position,p.radius,p.segment,p.index,p.velocity,p.orientation,p.left,p.robot_slot);
}
template<class V,class F> bool same_list(const V& a,const V& b,F key) {
    return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),
        [&](const auto& x,const auto& y){return key(x)==key(y);});
}
bool same_morph(const RobotMorph* a,const RobotMorph* b) {
    if(!a || !b) return a==b;
    if(a->radius!=b->radius || a->cloaked!=b->cloaked || a->parts.size()!=b->parts.size()) return false;
    for(unsigned i=0;i<a->parts.size();++i) {
        const auto& x=a->parts[i]; const auto& y=b->parts[i];
        if(x.phase!=y.phase || x.parent!=y.parent || !same_list(x.points,y.points,[](const auto& p){
            return std::tie(p.position,p.target,p.velocity,p.remaining);
        })) return false;
    }
    return true;
}
struct Events final : MatcenObserver,BossObserver {
    std::vector<std::array<int,3>> log;
    void OnMatcenActivated(std::size_t s) noexcept override {log.push_back({0,int(s),-1});}
    void OnMatcenGrid(std::size_t s) noexcept override {log.push_back({1,int(s),-1});}
    void OnMatcenBlocked(std::size_t s) noexcept override {log.push_back({2,int(s),-1});}
    void OnMatcenCreated(std::size_t s,int id) noexcept override {log.push_back({3,int(s),id});}
    void OnMatcensReset() noexcept override {log.clear();}
    void OnBossTeleport(std::size_t s,int room) noexcept override {log.push_back({4,int(s),room});}
    void OnBossShot(std::size_t s) noexcept override {log.push_back({5,int(s),-1});}
    void OnBossDeathFlash(std::size_t s) noexcept override {log.push_back({6,int(s),-1});}
    void OnGateAttempt(std::size_t s) noexcept override {log.push_back({7,int(s),-1});}
    void OnGateCreated(std::size_t s,int id) noexcept override {log.push_back({8,int(s),id});}
    void OnBossesReset() noexcept override {log.clear();}
};
std::shared_ptr<RobotMorph> model() {
    auto m=std::make_shared<RobotMorph>();
    m->radius=one; m->parts.resize(2);
    m->parts[0].points={{{2*one,0,0}},{{-2*one,0,0}},{{0,0,0}}};
    m->parts[1].parent=0; m->parts[1].points={{{0,one,0}},{{0,0,0}}};
    m->Prepare(); return m;
}
enum class Mode { Family, Boss };
struct Run {
    Mode mode;
    std::shared_ptr<D1Collision> world;
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},PlayerResources{},difficulty);
    std::shared_ptr<Events> events=std::make_shared<Events>();
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    static FlightState start() {FlightState s; s.position={0,0,15*one}; return s;}
    static auto launcher(Mode mode,const std::shared_ptr<D1Collision>& w,const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition d; d.wait=one/8; d.energy=2*one; d.radius=one/4; d.length=one;
        d.lifetime=one/6; d.speed.fill(240*one); d.strength.fill(one); d.flash_sound=83;
        std::array<LaserDefinition,4> levels; levels.fill(d);
        auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},w,items,nullptr,difficulty);
        HomingRobot robot; robot.segment=0; robot.position=w->Center(0); robot.radius=one/2;
        robot.strength=100*one; robot.death_time=one/2; robot.death_clip=3; robot.hit_clip=1;
        robot.movable=false; robot.mass=4096*one; robot.score_value=123; robot.factory_model=model();
        robot.sounds.explosion=11;
        HomingTargets types(23), level(prefix);
        for(unsigned id=0;id<types.size();++id) { robot.type_id=id; types[id]=robot; }
        std::vector<Matcen> sites;
        if(mode==Mode::Family) {
            types[2]->strength=4*one;
            types[2]->contents={2,3,2,0,true};
            types[2]->debris[0]=one/4;
            sites={{1,1u<<2},{4,1u<<3}};
        } else {
            robot.type_id=21; robot.boss=2; robot.movable=true; robot.behavior=RobotBehavior::Normal;
            robot.segment=1; robot.position=w->Center(1); robot.radius=one;
            RobotSkill skill; skill.turn_time=one; skill.field_of_view=-one; robot.skills.fill(skill);
            level[2]=robot;
            for(int room=2;room<=16;++room) sites.push_back({room,1u<<3});
        }
        gun->BindRobots(std::move(level),{},std::move(types));
        gun->BindMatcens(std::move(sites),one);
        gun->SetRobotControls({true,false,nullptr});
        return gun;
    }
    explicit Run(Mode m):mode(m),world(collision_fixture::Corridor(m==Mode::Boss?18:7).Build()),
        gun(launcher(m,world,items)),flight(start(),{3*one,one/16,6*one,one/4,0},world,one,false,
            nullptr,nullptr,nullptr,nullptr,items,gun) {
        events->log.reserve(64); gun->SetMatcenObserver(events);gun->SetBossObserver(events);
    }
    void tick(unsigned n) {
        if(mode==Mode::Family) {
            if(n==1) gun->TriggerMatcen(1);
            if(n==50) gun->TriggerMatcen(4);
        } else {
            if(n==180) for(int room=2;room<=15;++room) gun->TriggerMatcen(room);
            if(n==210) gun->TriggerMatcen(16);
        }
        FlightAxes axes{}; axes.fire=mode==Mode::Family && (n==34 || n==43 || n==52);
        flight.Advance(axes,elapsed(n)-elapsed(n-1));
        require(flight.Ticks()==n && !flight.Death().Active() && !flight.Finished(),"unexpected flight transition");
    }
};
void compare(const Run& a,const Run& b) {
    const auto& x=*a.gun; const auto& y=*b.gun;
    require(a.flight.Ticks()==b.flight.Ticks() && a.flight.GameTime()==b.flight.GameTime() &&
        motion(a.flight.State())==motion(b.flight.State()) &&
        a.items->Player().energy==b.items->Player().energy && a.items->Player().shields==b.items->Player().shields &&
        a.items->Player().score==b.items->Player().score && x.RobotSlots()==y.RobotSlots() &&
        x.RobotKills()==y.RobotKills() && x.ChildrenCreated()==y.ChildrenCreated(),"flight, pilot or allocation differs");
    require(same_list(x.Matcens(),y.Matcens(),site) && same_list(x.Bolts(),y.Bolts(),bolt) &&
        same_list(x.Impacts(),y.Impacts(),impact) && same_list(x.RobotDebris(),y.RobotDebris(),piece),"station or effect differs");
    for(unsigned i=0;i<x.RobotSlots();++i) {
        require(x.RobotVisible(i)==y.RobotVisible(i),"hull visibility differs");
        if(i<prefix && !(a.mode==Mode::Boss && i==2)) continue;
        const auto& p=x.RobotTarget(i); const auto& q=y.RobotTarget(i);
        require(std::tie(p.type_id,p.segment,p.position,p.radius,p.orientation,p.cloaked,p.behavior)==
            std::tie(q.type_id,q.segment,q.position,q.radius,q.orientation,q.cloaked,q.behavior) &&
            x.RobotExploding(i)==y.RobotExploding(i) && x.RobotShields(i)==y.RobotShields(i) &&
            same_morph(x.Morph(i),y.Morph(i)),"robot identity, health or morph differs");
        // Removed hulls have no observable continuation motion requirement.
        if(x.RobotVisible(i)) require(motion(x.RobotMotion(i))==motion(y.RobotMotion(i)) &&
            awareness(x.Awareness(i))==awareness(y.Awareness(i)) && joints(x.Joints(i))==joints(y.Joints(i)),
            "live robot motion, AI or pose differs");
    }
}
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
    r.gun->PlayMatcenSounds([&](std::size_t id,Fixed left,Fixed right){
        cues.emplace_back(-100-int(id),-1,FixedVector{},left,right,CombatCue::Weapon);
    });
    if(r.mode==Mode::Boss) if(auto s=r.gun->TakeGateSound(2))
        cues.emplace_back(-200,-1,FixedVector{},s->left,s->right,CombatCue::Weapon);
    return cues;
}
template<class Mutation> void rejected(const FlightCheckpoint& cp,Mutation mutate) {
    auto bad=cp; mutate(bad.launcher);
    Run candidate(Mode::Family), blank(Mode::Family); bool invalid=false;
    try {candidate.flight.RestoreCheckpoint(bad);} catch(const std::invalid_argument&) {invalid=true;}
    require(invalid,"malformed generated checkpoint accepted");
    compare(candidate,blank);
    require(candidate.events->log.empty() && kills(*candidate.gun).empty() && births(*candidate.gun).empty(),"failed restore published reports");
    candidate.flight.RestoreCheckpoint(cp);
    require(candidate.flight.Ticks()==cp.ticks && candidate.events->log.empty(),"valid retry failed");
}
void family() {
    Run control(Mode::Family); auto repeated=std::make_unique<Run>(Mode::Family);
    unsigned damage=0,zero=0,kill=0,split=0,removed=0,second=0,loads=0,negatives=0;
    Fixed previous=4*one;
    std::uint32_t rng=1;
    for(unsigned n=1;n<=165;++n) {
        control.tick(n); repeated->tick(n); compare(control,*repeated);
        require(control.events->log==repeated->events->log,"station event divergence");
        for(const auto& e:control.events->log) if(e[0]==3) {
            if(e[1]==0) require(n==32 && e[2]==6,"first factory birth");
            else {require(!second && n==81 && e[1]==1 && e[2]==9 && split,"interleaved factory birth");second=n;}
        }
        if(n>=32) {
            auto& g=*control.gun; const auto hp=g.RobotShields(6);
            if(hp!=previous) {
                if(hp>0) {require(n==40 && hp==2*one && !g.RobotKills() && g.Morph(6),"nonlethal morph damage");damage=n;}
                else if(hp==0) {require(n==49 && !g.RobotKills() && g.Morph(6) && g.RobotVisible(6),"zero shields is live");zero=n;}
                else {kill=n; require(n==58 && hp==-one && g.Morph(6) && g.RobotVisible(6) && !g.RobotExploding(6),"kill during morph");}
                previous=hp;
                std::cout<<"shield transition tick "<<n<<" raw "<<hp<<"\n";
            }
            if(kill && n>kill) require(!g.Morph(6),"morph retained after death");
            if(g.RobotExploding(6) && !split) {split=n;require(time(n)-time(kill-1)>=one/4 && time(n-1)-time(kill-1)<one/4 && g.RobotVisible(6),"breakup boundary");}
            if(!g.RobotVisible(6) && !removed) {removed=n;require(time(n)-time(split)>=one/4 && time(n-1)-time(split)<one/4,"hull removal boundary");}
            if(split && n>=split && n<split+20 && !g.RobotDebris().empty())
                require(g.RobotDebris().front().robot_slot==6,"debris provenance");
        }
        // Capture before consuming reports, after presentation audio was drained.
        require(audio(control)==audio(*repeated),"audio divergence");
        const auto cp=repeated->flight.CaptureCheckpoint();
        const auto k=kills(*control.gun); const auto b=births(*control.gun);
        require(k==kills(*repeated->gun) && b==births(*repeated->gun),"report divergence");
        if(n==kill) require(k.size()==1 && k[0]==std::make_tuple(6,RobotKillCause::Direct,-1,true,123,123,0),"kill credit");
        else require(k.empty(),"unexpected kill report");
        if(n==split) require(b.size()==1 && b[0]==std::make_tuple(6,2u,2u,7),"child report");
        else require(b.empty(),"unexpected offspring report");
        const auto& l=cp.launcher;
        if(!split) require(l.offspring_random==1,"offspring RNG consumed before breakup");
        require(l.generated.size()==control.gun->ChildrenCreated(),"generated records");
        if(n>=32) require(std::get<GeneratedRobot::Factory>(l.generated[0].source).station==0,"factory origin");
        if(kill) {
            require(l.deaths.size()==1 && l.deaths[0].slot==6,"retained death identity");
            if(removed) require(!l.deaths[0].elapsed,"removed hull retained elapsed");
            else {
                const auto expected=split?one/4+time(n)-time(split):time(n)-time(kill-1);
                require(l.deaths[0].elapsed==expected,"death elapsed oracle");
            }
        }
        if(n==split) {
            for(unsigned i=0;i<6;++i) rng=rng*1103515245u+12345u;
            require(l.offspring_random==rng,"offspring RNG six scatter draws");
            for(unsigned i=1;i<=2;++i) {
                const auto& c=std::get<GeneratedRobot::Child>(l.generated[i].source);
                require(c.parent==6 && l.generated[i].type==3 && c.position==control.gun->RobotMotion(6).position,"child provenance");
                require(c.segment==control.gun->RobotMotion(6).segment &&
                    control.gun->RobotTarget(prefix+i).radius==one/2 && !control.gun->Morph(prefix+i),"offspring hull type");
            }
            require(!control.gun->RobotDebris().empty(),"debris absent at breakup");
            rejected(cp,[](auto& x){std::get<GeneratedRobot::Child>(x.generated[1].source).parent=7;});
            rejected(cp,[](auto& x){x.generated[1].type=2;});
            rejected(cp,[](auto& x){x.deaths.clear();});
            negatives+=3;
        }
        if(split) require(l.offspring_random==rng,"offspring RNG changed after breakup");
        if(second) require(std::get<GeneratedRobot::Factory>(l.generated[3].source).station==1 &&
            l.generated[3].type==3 && control.gun->RobotTarget(9).radius==one,"same-type factory identity");
        if(removed && n==removed) require(std::any_of(l.impacts.begin(),l.impacts.end(),[](const auto& i){
            return std::holds_alternative<ImpactCheckpoint::RobotBlast>(i.source);}),"independent blast lost with hull");
        auto fresh=std::make_unique<Run>(Mode::Family);
        fresh->flight.RestoreCheckpoint(cp); ++loads; compare(control,*fresh);
        require(fresh->events->log.empty() && kills(*fresh->gun).empty() && births(*fresh->gun).empty() &&
            audio(*fresh).empty(),"restore replayed presentation or reports");
        repeated=std::move(fresh); control.events->log.clear();
    }
    require(damage && zero>damage && kill>zero && split>kill && removed>split && second>split,"missing lifecycle transition");
    std::cout<<"family damage "<<damage<<" zero "<<zero<<" kill "<<kill<<" split "<<split<<" second factory "<<second
        <<" removed "<<removed<<" loads "<<loads<<" comparisons "<<2*loads<<" malformed "<<negatives<<" retry "<<negatives<<"\n";
}
void boss() {
    Run a(Mode::Boss),b(Mode::Boss);
    unsigned attempts=0,gates=0,first=0,excluded=0;
    for(unsigned n=1;n<=500;++n) {
        a.tick(n);b.tick(n);compare(a,b);
        require(a.events->log==b.events->log && audio(a)==audio(b) && kills(*a.gun)==kills(*b.gun) &&
            births(*a.gun)==births(*b.gun),"boss event or report divergence");
        const auto& x=a.gun->Bosses().at(2).cycle; const auto& y=b.gun->Bosses().at(2).cycle;
        require(std::tie(x.time,x.start,x.end,x.last_teleport,x.cloaked,x.hit,x.random,x.gate.last,x.gate.random,x.gate.signal)==
            std::tie(y.time,y.start,y.end,y.last_teleport,y.cloaked,y.hit,y.random,y.gate.last,y.gate.random,y.gate.signal),"boss clock divergence");
        for(const auto& e:a.events->log) {
            if(e[0]==7) ++attempts;
            if(e[0]==8) {
                ++gates;if(!first) first=n;
                require(n==241*gates && e[2]==19+int(gates),"gate tick and append order");
                std::uint32_t expected=1;for(unsigned i=0;i<4*gates;++i) expected=expected*1103515245u+12345u;
                require(x.gate.random==expected,"gate RNG four draws");
                const auto& t=a.gun->RobotTarget(e[2]);
                require(t.type_id==(gates==1?19u:20u) && t.segment==3 &&
                    bool(a.gun->Morph(e[2]))==(gates==2),"gate identity and shared morph pool");
                std::cout<<"gate tick "<<n<<" slot "<<e[2]<<" type "<<t.type_id<<" room "<<t.segment
                    <<" morph "<<bool(a.gun->Morph(e[2]))<<" RNG "<<x.gate.random<<"\n";
            }
        }
        if(n==211) require(a.gun->ChildrenCreated()==14,"fourteen station births");
        if(n==241) require(first==241 && a.gun->ChildrenCreated()==15,"gate before fifteenth factory");
        if(n>=241) require(a.gun->Matcens().back().forming &&
            a.gun->Matcens().back().capacity==5 && a.gun->Matcens().back().timer==one/2,"shared quota did not freeze station");
        if(n==1 || n==241 || n==500) {
            bool refused=false;
            try {(void)a.flight.CaptureCheckpoint();}
            catch(const std::invalid_argument& e) {refused=std::string(e.what())=="Unsupported launcher state for flight checkpoint.";}
            require(refused,"boss checkpoint unexpectedly admitted");
            compare(a,b); ++excluded;
        }
        a.events->log.clear();b.events->log.clear();
    }
    require(gates==2 && attempts==gates && a.gun->ChildrenCreated()==14+gates,"boss gates not independent of quota");
    std::cout<<"boss comparisons 500 attempts "<<attempts<<" births "<<gates<<" first "<<first<<" capture exclusions "<<excluded<<"\n";
}
}
int main() {
    try {family();boss();std::cout<<"GENERATED ROBOT OBSERVER PASS\n";}
    catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}
