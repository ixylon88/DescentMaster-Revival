// Research adapter; requires the pinned external Win64 checkout.
// Reuse its original-mine receiver without duplicating engine code.
#define main stock_probe_main
#include "tools/diagnostics/save_mine_probe.cpp"
#undef main
#include "tests/laser_fixtures.h"
#include "tests/trigger_runtime_fixtures.h"
#include <sstream>

namespace {
using namespace descent;
using namespace gameplay;
using math::one;

template<class T,class Emit>
void Array(std::ostream& out,const T& list,Emit emit)
{
    out<<'[';
    bool first=true;
    for (const auto& x:list) {
        if (!first) out<<',';
        first=false;
        emit(out,x);
    }
    out<<']';
}
template<class T>
void Number(std::ostream& out,const T& n) { out<<n; }

template<class T>
void Optional(std::ostream& out,const std::optional<T>& n)
{
    if (n) out<<*n;
    else out<<"null";
}

void PilotOut(std::ostream& out,const PlayerResources& p)
{
    out<<"{\"energy\":"<<p.energy<<",\"shields\":"<<p.shields
       <<",\"score\":"<<p.score<<",\"lives\":"<<unsigned(p.lives)
       <<",\"hostages\":"<<unsigned(p.hostages_on_board)
       <<",\"kills\":"<<p.total_kills<<'}';
}

// Deliberately narrow readback: no original geometry, orientation, assets,
// rendered pixels or audio samples. Include ordered pending event values.
std::string Owners(const physics::FlightCheckpoint& a, math::Timestamp time)
{
    std::ostringstream s;
    s<<"{\"tick\":"<<a.ticks<<",\"remainder\":"<<a.remainder<<",\"game_time\":"<<time
     <<",\"entry\":";
    PilotOut(s,a.entry);
    s<<",\"pilot\":";
    PilotOut(s,a.pilot);
    s<<",\"pilot_delta\":{";
    bool first=true;
    for (const auto& [key,field]:data::ProjectPilotDelta(a.entry,a.pilot,a.launcher.deaths.size())) {
        if (!first) s<<',';
        first=false;
        s<<'"'<<key<<"\":[\""<<field.type<<"\",\""<<field.value<<"\"]";
    }
    s<<"},\"input\":["<<(a.fire?"true":"false")<<','<<(a.secondary?"true":"false")<<','
     <<(a.flare?"true":"false")<<','<<a.drops<<']';
    s<<",\"last_rescue\":";
    Optional(s,a.items.last_rescue);
    s<<",\"removed_slots\":";
    Array(s,a.items.removed,[](auto& o,const auto& x){
        o<<"["<<x.slot<<','<<static_cast<unsigned>(x.kind)<<','<<x.id<<']';
    });
    const auto& f=a.feedback;
    s<<",\"feedback\":{\"added\":"<<f.added<<",\"score_time\":"<<f.score_time
     <<",\"message_time\":"<<f.message_time<<",\"messages\":";
    Array(s,f.messages,[](auto& o,const auto& x){
        o<<'['<<static_cast<unsigned>(x.kind)<<','<<x.id<<','<<(x.used?"true":"false")<<','<<x.value<<']';
    });
    s<<",\"sounds\":";
    Array(s,f.sounds,Number<int>);
    s<<",\"selections\":";
    Array(s,f.selections,[](auto& o,const auto& x){
        o<<'['<<x.id<<','<<(x.restart?"true":"false")<<']';
    });
    s<<"},\"level_slots\":"<<a.launcher.level_slots<<",\"generated\":"<<a.launcher.generated.size()
     <<",\"deaths\":";
    Array(s,a.launcher.deaths,[](auto& o,const auto& d){
        Require(!d.boss,"Ordinary-death-only research lane");
        o<<"{\"slot\":"<<d.slot<<",\"elapsed\":";
        Optional(o,d.elapsed);
        o<<'}';
    });
    // Combat sound metadata only; per-event position/gain validation remains
    // native. Separate this queue from pickup sounds and HUD messages.
    s<<",\"combat_sounds\":";
    Array(s,a.launcher.sounds,[](auto& o,const auto& c){
        o<<'['<<static_cast<unsigned>(c.cue)<<','<<c.id<<']';
    });
    s<<'}';
    return s.str();
}

void Emit(const char* lane,const char* phase,const std::string& state)
{
    std::cout<<"{\"lane\":\""<<lane<<"\",\"phase\":\""<<phase<<"\",\"state\":"<<state<<"}\n";
}

std::string Read(Flight& run)
{
    return Owners(run.Capture().flight,run.flight.GameTime());
}

void Pair(Flight& a,Flight& b,const char* lane,const char* phase)
{
    const auto left=a.Capture(),right=b.Capture();
    Compare(left,right,left.flight.ticks);
    const auto state=Read(a);
    Require(state==Read(b),"Owner observation diverged");
    Emit(lane,phase,state);
}

template<class Mutate>
void RejectFresh(const path& hog,const path& pig,const scene::CampaignCheckpoint& good,
                 Flight& outgoing,Mutate mutate,const char* lane,const char* label)
{
    Flight receiver(good.OpenBasis(hog,pig),good.Entry());
    auto bad=good;
    mutate(bad.flight);
    const auto old=Read(outgoing);
    const auto before=Pilot(receiver.Pickups().Player());
    const auto feedback=receiver.Pickups().CaptureFeedback();
    bool rejected=false;
    try { receiver.Restore(bad); }
    catch (const std::invalid_argument&) { rejected=true; }
    Require(rejected,"Native fresh receiver accepted malformed checkpoint");
    const auto after=receiver.Pickups().CaptureFeedback();
    Require(!receiver.flight.Ticks() && !receiver.flight.GameTime() &&
            Pilot(receiver.Pickups().Player())==before && after.sounds==feedback.sounds &&
            after.messages==feedback.messages && after.added==feedback.added &&
            after.score_time==feedback.score_time && after.message_time==feedback.message_time &&
            Read(outgoing)==old,"Rejected load changed owners");
    CheckPlacements(receiver);
    receiver.Restore(good);
    Require(Read(receiver)==Owners(good.flight,receiver.flight.GameTime()),"Valid retry differs");
    std::cout<<"{\"lane\":\""<<lane<<"\",\"reject\":\""<<label<<"\"}\n";
}

void CollectOwners(const path& hog,const path& pig,const scene::CampaignCheckpoint& entry,
                   const char* label,const std::vector<std::uint16_t>& ordinals)
{
    Flight a(entry.OpenBasis(hog,pig),entry.Entry());
    const auto& target=a.Basis().level.objects.objects.at(ordinals.front());
    auto approach=entry;
    approach.flight.ship.segment=target.segment;
    approach.flight.ship.position={target.position.x,target.position.y,target.position.z};
    approach.flight.ship.velocity={one,0,0};
    a.Restore(approach);
    a.flight.Advance({},1);
    auto pending=a.Capture();
    scene::StockCheckpoint change(pending,a.Basis());
    Require(change.removed==ordinals,"unexpected stock removal");
    Require(pending.flight.ticks==2 && !pending.flight.launcher.deaths.size(),"unexpected contact clock/death");
    Flight b(change.OpenBasis(hog,pig),change.Entry());
    b.Restore(change.Expand(b.Basis()));
    Pair(a,b,label,"pending");
    Require(pending.flight.feedback.sounds.size()==ordinals.size(),"unexpected pending cue count");

    // Change only the queue, not the HUD or authoritative reward. Run the
    // genuine delivery method with a data sink, no sound is played.
    std::vector<int> delivered_a,delivered_b;
    a.Pickups().PlaySounds([&](int id){delivered_a.push_back(id);});
    b.Pickups().PlaySounds([&](int id){delivered_b.push_back(id);});
    Require(delivered_a==pending.flight.feedback.sounds && delivered_a==delivered_b,
            "Delivery order");
    Pair(a,b,label,"delivered");
    const auto consumed=a.Capture();
    Flight c(change.OpenBasis(hog,pig),change.Entry());
    c.Restore(scene::StockCheckpoint(consumed,a.Basis()).Expand(c.Basis()));
    Pair(a,c,label,"delivered_reload");
    c.Pickups().PlaySounds([](int){throw std::runtime_error("repeated sound delivery");});
    // A sub-tick input is not a new simulation state. Then cross one tick.
    a.flight.Advance({},1);
    c.flight.Advance({},1);
    Pair(a,c,label,"subtick");
    a.flight.Advance({},16666666);
    c.flight.Advance({},16666666);
    Pair(a,c,label,"next");
    Require(a.Pickups().Player().score==pending.flight.pilot.score &&
            a.Pickups().Player().hostages_on_board==pending.flight.pilot.hostages_on_board &&
            a.Pickups().Player().energy==pending.flight.pilot.energy &&
            a.Pickups().Player().shields==pending.flight.pilot.shields &&
            a.Capture().flight.feedback.sounds.empty(),"repeated contact effect");

    // The running flight is separate. A failed candidate is discarded or
    // retried on its still-fresh receiver; never restore in-place.
    RejectFresh(hog,pig,pending,a,[](auto& f){f.remainder=1'000'000'000;},label,"remainder_range");
    RejectFresh(hog,pig,pending,a,[](auto& f){f.feedback.message_time=3*one+1;},label,"hud_timer_range");
    RejectFresh(hog,pig,pending,a,[](auto& f){f.feedback.sounds.push_back(-1);},label,"negative_sound");
    if (pending.flight.items.last_rescue) {
        RejectFresh(hog,pig,pending,a,[](auto& f){f.items.last_rescue.reset();},label,"rescue_missing");
        RejectFresh(hog,pig,pending,a,[](auto& f){*f.items.last_rescue+=1;},label,"rescue_off_tick");
        RejectFresh(hog,pig,pending,a,[](auto& f){f.pilot.hostages_on_board=0;},label,"passenger_missing");
        RejectFresh(hog,pig,pending,a,[](auto& f){f.items.last_rescue=physics::FlightSimulation::TimeAt(f.ticks+1);},
                    label,"rescue_future");
    }
    const auto before=Read(a);
    bool rejected=false;
    try { a.Restore(pending); } catch (const std::invalid_argument&) { rejected=true; }
    Require(rejected && before==Read(a),"Nonfresh receiver policy");
    std::cout<<"{\"lane\":\""<<label<<"\",\"reject\":\"nonfresh_receiver\"}\n";

}

struct KillRun {
    std::shared_ptr<const physics::D1Collision> world=collision_fixture::Corridor(1).Build();
    static PlayerResources Entry()
    {
        PlayerResources p;
        p.total_kills=7;
        p.score=1200;
        return p;
    }
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},Entry(),2);
    std::shared_ptr<D1Laser> gun=std::make_shared<D1Laser>(
        laser_fixture::Definitions(),laser_fixture::Guns(),world,items,nullptr,2,nullptr,
        std::nullopt,std::nullopt,std::nullopt,std::nullopt,laser_fixture::Concussion());
    physics::FlightSimulation flight{{},trigger_runtime_fixture::ship,world,one,false,{},{},{},{},items,gun};
    KillRun()
    {
        // Invented corridor and robot, not a reconstruction of a commercial mine.
        auto target=laser_fixture::GuidanceTarget({0,0,10*one},0);
        target.radius=3*one;
        target.strength=one;
        target.score_value=500;
        target.sounds.explosion=11;
        gun->BindRobots({std::nullopt,target});
        gun->BindAppearance(one,73);
    }
    std::string Read() const { return Owners(flight.CaptureCheckpoint(),flight.GameTime()); }
};

void KillPair(KillRun& a,KillRun& b,const char* phase)
{
    Require(a.Read()==b.Read(),"Synthetic death owner differs");
    Emit("death",phase,a.Read());
}
template<class Mutate>
void KillReject(KillRun& outgoing,const physics::FlightCheckpoint& good,Mutate mutate,const char* label)
{
    KillRun receiver;
    auto bad=good;
    mutate(bad);
    const auto before=outgoing.Read();
    const auto pilot=Pilot(receiver.items->Player());
    bool rejected=false;
    try { receiver.flight.RestoreCheckpoint(bad); }
    catch(const std::invalid_argument&) { rejected=true; }
    Require(rejected && before==outgoing.Read() && receiver.flight.Ticks()==0 &&
            receiver.gun->RobotKills()==0 && Pilot(receiver.items->Player())==pilot,
            "Death rejection was not transactional");
    receiver.flight.RestoreCheckpoint(good);
    Require(receiver.Read()==Owners(good,receiver.flight.GameTime()),"Death retry differs");
    std::cout<<"{\"lane\":\"death\",\"reject\":\""<<label<<"\"}\n";
}

void DeathOwners()
{
    KillRun a;
    a.flight.Advance({},16666667);
    Emit("death","before",a.Read());
    physics::FlightAxes fire{};
    fire.fire=true;
    // Real weapon/robot collision, no manual score or death-list edit.
    for (unsigned i=0;i<60 && a.gun->RobotKills()==0;++i)
        a.flight.Advance(fire,16666667);
    Require(a.gun->RobotKills()==1,"Synthetic shot failed to kill");
    const auto killed=a.flight.CaptureCheckpoint();
    Require(killed.launcher.deaths.size()==1 && killed.launcher.deaths[0].slot==1 &&
            killed.launcher.deaths[0].elapsed && killed.pilot.total_kills==8 && killed.pilot.score==1700,
            "Unexpected synthetic death result");
    KillRun b;
    b.flight.RestoreCheckpoint(killed);
    KillPair(a,b,"killed");
    // Draining kill reports on the original is NOT the death ledger.
    const auto reports=a.gun->TakeRobotKills();
    Require(reports.size()==1 && reports[0].slot==1 && reports[0].credited &&
            reports[0].points==500 && b.gun->TakeRobotKills().empty(),"Unexpected kill report policy");
    KillPair(a,b,"report_drained");
    std::cout<<"{\"lane\":\"death\",\"report\":{\"slot\":"<<reports[0].slot
             <<",\"credited\":true,\"points\":"<<reports[0].points<<"}}\n";
    KillReject(a,killed,[](auto& f){f.launcher.deaths[0].elapsed=1;},"death_off_tick");
    KillReject(a,killed,[](auto& f){f.launcher.deaths[0].slot=0;},"nonrobot_slot");
    KillReject(a,killed,[](auto& f){f.launcher.deaths.push_back(f.launcher.deaths[0]);},"duplicate_death");
    KillReject(a,killed,[](auto& f){--f.pilot.total_kills;},"kill_count");
    bool blast=false, removed=false;
    for (unsigned i=0;i<100;++i) {
        a.flight.Advance({},16666667);
        b.flight.Advance({},16666667);
        Require(a.Read()==b.Read(),"Synthetic death suffix differs");
        const auto now=a.flight.CaptureCheckpoint();
        const auto& death=now.launcher.deaths.at(0);
        if (!blast && death.elapsed && *death.elapsed>=robot_death_delay) {
            blast=true;
            KillPair(a,b,"breakup");
        }
        if (!removed && !death.elapsed) {
            removed=true;
            KillPair(a,b,"removed");
            KillRun c;
            c.flight.RestoreCheckpoint(now);
            KillPair(a,c,"removed_reload");
        }
        if (removed) break;
    }
    Require(blast && removed && a.items->Player().score==1700 && a.items->Player().total_kills==8,
            "Synthetic death phases incomplete or duplicate credit");
}
}

int main(int argc,char** argv)
{
    try {
        Require(argc==3,"Expected HOG and PIG paths");
        const path hog(argv[1]),pig(argv[2]);
        Flight a(data::LoadSaveBasis(hog,"level01.rdl",pig),scene::LevelEntry{"level01.rdl",{},2});
        a.ExploreStart();
        physics::FlightAxes input{};
        input.forward=1;
        a.flight.Advance(input,33333333);
        const auto entry=a.Capture();
        Require(entry.flight.ticks==1,"Unexpected first tick");
        Emit("stock","entry",Read(a));
        CollectOwners(hog,pig,entry,"shield",{13});
        CollectOwners(hog,pig,entry,"hostage",{34});
        CollectOwners(hog,pig,entry,"pair",{2,6});
        DeathOwners();
        std::cout<<"{\"status\":\"PASS\"}\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"OWNER CAPTURE FAIL: "<<e.what()<<'\n';
        return 1;
    }
}
