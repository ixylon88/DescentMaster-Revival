// Data-free native owner boundary: gate, terminal boss, countdown and escape.
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
#include "core/d1_endlevel.h"
#include "core/d1_progression.h"
#include "collision_fixtures.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <tuple>

namespace {
using namespace descent::math;
using namespace descent::physics;
using namespace descent::gameplay;
constexpr unsigned Q=one, boss=2, prefix=6, difficulty=4;
void check(bool pass,const char* why){if(!pass)throw std::runtime_error(why);}
constexpr std::uint64_t ns(unsigned n){return (std::uint64_t(n)*1000000000+59)/60;}
constexpr Fixed t(unsigned n){return Fixed(std::uint64_t(n)*one/60);}
auto pose(const FlightState& s){return std::tie(s.position,s.velocity,s.rotational_velocity,s.orientation,s.segment,s.turnroll);}
auto pilot(const PlayerResources& p){
    return std::tie(p.energy,p.shields,p.flags,p.lives,p.dead,p.ghost,p.endlevel,p.total_kills,p.score,p.hostages_on_board,
                    p.cloak_time,p.invulnerable_time,p.signature,p.inventory.primary_flags,p.inventory.secondary_flags,
                    p.inventory.primary_ammo,p.inventory.secondary_ammo,p.inventory.laser_level,p.inventory.primary,p.inventory.secondary);
}
auto cycle(const BossCycle& c){return std::tie(c.time,c.start,c.end,c.last_teleport,c.cloaked,c.hit,c.random,c.gate.last,c.gate.random,
                                              c.gate.signal,c.death.elapsed,c.death.random);}
auto countdown(const ReactorCountdown& c){return std::tie(c.destroyed,c.timer,c.seconds,c.white,c.random,c.flash_size,
                                                         c.audio.voice,c.audio.sirens,c.audio.detonated);}
auto ai(const RobotAwareness& a){return std::tie(a.intent,a.visibility,a.previous_visibility,a.next_fire,a.alert,a.memory,
                                                a.path.count,a.path.index,a.path.segments,a.path.points,a.danger_shot);}
auto shot(const LaserBolt& b){return std::tie(b.slot,b.position,b.velocity,b.segment,b.life,b.age,b.owner_robot,b.weapon);}
auto flash(const LaserImpact& i){return std::tie(i.slot,i.position,i.age,i.size,i.segment,i.clip,i.attached_to,i.destroyed_robot);}
template<class V,class F> bool same(const V& a,const V& b,F f){
    return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),[&](const auto& x,const auto& y){return f(x)==f(y);});
}
struct Observer final:BossObserver{
    unsigned attempts=0,births=0,jumps=0;
    void OnBossTeleport(std::size_t,int)noexcept override{++jumps;}
    void OnBossShot(std::size_t)noexcept override{}
    void OnBossDeathFlash(std::size_t)noexcept override{}
    void OnGateAttempt(std::size_t)noexcept override{++attempts;}
    void OnGateCreated(std::size_t,int)noexcept override{++births;}
    void OnBossesReset()noexcept override{attempts=births=jumps=0;}
};
std::shared_ptr<RobotMorph> model(){
    auto m=std::make_shared<RobotMorph>();m->radius=one;m->parts.resize(2);
    m->parts[0].points={{{2*one,0,0}},{{-2*one,0,0}},{{0,0,0}}};
    m->parts[1].parent=0;m->parts[1].points={{{0,one,0}},{{0,0,0}}};m->Prepare();return m;
}
auto world(){
    auto c=collision_fixture::Corridor(12);
    c.segments.back().children[4]=-2;
    return c.Build();
}
auto triggers(const D1Collision& w,int room,int from,bool secret){
    const auto flags=static_cast<std::uint16_t>(secret?D1TriggerFlag::SecretExit:D1TriggerFlag::Exit);
    return std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{{flags,-1,{}}},
        std::vector<TriggerWall>{{from,4,-1,0,D1WallType::Open,0}},w,std::vector<TriggerLink>{},room);
}
auto launcher(const std::shared_ptr<D1Collision>& w,const std::shared_ptr<D1Pickups>& items,bool with_boss,bool kill){
    LaserDefinition d;d.wait=one/8;d.energy=one;d.radius=one/4;d.length=one;d.lifetime=one/2;
    d.speed.fill(240*one);d.strength.fill(one);d.flash_sound=83;
    std::array<LaserDefinition,4> levels;levels.fill(d);
    auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},w,items,nullptr,difficulty);
    HomingTargets level(prefix),child(with_boss?23:0);
    if(with_boss){
        HomingRobot r;r.segment=0;r.position=w->Center(0);r.radius=one;r.strength=100*one;
        r.mass=4096*one;r.death_time=one/2;r.death_clip=3;r.hit_clip=-1;r.movable=false;
        r.factory_model=model();r.score_value=123;r.sounds.explosion=11;
        for(unsigned i=0;i<child.size();++i){r.type_id=i;child[i]=r;}
        r.type_id=21;r.boss=2;r.movable=true;r.behavior=RobotBehavior::Normal;r.segment=1;r.position=w->Center(1);
        r.orientation=DirectionMatrix({0,0,-one});r.strength=kill?0:100*one;
        RobotSkill skill;skill.turn_time=one;skill.field_of_view=-one;skill.burst=1;r.skills.fill(skill);
        level[boss]=r;
    }
    gun->BindRobots(std::move(level),{},std::move(child));gun->SetRobotControls({true,false,nullptr});return gun;
}
struct Run{
    std::shared_ptr<D1Collision> w=world();
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<D1Triggers> tr;
    std::shared_ptr<D1Laser> gun;
    std::shared_ptr<Observer> ob=std::make_shared<Observer>();
    FlightSimulation flight;
    Run(FlightState start,ShipParameters ship,bool with_boss,bool kill,int room,int from,bool secret=false,unsigned lives=3,PlayerResources carried={}):
        items(std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},[&]{carried.lives=lives;return carried;}(),difficulty)),
        tr(triggers(*w,room,from,secret)),gun(launcher(w,items,with_boss,kill)),
        flight(start,ship,w,one,false,nullptr,nullptr,tr,nullptr,items,gun){
        gun->SetBossObserver(ob);
    }
    void tick(unsigned n,FlightAxes a={}){flight.Advance(a,ns(n)-ns(n-1));}
    const BossCycle& boss_cycle()const{return gun->Bosses().at(boss).cycle;}
    unsigned helpers()const{
        unsigned a=0;for(unsigned i=prefix;i<gun->RobotSlots();++i)a+=gun->RobotVisible(i);return a;
    }
    void drain(){
        (void)gun->TakeCombatSounds(flight.State());(void)gun->TakeRobotKills();
        if(gun->Bosses().count(boss)){(void)gun->TakeGateSound(boss);gun->PlayBossDeathSounds(boss,[](int,Fixed,Fixed){});}
        tr->PlayCountdown([](int,Fixed){},[](int,Fixed){});
    }
};
constexpr ShipParameters ship{3*one,one/16,6*one,one/4,0};
FlightState boss_start(){FlightState s;s.position={0,0,28*one};s.segment=1;return s;}
void compare(const Run& a,const Run& b){
    check(a.flight.Ticks()==b.flight.Ticks()&&a.flight.Exit()==b.flight.Exit()&&pose(a.flight.State())==pose(b.flight.State())&&
          pilot(a.items->Player())==pilot(b.items->Player())&&countdown(a.tr->Reactor())==countdown(b.tr->Reactor()),"flight/player/countdown divergence");
    check(a.gun->RobotSlots()==b.gun->RobotSlots()&&a.gun->RobotKills()==b.gun->RobotKills()&&
          same(a.gun->Bolts(),b.gun->Bolts(),shot)&&same(a.gun->Impacts(),b.gun->Impacts(),flash),"object/effect divergence");
    if(a.gun->Bosses().count(boss))check(cycle(a.boss_cycle())==cycle(b.boss_cycle()),"boss mismatch");
    for(unsigned i=0;i<a.gun->RobotSlots();++i){
        check(a.gun->RobotVisible(i)==b.gun->RobotVisible(i),"robot visibility");
        if(!a.gun->RobotVisible(i))continue;
        check(a.gun->RobotShields(i)==b.gun->RobotShields(i)&&pose(a.gun->RobotMotion(i))==pose(b.gun->RobotMotion(i))&&
              ai(a.gun->Awareness(i))==ai(b.gun->Awareness(i)),"robot state");
        const auto* x=a.gun->Morph(i);const auto* y=b.gun->Morph(i);
        check(bool(x)==bool(y),"morph presence");
        if(x){
            check(x->radius==y->radius&&x->cloaked==y->cloaked&&x->parts.size()==y->parts.size(),"morph owner");
            for(unsigned k=0;k<x->parts.size();++k){const auto& u=x->parts[k];const auto& v=y->parts[k];
                check(u.phase==v.phase&&u.parent==v.parent&&same(u.points,v.points,[](const auto& p){return std::tie(p.position,p.target,p.velocity,p.remaining);}),"morph state");}
        }
    }
}
void refusal(Run& a){
    try{(void)a.flight.CaptureCheckpoint();}catch(const std::invalid_argument&){return;}
    throw std::runtime_error("unsupported boundary captured");
}
void gate_restore(){
    Run control(boss_start(),ship,true,false,-1,1);
    auto test=std::make_unique<Run>(boss_start(),ship,true,false,-1,1);
    unsigned restored=0,morph=0,mutations=0,pending=0;
    for(unsigned n=1;n<=450;++n){
        control.tick(n);test->tick(n);compare(control,*test);
        if(n==181||n==362){
            auto early=std::make_unique<Run>(boss_start(),ship,true,false,-1,1);
            early->flight.RestoreCheckpoint(test->flight.CaptureCheckpoint());compare(control,*early);
            check(!early->gun->TakeGateSound(boss)&&bool(test->gun->TakeGateSound(boss))&&bool(control.gun->TakeGateSound(boss)),"documented transient gate cue");
            ++pending;
        }
        control.drain();test->drain();
        auto saved=test->flight.CaptureCheckpoint();
        check(saved.launcher.bosses.size()==1&&saved.launcher.bosses[0].gate.has_value(),"missing gate owner");
        check(saved.launcher.generated.size()==control.gun->RobotSlots()-prefix,"gate identities");
        for(const auto& g:saved.launcher.generated){
            const auto& s=std::get<GeneratedRobot::Gate>(g.source);
            morph+=!s.parts.empty();check(control.w->Contains(s.position,s.segment),"gate birth geometry");
        }
        auto fresh=std::make_unique<Run>(boss_start(),ship,true,false,-1,1);
        if(n==181){
            auto bad=saved;bad.launcher.generated.clear();
            bool rejected=false;try{fresh->flight.RestoreCheckpoint(bad);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected&&fresh->flight.Ticks()==0&&fresh->gun->RobotSlots()==prefix,"non-atomic missing gate");
            ++mutations;
        }
        fresh->flight.RestoreCheckpoint(saved);compare(control,*fresh);
        check(fresh->ob->births==0&&fresh->ob->attempts==0&&!fresh->gun->TakeGateSound(boss),"gate replay");
        test=std::move(fresh);++restored;
    }
    check(control.ob->births==2&&control.helpers()==2&&morph>0,"gate restore coverage");
    std::cout<<"gate restores "<<restored<<" births "<<control.ob->births<<" forming records "<<morph<<" rejected "<<mutations<<" pending cue discarded "<<pending<<"\n";
}
auto escape_key(const EscapePose& p){return std::tie(p.position,p.orientation,p.segment);}
auto tunnel_flash(const TunnelFlash& f){return std::tie(f.position,f.segment,f.radius,f.left,f.large,f.exterior);}
void escape(Run& frozen,Run& control){
    const auto& s=frozen.flight.State();
    EndlevelSite site;site.room=11;site.side=4;site.center=frozen.w->Center(11);
    site.mouth=frozen.w->SideCenter(11,4);site.station=Add(site.mouth,{0,0,200*one});
    D1Endlevel a,b;
    EscapePose p{s.position,s.orientation,s.segment};
    check(a.Start(*frozen.w,site,p,frozen.flight.ExitMotion(),one,one,one/4)&&
          b.Start(*control.w,site,p,control.flight.ExitMotion(),one,one,one/4),"valid escape route refused");
    unsigned n=0,cues=0,exterior=0,look=0,outside=0,stopped=0,flashmax=0;Fixed fast=0,slow=0;
    while(a.Phase()!=EndlevelPhase::Finished&&n<3602){
        ++n;const auto before=a.Camera();const auto phase_before=a.Phase();FlightAxes all;all.forward=all.pitch=1;all.fire=all.fire_secondary=true;
        const auto cue=a.Advance(*frozen.w,ns(n)-ns(n-1)),other=b.Tick(*control.w,t(n)-t(n-1));
        frozen.flight.Advance(all,ns(n)-ns(n-1)); // ongoing input cannot revive settled flight
        check(cue==other&&a.Phase()==b.Phase()&&a.Outside()==b.Outside()&&a.Wreck()==b.Wreck()&&
              escape_key(a.Ship())==escape_key(b.Ship())&&escape_key(a.Camera())==escape_key(b.Camera())&&
              same(a.Flashes(),b.Flashes(),tunnel_flash),"escape cadence mismatch");
        compare(frozen,control); // frozen flight compared to never advanced owner
        if(phase_before==EndlevelPhase::LookBack && a.Phase()==phase_before && before.segment==a.Camera().segment){
            const auto speed=Divide(Magnitude(Subtract(a.Camera().position,before.position)),t(n)-t(n-1));
            if(n>look+20&&n<look+100)fast=std::max(fast,speed);
            if(n>look+168)slow=std::max(slow,speed);
        }
        if(!look&&a.Phase()==EndlevelPhase::LookBack)look=n;
        if(!outside&&a.Phase()==EndlevelPhase::Outside)outside=n;
        if(!stopped&&a.Phase()==EndlevelPhase::Stopped)stopped=n;
        cues+=cue!=EndlevelSound::None;exterior+=cue==EndlevelSound::Exterior;
        flashmax=std::max(flashmax,unsigned(a.Flashes().size()));
    }
    check(look&&outside&&stopped&&exterior==1&&a.Wreck()&&n<=3600&&a.Phase()==EndlevelPhase::Finished,"escape did not complete");
    check(fast>55*one&&slow>45*one&&slow<55*one,"lookback exact-zero speed reduction");
    check(a.Advance(*frozen.w,ns(1))==EndlevelSound::None&&a.Ticks()==n,"terminal escape replay");
    std::cout<<"escape "<<n<<" lookback "<<look<<" outside "<<outside<<" stopped "<<stopped<<" exterior "<<exterior<<" cues "<<cues<<" flash max "<<flashmax<<" camera fast "<<fast<<" slow "<<slow<<"\n";
}
void boss_handoff(bool go){
    Run a(boss_start(),ship,true,true,1,1),b(boss_start(),ship,true,true,1,1);
    unsigned terminal=0,removed=0,end=0,voice=0;
    for(unsigned n=1;n<3000;++n){
        FlightAxes axes;axes.fire=n==1;axes.forward=go&&n>=600;
        a.tick(n,axes);b.tick(n,axes);compare(a,b);
        if(!terminal&&a.tr->Reactor().destroyed){terminal=n;check(a.boss_cycle().death.Finished()&&a.helpers()==2,"boss terminal without helper survival");refusal(a);}
        if(!removed&&!a.gun->RobotVisible(boss))removed=n;
        if(!voice&&a.tr->Reactor().audio.voice)voice=n;
        a.drain();b.drain();
        if(a.flight.Finished()){end=n;break;}
    }
    check(terminal==365&&removed==394&&a.helpers()==2&&a.ob->births==2&&a.items->Player().score==123,"boss handoff coverage");
    check(end&&a.flight.Exit()==(go?MineExit::Normal:MineExit::Failed),"wrong exit");
    check(a.tr->Reactor().timer==t(end-(go?1:0))-t(terminal-1)-1,"countdown skipped crossing tick");
    refusal(a);
    std::cout<<"boss "<<go<<" terminal "<<terminal<<" removed "<<removed<<" voice "<<voice<<" end "<<end<<" timer "<<a.tr->Reactor().timer<<" white "<<a.tr->Reactor().white<<" lives "<<unsigned(a.items->Player().lives)<<" helpers "<<a.helpers()<<"\n";
    if(go){
        escape(a,b);
        auto p=PlayerForNextLevel(a.items->Player(),difficulty);
        check(!p.endlevel&&p.lives==3&&p.score==123&&p.energy>=100*one&&p.shields>=100*one,"next pilot state");
        Run next(boss_start(),ship,true,false,-1,1,false,p.lives,p);
        check(next.flight.Ticks()==0&&next.helpers()==0&&next.gun->RobotSlots()==prefix&&!next.tr->Reactor().destroyed&&pilot(next.items->Player())==pilot(p),"new owner not fresh");
    }else{
        check(a.items->Player().lives==2&&!a.items->Player().energy&&!a.items->Player().shields,"failed outcome");
        a.flight.Advance({},ns(6));compare(a,b);
    }
    a.flight.Reset();b.flight.Reset();compare(a,b);
    check(!a.flight.Ticks()&&a.helpers()==0&&!a.tr->Reactor().destroyed&&!a.boss_cycle().death.Started()&&!a.boss_cycle().gate.last,"reset owner");
}
// An isolated, deliberately pre-latched countdown with no reactor or robots.
// Calibrate initial position using an unimpeded native no-input displacement,
// never modifying the running flight. Crossing and whiteout then compete.
void timer_model(){
    for(int delta:{-1,0,1}){
        Fixed timer=2*one;bool old_fast=true,new_fast=true;
        for(unsigned n=1;n<=66;++n){
            Fixed dt=n==64?2048+delta:2048;
            // Mathematical witness for the two threshold predicates.
            if(timer>0){timer-=dt;if(timer<0)old_fast=false;if(timer<=0)new_fast=false;}
            if(n==64)check(old_fast==(delta<=0)&&new_fast==(delta<0),"timer boundary");
        }
        check(old_fast==(delta==0)&&!new_fast,"zero guard model");
    }
    std::cout<<"timer model 3 boundaries\n";
}
void race(unsigned target,bool secret,unsigned lives){
    const ShipParameters coast{one,1,one,one,0};
    auto w=world();FlightState calibration;calibration.position[2]=-15*one;calibration.velocity={0,0,4*one};
    for(unsigned n=1;n<=target;++n)StepFlight(calibration,coast,{},t(n)-t(n-1),t(n),true,w.get(),one);
    const auto distance=calibration.position[2]+15*one;
    const int from=distance/(40*one);
    FlightState start;start.velocity={0,0,4*one};start.position[2]=(20+40*from)*one-distance+2;
    check(calibration.velocity[2]>0&&w->Contains(start.position,0),"race calibration");
    Run a(start,coast,false,false,0,from,secret,lives);
    a.tr->DestroyReactor(nullptr);
    unsigned end=0;
    for(unsigned n=1;n<=target+3;++n){a.tick(n);if(a.flight.Finished()){end=n;break;}}
    const unsigned fail=2044;
    // The timer begins at -1; strict white>64 at 34.0625 s.
    const auto expected=target<=fail? (secret?MineExit::Secret:MineExit::Normal):(lives==1?MineExit::GameOver:MineExit::Failed);
    std::cout<<"race witness start "<<start.position[2]<<" final "<<a.flight.State().position[2]<<" room "<<a.flight.State().segment<<" target "<<target<<" end "<<end<<" exit "<<int(a.flight.Exit())<<" timer "<<a.tr->Reactor().timer<<std::endl;
    check(end==std::min(target,fail)&&a.flight.Exit()==expected,"race crossing/whiteout");
    check(a.tr->Reactor().destroyed==!secret,"secret latch");
    auto prior=a.tr->Reactor().timer;auto p=a.items->Player();a.flight.Advance({},ns(6));
    check(a.flight.Ticks()==end&&a.tr->Reactor().timer==prior&&pilot(a.items->Player())==pilot(p),"terminal repeated tick");
    std::cout<<"race target "<<target<<" secret "<<secret<<" lives in "<<lives<<" end "<<end<<" exit "<<int(a.flight.Exit())<<" timer "<<prior<<" white "<<a.tr->Reactor().white<<" lives out "<<unsigned(p.lives)<<"\n";
}
}
int main()try{
    timer_model();gate_restore();boss_handoff(true);boss_handoff(false);
    for(unsigned n:{2043u,2044u,2045u})race(n,false,3);
    race(2044,true,3);race(2045,false,1);
    check(NextLevel(10,27,MineExit::Secret)==-1&&NextLevel(-1,27,MineExit::Normal)==11&&
          NextLevel(-1,27,MineExit::Failed)==11&&NextLevel(27,27,MineExit::Normal)==0&&NextLevel(10,27,MineExit::GameOver)==0,"level routes");
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
