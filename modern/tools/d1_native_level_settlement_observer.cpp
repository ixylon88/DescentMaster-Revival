// Data-free observer: passenger identities, score settlement and next-mine pilot.
#include "core/d1_bonus.h"
#include "core/d1_progression.h"
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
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
constexpr int Q=65536;
void check(bool pass,const char* why){if(!pass)throw std::runtime_error(why);}
auto pilot(const PlayerResources& p){
    return std::tie(p.energy,p.shields,p.flags,p.lives,p.dead,p.ghost,p.endlevel,p.total_kills,p.score,p.hostages_on_board,
                    p.cloak_time,p.invulnerable_time,p.signature,p.inventory.primary_flags,p.inventory.secondary_flags,
                    p.inventory.primary_ammo,p.inventory.secondary_ammo,p.inventory.laser_level,p.inventory.primary,p.inventory.secondary);
}
// Independent integer model on the bounded, non-overflowing domain.
// Wide boundary cases below explicitly model the port's wrap policy.
int whole(int raw){return raw>=0?raw/Q:-int((-std::int64_t(raw)+Q-1)/Q);}
void bonus_matrix(){
    unsigned count=0,credits=0,extra_cases=0;
    for(unsigned d=0;d<5;++d)for(int slot:{1,-1,27})for(bool cheats:{false,true})
    for(int lives:{0,1,3})for(unsigned start:{0u,2u})for(unsigned aboard=0;aboard<=start;++aboard)
    for(int raw:{-1,0,Q-1,Q,100*Q-1,100*Q,200*Q+1})
    for(int earned:{0,199,200,49999,50000,125001}){
        PlayerResources p;p.score=49000+earned;p.shields=raw;p.energy=200*Q-raw;
        p.lives=static_cast<std::uint8_t>(lives);p.hostages_on_board=static_cast<std::uint8_t>(aboard);
        const auto before=p;
        const auto b=CalculateBonus(p,{slot,27,start},49000,d,cheats);
        const int mult=int(d)+1;
        const int s=cheats?0:whole(p.shields)*10*mult,e=cheats?0:whole(p.energy)*5*mult;
        const int h=cheats?0:int(aboard)*500*mult;
        const int skill=cheats||d<2?0:(earned*(int(d)-1)/200)*100;
        const bool full=!cheats&&aboard==start,row=slot==27&&lives!=0,ship=row&&!cheats;
        const int f=full?int(aboard)*1000*mult:0,v=ship?lives*10000:0;
        const int total=s+e+h+skill+f+v,after=p.score+total;
        check(pilot(before)==pilot(p),"preview mutated pilot");
        check(std::tie(b.shields,b.energy,b.hostages,b.skill,b.full_rescue,b.ships,b.total,b.score,
                       b.rescue_line,b.ship_row,b.ship_line)==std::tie(s,e,h,skill,f,v,total,after,full,row,ship),"bonus formula/row mismatch");
        const auto extra=after/50000-p.score/50000;
        check(p.AddPoints(b.total)==extra&&p.score==after&&p.lives==lives+extra,"score credit mismatch");
        credits+=extra;extra_cases+=extra!=0;++count;
    }
    // Explicit settlement across two thresholds with the final ship award
    // calculated from lives before credit, not recursively recomputed.
    PlayerResources finish;finish.score=49000;finish.lives=5;finish.hostages_on_board=2;
    const auto b=CalculateBonus(finish,{27,27,2},0,4);
    check(b.ships==50000&&b.total==146000&&b.score==195000,"final preview");
    check(finish.AddPoints(b.total)==3&&finish.lives==8&&finish.score==195000,"final commit");
    // Historical byte storage and 32-bit score limits are not claims of stock
    // campaign reachability. These are explicit policy observations.
    PlayerResources p;p.score=49999;p.lives=255;
    check(p.AddPoints(1)==1&&p.lives==0&&p.score==50000,"byte wrap policy");
    D1Pickups zero({},p,4);
    check(!zero.LoseLife()&&zero.Player().lives==0,"zero-life debit policy");
    p.score=49999;p.lives=254;
    check(p.AddPoints(1)==1&&p.lives==255,"last representable award");
    p.score=49999;p.lives=254;
    check(p.AddPoints(50001)==2&&p.lives==0,"multi-threshold wrap");
    D1Pickups direct({{{{0,0,0},Q,0,true},0,1,PickupKind::Powerup}},p,4);
    direct.Player().lives=255;
    check(direct.Contact(0)&&direct.Player().lives==0&&!direct.Present(0),"direct pickup wrap");
    p.score=std::numeric_limits<std::int32_t>::max();p.lives=3;
    const auto old=p.score;const auto expected=std::numeric_limits<std::int32_t>::min();
    const auto diff=expected/50000-old/50000;
    check(p.AddPoints(1)==diff&&p.score==expected&&p.lives==static_cast<std::uint8_t>(3+diff),"score wrap policy");
    std::cout<<"bonus cases "<<count<<" additional-life cases "<<extra_cases<<" total awards "<<credits<<" final pre-credit case 1; boundary cases 6\n";
}
void routes(){
    unsigned count=0;
    for(int last:{7,27})for(int level=1;level<=last;++level){
        int secret=0;if(last==27){if(level==10)secret=-1;if(level==21)secret=-2;if(level==24)secret=-3;}
        for(auto mode:{MineExit::None,MineExit::Normal,MineExit::Secret,MineExit::Failed,MineExit::GameOver}){
            const int expected=mode==MineExit::Secret?secret:
                ((mode==MineExit::Normal||mode==MineExit::Failed)&&level<last?level+1:0);
            check(NextLevel(level,last,mode)==expected,"positive route");++count;
        }
    }
    constexpr std::array<int,3> returns{11,22,25};
    for(int n=1;n<=3;++n)for(auto mode:{MineExit::None,MineExit::Normal,MineExit::Secret,MineExit::Failed,MineExit::GameOver}){
        check(NextLevel(-n,27,mode)==(mode==MineExit::Normal||mode==MineExit::Failed?returns[n-1]:0),"secret return");++count;
    }
    unsigned floors=0;
    for(unsigned d=0;d<5;++d)for(int e:{0,100*Q-1,100*Q,150*Q})for(int s:{0,100*Q-1,100*Q,200*Q})
    for(int ammo:{0,3,7,18}){
        PlayerResources p;p.energy=e;p.shields=s;p.flags=1|2|4|8|16|2048;
        p.cloak_time=3*Q;p.invulnerable_time=4*Q;p.hostages_on_board=2;
        p.dead=p.ghost=p.endlevel=true;p.signature=123;p.score=150000;p.lives=7;p.total_kills=11;
        p.inventory.secondary_ammo[0]=ammo;p.inventory.secondary_ammo[2]=6;p.inventory.laser_level=3;
        p.inventory.primary_flags=31;p.inventory.primary_ammo[1]=100;
        const auto q=PlayerForNextLevel(p,d);
        check(q.energy==std::max(e,100*Q)&&q.shields==std::max(s,100*Q)&&q.inventory.secondary_ammo[0]==std::max(ammo,7-int(d)),"resource floor");
        check(q.flags==16&&!q.cloak_time&&!q.invulnerable_time&&!q.hostages_on_board&&!q.dead&&!q.ghost&&!q.endlevel&&!q.signature,"mine-local clear");
        check(q.score==p.score&&q.lives==p.lives&&q.total_kills==p.total_kills&&q.inventory.primary_flags==p.inventory.primary_flags&&
              q.inventory.laser_level==p.inventory.laser_level&&q.inventory.primary_ammo==p.inventory.primary_ammo&&q.inventory.secondary_ammo[2]==6,"pilot continuity");
        ++floors;
    }
    std::cout<<"route cases "<<count<<" resource handoffs "<<floors<<"\n";
}
constexpr unsigned difficulty=4;
std::uint64_t ns(unsigned n){return (std::uint64_t(n)*1000000000+59)/60;}
std::shared_ptr<D1Triggers> make_triggers(const D1Collision& w,bool secret,bool fail){
    return std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{{static_cast<std::uint16_t>(secret?D1TriggerFlag::SecretExit:D1TriggerFlag::Exit),-1,{}}},
        std::vector<TriggerWall>{{fail?10:0,4,-1,0,D1WallType::Open,0}},w,std::vector<TriggerLink>{},fail?1:-1);
}
std::vector<PickupDefinition> passengers(){
    return {{{{0,0,5*Q},2*Q,0,true},0,1,PickupKind::Hostage},
            {{{15*Q,0,45*Q},2*Q,1,true},1,1,PickupKind::Hostage}};
}
PlayerResources entry(unsigned lives,int score){
    PlayerResources p;p.score=score;p.lives=static_cast<std::uint8_t>(lives);
    p.energy=80*Q;p.shields=125*Q;p.inventory=NewShipInventory(difficulty);p.inventory.secondary_ammo[0]=12;return p;
}
std::shared_ptr<D1Laser> make_gun(const std::shared_ptr<D1Collision>& w,const std::shared_ptr<D1Pickups>& items){
    LaserDefinition d;d.wait=Q/8;d.energy=Q;d.radius=Q/4;d.length=Q;d.lifetime=Q/2;
    d.speed.fill(240*Q);d.strength.fill(Q);
    std::array<LaserDefinition,4> levels;levels.fill(d);
    auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},w,items,nullptr,difficulty);
    gun->BindRobots({}, {}, {});return gun;
}
struct Run{
    std::shared_ptr<D1Collision> world=collision_fixture::Corridor(12).Build();
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    Run(bool secret,bool fail,unsigned lives, int score=49000):
        items(std::make_shared<D1Pickups>(passengers(),entry(lives,score),difficulty)),triggers(make_triggers(*world,secret,fail)),
        gun(make_gun(world,items)),
        flight([&]{FlightState p;p.velocity={0,0,fail?6*Q:20*Q};return p;}(),
            {3*Q,1,6*Q,Q/4,0},world,Q,false,nullptr,nullptr,triggers,nullptr,items,gun){}
    void tick(unsigned n){flight.Advance({},ns(n)-ns(n-1));}
    unsigned sounds(){unsigned result=0;items->PlaySounds([&](int s){result+=s==hostage_sound;});return result;}
};
void compare(const Run& a,const Run& b){
    check(a.flight.Ticks()==b.flight.Ticks()&&a.flight.Exit()==b.flight.Exit()&&a.flight.State().position==b.flight.State().position&&
          a.flight.State().velocity==b.flight.State().velocity&&a.flight.State().segment==b.flight.State().segment&&
          pilot(a.items->Player())==pilot(b.items->Player())&&a.items->Present(0)==b.items->Present(0)&&
          a.items->Present(1)==b.items->Present(1),"restored passenger flight divergence");
}
void successful(bool secret){
    Run a(secret,false,3);auto b=std::make_unique<Run>(secret,false,3);
    unsigned contact_tick=0,restores=0,cues=0,mutations=0;
    for(unsigned n=1;n<300;++n){
        a.tick(n);b->tick(n);compare(a,*b);
        if(!a.items->Present(0)&&!contact_tick){
            auto pending=std::make_unique<Run>(secret,false,3);
            pending->flight.RestoreCheckpoint(b->flight.CaptureCheckpoint());compare(a,*pending);
            check(pending->sounds()==1&&!pending->sounds(),"pending rescue cue delivery");
        }
        const auto cue=a.sounds();check(cue==b->sounds(),"pickup cue count");cues+=cue;
        if(!a.items->Present(0)&&!contact_tick){
            contact_tick=n;check(cue==1&&a.items->Present(1)&&a.items->Player().score==50000&&a.items->Player().lives==4&&
                a.items->Player().hostages_on_board==1,"actual hostage rescue");
        }
        if(a.flight.Finished())break;
        if(!contact_tick)continue;
        const auto cp=b->flight.CaptureCheckpoint();
        check(cp.items.removed.size()==1&&cp.items.removed[0].slot==0&&cp.items.last_rescue==FlightSimulation::TimeAt(contact_tick),"passenger identity and timestamp");
        auto fresh=std::make_unique<Run>(secret,false,3);
        if(n==contact_tick){
            auto bad=cp;bad.items.removed.clear();
            bool rejected=false;try{fresh->flight.RestoreCheckpoint(bad);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected&&fresh->flight.Ticks()==0&&fresh->items->Present(0)&&fresh->items->Player().score==49000,"missing hostage identity atomicity");++mutations;
        }
        fresh->flight.RestoreCheckpoint(cp);compare(a,*fresh);
        check(!fresh->sounds(),"drained rescue cue replayed");
        b=std::move(fresh);++restores;
    }
    const auto exit=secret?MineExit::Secret:MineExit::Normal;
    check(a.flight.Exit()==exit&&contact_tick&&restores&&cues==1&&a.items->Present(1),"route coverage");
    const auto settled=a.items->Player();
    bool refused=false;try{(void)a.flight.CaptureCheckpoint();}catch(const std::invalid_argument&){refused=true;}
    check(refused&&!a.items->Contact(1)&&a.items->Present(1),"terminal owner admission");
    a.flight.Advance({},100000000);check(pilot(settled)==pilot(a.items->Player()),"exit mutated outgoing pilot");
    const auto bonus=CalculateBonus(settled,{10,27,2},a.items->EntryScore(),difficulty);
    auto p=settled;p.AddPoints(bonus.total);
    check(bonus.skill==1500&&bonus.hostages==2500&&!bonus.rescue_line&&bonus.shields==6250&&bonus.energy==2000&&bonus.total==12250&&p.score==62250,"observed bonus handoff");
    const auto next=PlayerForNextLevel(p,difficulty);
    D1Pickups fresh(passengers(),next,difficulty);
    check(fresh.Present(0)&&fresh.Present(1)&&fresh.Messages().empty()&&fresh.EntryScore()==62250&&next.hostages_on_board==0&&next.lives==4&&next.energy==100*Q&&next.shields==125*Q&&next.inventory.secondary_ammo[0]==12,"next owner pilot");
    std::cout<<(secret?"secret":"normal")<<" pickup "<<contact_tick<<" exit "<<a.flight.Ticks()<<" restores "<<restores<<" rejected "<<mutations<<" cues "<<cues
             <<" score "<<p.score<<" lives "<<int(p.lives)<<" next "<<NextLevel(10,27,exit)<<"\n";
}
void failed(unsigned lives,int start_score=49000){
    Run a(false,true,lives,start_score);
    // Isolate countdown lateness after a genuine contact; no physical reactor.
    a.triggers->DestroyReactor(nullptr);
    unsigned cues=0,contact_tick=0;
    for(unsigned n=1;n<=2500&&!a.flight.Finished();++n){
        a.tick(n);const auto cue=a.sounds();cues+=cue;
        if(!a.items->Present(0)&&!contact_tick){contact_tick=n;check(a.items->Player().hostages_on_board==1&&a.items->Player().score==start_score+1000,"failed-route pickup");}
    }
    const auto p=a.items->Player();
    bool refused=false;try{(void)a.flight.CaptureCheckpoint();}catch(const std::invalid_argument&){refused=true;}
    check(refused,"failed owner admitted");
    if(start_score==48000){
        check(contact_tick&&cues==1&&a.flight.Exit()==MineExit::GameOver&&!p.lives&&p.score==49000&&!p.hostages_on_board,"last-life failure");
        a.flight.Advance({},100000000);check(pilot(p)==pilot(a.items->Player()),"repeated GameOver debit");
        check(NextLevel(10,27,MineExit::GameOver)==0,"GameOver route");
        std::cout<<"game over pickup "<<contact_tick<<" exit "<<a.flight.Ticks()<<" score "<<p.score<<" lives 0; no bonus\n";return;
    }
    // Pickup crossed 50k and added an extra ship, even with one initial life.
    check(contact_tick&&cues==1&&a.flight.Exit()==MineExit::Failed&&p.lives==lives&&p.score==50000&&!p.hostages_on_board&&
           !p.energy&&!p.shields&&a.items->Present(1),"failed-route debit");
    a.flight.Advance({},100000000);check(pilot(p)==pilot(a.items->Player()),"repeated failed debit");
    const auto regular=CalculateBonus(p,{10,27,2},a.items->EntryScore(),difficulty);
    const auto final=CalculateBonus(p,{27,27,2},a.items->EntryScore(),difficulty);
    check(regular.total==1500&&final.total==1500+int(lives)*10000&&final.hostages==0,"failed/last bonus");
    auto credited=p;credited.AddPoints(regular.total);
    const auto next=PlayerForNextLevel(credited,difficulty);
    check(next.energy==100*Q&&next.shields==100*Q&&next.inventory.secondary_ammo[0]==3&&next.score==51500&&next.lives==lives,"failed-next new ship");
    std::cout<<"failed initial lives "<<lives<<" pickup "<<contact_tick<<" exit "<<a.flight.Ticks()<<" lives "<<int(p.lives)
             <<" score "<<next.score<<" final bonus "<<final.total<<"\n";
}
}
int main(){
    try{bonus_matrix();routes();successful(false);successful(true);failed(1);failed(3);failed(1,48000);std::cout<<"LEVEL SETTLEMENT PASS\n";}
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
