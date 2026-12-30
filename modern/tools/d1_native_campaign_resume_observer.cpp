// Data-free native owner witness: later-mine checkpoint and campaign settlement.
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
#include "core/d1_endlevel.h"
#include "scene/main_menu.h"
#include "scene/high_scores.h"
#include "collision_fixtures.h"
#include <algorithm>
#include <array>
#include <chrono>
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
constexpr int Q=one;
constexpr unsigned skill=4;
void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
constexpr std::uint64_t ns(unsigned n){return (std::uint64_t(n)*1000000000+59)/60;}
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
FlightState start(){FlightState s;s.velocity={0,0,20*Q};return s;}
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

struct Mine {
    std::shared_ptr<D1Collision> world=[] {
        collision_fixture::Corridor c(12); c.segments.back().children[4]=-2; return c.Build();
    }();
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    Mine(PlayerResources p,bool secret):
        items(std::make_shared<D1Pickups>(places(),p,skill,types())),
        triggers(std::make_shared<D1Triggers>(
            std::vector<TriggerDefinition>{{static_cast<std::uint16_t>(secret?D1TriggerFlag::SecretExit:D1TriggerFlag::Exit),-1,{}}},
            std::vector<TriggerWall>{{0,4,-1,0,D1WallType::Open,0}},*world,
            std::vector<TriggerLink>{},-1)),
        gun(std::make_shared<D1Laser>(std::array<LaserDefinition,4>{weapon(),weapon(),weapon(),weapon()},
            std::array<FixedVector,8>{},world,items,nullptr,skill)),
        flight(start(),{3*Q,1,6*Q,Q/4,0},world,Q,false,nullptr,nullptr,triggers,nullptr,items,gun) {
        HomingRobot r;r.segment=0;r.position={0,0,15*Q};r.radius=Q/2;r.strength=Q;
        r.mass=4096*Q;r.death_time=Q/2;r.death_clip=3;r.hit_clip=1;r.movable=false;
        r.score_value=123;r.type_id=0;
        HomingTargets targets(2);targets[1]=r;
        gun->BindRobots(std::move(targets),{}, {});
    }
    void tick(unsigned n){
        FlightAxes a;a.fire=n==2;
        flight.Advance(a,ns(n)-ns(n-1));
        check(flight.Ticks()==n,"flight tick");
    }
    void run(){
        for(unsigned n=1;n<2500&&!flight.Finished();++n)tick(n);
        check(flight.Finished(),"mine did not exit");
    }
};
auto ledger_key(const ScoreProgress& s){return std::tie(s.first,s.last,s.robots,s.hostages,s.rescued,s.ticks);}
auto row_key(const HighScore& s){return std::tie(s.name,s.score,s.first,s.last,s.difficulty,s.kills,s.rescues,s.seconds);}
auto bonus_key(const LevelBonus& b){return std::tie(b.shields,b.energy,b.hostages,b.skill,b.full_rescue,b.ships,b.total,b.score,b.rescue_line,b.ship_row,b.ship_line);}
void same(const Mine& a,const Mine& b){
    check(a.flight.Ticks()==b.flight.Ticks()&&motion_key(a.flight.State())==motion_key(b.flight.State())&&
        pilot_key(a.items->Player())==pilot_key(b.items->Player())&&a.flight.Exit()==b.flight.Exit()&&
        a.gun->RobotKills()==b.gun->RobotKills()&&a.gun->RobotSlots()==b.gun->RobotSlots()&&
        a.gun->Bolts().size()==b.gun->Bolts().size()&&a.gun->Impacts().size()==b.gun->Impacts().size(),
        "flight projection differs");
    for(unsigned i=0;i<places().size();++i)check(a.items->Present(i)==b.items->Present(i),"pickup differs");
    check(a.items->LastRescueTime()==b.items->LastRescueTime()&&a.items->Messages().size()==b.items->Messages().size(),"feedback differs");
}
template<class F> void reject(F f,const char* why){
    bool refused=false;try{f();}catch(const std::invalid_argument&){refused=true;}check(refused,why);
}
struct Result {
    LevelBonus bonus;HighScore row;ScoreProgress progress;PlayerResources pilot;
    std::optional<LevelEntry> next;std::uint64_t escape_ticks;unsigned awards,ending;
};
Result finish(Mine& mine,const ResultLevel& l,ScoreProgress progress,const D1Menu& art){
    check(mine.flight.Finished(),"settlement before exit");
    const auto frozen=mine.flight.Ticks();const auto on_board=mine.items->Player().hostages_on_board;
    D1Endlevel escape;
    if(mine.flight.Exit()==MineExit::Normal){
        EndlevelSite site;site.room=11;site.side=4;site.center=mine.world->Center(11);
        site.mouth=mine.world->SideCenter(11,4);site.station=Add(site.mouth,{0,0,200*Q});
        const auto& s=mine.flight.State();
        check(escape.Start(*mine.world,site,{s.position,s.orientation,s.segment},mine.flight.ExitMotion(),Q,Q,Q/4),"escape start");
        for(unsigned n=1;n<=3600&&escape.Phase()!=EndlevelPhase::Finished;++n){
            escape.Advance(*mine.world,ns(n)-ns(n-1));
            mine.flight.Advance({},ns(n)-ns(n-1));
            check(mine.flight.Ticks()==frozen,"escape advanced frozen flight");
        }
        check(escape.Phase()==EndlevelPhase::Finished&&escape.Ticks()>60,"escape coverage");
    }
    LevelResults result;result.Begin(mine.flight.Exit(),l,*mine.items,&art,false);
    const auto previous=progress;
#ifdef PROBE_COMMIT_SCORE
    check(!result.CommitScore(progress,l,frozen,on_board,&escape)&&ledger_key(previous)==ledger_key(progress),"premature ledger");
#endif
    const auto bonus=result.Bonus();
    const auto settled=settle(result,*mine.items);
    check(settled.awards==1&&mine.items->Player().score==bonus.score,"bonus commit");
#ifdef PROBE_COMMIT_SCORE
    check(result.CommitScore(progress,l,frozen,on_board,&escape),"missing ledger");
    const auto committed=progress;
    check(!result.CommitScore(progress,l,frozen,on_board,&escape)&&ledger_key(committed)==ledger_key(progress),"duplicate ledger");
    check(progress.ticks==previous.ticks+frozen+escape.Ticks(),"escape-inclusive ledger");
#else
    progress.Finish(l,frozen,on_board);
    check(progress.ticks==previous.ticks+frozen,"flight-only ledger");
#endif
    check(progress.robots==previous.robots+l.robots&&progress.rescued==previous.rescued+on_board&&
        progress.hostages==previous.hostages+l.mine.hostages,"ledger totals");
    reject([&]{(void)mine.flight.CaptureCheckpoint();},"terminal flight checkpoint accepted");
    return {bonus,progress.Result(mine.items->Player(),skill,"TEST"),progress,
        mine.items->Player(),settled.next,escape.Ticks(),settled.awards,settled.ending};
}
void print(const char* label,const Result& r){
    std::cout<<label<<" score "<<r.row.score<<" skill "<<r.bonus.skill<<" bonus "<<r.bonus.total
        <<" ships "<<r.bonus.ships<<" kills "<<r.pilot.total_kills<<"/"<<r.progress.robots
        <<" rescued "<<r.progress.rescued<<"/"<<r.progress.hostages
        <<" campaign_ticks "<<r.progress.ticks<<" escape "<<r.escape_ticks
        <<" seconds "<<r.row.seconds<<" route "<<r.row.first<<":"<<r.row.last
        <<" ratios "<<r.row.kills<<","<<r.row.rescues
        <<" next "<<(r.next?r.next->name:"-")<<" awards "<<r.awards<<" ending "<<r.ending<<"\n";
}
void test(){
    const auto art=menu();
    Mine first(new_pilot(),true);first.run();check(first.flight.Exit()==MineExit::Secret,"first exit");
    auto first_level=level(10,1,2);first_level.secret="levels1.rdl";
    const auto prefix=finish(first,first_level,{},art);
    check(prefix.next&&prefix.next->name==first_level.secret&&prefix.pilot.total_kills==1&&prefix.progress.rescued==1,"first mine ledger");
    print("first",prefix);
    const auto carry=prefix.next->pilot;
    Mine uninterrupted(carry,false);
    constexpr unsigned cut=25;
    for(unsigned n=1;n<=cut;++n)uninterrupted.tick(n);
    const auto checkpoint=uninterrupted.flight.CaptureCheckpoint();
    check(checkpoint.ticks==cut&&checkpoint.pilot.score>carry.score&&checkpoint.pilot.total_kills==carry.total_kills+1&&
        checkpoint.pilot.hostages_on_board==1&&!uninterrupted.items->Present(0),"nontrivial checkpoint");
    Mine restored(carry,false),retry(carry,false);
    auto wrong_kills=carry;++wrong_kills.total_kills;Mine invalid(wrong_kills,false);
    reject([&]{invalid.flight.RestoreCheckpoint(checkpoint);},"incorrect entry kills accepted");
    check(!invalid.flight.Ticks(),"wrong kills changed receiver");
    auto bad=checkpoint;++bad.pilot.total_kills;
    reject([&]{retry.flight.RestoreCheckpoint(bad);},"incorrect checkpoint kills accepted");
    check(!retry.flight.Ticks()&&retry.items->Present(0),"rejected restore mutated receiver");
    retry.flight.RestoreCheckpoint(checkpoint);
    restored.flight.RestoreCheckpoint(checkpoint);
    auto wrong_score=carry;wrong_score.score=0;Mine mismatched(wrong_score,false);
    mismatched.flight.RestoreCheckpoint(checkpoint);
    check(restored.items->EntryScore()==carry.score&&mismatched.items->EntryScore()==0,"entry score baseline");
    same(uninterrupted,restored);same(uninterrupted,retry);same(uninterrupted,mismatched);
    std::cout<<"cut "<<cut<<" entry "<<carry.score<<" live "<<checkpoint.pilot.score
        <<" kills "<<checkpoint.pilot.total_kills<<" wrong-entry-kills rejected; wrong-entry-score accepted\n";
    for(unsigned n=cut+1;!uninterrupted.flight.Finished()&&n<=2500;++n){
        uninterrupted.tick(n);restored.tick(n);retry.tick(n);mismatched.tick(n);
        same(uninterrupted,restored);same(uninterrupted,retry);same(uninterrupted,mismatched);
    }
    check(uninterrupted.flight.Exit()==MineExit::Normal,"later exit");
    auto later=level(-1,1,2);
    const auto a=finish(uninterrupted,later,prefix.progress,art);
    const auto b=finish(restored,later,prefix.progress,art);
    const auto c=finish(retry,later,{},art); // deliberately omit prior-mine ledger
    const auto d=finish(mismatched,later,prefix.progress,art);
    check(bonus_key(a.bonus)==bonus_key(b.bonus)&&row_key(a.row)==row_key(b.row)&&ledger_key(a.progress)==ledger_key(b.progress)&&
        a.next&&b.next&&a.next->name=="level11.rdl"&&a.next->name==b.next->name&&pilot_key(a.next->pilot)==pilot_key(b.next->pilot),
        "correct continuation differs");
    check(bonus_key(a.bonus)==bonus_key(c.bonus)&&a.row.score==c.row.score&&a.row.first!=c.row.first&&a.row.seconds>=c.row.seconds&&
        a.progress.robots!=c.progress.robots,"missing campaign ledger not observed");
    check(a.bonus.skill!=d.bonus.skill&&a.row.score!=d.row.score&&a.bonus.shields==d.bonus.shields&&a.bonus.energy==d.bonus.energy&&
        ledger_key(a.progress)==ledger_key(d.progress),"entry score not reflected in bonus");
    print("later uninterrupted",a);print("later restored",b);print("later missing ledger",c);print("later wrong entry score",d);
    // Standalone final-mine fixture from the same carried state (not a claim
    // that the preceding route skips mines 11-26).
    Mine final_a(a.next->pilot,false),final_b(a.next->pilot,false);
    for(unsigned n=1;n<=cut;++n)final_a.tick(n);
    final_b.flight.RestoreCheckpoint(final_a.flight.CaptureCheckpoint());
    for(unsigned n=cut+1;!final_a.flight.Finished()&&n<=2500;++n){
        final_a.tick(n);final_b.tick(n);same(final_a,final_b);
    }
    auto last=level(27,1,2,true);
    const auto ea=finish(final_a,last,a.progress,art),eb=finish(final_b,last,a.progress,art);
    check(ea.ending==1&&eb.ending==1&&!ea.next&&!eb.next&&ea.bonus.ships>0&&
        bonus_key(ea.bonus)==bonus_key(eb.bonus)&&row_key(ea.row)==row_key(eb.row),"final settlement");
    print("final control",ea);print("final restored",eb);
}
} // namespace
int main(){try{test();std::cout<<"PASS later-mine campaign continuation\n";}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
