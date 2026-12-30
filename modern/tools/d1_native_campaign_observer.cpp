// Data-free native campaign witness: two deaths, secret route and terminal ledger.
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
#include "core/d1_endlevel.h"
#include "scene/high_scores.h"
#include "collision_fixtures.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <tuple>

namespace {
using namespace descent::math;
using namespace descent::physics;
using namespace descent::gameplay;
using namespace descent::scene;
constexpr int Q=one;
constexpr unsigned skill=4;
void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
constexpr std::uint64_t ns(unsigned n){return (std::uint64_t(n)*1000000000+59)/60;}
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
    return std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{{static_cast<std::uint16_t>(D1TriggerFlag::SecretExit),-1,{}}},
        std::vector<TriggerWall>{{4,4,1,-1,D1WallType::Door},{5,5,0,-1,D1WallType::Door},{1,4,-1,0,D1WallType::Open,0}},w,std::vector<TriggerLink>{},2);
}
auto places(){
    return std::vector<PickupDefinition>{{{{0,0,5*Q},2*Q,0,true},0,1,PickupKind::Hostage},
      {{{0,0,9*Q},Q,0,true},4,1}, {{{15*Q,0,45*Q},2*Q,1,true},1,1,PickupKind::Hostage}};
}
PlayerResources start_pilot(unsigned lives,int score,bool bombs,unsigned initial_kills){
    PlayerResources p;p.energy=80*Q;p.shields=100*Q;p.lives=lives;p.score=score;p.signature=19;p.total_kills=static_cast<std::uint16_t>(initial_kills);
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
    Run(unsigned lives,int score,bool bombs=false,unsigned initial_kills=0):items(std::make_shared<D1Pickups>(places(),start_pilot(lives,score,bombs,initial_kills),skill,types())),
        gun(make_gun(w,doors,items,bombs)),flight(start(),{3*Q,Q/64,6*Q,Q/4,0},w,Q,false,doors,nullptr,tr,nullptr,items,gun,death_effects()){}
    void tick(unsigned n,bool warm){
        if(warm&&n==1){check(doors->Trigger(4,4),"fixture door trigger");gun->TriggerMatcen(3);}
        FlightAxes a;if(n>707)a.forward=1;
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
struct QuietMine {
    std::shared_ptr<D1Collision> world=[] { collision_fixture::Corridor c(12); c.segments.back().children[4]=-2; return c.Build(); }();
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    QuietMine(PlayerResources p,bool fail):
        items(std::make_shared<D1Pickups>(places(),p,skill,types())),
        triggers(std::make_shared<D1Triggers>(
            std::vector<TriggerDefinition>{{static_cast<std::uint16_t>(D1TriggerFlag::Exit),-1,{}}},
            std::vector<TriggerWall>{{fail?10:0,4,-1,0,D1WallType::Open,0}},*world,
            std::vector<TriggerLink>{},fail?1:-1)),
        gun(std::make_shared<D1Laser>(std::array<LaserDefinition,4>{weapon(),weapon(),weapon(),weapon()},
            std::array<FixedVector,8>{},world,items,nullptr,skill)),
        flight([&]{auto s=start();if(fail)s.velocity={0,0,6*Q};return s;}(),
            {3*Q,1,6*Q,Q/4,0},world,Q,false,nullptr,nullptr,triggers,nullptr,items,gun) {
        gun->BindRobots({}, {}, {});
        if(fail)triggers->DestroyReactor(nullptr);
    }
    void run(){
        for(unsigned n=1;n<2500&&!flight.Finished();++n)flight.Advance({},ns(n)-ns(n-1));
        check(flight.Finished(),"quiet mine did not settle");
    }
};
ResultLevel level(int number,unsigned robots,unsigned hostages){
    ResultLevel l;l.mine={number,27,hostages};l.robots=robots;return l;
}
PlayerResources settle(ScoreProgress& progress,const ResultLevel& l,D1Pickups& items,FlightSimulation& flight){
    auto p=items.Player();const auto exit=flight.Exit();
    check(flight.Finished(),"settlement before terminal flight");
    const auto previous=progress.ticks;
    const auto saved=exit==MineExit::Normal||exit==MineExit::Secret?p.hostages_on_board:0u;
    if(exit!=MineExit::GameOver)p.AddPoints(CalculateBonus(p,l.mine,items.EntryScore(),skill).total);
    progress.Finish(l,flight.Ticks(),saved);
    check(progress.ticks==previous+flight.Ticks(),"settlement tick debit");
    const auto row=progress.Result(p,skill,"TEST");
    check(row.score==p.score&&row.seconds==int(progress.ticks/60)&&row.first==10&&row.last==l.mine.number,"score row");
    std::cout<<"settle level "<<l.mine.number<<" flight "<<flight.Ticks()<<" campaign "<<progress.ticks
             <<" score "<<p.score<<" lives "<<int(p.lives)<<" kills "<<p.total_kills<<"/"<<progress.robots
             <<" rescued "<<progress.rescued<<"/"<<progress.hostages<<" ratios "<<row.kills<<","<<row.rescues
             <<" seconds "<<row.seconds<<"\n";
    return p;
}
void campaign(){
    Run first(3,24000);ScoreProgress progress;
    unsigned deaths=0,continued=0,lethal=0,exploded=0;
    for(unsigned n=1;n<=1500&&!first.flight.Finished();++n){
        first.tick(n,true);first.combat();
        if(first.flight.Death().Active()){
            if(!lethal){
                lethal=n;++deaths;
                if(deaths==2)first.gun->SetRobotFire(false);
            }
            if(first.flight.Death().Exploded()){
                if(!exploded)exploded=n;
                // The second wait lets the already airborne weapons expire. This is a
                // controlled synthetic timing choice, not a change to the live ship.
                if(n==exploded+(deaths==2?330u:5u)){
                    const auto old=first.items->Player();const auto elapsed=first.flight.Ticks();
                    check(first.flight.ContinueAfterDeath(),"continue");
                    check(!first.flight.ContinueAfterDeath(),"duplicate continue");
                    const auto& p=first.items->Player();
                    check(p.score==old.score&&p.total_kills==old.total_kills&&p.lives+1==old.lives&&
                        !p.hostages_on_board&&first.flight.Ticks()==elapsed&&!progress.ticks&&!progress.robots,"respawn ledger");
                    check(!first.items->Present(0),"lost hostage respawned");
                    std::cout<<"death "<<deaths<<" lethal "<<lethal<<" exploded "<<exploded<<" continue "<<n
                             <<" score "<<p.score<<" kills "<<p.total_kills<<" lives "<<int(p.lives)<<"\n";
                    ++continued;lethal=exploded=0;
                }
            }
        }
        check(!progress.ticks&&!progress.hostages,"premature commit");
    }
    check(continued==2&&deaths==2&&first.flight.Exit()==MineExit::Secret,"first mine must exit after two deaths");
    const auto p1=settle(progress,level(10,1,2),*first.items,first.flight);
    check(p1.total_kills==1&&progress.rescued==0&&p1.lives==1,"first ledger");
    check(NextLevel(10,27,MineExit::Secret)==-1,"secret route");
    const auto carry=PlayerForNextLevel(p1,skill);
    QuietMine secret(carry,false);secret.run();
    check(secret.flight.Exit()==MineExit::Normal&&secret.items->EntryScore()==p1.score&&
        secret.items->Player().total_kills==1&&secret.items->Player().hostages_on_board==1,"secret level");
    // Run the real, independent escape controller; flight ticks remain frozen.
    D1Endlevel escape;EndlevelSite site;site.room=11;site.side=4;site.center=secret.world->Center(11);
    site.mouth=secret.world->SideCenter(11,4);site.station=Add(site.mouth,{0,0,200*Q});
    const auto& state=secret.flight.State();
    check(escape.Start(*secret.world,site,{state.position,state.orientation,state.segment},secret.flight.ExitMotion(),Q,Q,Q/4),"escape start");
    const auto frozen=secret.flight.Ticks();
    for(unsigned n=1;n<=3600&&escape.Phase()!=EndlevelPhase::Finished;++n){
        escape.Advance(*secret.world,ns(n)-ns(n-1));
        secret.flight.Advance({},ns(n)-ns(n-1));
        check(secret.flight.Ticks()==frozen,"escape advanced frozen flight");
    }
    check(escape.Phase()==EndlevelPhase::Finished&&escape.Ticks()>60,"escape coverage");
    const auto p2=settle(progress,level(-1,0,2),*secret.items,secret.flight);
    check(progress.rescued==1&&progress.hostages==4&&progress.robots==1,"secret ledger");
    auto inclusive=progress;inclusive.ticks+=escape.Ticks();
    std::cout<<"escape ticks "<<escape.Ticks()<<" app seconds "<<progress.Result(p2,skill).seconds
             <<" including escape "<<inclusive.Result(p2,skill).seconds<<"\n";
    check(NextLevel(-1,27,MineExit::Normal)==11,"return route");
    QuietMine last(PlayerForNextLevel(p2,skill),true);last.run();
    check(last.flight.Exit()==MineExit::GameOver,"last life failed route");
    const auto before=last.items->Player();
    const auto p3=settle(progress,level(11,0,2),*last.items,last.flight);
    check(p3.score==before.score&&!p3.lives&&progress.rescued==1&&progress.hostages==6&&
          progress.Result(p3,skill).rescues==16&&progress.Result(p3,skill).kills==100,"terminal ledger");
    last.flight.Advance({},100000000);check(last.flight.Ticks()+frozen+first.flight.Ticks()==progress.ticks,"terminal tick freeze");
}
void counter_limits(){
    for(unsigned entry:{32767u,65535u}){
        Run r(3,0,false,entry);
        for(unsigned n=1;n<=30&&!r.gun->RobotKills();++n)r.tick(n,true);
        const auto& p=r.items->Player();
        check(r.gun->RobotKills()==1&&p.total_kills==static_cast<std::uint16_t>(entry+1)&&p.score==1123,
              "native counter boundary");
        std::cout<<"native kill counter "<<entry<<" -> "<<p.total_kills<<" local "<<r.gun->RobotKills()
                 <<" score "<<p.score<<" tick "<<r.flight.Ticks()<<"\n";
    }
}
void limits(){
    PlayerResources p;p.total_kills=328;p.score=1234;
    ScoreProgress c;c.Finish(level(10,0,0),59,0);
    check(c.Result(p,skill).seconds==0&&c.Result(p,skill).kills==0,"zero denominator");
    c.Finish(level(-1,1,1),1,0);
    auto row=c.Result(p,skill);
    check(row.seconds==1&&row.kills==32767&&row.first==10&&row.last==-1,"ratio and subsecond carry");
    check(ScoreLevels(row.first,row.last)=="10-S1","signed secret slot");
    p.total_kills=3;c.Finish(level(11,1,1),60,1);
    row=c.Result(p,skill);
    check(row.kills==150&&row.rescues==50&&row.seconds==2,"above-100 generated kill ratio");
    ScoreProgress long_run;
    long_run.Finish(level(1,1,1),128ull*3600*60,0);
    check(ScoreTime(long_run.Result(p,skill).seconds)=="128:00:00","128 hour boundary");
    long_run.Finish(level(2,1,1),std::uint64_t(std::numeric_limits<int>::max())*60,0);
    check(long_run.Result(p,skill).seconds==std::numeric_limits<int>::max(),"seconds clamp");
    auto duplicated=c;duplicated.Finish(level(11,1,1),60,1);
    check(duplicated.ticks==c.ticks+60&&duplicated.robots==c.robots+1,"not an idempotent API");
    std::cout<<"bounds zero denominator, 59+1 ticks, >100 percent, ratio clamp, signed secret, 128 hours, int clamp, duplicate Finish\n";
}
}
int main(){
    try{campaign();counter_limits();limits();std::cout<<"CAMPAIGN PASS\n";}
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
