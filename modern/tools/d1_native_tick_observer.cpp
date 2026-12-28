// Independent external research harness. Uses public Win64 interfaces only.
// No engine modifications, assets, renderer, sound, restore or file format.
#include "core/flight_simulation.h"
#include "collision_fixtures.h"
#include "scene/movement_report.h"

#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using descent::math::one;
using descent::math::Timestamp;
using descent::physics::FlightAxes;
using descent::physics::FlightSimulation;
using descent::physics::FlightState;
using descent::physics::MineExit;

constexpr unsigned count = 120;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

FlightSimulation new_flight()
{
    // Geometry-free, no transition-capable systems; valid artificial ship.
    return FlightSimulation({}, {3*one, one/16, 12*one, one/4, one/32});
}

struct Sample {
    std::uint64_t tick;
    Timestamp time;
    FlightState ship;
};

bool same(const Sample& a, const Sample& b)
{
    // Compare values, not padding, addresses, floating approximations or hashes.
    return a.tick == b.tick && a.time == b.time &&
        a.ship.position == b.ship.position &&
        a.ship.velocity == b.ship.velocity &&
        a.ship.rotational_velocity == b.ship.rotational_velocity &&
        a.ship.orientation == b.ship.orientation &&
        a.ship.turnroll == b.ship.turnroll && a.ship.segment == b.ship.segment;
}

Sample read(const FlightSimulation& flight)
{
    // The scenario excludes all transition owners. A generic observer could not
    // infer internal commit class merely from these public predicates.
    require(!flight.Finished() && flight.Exit() == MineExit::None &&
            !flight.Death().Active(), "unexpected transition");
    return {flight.Ticks(), flight.GameTime(), flight.State()};
}

constexpr std::uint64_t elapsed_at(unsigned n)
{
    // ceil(n * 1e9 / 60); integer wall-clock stimulus supplied externally.
    return (std::uint64_t(n)*1'000'000'000 + 59)/60;
}

FlightAxes axes(unsigned scenario, unsigned tick)
{
    FlightAxes input{};
    if (scenario == 1) {
        input.forward = 1;
        input.right = tick <= 60 ? 1 : -1;
    } else if (scenario == 2) {
        input.pitch = tick <= 40 ? 1 : (tick <= 80 ? -1 : 0);
        input.heading = tick % 20 < 10 ? -1 : 1;
        input.bank = tick % 3 == 0 ? 1 : 0;
        input.cruise = tick <= 10 ? 1 : 0;
        input.stop_cruise = tick == 70;
        input.up = tick % 7 == 0 ? -1 : 0;
    }
    return input;
}

void advance_one(FlightSimulation& flight, unsigned scenario, unsigned tick)
{
    // Both lanes perform the same boundary qualification. No clock reads
    // other than public tick count are needed to drive the fixed input schedule.
    const auto before = flight.Ticks();
    flight.Advance(axes(scenario,tick), elapsed_at(tick)-elapsed_at(tick-1));
    require(before == tick-1 && flight.Ticks() == tick, "not exactly one tick");
}

void qualified_read(const FlightSimulation& flight, std::uint64_t before)
{
    require(flight.Ticks() == before+1, "outer call did not commit exactly one tick");
    (void)read(flight);
}

bool rejected(const FlightSimulation& flight, std::uint64_t before)
{
    try { qualified_read(flight,before); }
    catch (const std::runtime_error&) { return true; }
    return false;
}

void scheduler_controls()
{
    auto flight = new_flight();
    flight.Advance({},0);
    require(flight.Ticks()==0 && rejected(flight,0), "zero call admitted");
    flight.Advance({},16'666'666);
    require(flight.Ticks()==0 && rejected(flight,0), "subtick call admitted");
    flight.FlushControls(); // retain pending time
    flight.Advance({},1);
    qualified_read(flight,0);

    auto suspended = new_flight();
    suspended.Advance({},16'666'666);
    suspended.Suspend(); // discard pending time
    suspended.Advance({},1);
    require(suspended.Ticks()==0 && rejected(suspended,0), "suspend retained elapsed");

    auto grouped = new_flight();
    auto split = new_flight();
    FlightAxes held{};
    held.forward=1; held.heading=-1;
    grouped.Advance(held,100'000'000);
    require(grouped.Ticks()==6 && rejected(grouped,0), "catch-up call admitted");
    for (unsigned n=1;n<=6;++n)
        split.Advance(held,elapsed_at(n)-elapsed_at(n-1));
    require(same(read(grouped),read(split)), "equal elapsed/grouping endpoint differs");
    const auto before=grouped.Ticks();
    const auto endpoint=read(grouped);
    grouped.Advance({},100'000'001);
    require(grouped.Ticks()==before && rejected(grouped,before) &&
            same(endpoint,read(grouped)), "stall changed projected state or admitted tick");
    grouped.Reset();
    require(grouped.Ticks()==0 && grouped.GameTime()==0, "reset clock");
    std::cout << "scheduler controls: 0/subtick/1/6/stall, reset, flush/suspend; "
              << "six-tick endpoint equals split endpoint\n";
}

void noninterference()
{
    for (unsigned scenario=0; scenario<3; ++scenario) {
        auto observed=new_flight();
        std::array<Sample,count> samples{};
        const auto initial=read(observed);
        for (unsigned n=1;n<=count;++n) {
            advance_one(observed,scenario,n);
            samples[n-1]=read(observed);
            require(samples[n-1].time == Timestamp(n)*one/60, "clock mismatch");
            require(same(samples[n-1],read(observed)), "repeat read differs");
        }
        require(same(samples.back(),read(observed)), "final repeated read differs");
        if (scenario!=0)
            require(initial.ship.position != samples.back().ship.position ||
                    initial.ship.orientation != samples.back().ship.orientation,
                    "stimulus did not change motion");
        // Independent, fresh capture-off control per prefix. No intermediate
        // projected state reads; only the same boundary count validations.
        for (unsigned target=1; target<=count; ++target) {
            auto control=new_flight();
            for (unsigned n=1;n<=target;++n) advance_one(control,scenario,n);
            require(same(samples[target-1],read(control)),
                    "projection differs: case "+std::to_string(scenario)+
                    ", tick "+std::to_string(target));
        }
        // Corrupt local copies, never the engine. Check that the selected
        // comparator cannot silently accept these particular changed values.
        auto altered=samples.back(); ++altered.tick;
        require(!same(altered,samples.back()), "tick mutation missed");
        altered=samples.back(); ++altered.time;
        require(!same(altered,samples.back()), "time mutation missed");
        altered=samples.back(); ++altered.ship.position[0];
        require(!same(altered,samples.back()), "position mutation missed");
        altered=samples.back(); ++altered.ship.velocity[1];
        require(!same(altered,samples.back()), "velocity mutation missed");
        altered=samples.back(); ++altered.ship.rotational_velocity[2];
        require(!same(altered,samples.back()), "rotation mutation missed");
        altered=samples.back(); ++altered.ship.orientation[1][0];
        require(!same(altered,samples.back()), "basis mutation missed");
        altered=samples.back(); ++altered.ship.turnroll;
        require(!same(altered,samples.back()), "turnroll mutation missed");
        altered=samples.back(); ++altered.ship.segment;
        require(!same(altered,samples.back()), "segment mutation missed");
        std::cout << "case " << scenario << ": " << count
                  << " independent prefix comparisons, repeat-read and 8 mutation controls passed\n";
    }
}

// Reuse existing core geometry and the existing diagnostic accumulator.
// A = report bound + reads each tick. B = bound + endpoint read only.
// C = no report bound + endpoint read only; there are no counters in C.
struct CorridorSample {
    Sample state;
    std::uint64_t contacts;
    std::uint64_t rejected;
};

using descent::scene::ShipMovementReport;

CorridorSample read_corridor(const FlightSimulation& flight, const ShipMovementReport& report)
{
    return {read(flight), report.WallContacts(), report.RejectedMoves()};
}

bool same(const CorridorSample& a, const CorridorSample& b)
{
    return same(a.state,b.state) && a.contacts==b.contacts && a.rejected==b.rejected;
}

enum class CorridorCase { Clear, EndWall, SideWall };

FlightSimulation new_corridor(CorridorCase scenario)
{
    FlightState start{};
    // Two 40-unit cubes, from z=-20 through z=60; +x solid at x=20.
    // The open common portal is z=20. Radius 5. All values are synthetic.
    if (scenario==CorridorCase::SideWall) {
        start.position = {14*one,0,0};
        start.velocity = {8*one,0,3*one};
    } else {
        start.position = {0,0,18*one};
        start.velocity = {0,0,8*one};
    }
    return FlightSimulation(start,{3*one,one/16,12*one,one/4,0},
                            collision_fixture::Corridor(2).Build(),5*one);
}

void corridor_tick(FlightSimulation& flight, CorridorCase scenario, unsigned n)
{
    FlightAxes input{};
    input.forward = scenario==CorridorCase::EndWall || n<=12;
    if (scenario==CorridorCase::SideWall) input.right = 1;
    const auto before=flight.Ticks();
    flight.Advance(input,elapsed_at(n)-elapsed_at(n-1));
    require(before==n-1 && flight.Ticks()==n,"corridor: not exactly one tick");
}

void corridor_noninterference()
{
    for (const auto scenario : {CorridorCase::Clear,CorridorCase::EndWall,CorridorCase::SideWall}) {
        const auto label=scenario==CorridorCase::Clear ? "clear" :
                         scenario==CorridorCase::EndWall ? "end wall" : "side wall";
        auto observed=new_corridor(scenario);
        const auto report=descent::scene::ObserveShipMovement(observed);
        const auto initial=read_corridor(observed,*report);
        require(initial.contacts==0 && initial.rejected==0,"nonempty report at start");
        auto previous=initial;
        std::array<CorridorSample,count> samples{};
        unsigned first_contact=0, first_room_change=0, contact_ticks=0;
        for (unsigned n=1;n<=count;++n) {
            corridor_tick(observed,scenario,n);
            const auto sample=read_corridor(observed,*report);
            samples[n-1]=sample;
            require(sample.state.time==Timestamp(n)*one/60,"corridor clock mismatch");
            require(same(sample,read_corridor(observed,*report)),"corridor repeat read differs");
            require(sample.contacts>=previous.contacts && sample.rejected>=previous.rejected,
                    "report counter regressed within epoch");
            require(sample.rejected==0,"unexpected rejected movement");
            if (sample.contacts>previous.contacts) {
                ++contact_ticks;
                if (!first_contact) first_contact=n;
            }
            if (sample.state.ship.segment!=initial.state.ship.segment && !first_room_change)
                first_room_change=n;
            previous=sample;
        }
        // Scope qualification: reachability comes from actual observations,
        // not an assumed geometry result or a query repeated by the observer.
        require(initial.state.ship.position!=samples.back().state.ship.position,
                "corridor stimulus did not move ship");
        if (scenario!=CorridorCase::Clear) {
            require(first_contact>1 && first_contact<count,"wall case not reached with pre/post ticks");
            const auto& before=samples[first_contact-2];
            const auto& after=samples[first_contact-1];
            require(before.contacts==0 && after.contacts>0,"first reported contact boundary");
            if (scenario==CorridorCase::SideWall) {
                require(samples.back().state.ship.position[2]>after.state.ship.position[2],
                        "no subsequent tangential displacement");
                require(before.state.ship.position[0]<15*one &&
                        after.state.ship.position[0]==15*one &&
                        after.state.ship.segment==0,"side-plane boundary mismatch");
            } else {
                require(first_room_change>1 && first_room_change<first_contact &&
                        before.state.ship.position[2]<55*one &&
                        after.state.ship.position[2]==55*one &&
                        after.state.ship.segment==1,"end-plane boundary mismatch");
            }
            // The core reconstructs velocity from WHOLE-tick displacement.
            // Independent positive-axis Q16.16 arithmetic for these two
            // supplied first-contact cases, not a reconstruction of inner FVI.
            const unsigned normal_axis = scenario==CorridorCase::SideWall ? 0u : 2u;
            const auto dt=after.state.time-before.state.time;
            const auto displacement=std::int64_t(after.state.ship.position[normal_axis])-
                                    before.state.ship.position[normal_axis];
            require(dt>0 && displacement>0,"positive first-contact displacement required");
            const auto reciprocal=std::int64_t(one)*one/dt;
            const auto expected_normal=displacement*reciprocal/one;
            require(after.state.ship.velocity[normal_axis]==expected_normal &&
                    expected_normal>0,"whole-tick reconstructed normal velocity mismatch");
            std::cout << label << ": first contact tick " << first_contact
                      << ", raw x " << before.state.ship.position[0] << " -> "
                      << after.state.ship.position[0] << ", raw vx "
                      << before.state.ship.velocity[0] << " -> " << after.state.ship.velocity[0]
                      << ", raw z " << before.state.ship.position[2] << " -> "
                      << after.state.ship.position[2] << ", raw vz "
                      << before.state.ship.velocity[2] << " -> " << after.state.ship.velocity[2]
                      << ", total contacts "
                      << samples.back().contacts << ", contact ticks " << contact_ticks
                      << ", raw dt " << dt << ", independent normal velocity " << expected_normal << std::endl;
        } else {
            if (first_contact) {
                const auto& hit=samples[first_contact-1].state.ship;
                std::cerr << "clear: unexpected contact at " << first_contact
                          << ", segment " << hit.segment << ", raw xyz "
                          << hit.position[0] << " " << hit.position[1] << " " << hit.position[2]
                          << ", first segment change " << first_room_change << std::endl;
            }
            require(first_contact==0 && samples.back().contacts==0,"clear case had wall contact");
            require(first_room_change>1 && first_room_change<count &&
                    samples.back().state.ship.segment==1,"open portal not crossed");
            std::cout << "clear: first segment change tick " << first_room_change << ", "
                      << samples[first_room_change-2].state.ship.segment << " -> "
                      << samples[first_room_change-1].state.ship.segment << ", no wall contacts" << std::endl;
        }
        // Independent instances, identical input/time/geometry. Case B
        // distinguishes reading the report from merely binding it. Case C
        // distinguishes binding the report from flight without diagnostics.
        for (unsigned target=1;target<=count;++target) {
            auto bound=new_corridor(scenario);
            const auto bound_report=descent::scene::ObserveShipMovement(bound);
            auto plain=new_corridor(scenario);
            for (unsigned n=1;n<=target;++n) {
                corridor_tick(bound,scenario,n);
                corridor_tick(plain,scenario,n);
            }
            const auto comparison=std::string(label)+", tick "+std::to_string(target);
            require(same(samples[target-1],read_corridor(bound,*bound_report)),
                    "bound prefix differs: "+comparison);
            require(same(samples[target-1].state,read(plain)),
                    "unbound prefix differs: "+comparison);
        }
        // Report-presence is a property of the lane, not zero totals in C.
        auto altered=samples.back(); ++altered.contacts;
        require(!same(altered,samples.back()),"contact mutation missed");
        altered=samples.back(); ++altered.rejected;
        require(!same(altered,samples.back()),"rejection mutation missed");
        // The report reset is a separate epoch; never infer that an event
        // disappeared simply because the accumulator was intentionally reset.
        observed.Reset();
        const auto reset=read_corridor(observed,*report);
        require(same(reset,initial),"corridor reset did not restore sampled start and zero totals");
        std::cout << label << ": " << count
                  << " bound and " << count << " unbound prefix comparisons, repeat-read, "
                  << "two report mutation controls and reset passed" << std::endl;
    }
}

} // namespace

int main()
{
    try {
        scheduler_controls();
        noninterference();
        corridor_noninterference();
        std::cout << "NATIVE TICK OBSERVER PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "NATIVE TICK OBSERVER FAIL: " << e.what() << '\n';
        return 1;
    }
}
