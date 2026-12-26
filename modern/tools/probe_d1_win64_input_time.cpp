// Independent research fixture for the existing FlightClockTest friend.
// Build against the pinned Win64 portable core; no engine code is modified.
// Invented flight state and weapon definitions, not an actual save or game mine.
#include "core/flight_simulation.h"
#include "collision_fixtures.h"
#include <iostream>
#include <limits>
#include <stdexcept>
#include <tuple>

namespace descent::physics {
struct FlightClockTest {
    struct Temporal {
        std::uint64_t ticks, pending;
        Fixed pitch, heading;
        int cruise;
        bool fire, secondary, flare;
        unsigned drops;
    };
    static Temporal Read(const FlightSimulation& s) {
        return {s.ticks_,s.pending_,s.pitch_,s.heading_,s.cruise_percent_,
                s.pending_fire_,s.pending_secondary_,s.pending_flare_,s.pending_drops_};
    }
    // Test-only transfer between fresh equivalent *subset* fixtures.
    // No production restore or complete serialization is implied.
    static void Transfer(FlightSimulation& to, const FlightSimulation& from, Temporal v) {
        to.state_=from.state_;
        to.ticks_=v.ticks; to.pending_=v.pending; to.pitch_=v.pitch; to.heading_=v.heading;
        to.cruise_percent_=v.cruise; to.pending_fire_=v.fire;
        to.pending_secondary_=v.secondary; to.pending_flare_=v.flare; to.pending_drops_=v.drops;
    }
    static math::Timestamp At(std::uint64_t tick) { return FlightSimulation::TimeAt(tick); }
    static void SetTickForBoundCheck(FlightSimulation& s, std::uint64_t tick) { s.ticks_=tick; }
};
}

namespace {
using namespace descent;
using namespace math;
using namespace physics;
using namespace gameplay;
using T=FlightClockTest;
constexpr ShipParameters parameters{3*one,one/16,12*one,one/4,one/32};
void Check(bool v, const char* message) {
    if (!v) throw std::runtime_error(message);
}
auto Pose(const FlightState& s) {
    return std::make_tuple(s.position,s.velocity,s.rotational_velocity,s.orientation,s.turnroll,
                           s.segment,s.wall_contacts,s.rejected_moves);
}
auto Temporal(const T::Temporal& t) {
    return std::make_tuple(t.ticks,t.pending,t.pitch,t.heading,t.cruise,t.fire,t.secondary,t.flare,t.drops);
}
bool Equal(const FlightSimulation& a,const FlightSimulation& b) {
    return Pose(a.State())==Pose(b.State()) && Temporal(T::Read(a))==Temporal(T::Read(b));
}
void Vec(const FixedVector& v) { std::cout<<'['<<v[0]<<','<<v[1]<<','<<v[2]<<']'; }
void TemporalJson(const FlightSimulation& s) {
    const auto t=T::Read(s);
    std::cout<<"{\"tick\":"<<t.ticks<<",\"time\":"<<s.GameTime()<<",\"pending\":"<<t.pending
             <<",\"pitch\":"<<t.pitch<<",\"heading\":"<<t.heading<<",\"cruise\":"<<t.cruise
             <<",\"fire\":"<<t.fire<<",\"secondary\":"<<t.secondary<<",\"flare\":"<<t.flare
             <<",\"drops\":"<<t.drops<<",\"position\":";
    Vec(s.State().position);
    std::cout<<",\"velocity\":"; Vec(s.State().velocity);
    std::cout<<",\"rotation\":"; Vec(s.State().rotational_velocity);
    std::cout<<",\"orientation\":[";
    for(unsigned i=0;i<3;++i) { if(i) std::cout<<','; Vec(s.State().orientation[i]); }
    std::cout<<"],\"turnroll\":"<<s.State().turnroll<<",\"segment\":"<<s.State().segment
             <<",\"wall_contacts\":"<<s.State().wall_contacts
             <<",\"rejected_moves\":"<<s.State().rejected_moves<<'}';
}
std::array<LaserDefinition,4> Definitions() {
    LaserDefinition d{};
    d.energy=one; d.wait=one/4; d.radius=one/4; d.length=one;
    d.lifetime=one; d.speed.fill(40*one); d.strength.fill(one);
    return {d,d,d,d};
}
struct WeaponFixture {
    std::shared_ptr<const D1Collision> world=collision_fixture::Corridor(4).Build();
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{});
    std::shared_ptr<D1Laser> gun=std::make_shared<D1Laser>(Definitions(),std::array<FixedVector,8>{},world,items);
    FlightSimulation flight{{},parameters,world,2*one,false,{},{},{},{},items,gun};
};
void WeaponJson(const WeaponFixture& f) {
    std::cout<<"{\"salvos\":"<<f.gun->Salvos()<<",\"bolts\":"<<f.gun->Bolts().size()
             <<",\"energy\":"<<f.items->Player().energy<<",\"pickup_time\":"<<f.items->GameTime()
             <<",\"next_fire\":"<<f.gun->Clock().next<<",\"temporal\":";
    TemporalJson(f.flight); std::cout<<'}';
}
}

int main() {
    try {
        std::cout<<std::boolalpha<<"{\"clock\":[";
        FlightSimulation c({},parameters);
        for(std::uint64_t n=1;n<=60;++n) {
            // ceil endpoints to avoid asking for a tick before its boundary.
            const auto ns=(n*1'000'000'000+59)/60-((n-1)*1'000'000'000+59)/60;
            c.Advance({},ns);
            Check(c.Ticks()==n,"Clock tick");
            if(n!=1) std::cout<<',';
            std::cout<<c.GameTime();
        }
        Check(c.GameTime()==one,"One exact fixed-point second");
        constexpr std::uint64_t wrap=32768ULL*60;
        const auto limit=(static_cast<std::uint64_t>(std::numeric_limits<Timestamp>::max())/one-32768)*60;
        FlightSimulation exhausted({},parameters);
        T::SetTickForBoundCheck(exhausted,limit);
        bool rejected=false;
        try { exhausted.Advance({},16'666'667); } catch(const std::overflow_error&) { rejected=true; }
        Check(rejected && exhausted.Ticks()==limit,"Clock bound");
        std::cout<<"],\"wide_clock\":{\"before_i32_boundary\":"<<T::At(wrap-1)
                 <<",\"at_i32_boundary\":"<<T::At(wrap)<<",\"after_i32_boundary\":"<<T::At(wrap+1)
                 <<",\"limit_tick\":"<<limit<<",\"limit_guard\":"<<rejected<<'}';

        FlightSimulation a({},parameters), clone({},parameters), no_phase({},parameters),
            no_ramp({},parameters), no_cruise({},parameters), no_tick({},parameters);
        FlightAxes turn{}; turn.pitch=1; turn.heading=-1; turn.cruise=1;
        a.Advance(turn,100'000'000);
        FlightAxes taps{}; taps.fire=taps.fire_secondary=taps.fire_flare=true; taps.drop_bombs=99;
        a.Advance(taps,8'000'000);
        const auto v=T::Read(a);
        Check(v.ticks==6 && v.pending==480'000'000 && v.pitch>0 && v.heading<0 &&
              v.cruise==30 && v.fire && v.secondary && v.flare && v.drops==10,"Buffered boundary");
        std::cout<<",\"checkpoint\":"; TemporalJson(a);
        T::Transfer(clone,a,v);
        auto changed=v; changed.pending=0; T::Transfer(no_phase,a,changed);
        changed=v; changed.pitch=changed.heading=0; T::Transfer(no_ramp,a,changed);
        changed=v; changed.cruise=0; T::Transfer(no_cruise,a,changed);
        changed=v; changed.ticks=0; T::Transfer(no_tick,a,changed);
        turn.cruise=0;
        for(auto* s:{&a,&clone,&no_phase,&no_ramp,&no_cruise,&no_tick}) s->Advance(turn,8'666'667);
        Check(Equal(a,clone),"Subset transfer diverged");
        Check(no_phase.Ticks()!=a.Ticks(),"Partial clock not necessary");
        Check(Pose(no_ramp.State())!=Pose(a.State()),"Ramps not affecting next pose");
        Check(Pose(no_cruise.State())!=Pose(a.State()),"Cruise not affecting next pose");
        Check(no_tick.GameTime()!=a.GameTime(),"Tick phase not necessary");
        std::cout<<",\"after\":{\"reference\":"; TemporalJson(a);
        std::cout<<",\"subset_clone\":"; TemporalJson(clone);
        std::cout<<",\"omit_pending\":"; TemporalJson(no_phase);
        std::cout<<",\"omit_ramps\":"; TemporalJson(no_ramp);
        std::cout<<",\"omit_cruise\":"; TemporalJson(no_cruise);
        std::cout<<",\"omit_tick\":"; TemporalJson(no_tick);
        std::cout<<'}';

        FlightSimulation modes({},parameters);
        turn.cruise=1; modes.Advance(turn,100'000'000); modes.Advance(taps,8'000'000);
        std::cout<<",\"modes\":{\"before\":"; TemporalJson(modes);
        modes.FlushControls(); std::cout<<",\"flush\":"; TemporalJson(modes);
        Check(T::Read(modes).pending==480'000'000 && T::Read(modes).cruise==30,"Flush state");
        FlightAxes stop{}; stop.stop_cruise=true; modes.Advance(stop,0);
        std::cout<<",\"stop_cruise_zero_tick\":"; TemporalJson(modes);
        Check(modes.Ticks()==6 && T::Read(modes).cruise==0,"Zero-tick cruise command");
        modes.Suspend(); std::cout<<",\"suspend\":"; TemporalJson(modes);
        Check(T::Read(modes).pending==0 && modes.Ticks()==6,"Suspend state");
        modes.Advance(taps,100'000'001);
        std::cout<<",\"stall\":"; TemporalJson(modes);
        Check(T::Read(modes).pending==0 && modes.Ticks()==6 && !T::Read(modes).fire,"Stall state");
        modes.Reset(); std::cout<<",\"reset\":"; TemporalJson(modes); std::cout<<'}';

        WeaponFixture w, copy, lost;
        FlightAxes fire{}; fire.fire=true;
        w.flight.Advance(fire,8'000'000);
        Check(w.flight.Ticks()==0 && w.gun->Salvos()==0 && T::Read(w.flight).fire,"Zero-tick tap");
        std::cout<<",\"weapon\":{\"before\":"; WeaponJson(w);
        auto clock=T::Read(w.flight);
        T::Transfer(copy.flight,w.flight,clock);
        clock.fire=false; T::Transfer(lost.flight,w.flight,clock);
        for(auto* f:{&w,&copy,&lost}) f->flight.Advance({},8'666'667);
        Check(w.gun->Salvos()==1 && copy.gun->Salvos()==1 && lost.gun->Salvos()==0,"Actual latched shot");
        Check(w.items->Player().energy==copy.items->Player().energy &&
              lost.items->Player().energy>w.items->Player().energy,"Actual energy effect");
        Check(Equal(w.flight,copy.flight),"Weapon fixture subset transfer");
        std::cout<<",\"reference\":"; WeaponJson(w);
        std::cout<<",\"subset_clone\":"; WeaponJson(copy);
        std::cout<<",\"omit_primary_latch\":"; WeaponJson(lost);
        std::cout<<'}';

        // Publication retains two different consumers' evidence. The list
        // halves at 50 entries; WasDrawn retains the full set.
        RenderedRobots rendered;
        for(int slot=0;slot<51;++slot) rendered.Record(slot);
        Check(rendered.Count()==26 && rendered.Slot(25)==50 && rendered.WasDrawn(49),
              "Drawn set/list truncation");
        bool listed49=false;
        for(unsigned n=0;n<rendered.Count();++n) listed49|=rendered.Slot(n)==49;
        Check(!listed49,"Drawn set must not be reconstructed from truncated list");
        std::cout<<",\"render_publication\":{\"count\":"<<rendered.Count()
                 <<",\"ordered_slots\":[";
        for(unsigned n=0;n<rendered.Count();++n) {
            if(n) std::cout<<',';
            std::cout<<rendered.Slot(n);
        }
        std::cout<<"],\"drawn_slots\":[";
        bool comma=false;
        for(std::size_t n=0;n<350;++n) if(rendered.WasDrawn(n)) {
            if(comma) std::cout<<',';
            std::cout<<n; comma=true;
        }
        rendered.Clear();
        Check(rendered.Count()==0 && !rendered.WasDrawn(49),"Clear publication");
        std::cout<<"],\"clear_count\":"<<rendered.Count()
                 <<",\"clear_drawn49\":"<<rendered.WasDrawn(49)<<"}}\n";
        return 0;
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
