// Data-free native observation: path ownership and boss hit latch on respawn.
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
#include "collision_fixtures.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <tuple>

namespace {
using namespace descent::math;
using namespace descent::physics;
using namespace descent::gameplay;
constexpr int Q=one;
constexpr unsigned skill=4,flee_slot=1,boss_slot=2;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
constexpr std::uint64_t ns(unsigned n){return (std::uint64_t(n)*1000000000+59)/60;}
auto motion(const FlightState& s){return std::tie(s.position,s.velocity,s.orientation,s.rotational_velocity,s.turnroll,s.segment);}
auto path(const RobotPath& p){return std::tie(p.count,p.index,p.direction,p.submode,p.segments,p.points);}
auto awareness(const RobotAwareness& a){return std::tuple_cat(path(a.path),
    std::tie(a.intent,a.visibility,a.previous_visibility,a.since_check,a.memory,a.alert,a.last_seen,
             a.skip,a.pursuit,a.pursuing,a.danger_shot,a.next_fire,a.gun,a.rapid,a.stimulus,a.goal_side));}
auto cycle(const BossCycle& c){return std::tie(c.time,c.start,c.end,c.last_teleport,c.cloaked,c.hit,c.random,c.gate.last,c.gate.random,c.death.elapsed);}
auto bolt(const LaserBolt& b){return std::tie(b.slot,b.owner_robot,b.pilot_shot,b.weapon,b.position,b.velocity,b.segment,b.life,b.age,b.shields,b.last_hit);}
auto pilot(const PlayerResources& p){return std::tie(p.shields,p.energy,p.dead,p.ghost,p.lives,p.score,p.flags,p.signature,p.hostages_on_board);}
PlayerResources start_pilot(){PlayerResources p;p.lives=3;p.shields=100*Q;p.energy=100*Q;p.signature=19;p.inventory=NewShipInventory(skill);return p;}
LaserDefinition weapon(){LaserDefinition d;d.wait=Q/8;d.energy=Q;d.radius=Q/4;d.length=Q;d.lifetime=8*Q;
    d.speed.fill(30*Q);d.strength.fill(Q);d.impact_clip=1;d.impact_size=Q;return d;}
auto launcher(const std::shared_ptr<D1Collision>& w,const std::shared_ptr<D1Pickups>& items){
    auto d=weapon();std::array<LaserDefinition,4> levels;levels.fill(d);
    auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},w,items,nullptr,skill);
    HomingRobot r;r.segment=3;r.position=w->Center(3);r.radius=Q/2;r.strength=100*Q;r.mass=4096*Q;
    r.death_time=Q/2;r.death_clip=3;r.hit_clip=1;r.movable=true;r.type_id=1;r.behavior=RobotBehavior::RunFrom;
    RobotSkill s;s.turn_time=Q;s.max_speed=4*Q;s.field_of_view=-Q;s.burst=1;r.skills.fill(s);
    auto boss=r;boss.segment=2;boss.position=w->Center(2);boss.radius=Q;boss.type_id=21;boss.boss=1;
    boss.behavior=RobotBehavior::Normal;boss.orientation=DirectionMatrix(FixedVector{0,0,-Q});s.max_speed=0;boss.skills.fill(s);
    auto enemy=r;enemy.segment=0;enemy.position={0,0,-13*Q};enemy.type_id=3;enemy.behavior=RobotBehavior::Still;
    enemy.orientation=DirectionMatrix(FixedVector{0,0,Q});s.max_speed=0;s.firing_wait=Q/4;enemy.skills.fill(s);
    auto mounts=std::make_shared<RobotGuns>();mounts->count=1;mounts->weapon=13;mounts->points[0]={0,0,2*Q};enemy.guns=mounts;
    HomingTargets level(4);level[flee_slot]=r;level[boss_slot]=boss;level[3]=enemy;
    auto fire=d;fire.energy=0;fire.length=0;fire.speed.fill(15*Q);fire.strength.fill(110*Q);
    gun->BindRobots(std::move(level),{{13,RobotWeapon{fire,2,Q/2}}});
    return gun;
}
struct Run{
    std::shared_ptr<D1Collision> world=collision_fixture::Corridor(8).Build();
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},start_pilot(),skill,DropTypes{});
    std::shared_ptr<D1Triggers> triggers=std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{},std::vector<TriggerWall>{},*world,std::vector<TriggerLink>{},-1);
    std::shared_ptr<D1Laser> gun=launcher(world,items);
    FlightSimulation flight{FlightState{}, {3*Q,Q/64,6*Q,Q/4,0},world,Q,false,nullptr,nullptr,triggers,nullptr,items,gun};
    const BossCycle& boss()const{return gun->Bosses().at(boss_slot).cycle;}
    const RobotAwareness& flee()const{return gun->Awareness(flee_slot);}
    void tick(unsigned n,bool fire){
        FlightAxes a;a.fire=fire;
        flight.Advance(a,ns(n)-ns(n-1));require(flight.Ticks()==n,"lost flight tick");
    }
    void drain(){
        gun->TakeCombatSounds(flight.State());gun->PlayReactorSounds([](int,Fixed,Fixed){});
        items->PlaySounds([](int){});items->PlaySelectionSounds([](SelectionSound){});
    }
};
void compare(const Run& a,const Run& b){
    require(a.flight.Ticks()==b.flight.Ticks()&&motion(a.flight.State())==motion(b.flight.State())&&pilot(a.items->Player())==pilot(b.items->Player())&&
        a.flight.Death().Stage()==b.flight.Death().Stage()&&a.flight.Death().Elapsed()==b.flight.Death().Elapsed()&&cycle(a.boss())==cycle(b.boss()),"pilot/boss equality");
    for(unsigned i:{flee_slot,boss_slot,3u})
        require(motion(a.gun->RobotMotion(i))==motion(b.gun->RobotMotion(i))&&awareness(a.gun->Awareness(i))==awareness(b.gun->Awareness(i))&&
            a.gun->RobotShields(i)==b.gun->RobotShields(i),"robot equality");
    const auto& x=a.gun->Bolts();const auto& y=b.gun->Bolts();
    require(x.size()==y.size()&&std::equal(x.begin(),x.end(),y.begin(),[](const auto& s,const auto& t){return bolt(s)==bolt(t);}),"projectile equality");
}
void report(const Run& r,const char* name){
    const auto& p=r.flee().path;const auto& c=r.boss();
    std::cout<<name<<" tick "<<r.flight.Ticks()<<" stage "<<int(r.flight.Death().Stage())<<" route "<<p.count<<"/"<<p.index
             <<" direction "<<p.direction<<" mode "<<int(r.flee().pursuit)<<" pos "<<r.gun->RobotMotion(flee_slot).position[2]
             <<" boss time "<<c.time<<" hit "<<c.hit<<" cloak "<<c.cloaked<<" start "<<c.start<<" last jump "<<c.last_teleport
             <<" shields "<<r.gun->RobotShields(boss_slot)<<" pilot "<<r.items->Player().shields<<" bolts "<<r.gun->Bolts().size()<<"\n";
}
void experiment(){
    Run a,b;unsigned lethal=0,blast=0,hit=0,end=0,first_path=0,refused=0;Timestamp frozen=0;
    for(unsigned n=1;n<360;++n){
        a.tick(n,n==1);b.tick(n,n==1);compare(a,b);a.drain();b.drain();
        if(!first_path&&a.flee().path.count>1){first_path=n;report(a,"first route");}
        if(!lethal&&a.flight.Death().Active()){lethal=n;frozen=a.boss().time;report(a,"lethal");}
        if(lethal){
            require(a.boss().time==frozen,"boss AI clock advanced in absent-pilot phase");
            bool blocked=false;try{(void)a.flight.CaptureCheckpoint();}catch(const std::invalid_argument&){blocked=true;}
            require(blocked,"capture during player death admitted");++refused;
        }
        if(!blast&&a.flight.Death().Exploded()){blast=n;report(a,"exploded");}
        if(!hit&&a.boss().hit){hit=n;report(a,"pending hit");}
        if(blast&&n>=blast+5&&a.boss().hit){end=n;break;}
        require(!a.triggers->Reactor().destroyed,"reactor destroyed");
    }
    report(a,"before continue");
    require(first_path&&first_path<lethal&&blast&&hit&&end&&hit>lethal&&a.boss().hit&&a.flee().path.count>1&&a.flee().path.index>0,"route/hit/death boundary not reached");
    const auto old=a.flee();const auto old_boss=a.boss();const auto old_motion=a.gun->RobotMotion(flee_slot);
    require(a.flight.ContinueAfterDeath()&&b.flight.ContinueAfterDeath(),"continue");
    compare(a,b);report(a,"after continue");
    require(a.flight.Ticks()==end&&a.items->Player().lives==2&&!a.flight.Death().Active()&&a.items->Player().shields==100*Q,"respawn state");
    require(awareness(a.flee())==awareness(old)&&motion(a.gun->RobotMotion(flee_slot))==motion(old_motion)&&cycle(a.boss())==cycle(old_boss),"respawn changed AI owner");
    const auto cp=b.flight.CaptureCheckpoint();
    require(cp.launcher.bosses.size()==1&&cp.launcher.bosses[0].hit&&cp.launcher.bosses[0].time==frozen,"checkpoint boss latch");
    std::cout<<"route rooms";for(int i=0;i<old.path.count;++i)std::cout<<" "<<old.path.segments[i];
    std::cout<<" path rng "<<cp.launcher.path_random<<" flight time "<<a.flight.GameTime()<<" death capture refused "<<refused<<"\n";
    auto fresh=std::make_unique<Run>();fresh->flight.RestoreCheckpoint(cp);compare(a,*fresh);
    auto invalid=cp;auto it=std::find_if(invalid.launcher.targets.begin(),invalid.launcher.targets.end(),[](const auto& r){return r.slot==flee_slot;});
    require(it!=invalid.launcher.targets.end(),"missing route owner");
    it->awareness.path.index=it->awareness.path.count;
    Run rejected;bool blocked=false;try{rejected.flight.RestoreCheckpoint(invalid);}catch(const std::invalid_argument&){blocked=true;}
    require(blocked&&!rejected.flight.Ticks()&&rejected.flee().path.count==0,"invalid cursor published");
    rejected.flight.RestoreCheckpoint(cp);compare(a,rejected);
    // Explicit hypothetical selective route invalidation, not a DOS emulator.
    // Keep clock and random streams, leave the boss latch alone.
    auto without=cp;auto route=std::find_if(without.launcher.targets.begin(),without.launcher.targets.end(),[](const auto& r){return r.slot==flee_slot;});
    route->awareness.path={};
    Run cleared;cleared.flight.RestoreCheckpoint(without);
    require(!cleared.flee().path.count&&cleared.boss().hit&&motion(cleared.gun->RobotMotion(flee_slot))==motion(a.gun->RobotMotion(flee_slot)),"counterfactual baseline");
    unsigned restores=1,compared=0,diverged=0;
    // The independently restored route-cleared lane is only a comparison
    // of port path consumption, not a faithful DOS path generation.
    for(unsigned n=end+1;n<=end+60;++n){
        a.tick(n,false);fresh->tick(n,false);cleared.tick(n,false);compare(a,*fresh);++compared;
        if(!diverged&&(path(a.flee().path)!=path(cleared.flee().path)||motion(a.gun->RobotMotion(flee_slot))!=motion(cleared.gun->RobotMotion(flee_slot))))diverged=n;
        if(n==end+1){report(a,"first resumed");report(cleared,"hypothetical cleared");
            require(!a.boss().hit&&a.boss().cloaked&&a.boss().start==frozen+Timestamp((std::uint64_t(n)*Q)/60-(std::uint64_t(n-1)*Q)/60),"pending hit not consumed after respawn");
            const auto actual=a.flight.CaptureCheckpoint();const auto modified=cleared.flight.CaptureCheckpoint();
            require(actual.launcher.path_random!=modified.launcher.path_random,"path reset did not consume fresh RNG");
            std::cout<<"first resumed path rng "<<actual.launcher.path_random<<" hypothetical "<<modified.launcher.path_random<<" flight time "<<a.flight.GameTime()<<"\n";}
        a.drain();fresh->drain();cleared.drain();
        if(a.flight.Death().Active()) break;
        // Restore a new instance at the next supported boundary.
        auto next=std::make_unique<Run>();const auto c=fresh->flight.CaptureCheckpoint();next->flight.RestoreCheckpoint(c);compare(a,*next);
        fresh=std::move(next);++restores;
    }
    require(diverged&&compared&&restores>1,"path reset counterfactual/continuation not reached");
    report(a,"last paired");
    std::cout<<"route divergence "<<diverged<<" fresh restores "<<restores<<" paired ticks "<<compared<<" invalid cursor rejected 1\n";
}
}
int main(){try{experiment();std::cout<<"RESPAWN AI PASS\n";}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
