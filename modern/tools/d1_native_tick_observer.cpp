// Independent external research harness. Uses public Win64 interfaces only.
// No engine modifications, assets, renderer, sound, restore or file format.
#include "core/flight_simulation.h"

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
    std::cout << "NATIVE TICK OBSERVER PASS\n";
}
} // namespace

int main()
{
    try {
        scheduler_controls();
        noninterference();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "NATIVE TICK OBSERVER FAIL: " << e.what() << '\n';
        return 1;
    }
}
