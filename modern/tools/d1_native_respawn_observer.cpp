// Data-free continuation observer: ordinary death, intact reactor, retained mine.
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
#include "collision_fixtures.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <tuple>

namespace {
using namespace descent::math;
using namespace descent::physics;
using namespace descent::gameplay;
constexpr int Q=one;
constexpr unsigned skill=4;
void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
constexpr std::uint64_t ns(unsigned n){return (std::uint64_t(n)*1000000000+59)/60;}
auto motion(const FlightState& s){return std::tie(s.position,s.velocity,s.orientation,s.rotational_velocity,s.turnroll,s.segment);}
auto pilot(const PlayerResources& p){
    return std::tie(p.energy,p.shields,p.flags,p.lives,p.dead,p.ghost,p.endlevel,p.total_kills,p.score,p.hostages_on_board,
                    p.cloak_time,p.invulnerable_time,p.signature,p.inventory.primary_flags,p.inventory.secondary_flags,
                    p.inventory.primary_ammo,p.inventory.secondary_ammo,p.inventory.laser_level,p.inventory.primary,p.inventory.secondary);
}
auto bolt(const LaserBolt& b){
    return std::tie(b.slot,b.pilot_shot,b.owner_robot,b.weapon,b.level,b.position,b.velocity,b.orientation,b.segment,
                    b.age,b.life,b.radius,b.shields,b.goal,b.tracking,b.last_hit,b.bouncing,b.silent,b.stuck_segment,b.stuck_side);
}
auto impact(const LaserImpact& i){return std::tie(i.slot,i.position,i.age,i.size,i.segment,i.clip,i.attached_to,i.destroyed_robot);}
auto site(const Matcen& s){return std::tie(s.segment,s.types,s.enabled,s.forming,s.lives,s.capacity,s.remaining,s.timer);}
auto door(const DoorStatus& d){return std::tie(d.phase,d.flags,d.time,d.hit_points,d.frame,d.front);}
auto reactor(const ReactorTarget& r){return std::tie(r.shields,r.strength,r.body.active,r.fire.hit,r.fire.seen,r.fire.next,r.fire.random,r.random);}
auto drop(const PowerupDrop& d){return std::tie(d.id,d.count,d.velocity,d.lifetime,d.animation.frame,d.animation.time_left);}
auto appearance(const PlayerAppearance& p){return std::tie(p.position,p.segment,p.remaining,p.left,p.right);}
auto awareness(const RobotAwareness& a){return std::tie(a.intent,a.visibility,a.previous_visibility,a.next_fire,a.alert,a.memory,a.path.count,a.path.index,a.path.segments,a.path.points,a.danger_shot);}
template<class V,class F> bool same(const V& a,const V& b,F f){return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),[&](const auto& x,const auto& y){return f(x)==f(y);});}
auto make_world(){
    collision_fixture::Corridor c(8);
    c.segments[4].walls[4]=c.segments[5].walls[5]=true;
    return c.Build();
}
auto make_doors(const D1Collision& w){
    DoorDefinition d{{{{4,4,0,1},{5,5,0,1}}},Q/2,4};
    d.open_sound=61;
    return std::make_shared<D1Doors>(std::vector<DoorDefinition>{d},w);
}
auto make_triggers(const D1Collision& w){
    return std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{},
        std::vector<TriggerWall>{{4,4,1,-1,D1WallType::Door},{5,5,0,-1,D1WallType::Door}},w,std::vector<TriggerLink>{},2);
}
auto places(){
    return std::vector<PickupDefinition>{{{{0,0,5*Q},2*Q,0,true},0,1,PickupKind::Hostage},
      {{{0,0,9*Q},Q,0,true},4,1}, {{{15*Q,0,45*Q},2*Q,1,true},1,1,PickupKind::Hostage}};
}
PlayerResources start_pilot(unsigned lives,int score,bool bombs){
    PlayerResources p;p.energy=80*Q;p.shields=100*Q;p.lives=lives;p.score=score;p.signature=19;
    p.inventory=NewShipInventory(skill);p.inventory.laser_level=2;p.inventory.secondary_flags=bombs?5:1;
    p.inventory.secondary_ammo[0]=4;p.inventory.secondary_ammo[2]=bombs?4:0;
    return p;
}
DropTypes types(){DropTypes d{};for(auto& t:d)t={Q/2,Q/8,4,20};return d;}
LaserDefinition weapon(){
    LaserDefinition d;d.wait=Q/8;d.energy=Q;d.radius=Q/4;d.length=Q;d.lifetime=5*Q;
    d.speed.fill(120*Q);d.strength.fill(8*Q);d.impact_clip=1;d.impact_size=Q;return d;
}
std::shared_ptr<RobotMorph> model(){
    auto m=std::make_shared<RobotMorph>();m->radius=Q;
    m->parts.resize(1);m->parts[0].points={{{2*Q,0,0}},{{-2*Q,0,0}},{{0,0,0}}};m->Prepare();return m;
}
auto make_gun(const std::shared_ptr<D1Collision>& w,const std::shared_ptr<D1Doors>& doors,const std::shared_ptr<D1Pickups>& items,bool bombs){
    auto d=weapon();auto bomb=d;bomb.energy=0;bomb.ammo_usage=1;bomb.length=0;bomb.speed.fill(0);bomb.strength.fill(Q);
    bomb.damage_radius=Q;bomb.drag=Q/16;bomb.lifetime=20*Q;
    std::array<LaserDefinition,4> levels;levels.fill(d);
    std::array<FixedVector,8> guns{};guns[7]={4*Q,0,0};
    auto gun=std::make_shared<D1Laser>(levels,guns,w,items,doors,skill,nullptr,
        std::nullopt,std::nullopt,std::nullopt,std::nullopt,std::nullopt,std::nullopt,std::nullopt,std::nullopt,bombs?std::optional<LaserDefinition>(bomb):std::nullopt);
    auto fire=d;fire.energy=0;fire.length=0;fire.speed.fill(45*Q);fire.strength.fill(110*Q);
    RobotWeapon enemy{fire,2,Q/2};
    HomingRobot r;r.segment=0;r.position={0,0,15*Q};r.radius=Q/2;r.strength=Q;r.mass=4096*Q;
    r.death_time=Q/2;r.death_clip=3;r.hit_clip=1;r.movable=false;r.score_value=123;r.factory_model=model();
    r.type_id=0;r.sounds.explosion=11;
    auto child=r;child.strength=100*Q;child.type_id=1;HomingTargets level(3),generated(2);level[1]=r;generated[1]=child;
    gun->BindRobots(std::move(level),{{ReactorGuns::weapon,enemy}},std::move(generated));
    ReactorGuns mounts;mounts.count=1;mounts.points[0]={0,0,-3*Q};mounts.directions[0]={0,0,-Q};
    gun->BindReactor({{0,0,80*Q},2*Q,2},2,false,mounts);
    gun->BindMatcens({{3,2}},Q);
    gun->BindAppearance(Q/2,42);
    return gun;
}
FlightState start(){FlightState s;s.velocity={0,0,20*Q};return s;}
DeathEffectParameters death_effects(){DeathEffectParameters e;e.flash_time=Q/2;e.radii[0]=Q/4;return e;}
struct Run{
    std::shared_ptr<D1Collision> w=make_world();
    std::shared_ptr<D1Doors> doors=make_doors(*w);
    std::shared_ptr<D1Triggers> tr=make_triggers(*w);
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    Run(unsigned lives,int score,bool bombs=false):items(std::make_shared<D1Pickups>(places(),start_pilot(lives,score,bombs),skill,types())),
        gun(make_gun(w,doors,items,bombs)),flight(start(),{3*Q,Q/64,6*Q,Q/4,0},w,Q,false,doors,nullptr,tr,nullptr,items,gun,death_effects()){}
    void tick(unsigned n,bool warm){
        if(warm&&n==1){check(doors->Trigger(4,4),"fixture door trigger");gun->TriggerMatcen(3);}
        FlightAxes a;
        if(warm){a.fire=n==2;a.drop_bombs=n==45&&gun->HasProximity()?1:0;}
        flight.Advance(a,ns(n)-ns(n-1));
        check(flight.Ticks()==n,"lost flight tick");
    }
    unsigned combat(){
        unsigned n=0;for(const auto& s:gun->TakeCombatSounds(flight.State()))n+=s.cue==CombatCue::ShipExplosion;
        gun->PlayMatcenSounds([](std::size_t,Fixed,Fixed){});
        gun->PlayReactorSounds([](int,Fixed,Fixed){});
        items->PlaySounds([](int){});
        items->PlaySelectionSounds([](SelectionSound){});
        return n;
    }
};
void compare(const Run& a,const Run& b){
    check(a.flight.Ticks()==b.flight.Ticks()&&motion(a.flight.State())==motion(b.flight.State())&&pilot(a.items->Player())==pilot(b.items->Player())&&
          a.flight.Exit()==b.flight.Exit()&&a.flight.Death().Stage()==b.flight.Death().Stage()&&a.flight.Death().Elapsed()==b.flight.Death().Elapsed(),"pilot/clock/pose");
    check(door(a.doors->Status(0))==door(b.doors->Status(0))&&a.doors->Permissions()==b.doors->Permissions()&&
          reactor(*a.gun->Reactor())==reactor(*b.gun->Reactor())&&a.tr->Reactor().destroyed==b.tr->Reactor().destroyed,"door/reactor");
    check(same(a.gun->Matcens(),b.gun->Matcens(),site)&&same(a.gun->Bolts(),b.gun->Bolts(),bolt)&&
          same(a.gun->Impacts(),b.gun->Impacts(),impact)&&a.gun->RobotSlots()==b.gun->RobotSlots()&&
          a.gun->RobotKills()==b.gun->RobotKills()&&appearance(a.gun->Appearance())==appearance(b.gun->Appearance()),"launcher state");
    for(unsigned i=0;i<a.gun->RobotSlots();++i){
        check(a.gun->RobotVisible(i)==b.gun->RobotVisible(i),"robot visibility");
        if(a.gun->RobotVisible(i))check(a.gun->RobotShields(i)==b.gun->RobotShields(i)&&motion(a.gun->RobotMotion(i))==motion(b.gun->RobotMotion(i))&&
            awareness(a.gun->Awareness(i))==awareness(b.gun->Awareness(i)),"robot state");
    }
    check(a.items->Objects().size()==b.items->Objects().size()&&a.items->LastRescueTime()==b.items->LastRescueTime(),"item state");
    for(unsigned i=0;i<a.items->Objects().size();++i){
        check(a.items->Present(i)==b.items->Present(i),"presence");
        if(!a.items->Present(i))continue;
        const auto& x=a.items->Objects()[i];const auto& y=b.items->Objects()[i];
        check(std::tie(x.position,x.segment,x.active,x.radius)==std::tie(y.position,y.segment,y.active,y.radius),"pickup pose");
        if(i>=a.items->FirstDrop())check(drop(a.items->Drop(i))==drop(b.items->Drop(i)),"drop state");
    }
}
unsigned live_drops(const Run& r){
    unsigned n=0;for(unsigned i=r.items->FirstDrop();i<r.items->Objects().size();++i)n+=r.items->Present(i);return n;
}
unsigned count_bolts(const Run& r,bool bomb){
    return std::count_if(r.gun->Bolts().begin(),r.gun->Bolts().end(),[&](const auto& x){return (x.weapon==WeaponKind::Proximity)==bomb;});
}
void refused(Run& r){bool no=false;try{(void)r.flight.CaptureCheckpoint();}catch(const std::invalid_argument&){no=true;}check(no,"death capture admitted");}
void experiment(unsigned lives,int entry,bool with_bomb=false){
    Run a(lives,entry,with_bomb);auto b=std::make_unique<Run>(lives,entry,with_bomb);
    unsigned contact=0,key=0,kill=0,death=0,blast=0,end=0,refusals=0,ship_cues=0,birth=0;
    for(unsigned n=1;n<650;++n){
        a.tick(n,true);b->tick(n,true);compare(a,*b);
        const auto cues=a.combat();check(cues==b->combat(),"death cue");ship_cues+=cues;
        check(a.gun->TakeAppearanceSound()==b->gun->TakeAppearanceSound(),"entry appearance");
        if(!a.items->Present(0)&&!contact)contact=n;
        if(!a.items->Present(1)&&!key)key=n;
        if(a.gun->RobotKills()&&!kill)kill=n;
        if(a.gun->ChildrenCreated()&&!birth)birth=n;
        if(a.flight.Death().Active()){
            if(!death){death=n;check(a.items->Player().shields<0&&a.items->Player().dead&&!a.flight.Death().Exploded(),"lethal boundary");
                check(!a.flight.ContinueAfterDeath()&&!b->flight.ContinueAfterDeath(),"early continue");}
            refused(a);++refusals;
            if(a.flight.Death().Exploded()){
                if(!blast){blast=n;check(cues==1,"missing ship explosion");}
                if(n==blast+5){end=n;break;}
            }
        }
        check(!a.tr->Reactor().destroyed&&!a.gun->Reactor()->Destroyed(),"reactor unexpectedly destroyed");
    }
    const auto old=a.items->Player();
    const auto old_site=a.gun->Matcens().at(0);
    const auto old_door=a.doors->Status(0);
    const auto old_reactor=*a.gun->Reactor();
    const auto old_bolts=a.gun->Bolts();const auto old_impacts=a.gun->Impacts();
    const auto old_items=a.items->CaptureItems(*a.w);
    const auto drops=live_drops(a),normal=count_bolts(a,false),bombs=count_bolts(a,true);
    std::cout<<"phase entry "<<entry<<" hostage "<<contact<<" key "<<key<<" kill "<<kill<<" factory birth "<<birth<<" lethal "<<death<<" explosion "<<blast
             <<" continue "<<end<<" raw elapsed "<<a.flight.Death().Elapsed()<<" old score "<<old.score<<" old lives "<<int(old.lives)
             <<" drops "<<drops<<" ordinary bolts "<<normal<<" bombs "<<bombs<<" impacts "<<old_impacts.size()
             <<" factory lives "<<old_site.lives<<" capacity "<<old_site.capacity<<" disabled "<<!old_site.enabled<<" refused "<<refusals<<"\n";
    check(contact&&key&&kill&&birth&&death&&blast&&end&&ship_cues==1,"coverage of warm mine/death");
    check(old.hostages_on_board==1&&!a.items->Present(0)&&!a.items->Present(1)&&a.items->Present(2)&&old.flags&2,"old pilot/passenger state");
    check(drops>0&&old_site.enabled&&old_site.lives==2&&!old_reactor.Destroyed()&&!a.tr->Reactor().destroyed,"persistent state coverage");
    const auto counts=a.gun->RobotKills();const auto slots=a.gun->RobotSlots();
    const auto elapsed=a.flight.GameTime();
    check(a.flight.ContinueAfterDeath()&&b->flight.ContinueAfterDeath(),"continue refused");
    compare(a,*b);
    check(!a.flight.ContinueAfterDeath()&&!b->flight.ContinueAfterDeath(),"duplicate continue");
    check(a.flight.GameTime()==elapsed&&a.flight.Ticks()==end&&a.items->Player().score==old.score&&a.items->Player().lives==old.lives-1,"life or clock changed twice");
    if(!a.items->Player().lives){
        check(a.flight.Finished()&&a.flight.Exit()==MineExit::GameOver&&a.flight.Death().Stage()==DeathStage::GameOver,"last life not terminal");
        refused(a);a.flight.Advance({},100000000);check(a.flight.Ticks()==end,"GameOver advanced");
        std::cout<<"game over terminal, no respawn\n";return;
    }
    const auto& p=a.items->Player();
    const auto& s=a.gun->Matcens().at(0);
    check(!p.dead&&!p.ghost&&!p.endlevel&&p.energy==100*Q&&p.shields==100*Q&&!p.hostages_on_board&&!a.items->LastRescueTime()&&
          p.flags==2&&p.signature==old.signature&&p.total_kills==old.total_kills&&a.items->EntryScore()==entry&&
          p.inventory.primary_flags==1&&p.inventory.secondary_flags==1&&!p.inventory.laser_level&&p.inventory.secondary_ammo[0]==3&&p.inventory.secondary_ammo[2]==0,"new ship resources");
    check(motion(a.flight.State())==motion(start())&&a.flight.Death().Stage()==DeathStage::Flying&&
          !s.enabled&&!s.remaining&&s.lives==old_site.lives&&s.capacity==old_site.capacity&&s.timer==old_site.timer&&s.forming==old_site.forming&&
          a.gun->RobotKills()==counts&&a.gun->RobotSlots()==slots&&door(a.doors->Status(0))==door(old_door)&&reactor(*a.gun->Reactor())==reactor(old_reactor)&&
          same(a.gun->Bolts(),old_bolts,bolt)&&same(a.gun->Impacts(),old_impacts,impact)&&live_drops(a)==drops,"respawn reloaded mine");
    check(a.items->CaptureItems(*a.w).equipment_random==old_items.equipment_random&&a.gun->Appearance().segment<0&&a.gun->TakeAppearanceSound()<0,"respawn cursor");
    check(!a.items->Present(0)&&!a.items->Present(1)&&a.items->Present(2)&&normal>0,"retained non-proximity bolt coverage");
    std::cout<<"respawn lives "<<int(p.lives)<<" score "<<p.score<<" tick "<<end<<" retained ordinary "<<normal<<" proximity "<<bombs<<" drops "<<drops<<" slots "<<slots<<"\n";
    if(with_bomb){
        check(bombs>0,"separate live proximity retention not reached");
        refused(a); // binding itself is intentionally outside checkpoint support
        std::cout<<"proximity owner capture refused after respawn; bomb retained\n";return;
    }
    unsigned restores=0,mutations=0,pending_cues=0,live_ticks=0,next_death=0;
    auto restore=[&](bool mutate,bool pending){
        const auto cp=b->flight.CaptureCheckpoint();
        auto fresh=std::make_unique<Run>(lives,entry);
        if(mutate){
            auto bad=cp;bad.items.last_rescue=1;
            bool rejected=false;try{fresh->flight.RestoreCheckpoint(bad);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected&&fresh->flight.Ticks()==0&&fresh->items->Present(0)&&fresh->items->Player().score==entry,"invalid lost-passenger time published");++mutations;
        }
        fresh->flight.RestoreCheckpoint(cp);compare(a,*fresh);
        if(pending){check(fresh->gun->TakeAppearanceSound()==42&&fresh->gun->TakeAppearanceSound()<0,"pending appearance replay");++pending_cues;}
        else check(fresh->gun->TakeAppearanceSound()<0,"consumed appearance replay");
        b=std::move(fresh);++restores;
    };
    auto no_new=std::make_unique<Run>(lives,entry);
    no_new->flight.RestoreCheckpoint(b->flight.CaptureCheckpoint());
    no_new->gun->SetRobotFire(false); // independent counterfactual: only already airborne hostile shots
    restore(true,false);
    for(unsigned i=1;i<=180;++i){
        const unsigned n=end+i;a.tick(n,false);b->tick(n,false);no_new->tick(n,false);compare(a,*b);
        check(no_new->items->Player().shields==a.items->Player().shields&&no_new->flight.Death().Stage()==a.flight.Death().Stage(),"retained-shot control diverged");
        if(a.flight.Death().Active()){next_death=n;refused(a);check(a.items->Player().shields<0&&no_new->items->Player().dead,"old shot did not hit counterfactual");break;}
        ++live_ticks;
        check(a.combat()==b->combat(),"post-respawn sound");
        if(i==1){
            auto cue=a.gun->TakeAppearanceSound();check(cue==42,"new appearance cue");
            restore(false,true);
        }else{
            check(a.gun->TakeAppearanceSound()==b->gun->TakeAppearanceSound(),"appearance delivery");
            restore(false,false);
        }
    }
    check(restores>1&&pending_cues==1&&mutations==1&&next_death,"continuation coverage");
    std::cout<<"post-respawn live ticks "<<live_ticks<<" restored "<<restores<<" pending appearance "<<pending_cues<<" rejected mutation "<<mutations<<" next lethal "<<next_death<<" (also without new enemy fire)\n";
    // Continue the second ordinary death, not a new level entry.
    unsigned second_blast=0,second_end=0;
    for(unsigned n=next_death+1;n<next_death+180;++n){
        a.tick(n,false);b->tick(n,false);compare(a,*b);
        check(a.combat()==b->combat(),"second death cue");
        if(a.flight.Death().Exploded()&&!second_blast)second_blast=n;
        if(second_blast&&n==second_blast+5){second_end=n;break;}
    }
    check(second_end&&a.items->Player().lives==2&&a.items->Player().score==old.score,"second death coverage");
    const auto clock=a.flight.GameTime();
    check(a.flight.ContinueAfterDeath()&&b->flight.ContinueAfterDeath(),"second continue");
    compare(a,*b);
    check(a.flight.GameTime()==clock&&a.items->Player().lives==1&&a.items->Player().score==old.score&&!a.items->Present(0)&&
          !a.items->Present(1)&&a.items->Present(2)&&a.items->EntryScore()==entry&&!a.gun->Reactor()->Destroyed(),"second retained mine");
    auto fresh=std::make_unique<Run>(lives,entry);fresh->flight.RestoreCheckpoint(b->flight.CaptureCheckpoint());compare(a,*fresh);
    std::cout<<"second explosion "<<second_blast<<" second continue "<<second_end<<" lives "<<int(a.items->Player().lives)<<" score "<<a.items->Player().score<<" restored 1\n";
}
}
int main(){
    try{experiment(2,49000);experiment(1,47000);experiment(2,49000,true);std::cout<<"RESPAWN PASS\n";}
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
