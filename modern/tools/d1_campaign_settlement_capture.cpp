// Synthetic, source-pinned campaign continuation/settlement observer.
// Positions for terminal crossing and lethal damage are controlled inputs.
#include "collision_fixtures.h"
#include "continuation_fixture.h"
#include "core/d1_endlevel.h"
#include "core/flight_simulation.h"
#include "laser_fixtures.h"
#include "scene/campaign_checkpoint.h"
#include "scene/level_results.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <optional>
#include <utility>

namespace {
using namespace descent;
using namespace gameplay;
using namespace physics;
using namespace scene;
using namespace math;
struct Lane { const char* name; int level; bool secret,full; unsigned lives; unsigned lethal; bool exit; };
constexpr Lane lanes[]={{"normal",10,false,true,3,0,true},{"secret",10,true,false,3,0,true},
    {"failed",10,false,false,3,100,false},{"whiteout_death",10,false,true,3,2080,false},
    {"gameover",10,false,false,1,100,false},{"final",27,false,true,3,0,true}};
constexpr Lane dead_normal{"dead_normal",10,false,false,3,0,true};
constexpr Lane dead_secret{"dead_secret",10,true,false,3,0,true};
void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
void Vec(std::ostream& s,const FixedVector& v) { s<<'['<<v[0]<<','<<v[1]<<','<<v[2]<<']'; }
std::string Name(int n) { return formats::StockLevelName(n,formats::D1MineFormat::RegisteredRdl); }
PlayerResources Pilot(Lane l) {
    PlayerResources p; p.score=12500; p.total_kills=5; p.lives=static_cast<std::uint8_t>(l.lives);
    p.flags=6; p.energy=130*one; p.shields=115*one; p.inventory.secondary_ammo[0]=4; return p;
}
ScoreProgress Prior(Lane l) { return {l.level-3,l.level-1,10,5,3,179}; }
LevelEntry Entry(Lane l) { return {Name(l.level),Pilot(l),4}; }
ResultLevel Level(Lane l) {
    ResultLevel r; r.mine={l.level,27,2}; r.title="Fixture"; r.registered_campaign=true;
    r.registered_final=l.level==27; r.robots=0;
    const auto normal=NextLevel(l.level,27,MineExit::Normal);
    const auto secret=NextLevel(l.level,27,MineExit::Secret);
    if(normal) r.normal=Name(normal);
    if(secret) r.secret=Name(secret);
    return r;
}
std::string Progress(const ScoreProgress& p) {
    std::ostringstream s; s<<'['<<p.first<<','<<p.last<<','<<p.robots<<','<<p.hostages<<','<<p.rescued<<','<<p.ticks<<']'; return s.str();
}
std::string Player(const PlayerResources& p) {
    std::ostringstream s;
    s<<'['<<p.score<<','<<static_cast<unsigned>(p.lives)<<','<<p.energy<<','<<p.shields<<','<<p.flags
     <<','<<static_cast<unsigned>(p.hostages_on_board)<<','<<p.total_kills<<','<<(p.dead?"true":"false")
     <<','<<(p.ghost?"true":"false")<<','<<(p.endlevel?"true":"false")<<','<<static_cast<unsigned>(p.inventory.primary_flags)
     <<','<<static_cast<unsigned>(p.inventory.secondary_flags)<<','<<p.inventory.secondary_ammo[0]<<','<<p.signature<<']';
    return s.str();
}
std::string Bonus(const LevelBonus& b) {
    std::ostringstream s; s<<'['<<b.shields<<','<<b.energy<<','<<b.hostages<<','<<b.skill<<','<<b.full_rescue<<','<<b.ships
     <<','<<b.total<<','<<b.score<<','<<(b.rescue_line?"true":"false")<<','<<(b.ship_row?"true":"false")<<','<<(b.ship_line?"true":"false")<<']'; return s.str();
}
std::string High(const formats::HighScore& h) {
    std::ostringstream s; s<<'['<<h.score<<','<<h.first<<','<<h.last<<','<<h.difficulty<<','<<h.kills<<','<<h.rescues<<','<<h.seconds<<']';return s.str();
}
std::shared_ptr<D1Collision> Mine() {
    collision_fixture::Corridor c(5);
    for(unsigned i=0;i<2;++i) c.segments[i].walls[4]=c.segments[i+1].walls[5]=true;
    return c.Build();
}
std::shared_ptr<D1Doors> Doors(const D1Collision& m) {
    DoorDefinition front{{{{0,4,8,1},{1,5,8,1}}},one,6};
    DoorDefinition back{{{{1,4,8,1},{2,5,8,1}}},2*one,8};
    front.open_sound=15; back.open_sound=16;
    return std::make_shared<D1Doors>(std::vector<DoorDefinition>{front,back},m);
}
std::shared_ptr<D1Triggers> Triggers(Lane l,const D1Collision& m) {
    const auto flag=l.secret?D1TriggerFlag::SecretExit:D1TriggerFlag::Exit;
    return std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{{static_cast<std::uint16_t>(static_cast<unsigned>(flag)|16),one,{}}},
        std::vector<TriggerWall>{{0,4,1,0,D1WallType::Door},{1,5,0,-1,D1WallType::Door},
                                 {1,4,3,-1,D1WallType::Door},{2,5,2,-1,D1WallType::Door}},
        m,std::vector<TriggerLink>{{2,5},{0,4}},0);
}
std::vector<PickupDefinition> Hostages(Lane l) {
    return {{{{0,0,one/2},one,0,true},0,1,PickupKind::Hostage},
            {{l.full?FixedVector{one/2,0,one/2}:FixedVector{0,0,120*one},one,l.full?0:3,true},1,1,PickupKind::Hostage}};
}
DropTypes Drops() { DropTypes d{}; d[10]=d[11]={one/2,one/4,2,-1}; return d; }
auto Lasers() { auto d=laser_fixture::Definitions(); d[0].strength.fill(125*one); return d; }
FlightState Spawn() { FlightState s; s.velocity={0,0,one}; return s; }
DeathEffectParameters Effects() { DeathEffectParameters e; e.flash_time=one/4; e.radii[0]=one/2; e.radii[1]=one/3; return e; }
struct Run {
    Lane lane; LevelEntry entry; ResultLevel level; ScoreProgress prior;
    std::shared_ptr<D1Collision> mine=Mine();
    std::shared_ptr<D1Doors> doors=Doors(*mine);
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<D1Pickups> pilot;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    Run(Lane l,LevelEntry e,ScoreProgress p):lane(l),entry(std::move(e)),level(Level(l)),prior(p),
        triggers(Triggers(l,*mine)),
        pilot(std::make_shared<D1Pickups>(Hostages(l),entry.pilot,entry.difficulty,Drops())),
        gun(std::make_shared<D1Laser>(Lasers(),laser_fixture::Guns(),mine,pilot,doors,entry.difficulty)),
        flight(Spawn(),{4*one,one/16,12*one,one/4,0},mine,one,false,doors,{},triggers,{},pilot,gun,Effects()) {
        gun->BindReactor({{0,0,14*one},3*one,0,true},1,false);
    }
    explicit Run(Lane l):Run(l,Entry(l),Prior(l)){}
    void Tick(unsigned t,bool fire=true) {
        FlightAxes axes; axes.fire=fire && (t==1 || t==31);
        flight.Advance(axes,16'666'667);
        Check(flight.Ticks()==t,"lost tick");
    }
    void Kill() { auto& p=pilot->Player(); Check(p.ApplyDamage(p.shields+1) && p.dead,"lethal input"); }
    CampaignCheckpoint Save() const { return CampaignCheckpoint::Capture(entry.name,level,prior,flight); }
    std::string State(bool capture=false) const {
        const auto& c=triggers->Reactor(); const auto& d=flight.Death(); const auto& m=flight.State(); const auto& p=pilot->Player();
        std::ostringstream s;
        s<<"{\"tick\":"<<flight.Ticks()<<",\"time\":"<<flight.GameTime()<<",\"entry\":"<<Player(pilot->EntryPilot())
         <<",\"player\":"<<Player(p)<<",\"prior\":"<<Progress(prior)<<",\"exit\":"<<static_cast<int>(flight.Exit())
         <<",\"clock\":["<<(c.destroyed?"true":"false")<<','<<c.timer<<','<<c.seconds<<','<<c.white<<','<<c.random
         <<"],\"death\":["<<static_cast<int>(d.Stage())<<','<<d.Elapsed()<<','<<d.ExplosionAge()<<','<<d.Effects().Debris().size()
         <<','<<d.Effects().Flashes().size()<<"],\"ship\":["<<m.segment<<','; Vec(s,m.position);s<<',';Vec(s,m.velocity);
        s<<',';Vec(s,m.rotational_velocity);s<<",[";for(unsigned i=0;i<3;++i){if(i)s<<',';Vec(s,m.orientation[i]);}
        s<<"],"<<m.turnroll<<"],\"reactor\":"<<gun->Reactor()->shields<<",\"items\":["
         <<(pilot->Present(0)?"true":"false")<<','<<(pilot->Present(1)?"true":"false")<<',';
        if(auto r=pilot->LastRescueTime())s<<*r;else s<<"null";
        s<<','<<pilot->Objects().size()<<"],\"drops\":[";
        for(std::size_t i=pilot->FirstDrop();i<pilot->Objects().size();++i) {
            if(i!=pilot->FirstDrop())s<<',';
            const auto& drop=pilot->Drop(i); const auto& body=pilot->Objects()[i];
            s<<'['<<i<<','<<drop.id<<','<<drop.count<<','<<drop.lifetime<<','<<(pilot->Present(i)?"true":"false")<<','<<body.segment<<',';Vec(s,body.position);s<<']';
        }
        s<<"],\"feedback\":[";
        const auto f=pilot->CaptureFeedback(); s<<f.added<<','<<f.score_time<<','<<f.message_time<<",[";
        for(unsigned i=0;i<f.messages.size();++i){if(i)s<<',';const auto& q=f.messages[i];s<<'['<<static_cast<int>(q.kind)<<','<<q.id<<','<<(q.used?"true":"false")<<','<<q.value<<']';}
        s<<"],[";for(unsigned i=0;i<f.sounds.size();++i){if(i)s<<',';s<<f.sounds[i];}s<<"]]";
        if(capture) {
            const auto saved=Save();const auto& a=saved.flight.triggers->countdown->delivered;
            s<<",\"remainder\":"<<saved.flight.remainder<<",\"delivered\":["<<a.voice<<','<<a.sirens<<','<<(a.detonated?"true":"false")<<']';
        }
        s<<'}';return s.str();
    }
    void Drain() {
        pilot->ClearSounds(); pilot->ClearSelectionSounds();
        gun->PlayReactorSounds([](int,Fixed,Fixed){});
        triggers->PlayCountdown([](int,Fixed){},[](int,Fixed){});
        doors->ClearSounds();
    }
};
void Equal(const Run& a,const Run& b,bool capture=false) {
    if(a.State(capture)!=b.State(capture))
        throw std::runtime_error(std::string(a.lane.name)+" state mismatch "+std::to_string(a.flight.Ticks()));
    continuation_fixture::CompareProjectiles(*a.gun,*b.gun,Check);
}
std::unique_ptr<Run> Restore(Run& a,const CampaignCheckpoint& f) {
    auto b=std::make_unique<Run>(a.lane,f.Entry(),ScoreProgress{1,1,1,1,1,1});
    f.Restore(b->entry.name,b->level,b->flight,b->prior);
    return b;
}
std::unique_ptr<Run> Cut(Run& a) {
    const auto saved=a.Save();
    auto b=Restore(a,saved); Equal(a,*b,true);
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"cut\":"<<a.State(true)<<"}\n";
    return b;
}
void Refuse(Run& a,const char* phase) {
    bool rejected=false;try{(void)a.Save();}catch(const std::invalid_argument&){rejected=true;}
    Check(rejected,"non-live captured");
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"refused\":\""<<phase<<"\",\"tick\":"<<a.flight.Ticks()<<"}\n";
}
void Reject(Run& a) {
    const auto good=a.Save();
    const auto test=[&](const char* label,auto change){
        auto bad=good;change(bad);
        const ScoreProgress sentinel{1,1,1,1,1,1};Run b(a.lane,good.Entry(),sentinel);
        bool refused=false;try{bad.Restore(b.entry.name,b.level,b.flight,b.prior);}catch(const std::invalid_argument&){refused=true;}
        Check(refused && b.flight.Ticks()==0 && Progress(b.prior)==Progress(sentinel) &&
              b.pilot->Player().score==a.entry.pilot.score,"partially published campaign");
        good.Restore(b.entry.name,b.level,b.flight,b.prior);Equal(a,b,true);
        std::cout<<"{\"reject\":\""<<label<<"\"}\n";
    };
    test("wrong_route",[](auto& f){f.completed.last=1;});
    test("prior_rescues",[](auto& f){f.completed.rescued=6;});
    test("lost_entry_score",[](auto& f){f.flight.entry.score=0;});
    test("phantom_hostage",[](auto& f){f.flight.pilot.hostages_on_board=3;});
    test("rescue_after_tick",[](auto& f){f.flight.items.last_rescue=FlightSimulation::TimeAt(f.flight.ticks+1);});
    test("missing_prior",[](auto& f){f.completed={};});
}
CampaignCheckpoint Boundary(Run& a) {
    auto f=a.Save();
    auto& p=f.flight.ship; p.position={0,0,20*one-one/64};p.velocity={0,0,24*one};
    p.orientation=identity;p.rotational_velocity={};p.turnroll=0;
    return f;
}
formats::D1Menu Menu() {
    formats::D1Menu m; m.background.resize(64000,0);
    // Invented plain pixel glyphs, only to drive real fade/confirmation logic.
    formats::MenuFont font; font.width=1;font.height=1;font.first=32;
    font.glyphs.resize(95);for(auto& glyph:font.glyphs){glyph.width=1;glyph.pixels={0};}
    m.normal=m.text=font;
    m.labels={"Mine","Secret","complete","done","Secret","Shields","Energy","Hostages","Skill","Rescue","Ships","Total","Score","OK","Game Over","Failed"};
    return m;
}
unsigned Escape(Run& a,Run& b,D1Endlevel& x,D1Endlevel& y) {
    if(a.flight.Exit()!=MineExit::Normal) return 0;
    const auto site=EndlevelSite{4,4,a.mine->Center(4),a.mine->SideCenter(4,4),{0,0,250*one},identity};
    const auto start=[](Run& r){const auto& s=r.flight.State();return EscapePose{s.position,s.orientation,s.segment};};
    Check(x.Start(*a.mine,site,start(a),a.flight.ExitMotion(),one,one,one) &&
          y.Start(*b.mine,site,start(b),b.flight.ExitMotion(),one,one,one),"escape path");
    const auto frozen=a.State();
    unsigned frames=0;while(x.Phase()!=EndlevelPhase::Finished && frames<4000) {
        const auto cue=x.Advance(*a.mine,16'666'667);const auto other=y.Advance(*b.mine,16'666'667);
        Check(cue==other && x.Phase()==y.Phase() && x.Ticks()==y.Ticks() &&
              x.Ship().position==y.Ship().position && x.Camera().position==y.Camera().position,"escape continuation");
        ++frames;
    }
    Check(x.Phase()==EndlevelPhase::Finished && x.Ticks()>0 && x.Ticks()<3600 && x.Outside() && a.State()==frozen,"escape clock");
    const auto ticks=x.Ticks();
    x.Advance(*a.mine,100'000'000); y.Advance(*b.mine,100'000'000); Check(x.Ticks()==ticks && y.Ticks()==ticks,"terminal escape repeated");
    return ticks;
}
std::pair<std::optional<LevelEntry>,std::optional<LevelEntry>> Results(Run& a,Run& b,bool preview=true) {
    Equal(a,b);
    D1Endlevel x,y;const auto elapsed=Escape(a,b,x,y);
    const auto before=a.State();
    auto menu=Menu();LevelResults aa,bb;
    aa.Begin(a.flight.Exit(),a.level,*a.pilot,&menu,false);bb.Begin(b.flight.Exit(),b.level,*b.pilot,&menu,false);
    const auto bonus=Bonus(aa.Bonus());Check(bonus==Bonus(bb.Bonus()),"bonus projection");
    unsigned awards=0,confirmations=0,ending=0; bool committed=false;
    const auto on_board=a.pilot->Player().hostages_on_board;
    // Test that premature commit does not change completed history.
    Check(!aa.CommitScore(a.prior,a.level,a.flight.Ticks(),on_board,elapsed?&x:nullptr),"premature commit");
    Check(!aa.TakeNext(*a.pilot),"premature destination");
    for(unsigned frame=0;frame<1000;++frame) {
        Check(aa.Page()==bb.Page() && aa.AcceptsEnter()==bb.AcceptsEnter(),"menu phase");
        if(aa.Page()==ResultPage::Ending) {aa.FinishEnding();bb.FinishEnding();++ending;}
        const bool confirm=aa.AcceptsEnter();
        if(confirm)++confirmations;
        const bool award=aa.Advance(16'666'667,confirm,a.pilot->Player());
        Check(award==bb.Advance(16'666'667,confirm,b.pilot->Player()) &&
              Player(a.pilot->Player())==Player(b.pilot->Player()),"bonus settlement");
        awards+=static_cast<unsigned>(award);
        const bool ca=aa.CommitScore(a.prior,a.level,a.flight.Ticks(),on_board,elapsed?&x:nullptr);
        const bool cb=bb.CommitScore(b.prior,b.level,b.flight.Ticks(),on_board,elapsed?&y:nullptr);
        Check(ca==cb && Progress(a.prior)==Progress(b.prior),"ledger settlement");
        if(ca){committed=true;break;}
    }
    Check(committed && awards==static_cast<unsigned>(a.flight.Exit()!=MineExit::GameOver),"result not settled once");
    const auto settled=Player(a.pilot->Player());const auto progress=Progress(a.prior);
    for(unsigned f=0;f<10;++f) {
        Check(!aa.Advance(100'000'000,true,a.pilot->Player()) &&
              !aa.CommitScore(a.prior,a.level,a.flight.Ticks(),on_board,elapsed?&x:nullptr) &&
              Player(a.pilot->Player())==settled && Progress(a.prior)==progress,"repeat award or commit");
    }
    auto next=aa.TakeNext(*a.pilot),other=bb.TakeNext(*b.pilot);
    Check(bool(next)==bool(other) && !aa.TakeNext(*a.pilot) && !bb.TakeNext(*b.pilot),"handoff not consumed once");
    std::cout<<"{\"result\":\""<<a.lane.name<<"\",\"before\":"<<before<<",\"escape_ticks\":"<<elapsed
             <<",\"bonus\":"<<bonus<<",\"awards\":"<<awards<<",\"confirmations\":"<<confirmations<<",\"ending\":"<<ending
             <<",\"settled\":"<<settled<<",\"progress\":"<<progress<<",\"high\":"<<High(a.prior.Result(a.pilot->Player(),4))
             <<",\"next\":";
    if(next) {
        Check(next->name==other->name && Player(next->pilot)==Player(other->pilot),"next pilot differs");
        const int n=NextLevel(a.lane.level,27,a.flight.Exit()); Check(next->name==Name(n),"wrong destination");
        // New immutable fixture recipe plus the actual consumed entry pilot,
        // not an attempt to load any original HOG.
        Lane successor{"successor",n,false,false,next->pilot.lives,0,false};
        std::cout<<"{\"slot\":"<<n<<",\"pilot\":"<<Player(next->pilot);
        if(preview) {
            Run dest(successor,*next,a.prior);dest.Tick(1,false);dest.Drain();const auto save=dest.Save();
            auto loaded=Restore(dest,save);Equal(dest,*loaded,true);
            std::cout<<",\"first_cut\":"<<dest.State(true);
        }
        std::cout<<'}';
    } else std::cout<<"null";
    std::cout<<"}\n";
    return {next,other};
}
void Explore(Lane l) {
    Run a(l);std::unique_ptr<Run> b;
    for(unsigned t=1;t<=2200;++t) {
        if(l.lethal==t) {
            Check(bool(b),"no paired lethal reference");a.Kill();b->Kill();
            std::cout<<"{\"lane\":\""<<l.name<<"\",\"lethal\":"<<t<<"}\n";
        }
        a.Tick(t);if(b){b->Tick(t);Equal(a,*b);}
        if(t==3) Check(a.pilot->Player().hostages_on_board==(l.full?2:1),"geometric hostage contact missing");
        if(t==60) Check(a.triggers->Reactor().destroyed,"reactor not destroyed");
        const auto stage=a.flight.Death().Stage();
        std::cout<<"{\"lane\":\""<<l.name<<"\",\"step\":"<<t<<",\"state\":"<<a.State()<<"}\n";
        a.Drain();if(b)b->Drain();
        if(!a.flight.Finished() && !a.flight.Death().Active() && (t==1 || t==3 || t==12 || t==42 || t==60 || t==99 || t==1842 || t==2079))
            b=Cut(a);
        if(t==60 && std::string(l.name)=="normal") Reject(a);
        if(l.lethal==t) Refuse(a,"tumbling");
        if(stage==DeathStage::Exploded && !a.flight.Finished()) {
            Refuse(a,"exploded");
            Check(a.flight.ContinueAfterDeath() && b->flight.ContinueAfterDeath(),"death acknowledgement");
            Check(!a.flight.ContinueAfterDeath() && !b->flight.ContinueAfterDeath(),"death acknowledged twice");
            Equal(a,*b);
            std::cout<<"{\"lane\":\""<<l.name<<"\",\"ack\":"<<a.State()<<"}\n";
        }
        if(l.exit && t==99) {
            // Boundary pose is deliberately supplied, identical in both candidates.
            auto f=Boundary(a);auto x=Restore(a,f),y=Restore(a,f);Equal(*x,*y,true);
            std::cout<<"{\"lane\":\""<<l.name<<"\",\"boundary\":"<<x->State(true)<<"}\n";
            x->Tick(100,false);y->Tick(100,false);Equal(*x,*y);
            Check(x->flight.Exit()==(l.secret?MineExit::Secret:MineExit::Normal),"controlled exit not reached");
            Refuse(*x,"terminal");Results(*x,*y);break;
        }
        if(a.flight.Finished()) {
            Refuse(a,"terminal"); Check(b!=nullptr,"no paired terminal runtime");Results(a,*b);break;
        }
    }
}
void DeadExitAudit() {
    for(const auto& l:{dead_normal,dead_secret}) {
        Run a(l);
        for(unsigned t=1;t<=99;++t){a.Tick(t);a.Drain();}
        auto f=Boundary(a);auto b=Restore(a,f);auto c=Restore(a,f);
        std::cout<<"{\"audit_boundary\":\""<<l.name<<"\",\"state\":"<<b->State(true)<<"}\n";
        b->Kill();c->Kill();b->Tick(100,false);c->Tick(100,false);Equal(*b,*c);
        Check(b->flight.Death().Stage()==DeathStage::Tumbling && b->pilot->Player().dead &&
              b->pilot->Player().hostages_on_board==1 && b->pilot->Player().lives==3,"dying crossing fixture");
        Check(b->flight.Exit()==(l.secret?MineExit::Secret:MineExit::None),"dead exit guard changed");
        std::cout<<"{\"audit\":\""<<l.name<<"\",\"after\":"<<b->State()<<"}\n";
        if(l.secret) Results(*b,*c);
    }
}

struct Leg { int slot; MineExit exit; bool full; };
struct Chain { const char* name; bool direct; std::vector<Leg> legs; };
const std::vector<Chain> chains={
    {"s1",false,{{10,MineExit::Secret,false},{-1,MineExit::Normal,true},{11,MineExit::Normal,false},{12,MineExit::None,false}}},
    {"skip_s1",false,{{10,MineExit::Normal,false},{11,MineExit::Normal,false},{12,MineExit::None,false}}},
    {"s2_failed",false,{{21,MineExit::Secret,true},{-2,MineExit::Failed,false},{22,MineExit::Normal,true},{23,MineExit::None,false}}},
    {"s3_final",false,{{24,MineExit::Secret,false},{-3,MineExit::Normal,true},{25,MineExit::Normal,false},{26,MineExit::Normal,true},{27,MineExit::Normal,true}}},
    {"direct_s2",true,{{-2,MineExit::Normal,false},{22,MineExit::Normal,false},{23,MineExit::None,true}}}
};
// A rendered tint is not sufficient: the combat and pickup tracks own different random streams.
std::string ContinuationOwners(const Run& r) {
    const auto f=r.Save().flight;const auto& g=f.launcher;const auto p=f.palette.CaptureState();
    std::ostringstream s;s<<"{\"weapon_random\":"<<g.weapon_random<<",\"pursuit_random\":"<<g.pursuit_random
     <<",\"offset\":"<<g.offset<<",\"combat\":["<<p.palette[0]<<','<<p.palette[1]<<','<<p.palette[2]
     <<"],\"mixed\":";
    if(p.mixed)s<<'['<<(*p.mixed)[0]<<','<<(*p.mixed)[1]<<','<<(*p.mixed)[2]<<']';else s<<"null";
    s<<",\"pickup_random\":"<<p.pickup_random<<",\"pending_fusion\":"<<(p.pending_fusion_draw?"true":"false")<<",\"bolts\":[";
    for(std::size_t i=0;i<g.bolts.size();++i) {
        if(i)s<<',';
        const auto& b=g.bolts[i];s<<'['<<b.slot<<','<<b.pilot_shot<<','<<b.segment<<',';Vec(s,b.position);s<<',';Vec(s,b.velocity);s<<']';
    }
    s<<"]}";return s.str();
}
void PaletteProbe() {
    // Identical full-rescue placement, entry pilot and prior history except for score.
    for(const bool extra:{false,true}) {
        Lane lane{extra?"extra":"ordinary",23,false,true,3,0,false};auto e=Entry(lane);e.pilot.score=extra?49800:47000;
        Run a(lane,e,Prior(lane));auto b=std::make_unique<Run>(lane,e,Prior(lane));
        for(unsigned t=1;t<=60;++t) {
            a.Tick(t);b->Tick(t);Equal(a,*b);a.Drain();b->Drain();
            const bool cut=t==1 || t==12 || t==30 || t==31 || t==42 || t==43 || t==60;
            if(cut)b=Restore(*b,b->Save());
            Equal(a,*b,true);const auto owners=ContinuationOwners(a);
            Check(owners==ContinuationOwners(*b),"palette/weapon RNG continuation");
            std::cout<<"{\"palette_probe\":\""<<lane.name<<"\",\"step\":"<<t<<",\"cut\":"<<(cut?"true":"false")
                     <<",\"state\":"<<a.State(true)<<",\"continuation\":"<<owners<<"}\n";
        }
    }
}
void ChainReject(Run& a) {
    const auto good=a.Save();
    const auto check=[&](const char* label,auto change) {
        auto bad=good;change(bad);bool refused=false;
        const ScoreProgress sentinel{1,1,1,1,1,1};Run b(a.lane,good.Entry(),sentinel);
        try{bad.Restore(b.entry.name,b.level,b.flight,b.prior);}catch(const std::invalid_argument&){refused=true;}
        Check(refused && b.flight.Ticks()==0 && Progress(b.prior)==Progress(sentinel) &&
              Player(b.pilot->Player())==Player(good.Entry().pilot),"chain rejection published state");
        good.Restore(b.entry.name,b.level,b.flight,b.prior);Equal(a,b,true);
        std::cout<<"{\"chain_reject\":\""<<label<<"\"}\n";
    };
    check("wrong_slot",[](auto& f){f.mine.number=f.mine.number<0 ? -f.mine.number : -1;});
    check("wrong_predecessor",[](auto& f){f.completed.last=0; if(!f.completed.first)f.completed.last=1;});
    if(good.completed.first) {
        check("missing_history",[](auto& f){f.completed={};});
        check("reversed_history",[](auto& f){f.completed.first=27;});
    } else check("phantom_entry_score",[](auto& f){f.flight.entry.score=1;});
}
void AliasProbe(Run& a) {
    const auto good=a.Save();auto changed=good;
    const int last=changed.completed.last;
    if(last!=-1 && last!=-2 && last!=-3 && last!=10) return;
    const int source=last==-1 ? 10 : last==-2 ? 21 : last==-3 ? 24 : -1;
    if(NextLevel(source,27,MineExit::Normal)!=a.lane.level) return;
    changed.completed.last=source;
    const ScoreProgress sentinel{1,1,1,1,1,1};Run dest(a.lane,good.Entry(),sentinel);
    bool accepted=true;
    try{changed.Restore(dest.entry.name,dest.level,dest.flight,dest.prior);}
    catch(const std::invalid_argument&){accepted=false;}
    Check(accepted==(good.completed.first>0),"route alias admission changed");
    if(accepted) {
        Check(Progress(dest.prior)==Progress(changed.completed) && Player(dest.pilot->Player())==Player(a.pilot->Player()),"route alias state");
        // Validation establishes possible route, not a particular measured history.
        std::cout<<"{\"alias\":true,\"before\":"<<a.State(true)<<",\"after\":"<<dest.State(true)<<"}\n";
    } else {
        Check(dest.flight.Ticks()==0 && Progress(dest.prior)==Progress(sentinel),"rejected direct secret alias published");
        std::cout<<"{\"alias\":false,\"before\":"<<a.State(true)<<",\"altered_last\":"<<source<<"}\n";
    }
}
void CampaignChain(const Chain& chain) {
    const auto& first=chain.legs.front();Lane seed{chain.name,first.slot,first.exit==MineExit::Secret,first.full,3,0,false};
    LevelEntry entry=Entry(seed);ScoreProgress prior=Prior(seed);
    if(chain.direct) {entry.pilot=PlayerResources{};entry.pilot.inventory=NewShipInventory(4);prior={};}
    auto second_entry=entry;auto second_prior=prior;
    for(std::size_t i=0;i<chain.legs.size();++i) {
        const auto leg=chain.legs[i];Lane lane{chain.name,leg.slot,leg.exit==MineExit::Secret,leg.full,entry.pilot.lives,0,false};
        Check(entry.name==Name(leg.slot) && entry.name==second_entry.name && Player(entry.pilot)==Player(second_entry.pilot) &&
              Progress(prior)==Progress(second_prior),"actual next entry differs from route");
        auto a=std::make_unique<Run>(lane,entry,prior),b=std::make_unique<Run>(lane,second_entry,second_prior);
        std::cout<<"{\"chain\":\""<<chain.name<<"\",\"leg\":"<<i<<",\"slot\":"<<leg.slot
                 <<",\"name\":\""<<entry.name<<"\",\"start\":"<<a->State()<<"}\n";
        const unsigned finish=leg.exit==MineExit::Failed?220:leg.exit==MineExit::None?99:100;
        for(unsigned t=1;t<=finish;++t) {
            if(leg.exit==MineExit::Failed && t==100){a->Kill();b->Kill();}
            if(t==100 && leg.exit!=MineExit::Failed) {
                // Match the explicit pose change in both branches, then use real movement/trigger dispatch.
                a=Restore(*a,Boundary(*a));b=Restore(*b,Boundary(*b));Equal(*a,*b,true);
                std::cout<<"{\"chain_boundary\":"<<a->State(true)<<"}\n";
            }
            a->Tick(t);b->Tick(t);Equal(*a,*b);
            std::cout<<"{\"chain_step\":"<<t<<",\"state\":"<<a->State()<<"}\n";
            a->Drain();b->Drain();
            if(t==1 || t==3 || t==12 || t==42 || t==43 || t==60 || t==99) {
                const auto f=b->Save();b=Restore(*b,f);Equal(*a,*b,true);
                const auto owners=ContinuationOwners(*a);Check(owners==ContinuationOwners(*b),"chain palette/weapon RNG continuation");
                std::cout<<"{\"chain_cut\":"<<a->State(true)<<",\"continuation\":"<<owners<<"}\n";
                if(t==1){ChainReject(*a);AliasProbe(*a);}
            }
            if(leg.exit==MineExit::Failed && t==220) {
                Check(a->flight.Death().Stage()==DeathStage::Exploded && b->flight.Death().Stage()==DeathStage::Exploded,"secret failed death did not explode");
                Check(a->flight.ContinueAfterDeath() && b->flight.ContinueAfterDeath() && !a->flight.ContinueAfterDeath() && !b->flight.ContinueAfterDeath(),"secret death debit");
                Equal(*a,*b);std::cout<<"{\"chain_ack\":"<<a->State()<<"}\n";
            }
        }
        Check(a->flight.Exit()==leg.exit && b->flight.Exit()==leg.exit,"chain exit outcome");
        if(leg.exit==MineExit::None){Check(i+1==chain.legs.size(),"open mine not last");continue;}
        const auto next=Results(*a,*b,false);prior=a->prior;second_prior=b->prior;
        if(i+1==chain.legs.size()) Check(!next.first && !next.second,"final chain destination");
        else {Check(next.first && next.second,"missing chain successor");entry=*next.first;second_entry=*next.second;}
    }
}
}
int main(int argc,char** argv) {
    try {
        if(argc==2 && std::string(argv[1])=="campaign-chain") {
            for(const auto& chain:chains) CampaignChain(chain);
            PaletteProbe();
        } else {
            Check(argc==1,"unknown scenario");
            for(const auto& l:lanes) Explore(l);
            DeadExitAudit();
        }
        std::cout<<"{\"status\":\"PASS\"}\n";
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
