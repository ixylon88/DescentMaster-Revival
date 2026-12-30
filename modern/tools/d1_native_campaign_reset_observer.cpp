// Data-free native owner witness: abort, fresh campaign and high-score settlement.
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
#include "scene/main_menu.h"
#include "scene/high_scores.h"
#include "collision_fixtures.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <tuple>

namespace {
using namespace descent;
using namespace descent::math;
using namespace descent::physics;
using namespace descent::gameplay;
using namespace descent::scene;
using namespace descent::formats;
namespace fs=std::filesystem;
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
    return std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{},
        std::vector<TriggerWall>{{4,4,1,-1,D1WallType::Door},{5,5,0,-1,D1WallType::Door}},w,std::vector<TriggerLink>{},2);
}
auto places(){
    return std::vector<PickupDefinition>{{{{0,0,5*Q},2*Q,0,true},0,1,PickupKind::Hostage},
      {{{0,0,9*Q},Q,0,true},4,1}, {{{15*Q,0,45*Q},2*Q,1,true},1,1,PickupKind::Hostage}};
}
PlayerResources new_pilot(){
    PlayerResources p;p.inventory=NewShipInventory(skill);return p;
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
    explicit Run(PlayerResources pilot):items(std::make_shared<D1Pickups>(places(),pilot,skill,types())),
        gun(make_gun(w,doors,items,false)),flight(start(),{3*Q,Q/64,6*Q,Q/4,0},w,Q,false,doors,nullptr,tr,nullptr,items,gun,death_effects()){}
    void tick(unsigned n,bool warm){
        if(warm&&n==1){check(doors->Trigger(4,4),"fixture door trigger");gun->TriggerMatcen(3);}
        FlightAxes a;
        if(warm){a.fire=n==2;}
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
D1Menu menu(){
    // Only synthetic indexed colors, glyphs and text; no game resources.
    D1Menu m;m.background.assign(320*200,0);
    for(unsigned i=0;i<256;++i){
        m.palette.colors[i]={std::uint8_t(i%64),std::uint8_t(i%64),std::uint8_t(i%64)};
        for(auto& row:m.palette.fade)row[i]=static_cast<std::uint8_t>(i);
    }
    m.normal.width=4;m.normal.height=5;m.normal.first=32;
    m.normal.glyphs.assign(103,MenuGlyph{4,Bytes(20,32),{}});
    m.text=m.normal;
    m.death=DeathDialog{m.background,m.background,m.normal,m.normal};
    m.scores.emplace();m.scores->small=m.normal;
    m.scores->difficulties={"0","1","2","3","4"};
    m.scores->places={"1","2","3","4","5","6","7","8","9","10"};
    m.scores->heading="Scores";m.scores->winner="First";m.scores->title="Score";
    m.scores->prompt="Message";m.scores->placed="Rank";m.scores->empty="Empty";
    m.labels.game_over="Game over";m.labels.died_in_mine="Lost";
    m.labels.ok="OK";m.labels.level="Level";m.labels.complete="Complete";
    m.abort=AbortLabels{"Abort?","Yes","No"};
    return m;
}
auto pilot_key(const PlayerResources& p){
    return std::tie(p.energy,p.shields,p.flags,p.lives,p.dead,p.ghost,p.endlevel,p.signature,p.total_kills,p.score,
                    p.hostages_on_board,p.cloak_time,p.invulnerable_time,p.inventory.primary_flags,p.inventory.secondary_flags,
                    p.inventory.laser_level,p.inventory.primary,p.inventory.secondary,p.inventory.primary_ammo,p.inventory.secondary_ammo);
}
auto motion_key(const FlightState& s){return std::tie(s.position,s.velocity,s.orientation,s.segment,s.rotational_velocity,s.turnroll);}
auto matcen_key(const Matcen& s){return std::tie(s.segment,s.types,s.enabled,s.forming,s.lives,s.capacity,s.remaining,s.timer);}
auto reactor_key(const ReactorTarget& r){return std::tie(r.shields,r.strength,r.body.active,r.fire.hit,r.fire.seen,r.fire.next,r.fire.random,r.random);}
auto door_key(const DoorStatus& d){return std::tie(d.phase,d.flags,d.time,d.hit_points,d.frame,d.front);}
void equal_reset(const Run& a,const Run& b){
    check(a.flight.Ticks()==b.flight.Ticks()&&motion_key(a.flight.State())==motion_key(b.flight.State())&&
          pilot_key(a.items->Player())==pilot_key(b.items->Player())&&a.flight.Exit()==b.flight.Exit()&&
          a.flight.Death().Stage()==b.flight.Death().Stage(),"pilot/flight reset");
    check(a.gun->RobotKills()==b.gun->RobotKills()&&a.gun->RobotSlots()==b.gun->RobotSlots()&&
          a.gun->Bolts().size()==b.gun->Bolts().size()&&a.gun->Impacts().size()==b.gun->Impacts().size()&&
          matcen_key(a.gun->Matcens().at(0))==matcen_key(b.gun->Matcens().at(0))&&
          reactor_key(*a.gun->Reactor())==reactor_key(*b.gun->Reactor())&&
          a.doors->ActiveCount()==b.doors->ActiveCount()&&door_key(a.doors->Status(0))==door_key(b.doors->Status(0))&&
          a.tr->Reactor().destroyed==b.tr->Reactor().destroyed,"world reset");
    for(unsigned i=0;i<places().size();++i)check(a.items->Present(i)==b.items->Present(i),"placement reset");
    check(a.items->LastRescueTime()==b.items->LastRescueTime()&&a.items->Messages().size()==b.items->Messages().size(),"feedback reset");
}
ResultLevel level(int number,unsigned robots,unsigned hostages,bool final=false){
    ResultLevel l;l.mine={number,27,hostages};l.robots=robots;l.title="Fixture";l.registered_campaign=true;l.registered_final=final;
    if(!final)l.normal="level11.rdl";
    return l;
}
struct Settlement{
    unsigned awards=0,ending=0;std::optional<LevelEntry> next;
};
Settlement settle(LevelResults& r,D1Pickups& items){
    Settlement result;
    for(unsigned i=1;i<=600;++i){
        if(r.Page()==ResultPage::Ending){r.FinishEnding();++result.ending;}
        const bool confirm=r.AcceptsEnter();
        if(r.Advance(ns(i)-ns(i-1),confirm,items.Player()))++result.awards;
        if(auto next=r.TakeNext(items)){result.next=std::move(next);break;}
        if(r.FinalScoreConfirmed()||r.GameOverConfirmed())break;
    }
    check(result.next||r.FinalScoreConfirmed()||r.GameOverConfirmed(),"result page did not settle");
    check(!r.TakeNext(items)&&!r.Advance(ns(1),true,items.Player()),"duplicate result award/handoff");
    return result;
}
void score_ready(HighScoreScreen& board){
    for(unsigned n=1;n<=32;++n)board.Advance(ns(n)-ns(n-1),{},true);
    check(board.Light()==32&&!board.TakeSave()&&!board.Done(),"fade consumed confirmation");
}
void score_leave(HighScoreScreen& board){
    board.Advance(0,{},true);
    for(unsigned n=1;n<=32;++n)board.Advance(ns(n)-ns(n-1),{},true);
    check(board.Done()&&!board.TakeSave(),"duplicate score save/leave");
}
Bytes file_bytes(const fs::path& path){
    std::ifstream in(path,std::ios::binary);
    check(bool(in),"read test file");
    return Bytes(std::istreambuf_iterator<char>(in),{});
}
void put(const fs::path& path,const Bytes& data){
    std::ofstream out(path,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char*>(data.data()),static_cast<std::streamsize>(data.size()));
    out.close();check(bool(out),"write test fixture");
}
template<class F> void refused(F f,const char* why){
    bool rejected=false;try{f();}catch(const FormatError&){rejected=true;}check(rejected,why);
}
struct Scratch{
    fs::path root=fs::temp_directory_path()/("d1-campaign-reset-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Scratch(){check(fs::create_directory(root),"private scratch directory");}
    ~Scratch(){std::error_code ec;fs::remove_all(root,ec);}
};
void run_campaign(const D1Menu& art,const fs::path& path){
    ScoreProgress progress;
    HighScoreFile file(path);
    auto initial=file.Load("Init");check(!fs::exists(path),"load creates score file");
    // Run 1: actual intermediate result, then a changed mine and voluntary abort.
    QuietMine first(new_pilot(),false);first.run();
    check(first.flight.Exit()==MineExit::Normal,"intermediate exit");
    const auto l=level(10,0,2);
    LevelResults result;result.Begin(first.flight.Exit(),l,*first.items,&art,false);
    const auto pre=first.items->Player().score;
    const auto bonus=result.Bonus().total;
    auto intermediate=settle(result,*first.items);
    check(intermediate.awards==1&&intermediate.next&&intermediate.ending==0&&
          first.items->Player().score==pre+bonus&&intermediate.next->pilot.score==pre+bonus,"intermediate bonus");
    progress.Finish(l,first.flight.Ticks(),first.items->Player().hostages_on_board);
    const auto carried=intermediate.next->pilot;
    Run active(carried);for(unsigned n=1;n<=90;++n)active.tick(n,true);
    const auto& p=active.items->Player();
    std::cout<<"changed: dead "<<p.dead<<" score "<<p.score<<" carry "<<carried.score<<" kills "<<p.total_kills
             <<" aboard "<<int(p.hostages_on_board)<<" present "<<active.items->Present(0)<<active.items->Present(1)
             <<" births "<<active.gun->ChildrenCreated()<<" slots "<<active.gun->RobotSlots()
             <<" door "<<int(active.doors->Status(0).phase[0])<<" bolts "<<active.gun->Bolts().size()<<"\n";
    check(!p.dead&&p.score>carried.score&&p.total_kills==1&&p.hostages_on_board==1&&
          !active.items->Present(0)&&!active.items->Present(1)&&active.gun->ChildrenCreated()&&
          active.gun->RobotSlots()>3&&active.doors->Status(0).phase[0]!=DoorPhase::Closed&&active.gun->Bolts().size(),"changed mine fixture");
    active.flight.Advance({},ns(1)/2);
    const auto before_dialog=active.flight.CaptureCheckpoint();
    check(before_dialog.remainder>0&&active.flight.Ticks()==90,"fractional tick fixture");
    const auto snapshot=active.flight.State();const auto live=p;const auto time=active.flight.Ticks();
    AbortDialog no(art);check(no.Yes()&&no.Input({MenuKey::Down})==FlightAnswer::Pending&&!no.Yes(),"No selection");
    check(no.Input({MenuKey::Enter})==FlightAnswer::Resume,"No must resume");
    AbortDialog escape(art);check(escape.Input({MenuKey::Escape})==FlightAnswer::Resume,"Escape must resume");
    check(time==active.flight.Ticks()&&pilot_key(live)==pilot_key(p)&&motion_key(snapshot)==motion_key(active.flight.State()),"dialog altered flight");
    check(active.flight.CaptureCheckpoint().remainder==before_dialog.remainder,"cancel lost fractional tick");
    active.flight.Advance({},ns(1)-ns(1)/2);
    check(active.flight.Ticks()==time+1,"not resumed");
    AbortDialog yes(art);check(yes.Input({MenuKey::Enter})==FlightAnswer::Leave,"Yes must leave");
    check(!fs::exists(path)&&progress.ticks==first.flight.Ticks()&&progress.last==10,"abort committed active mine/score");
    std::cout<<"abort: committed "<<progress.ticks<<" active "<<active.flight.Ticks()<<" prior score "<<p.score
             <<" kills "<<p.total_kills<<" lives "<<int(p.lives)<<" remainder "<<before_dialog.remainder<<" table absent\n";
    // Diagnostic mine reset restores *entry* pilot; not a new game or ledger reset.
    active.flight.Advance({},ns(1)/2);
    active.flight.Reset();Run entry_control(carried);
    equal_reset(active,entry_control);
    bool tick_zero_refused=false;
    try{(void)active.flight.CaptureCheckpoint();}catch(const std::invalid_argument&){tick_zero_refused=true;}
    check(tick_zero_refused,"tick-zero capture admitted");
    const auto x=active.gun->CaptureLauncher(),y=entry_control.gun->CaptureLauncher();
    const auto items=active.items->CaptureItems(*active.w),baseline=entry_control.items->CaptureItems(*entry_control.w);
    const auto trigger=active.tr->CaptureTriggers(0);
    const auto door=active.doors->CaptureDoors(&trigger);
    check(items.removed.empty()&&items.live.empty()&&items.equipment_random==baseline.equipment_random&&
          x.generated.empty()&&x.deaths.empty()&&x.bolts.empty()&&x.impacts.empty()&&x.free_slots==y.free_slots&&
          x.factories.random==y.factories.random&&x.weapon_random==y.weapon_random&&x.path_random==y.path_random&&
          x.item_random==y.item_random&&x.offspring_random==y.offspring_random&&x.robot_random==y.robot_random&&
          x.alert_random==y.alert_random&&x.claw_random==y.claw_random&&x.pursuit_random==y.pursuit_random&&
          x.next_flare==y.next_flare&&x.next_missile==y.next_missile&&x.side_port==y.side_port&&
          door.active.empty()&&door.changed.empty()&&trigger.cleared.empty(),"reset owner fields");
    active.flight.Advance({},9'000'000);
    check(!active.flight.Ticks(),"reset retained prior fractional tick");
    active.flight.Reset();
    check(pilot_key(active.items->Player())==pilot_key(carried)&&progress.ticks==first.flight.Ticks(),"mine reset erased campaign");
    for(unsigned n=1;n<=90;++n){active.tick(n,true);entry_control.tick(n,true);equal_reset(active,entry_control);}
    std::cout<<"mine reset: entry score "<<carried.score<<" replay ticks "<<active.flight.Ticks()<<" committed "<<progress.ticks<<"\n";
    // New game: new local owner, explicit aggregate reset, independent persistent table.
    progress={};Run fresh(new_pilot()),fresh_control(new_pilot());
    check(fresh.items->Player().score==0&&fresh.items->Player().total_kills==0&&fresh.items->Player().lives==3&&
          !progress.ticks&&!progress.first&&!progress.last&&!progress.robots&&!progress.hostages&&!progress.rescued,"new game ledger");
    equal_reset(fresh,fresh_control);
    for(unsigned n=1;n<=90;++n){fresh.tick(n,true);fresh_control.tick(n,true);equal_reset(fresh,fresh_control);}
    std::cout<<"new game: score 0 lives 3 kills 0 ledger zero; 90 paired ticks\n";
    // Final success: actual final LevelResults ending and once-only bonus.
    QuietMine final(new_pilot(),false);final.run();
    auto last=level(27,0,2,true);
    LevelResults finish;finish.Begin(final.flight.Exit(),last,*final.items,&art,false);
    auto settled=settle(finish,*final.items);
    check(settled.awards==1&&settled.ending==1&&!settled.next&&finish.FinalScoreConfirmed(),"final settlement");
    const auto score=final.items->Player().score;
    progress.Finish(last,final.flight.Ticks(),final.items->Player().hostages_on_board);
    const auto row=progress.Result(final.items->Player(),skill,"TEST");
    check(row.score==score&&row.first==27&&row.last==27&&row.rescues==50,"final score row");
    // Abandon an unconfirmed winner screen: no mutation of the loaded table.
    {HighScoreScreen abandoned(art,initial,row);score_ready(abandoned);abandoned.Advance(0,"Discard");
     check(abandoned.Prompt()&&!abandoned.TakeSave()&&WriteHighScores(abandoned.Table())==WriteHighScores(initial),"unconfirmed winner mutated table");}
    check(!fs::exists(path),"abandoned prompt wrote file");
    HighScoreScreen board(art,initial,row);
    score_ready(board);check(board.Prompt()&&board.Typing(),"winner prompt");
    board.Advance(0,"First X\b");board.Advance(0,"Run",true);
    check(board.TakeSave()&&!board.TakeSave()&&!board.Prompt(),"single score save edge");
    file.Save(board.Table());
    const auto bytes=file_bytes(path);check(bytes.size()==294&&ReadHighScores(bytes).saying=="First Run","persist winner");
    refused([&]{file.Save(board.Table());},"second Save without reload");score_leave(board);
    std::cout<<"final: one bonus "<<score<<" exactly one save "<<bytes.size()<<" bytes\n";
    // New game after successful score: persisted table survives, no live ledger.
    progress={};auto preserved=file.Load("Ignore");check(WriteHighScores(preserved)==bytes,"new game removed persistent scores");
    auto overpilot=new_pilot();overpilot.lives=1;
    QuietMine over(overpilot,true);over.run();check(over.flight.Exit()==MineExit::GameOver,"actual last life");
    LevelResults gameover;auto overlevel=level(11,0,2);gameover.Begin(over.flight.Exit(),overlevel,*over.items,&art,false);
    auto end=settle(gameover,*over.items);
    check(!end.awards&&!end.next&&!end.ending&&gameover.GameOverConfirmed(),"GameOver bonus");
    progress.Finish(overlevel,over.flight.Ticks(),0);
    const auto lastrow=progress.Result(over.items->Player(),skill,"LAST");
    check(lastrow.score==1000&&!over.items->Player().lives&&lastrow.first==11&&lastrow.last==11&&lastrow.rescues==0,"gameover row");
    HighScoreScreen last_game(art,preserved,lastrow);score_ready(last_game);
    check(last_game.Place()==HighScores::count&&!last_game.Prompt()&&preserved.Place(preserved.rows.back().score)==HighScores::count,"non-placing row and strict bottom tie");
    score_leave(last_game);check(file_bytes(path)==bytes,"non-placing score changed file");
    HighScoreScreen view(art,preserved,{},true);score_ready(view);score_leave(view);
    check(file_bytes(path)==bytes,"view-only write");
    std::cout<<"gameover: "<<lastrow.score<<" score no bonus, last game only; bottom tie rejected, table unchanged\n";
}
void cooldown(){
    auto w=collision_fixture::Corridor(3).Build();
    auto items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},new_pilot(),skill,types());
    auto d=weapon();auto missile=d;missile.energy=0;missile.ammo_usage=1;missile.wait=Q/2;missile.damage_radius=Q;
    auto flare=d;flare.light=Q;flare.lifetime=5*Q;
    auto gun=std::make_shared<D1Laser>(std::array<LaserDefinition,4>{d,d,d,d},
        std::array<FixedVector,8>{},w,items,nullptr,skill,nullptr,std::nullopt,std::nullopt,std::nullopt,
        std::nullopt,missile,std::nullopt,std::nullopt,std::nullopt,std::nullopt,flare);
    FlightSimulation flight(start(),{3*Q,Q/64,6*Q,Q/4,0},w,Q,false,nullptr,nullptr,nullptr,nullptr,items,gun);
    FlightAxes a;a.fire_secondary=true;a.fire_flare=true;
    flight.Advance(a,ns(1));
    const auto fired=gun->CaptureLauncher();
    check(fired.next_flare>flight.GameTime()&&fired.next_missile>flight.GameTime()&&fired.side_port==1&&
          fired.bolts.size()==2&&items->Player().inventory.secondary_ammo[0]==2,"first missile/flare");
    flight.Advance(a,ns(2)-ns(1));
    check(gun->CaptureLauncher().side_port==1&&items->Player().inventory.secondary_ammo[0]==2,"cooldown failed");
    flight.Reset();const auto reset=gun->CaptureLauncher();
    check(!reset.next_flare&&!reset.next_missile&&!reset.side_port&&reset.bolts.empty()&&
          items->Player().inventory.secondary_ammo[0]==3,"old missile/flare deadline on reset");
    flight.Advance(a,ns(1));
    const auto repeat=gun->CaptureLauncher();
    check(repeat.next_flare==fired.next_flare&&repeat.next_missile==fired.next_missile&&
          repeat.side_port==1&&repeat.bolts.size()==2,"first shot after reset");
    std::cout<<"cooldown: flare "<<fired.next_flare<<" missile "<<fired.next_missile<<" side "<<fired.side_port
             <<" -> 0/0/0 -> same first shots\n";
}
void storage(const fs::path& root){
    const auto path=root/"valid.hi";HighScoreFile first(path),stale(path),other(root/"diagnostic"/"valid.hi");
    auto a=first.Load("Init"),b=stale.Load("Init");
    check(a.Insert({"A",20000,1,27,0},"Winner"),"insert valid");
    first.Save(a);const auto valid=file_bytes(path);
    check(b.Insert({"B",30000,1,27,0},"Stale"),"stale fixture");
    refused([&]{stale.Save(b);},"stale save");check(file_bytes(path)==valid,"stale replaced table");
    auto c=other.Load("Diagnostic");c.Insert({"D",40000,1,1,4},"Separate");other.Save(c);
    check(file_bytes(path)==valid,"diagnostic file changed campaign");
    const auto busy=fs::path(path.string()+".writing");check(fs::create_directory(busy),"staging conflict fixture");
    first.Load("Init");refused([&]{first.Save(a);},"staging conflict");check(file_bytes(path)==valid&&fs::is_directory(busy),"conflict touched data");
    fs::remove(busy);first.Save(a);check(file_bytes(path)==valid&&!fs::exists(busy),"retry or staging cleanup");
    unsigned rejected=0;
    for(unsigned damage=0;damage<9;++damage){
        auto bad=valid;
        switch(damage){
            case 0:bad.clear();break;
            case 1:bad.pop_back();break;
            case 2:bad.push_back(0);break;
            case 3:bad[0]=0;break;
            case 4:bad[3]=2;break;
            case 5:std::fill_n(bad.begin()+54,9,std::uint8_t{65});break;
            case 6:bad[54+15]=5;break;
            case 7:bad[54+13]=128;break;
            case 8:std::fill_n(bad.begin()+4,50,std::uint8_t{65});break;
        }
        put(path,bad);refused([&]{first.Load("");},"malformed file accepted");
        refused([&]{first.Save(a);},"malformed table overwritten");
        check(file_bytes(path)==bad,"malformed file not preserved");
        ++rejected;
    }
    put(path,valid);
    auto invalid=first.Load("");invalid.rows[0].seconds=-1;
    refused([&]{first.Save(invalid);},"invalid proposed row");
    check(file_bytes(path)==valid,"invalid proposal changed baseline");
    first.Save(a);check(file_bytes(path)==valid,"valid retry");
    std::cout<<"storage: "<<rejected<<" malformed originals preserved, stale/busy/invalid blocked, valid retry and diagnostic isolation\n";
}
}
int main(){
    try{Scratch scratch;const auto art=menu();run_campaign(art,scratch.root/"campaign.hi");cooldown();storage(scratch.root);std::cout<<"CAMPAIGN RESET PASS\n";}
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
