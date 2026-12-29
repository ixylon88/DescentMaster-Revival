// Independent external research harness. Uses public Win64 interfaces only.
// No engine modifications, assets, renderer, audio playback or file format.
// The continuation cases exercise the public in-memory checkpoint only.
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
#include "collision_fixtures.h"
#include "scene/movement_report.h"
#include "app/wall_action_report.h"

#include <algorithm>
#include <array>
#include <utility>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <tuple>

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

using descent::physics::D1Doors;
using descent::physics::D1Collision;
using descent::physics::DoorDefinition;
using descent::physics::DoorSide;
using descent::physics::DoorStatus;
using descent::physics::DoorPhase;
using descent::physics::DoorSound;
using descent::physics::DoorwayPermissions;

constexpr unsigned door_count=420;

std::shared_ptr<D1Collision> door_world()
{
    collision_fixture::Corridor corridor(3);
    // Mark both faces of the same portal as walls. D1Doors owns passage.
    corridor.segments[0].walls[4]=corridor.segments[1].walls[5]=true;
    return corridor.Build();
}

DoorDefinition automatic_door(bool locked)
{
    const auto flags=static_cast<std::uint8_t>(locked ? 24 : 16);
    DoorDefinition definition{};
    definition.sides={DoorSide{0,4,flags,1},DoorSide{1,5,flags,1}};
    definition.duration=one;
    definition.frames=6;
    definition.open_sound=15;
    definition.close_sound=16;
    return definition;
}

FlightState door_start()
{
    FlightState start{};
    start.position={0,0,14*one};
    start.velocity={0,0,8*one};
    return start;
}

struct DoorRun {
    const std::shared_ptr<D1Collision> world;
    const std::shared_ptr<D1Doors> doors;
    FlightSimulation flight;
    std::shared_ptr<descent::scene::ShipMovementReport> movement;
    std::shared_ptr<descent::app::DoorActionReport> actions;

    DoorRun(bool locked, bool bind) : DoorRun(locked,bind,door_start()) {}

    DoorRun(bool locked, bool bind, FlightState start) :
        world(door_world()),
        doors(std::make_shared<D1Doors>(std::vector<DoorDefinition>{automatic_door(locked)},*world)),
        flight(start,{3*one,one/16,12*one,one/4,0},world,5*one,false,doors)
    {
        if (bind) {
            movement=descent::scene::ObserveShipMovement(flight);
            actions=descent::app::ObserveDoors(*doors);
        }
    }
};

struct DoorSample {
    Sample state;
    DoorStatus status;
    DoorwayPermissions permissions;
    std::size_t active;
    std::vector<DoorSound> cues;
};

struct DoorReportSample {
    std::uint64_t contacts, rejected, activations;
};

DoorSample read_door(const DoorRun& run)
{
    require(run.doors->Count()==1,"unexpected door count");
    return {read(run.flight),run.doors->Status(0),run.doors->Permissions(),
            run.doors->ActiveCount(),run.doors->Sounds()};
}

DoorReportSample read_door_report(const DoorRun& run)
{
    require(run.movement && run.actions,"no report is not a zero-valued report");
    return {run.movement->WallContacts(),run.movement->RejectedMoves(),run.actions->Activations()};
}

bool same(const DoorStatus& a,const DoorStatus& b)
{
    return a.phase==b.phase && a.flags==b.flags && a.time==b.time &&
           a.hit_points==b.hit_points && a.frame==b.frame && a.front==b.front;
}

bool same(const DoorSound& a,const DoorSound& b)
{
    return a.face.segment==b.face.segment && a.face.side==b.face.side &&
           a.face.flags==b.face.flags && a.face.keys==b.face.keys &&
           a.id==b.id && a.opening==b.opening;
}

bool same(const DoorSample& a,const DoorSample& b)
{
    if (!same(a.state,b.state) || !same(a.status,b.status) ||
        a.permissions!=b.permissions || a.active!=b.active || a.cues.size()!=b.cues.size()) return false;
    for (std::size_t i=0;i<a.cues.size();++i)
        if (!same(a.cues[i],b.cues[i])) return false;
    return true;
}

bool same(const DoorReportSample& a,const DoorReportSample& b)
{
    return a.contacts==b.contacts && a.rejected==b.rejected && a.activations==b.activations;
}

bool passable(const DoorSample& sample)
{
    require(sample.permissions.size()==3,"wrong permission table size");
    const bool front=sample.permissions[0][4], back=sample.permissions[1][5];
    require(front==back,"paired permissions differ in this ordinary door fixture");
    require(front==bool(sample.status.flags[0]&2) && back==bool(sample.status.flags[1]&2),
            "opened bit and permission disagree");
    return front;
}

void door_tick(DoorRun& run,unsigned n)
{
    FlightAxes input{};
    input.forward=n<=75;
    const auto before=run.flight.Ticks();
    run.flight.Advance(input,elapsed_at(n)-elapsed_at(n-1));
    require(before==n-1 && run.flight.Ticks()==n,"door: not exactly one tick");
}

void door_noninterference()
{
    for (const bool locked : {false,true}) {
        const std::string label=locked ? "locked" : "automatic";
        DoorRun observed(locked,true);
        const auto initial=read_door(observed);
        const auto initial_report=read_door_report(observed);
        auto previous=initial;
        auto previous_report=initial_report;
        std::array<DoorSample,door_count> states{};
        std::array<DoorReportSample,door_count> reports{};
        unsigned first_contact=0, opening=0, opens=0, crosses=0, waits=0;
        unsigned closing=0, close_cue=0, blocks=0, retires=0;
        const auto clip=one/6; // Independent fixed-point frame length, truncated.
        require(initial.status.phase[0]==DoorPhase::Closed && initial.status.phase[1]==DoorPhase::Closed &&
                !passable(initial) && !initial.active && initial.cues.empty() &&
                !initial_report.contacts && !initial_report.rejected && !initial_report.activations,
                "unexpected initial door state");
        for (unsigned n=1;n<=door_count;++n) {
            door_tick(observed,n);
            const auto sample=read_door(observed);
            const auto totals=read_door_report(observed);
            states[n-1]=sample;
            reports[n-1]=totals;
            require(same(sample,read_door(observed)) && same(totals,read_door_report(observed)),
                    "repeat read changed door observation");
            require(sample.state.time==Timestamp(n)*one/60,"door clock");
            require(totals.contacts>=previous_report.contacts && totals.activations>=previous_report.activations &&
                    !totals.rejected,"nonmonotone report or rejected flight");
            const bool clear=passable(sample), was_clear=passable(previous);
            if (!first_contact && totals.contacts>previous_report.contacts) first_contact=n;
            if (sample.status.phase[0]==DoorPhase::Opening && previous.status.phase[0]==DoorPhase::Closed) {
                require(!opening && sample.status.phase[1]==DoorPhase::Opening &&
                        sample.status.time==0 && !clear && sample.active==1 && totals.activations==1 &&
                        sample.cues.size()==1 && sample.cues[0].id==15 && sample.cues[0].opening,
                        "first activation must start a single opening at time zero");
                opening=n;
            }
            if (clear && !was_clear) {
                require(!opens && sample.status.phase[0]==DoorPhase::Opening &&
                        previous.status.time<4*clip && sample.status.time>=4*clip &&
                        previous.status.frame==3 && sample.status.frame==4,
                        "opening threshold mismatch");
                opens=n;
                std::cout << "door first passable: tick " << n << ", time "
                          << previous.status.time << " -> " << sample.status.time
                          << ", frame " << previous.status.frame << " -> " << sample.status.frame << std::endl;
            }
            if (sample.state.ship.segment!=previous.state.ship.segment) {
                require(!crosses && clear && previous.state.ship.segment==0 &&
                        sample.state.ship.segment==1,"unexpected segment crossing");
                crosses=n;
                std::cout << "door crosses: tick " << n << ", z "
                          << previous.state.ship.position[2] << " -> " << sample.state.ship.position[2] << std::endl;
            }
            if (sample.status.phase[0]==DoorPhase::Waiting && previous.status.phase[0]==DoorPhase::Opening) {
                require(!waits && sample.status.phase[1]==DoorPhase::Waiting && sample.status.frame==5 &&
                        clear && sample.status.time>=5*clip && sample.active==1,
                        "carried opening time missing");
                waits=n;
                std::cout << "door waiting: tick " << n << ", retained time " << sample.status.time << std::endl;
            }
            if (sample.status.phase[0]==DoorPhase::Closing && previous.status.phase[0]==DoorPhase::Waiting) {
                require(!closing && sample.status.phase[1]==DoorPhase::Waiting &&
                        sample.status.time==0 && previous.status.time<=5*one &&
                        previous.status.time+sample.state.time-previous.state.time>5*one &&
                        sample.cues.size()==1 && clear,"closing boundary or split phase mismatch");
                closing=n;
                std::cout << "door starts closing: tick " << n << ", previous time " << previous.status.time
                          << ", phase Closing/Waiting, no close cue yet" << std::endl;
            }
            if (sample.cues.size()>previous.cues.size() && sample.cues.size()==2) {
                require(!close_cue && closing && n==closing+1 &&
                        sample.status.phase[0]==DoorPhase::Closing && sample.status.phase[1]==DoorPhase::Closing &&
                        sample.cues[1].id==16 && !sample.cues[1].opening,
                        "closing cue or phase synchronization mismatch");
                close_cue=n;
            }
            if (!clear && was_clear) {
                require(!blocks && sample.status.phase[0]==DoorPhase::Closing &&
                        previous.status.time<3*clip && sample.status.time>=3*clip &&
                        previous.status.frame==3 && sample.status.frame==2,"closing threshold mismatch");
                blocks=n;
                std::cout << "door blocks again: tick " << n << ", time "
                          << previous.status.time << " -> " << sample.status.time
                          << ", frame " << previous.status.frame << " -> " << sample.status.frame << std::endl;
            }
            if (sample.status.phase[0]==DoorPhase::Closed && previous.status.phase[0]==DoorPhase::Closing) {
                require(!retires && sample.status.phase[1]==DoorPhase::Closed && !sample.active &&
                        sample.status.frame==0 && !clear,"door did not retire closed");
                retires=n;
                std::cout << "door retires: tick " << n << ", inactive time " << sample.status.time << std::endl;
            }
            if (locked)
                require(same(sample.status,initial.status) && sample.permissions==initial.permissions &&
                        sample.state.ship.segment==0 && !sample.active && sample.cues.empty() &&
                        !totals.activations,"locked contact changed door or admitted passage");
            previous=sample;
            previous_report=totals;
        }
        require(first_contact>0,"door was never challenged by a wall contact");
        if (!locked) {
            require(first_contact==opening && opening<opens && opens<=crosses && crosses<closing &&
                    opens<waits && waits<closing && closing<close_cue && close_cue<blocks &&
                    blocks<retires && retires<door_count && previous.status.phase[0]==DoorPhase::Closed &&
                    previous.state.ship.segment==1 && previous.cues.size()==2 && previous_report.activations==1,
                    "ordinary automatic door sequence not reached");
            for (const auto& cue : previous.cues)
                require(cue.face.segment==0 && cue.face.side==4 && cue.face.flags==16 && cue.face.keys==1,
                        "door cue owner or definition identity");
        } else {
            require(!opening && !opens && !crosses && !waits && !closing && !close_cue && !blocks && !retires,
                    "locked control reached an ordinary-door transition");
        }
        std::cout << label << ": first contact " << first_contact << ", opening " << opening
                  << ", passable " << opens << ", crossing " << crosses << ", waiting " << waits
                  << ", closing " << closing << ", cue " << close_cue << ", blocked " << blocks << ", retired " << retires
                  << ", contacts " << previous_report.contacts << ", activations " << previous_report.activations << std::endl;

        for (unsigned target=1;target<=door_count;++target) {
            DoorRun bound(locked,true),plain(locked,false);
            for (unsigned n=1;n<=target;++n) {
                door_tick(bound,n);
                door_tick(plain,n);
            }
            const auto comparison=label+", tick "+std::to_string(target);
            require(same(states[target-1],read_door(bound)) &&
                    same(reports[target-1],read_door_report(bound)),"bound door prefix differs: "+comparison);
            require(same(states[target-1],read_door(plain)),"unbound door prefix differs: "+comparison);
        }

        // Mutation of local projected values proves the comparator does not
        // ignore the owner fields. Never mutate engine memory or drain a cue.
        auto altered=previous;
        altered.status.phase[1]=DoorPhase::Opening;
        require(!same(altered,previous),"phase mutation missed");
        altered=previous; altered.status.flags[1]^=2;
        require(!same(altered,previous),"flag mutation missed");
        altered=previous; ++altered.status.time;
        require(!same(altered,previous),"time mutation missed");
        altered=previous; ++altered.status.frame;
        require(!same(altered,previous),"frame mutation missed");
        altered=previous; altered.status.front^=1;
        require(!same(altered,previous),"front mutation missed");
        altered=previous; ++altered.status.hit_points;
        require(!same(altered,previous),"hit point mutation missed");
        altered=previous; altered.permissions[1][5]=!altered.permissions[1][5];
        require(!same(altered,previous),"permission mutation missed");
        altered=previous; ++altered.active;
        require(!same(altered,previous),"active-count mutation missed");
        altered=previous; altered.cues.clear();
        if (!locked) {
            require(!same(altered,previous),"pending cue mutation missed");
            altered=previous; std::swap(altered.cues[0],altered.cues[1]);
            require(!same(altered,previous),"cue order mutation missed");
        } else {
            altered.cues.push_back({{0,4,24,1},15,true});
            require(!same(altered,previous),"spurious cue mutation missed");
        }
        auto altered_report=previous_report; ++altered_report.activations;
        require(!same(altered_report,previous_report),"activation mutation missed");
        altered_report=previous_report; ++altered_report.contacts;
        require(!same(altered_report,previous_report),"contact mutation missed");
        altered_report=previous_report; ++altered_report.rejected;
        require(!same(altered_report,previous_report),"rejection mutation missed");
        observed.flight.Reset();
        require(same(read_door(observed),initial) && same(read_door_report(observed),initial_report),
                "door reset did not restore initial sampled state, cues and report");
        std::cout << label << ": " << door_count << " bound and " << door_count
                  << " unbound prefix comparisons, repeat-read, "
                  << (locked ? 12 : 13) << " mutation controls and reset passed" << std::endl;
    }
}

enum class ClosingCase { EarlyObstruction, LateObstruction, ReverseFull, ReverseDrained };

bool reversal_case(ClosingCase scenario)
{
    return scenario==ClosingCase::ReverseFull || scenario==ClosingCase::ReverseDrained;
}

FlightState closing_start(ClosingCase scenario)
{
    FlightState start{};
    start.position={0,0,(reversal_case(scenario)?30:14)*one};
    start.segment=reversal_case(scenario)?1:0;
    return start;
}

void closing_setup(DoorRun& run)
{
    require(run.doors->Trigger(0,4),"fixture trigger not admitted");
}

void closing_tick(DoorRun& run,ClosingCase scenario,unsigned n)
{
    FlightAxes input{};
    if (reversal_case(scenario)) {
        if (n>=332 && n<=345) input.forward=-1;
        if (scenario==ClosingCase::ReverseDrained && n==60) run.doors->ClearSounds();
    } else {
        const unsigned pulse=scenario==ClosingCase::EarlyObstruction?100:304;
        if (n>=pulse && n<pulse+4) input.forward=1;
        if (n>=330 && n<336) input.forward=-1;
    }
    const auto before=run.flight.Ticks();
    run.flight.Advance(input,elapsed_at(n)-elapsed_at(n-1));
    require(before==n-1 && run.flight.Ticks()==n,"closing: not exactly one tick");
}

// Raw clock oracle, independent of the public door elapsed field.
constexpr Timestamp closing_clock(unsigned n) { return Timestamp(n)*one/60; }

struct ClosingMilestones {
    const char* label;
    unsigned freeze_first,freeze_last,cue,blocked,retired;
};

ClosingMilestones milestones(ClosingCase scenario)
{
    switch (scenario) {
        case ClosingCase::EarlyObstruction: return {"early obstruction",302,342,343,372,392};
        case ClosingCase::LateObstruction: return {"late obstruction",310,341,302,363,383};
        case ClosingCase::ReverseFull: return {"back contact/full cue queue",0,0,302,331,0};
        case ClosingCase::ReverseDrained: return {"back contact/drained cue queue",0,0,302,331,0};
    }
    throw std::logic_error("unknown closing fixture");
}

bool same_except_cues(DoorSample a,DoorSample b)
{
    a.cues.clear(); b.cues.clear(); // Local copies, not the native queue.
    return same(a,b);
}

bool expected_poke(const DoorSample& sample)
{
    // One planar portal z=20, radius five and raw plane tolerance 250.
    // The test ship stays in one of these two local segments.
    const auto z=sample.state.ship.position[2];
    return sample.state.ship.segment==0 ? z>15*one+250 : z<25*one-250;
}

void closing_oracle(const DoorRun& run,ClosingCase scenario,const ClosingMilestones& m,
                    unsigned n,const DoorSample& prev,const DoorSample& curr,
                    const DoorReportSample& previous_report,const DoorReportSample& report)
{
    const bool reverse=reversal_case(scenario);
    const int segment=reverse?1:0;
    require(curr.state.tick==n && curr.state.time==closing_clock(n) &&
            curr.state.ship.segment==segment && !report.rejected,"closing: clock, segment or rejection");
    require(curr.state.ship.position[0]==0 && curr.state.ship.position[1]==0,
            "closing: left axial geometry");
    const bool native_poke=run.world->SpherePokes(curr.state.ship.position,segment,reverse?5:4,5*one);
    require(native_poke==expected_poke(curr),"closing: independent planar obstruction predicate");
    const auto q=one/6;
    const auto t=closing_clock(n);
    auto elapsed=t;
    auto front=DoorPhase::Opening, back=front;
    int frame=static_cast<int>(t/q);
    bool clear=frame>3, active=true;
    unsigned owner=0;
    if (n>=50 && n<=300) {
        front=back=DoorPhase::Waiting; frame=5; clear=true;
    } else if (n>=301) {
        const auto cap=m.retired?std::min(n,m.retired):n;
        elapsed=closing_clock(cap)-closing_clock(301);
        if (m.freeze_first && n>=m.freeze_first)
            elapsed-=closing_clock(std::min(n,m.freeze_last))-closing_clock(m.freeze_first-1);
        frame=5-static_cast<int>(elapsed/q);
        front=DoorPhase::Closing;
        back=n<m.cue?DoorPhase::Waiting:DoorPhase::Closing;
        clear=frame>=3;
        if (m.retired && n>=m.retired) {
            front=back=DoorPhase::Closed; frame=0; active=false;
        }
        if (reverse && n>=345) {
            // Door advancement precedes the contact on tick 345.
            // Retain the current closing image on the contact tick; then
            // integrate the complementary clock on later opening ticks.
            const auto closed_time=closing_clock(345)-closing_clock(301);
            elapsed=one-closed_time+t-closing_clock(345);
            owner=1;
            frame=n==345?5-static_cast<int>(closed_time/q):static_cast<int>(elapsed/q);
            front=back=n>=379?DoorPhase::Waiting:DoorPhase::Opening;
            frame=std::min(frame,5);
            clear=frame>3;
        }
    }
    require(curr.status.phase[0]==front && curr.status.phase[1]==back &&
            curr.status.time==elapsed && curr.status.frame==frame &&
            curr.status.front==owner && curr.status.hit_points==0 &&
            curr.active==std::size_t(active) && passable(curr)==clear,
            "closing: independent phase/time/frame/permission/owner oracle at "+std::to_string(n));
    require(curr.status.flags[0]==(clear?18:16) && curr.status.flags[1]==(clear?18:16),
            "closing: flags");
    const unsigned contacts=reverse?(n>=346?2u:n>=345?1u:0u):0u;
    const unsigned activations=reverse && n>=345?2u:1u;
    require(report.contacts==contacts && report.activations==activations,
            "closing: reached wall contact and activation counts");
    // Only the pre-movement geometry can block this tick's closing owner.
    const bool was_closing=prev.status.phase[prev.status.front]==DoorPhase::Closing;
    const bool frozen=m.freeze_first && n>=m.freeze_first && n<=m.freeze_last;
    if (was_closing) {
        require(expected_poke(prev)==frozen,"closing: pre-movement predicate/interval");
        if (frozen) {
            require(same(prev.status,curr.status) && prev.permissions==curr.permissions &&
                    prev.active==curr.active && prev.cues.size()==curr.cues.size() &&
                    same(previous_report,report),"blocked closing changed owner or report");
            for (std::size_t i=0;i<prev.cues.size();++i)
                require(same(prev.cues[i],curr.cues[i]),"blocked closing changed a pending cue");
        }
    }
    const bool drained=scenario==ClosingCase::ReverseDrained;
    std::vector<DoorSound> expected;
    if (!drained || n<60) expected.push_back({{0,4,16,1},15,true});
    if (n>=m.cue) expected.push_back({{0,4,16,1},16,false});
    if (drained && n>=345) expected.push_back({{1,5,16,1},15,true});
    require(curr.cues.size()==expected.size(),"closing: bounded cue count");
    for (std::size_t i=0;i<expected.size();++i)
        require(same(curr.cues[i],expected[i]),"closing: ordered cue identity");
}

void closing_noninterference()
{
    std::vector<DoorSample> full_queue_states;
    std::vector<DoorReportSample> full_queue_reports;
    for (const auto scenario : {ClosingCase::EarlyObstruction, ClosingCase::LateObstruction,
                                ClosingCase::ReverseFull, ClosingCase::ReverseDrained}) {
        const auto m=milestones(scenario);
        DoorRun run(false,true,closing_start(scenario));
        const auto initial=read_door(run);
        const auto initial_report=read_door_report(run);
        closing_setup(run);
        auto prev=read_door(run); auto pr=read_door_report(run);
        require(prev.active==1 && prev.status.time==0 && prev.status.phase[0]==DoorPhase::Opening &&
                prev.status.phase[1]==DoorPhase::Opening && !passable(prev) &&
                prev.cues.size()==1 && pr.activations==1 && !pr.contacts && !pr.rejected,
                "closing: trigger setup");
        std::vector<DoorSample> states;
        std::vector<DoorReportSample> reports;
        unsigned frozen_count=0, poke_entry=0,poke_exit=0;
        for (unsigned n=1;n<=door_count;++n) {
            closing_tick(run,scenario,n);
            const auto curr=read_door(run); const auto r=read_door_report(run);
            require(same(curr,read_door(run)) && same(r,read_door_report(run)),
                    "closing: repeat read");
            closing_oracle(run,scenario,m,n,prev,curr,pr,r);
            if (m.freeze_first && n>=m.freeze_first && n<=m.freeze_last) ++frozen_count;
            if (expected_poke(curr) && !expected_poke(prev)) {
                require(!poke_entry,"multiple obstruction entries"); poke_entry=n;
            }
            if (!expected_poke(curr) && expected_poke(prev)) {
                require(!poke_exit,"multiple obstruction exits"); poke_exit=n;
            }
            if (scenario==ClosingCase::ReverseDrained) {
                require(same_except_cues(curr,full_queue_states.at(n-1)) &&
                        same(r,full_queue_reports.at(n-1)),"cue consumption changed other projected state");
            }
            if (n==301 || n==m.freeze_first || n==m.freeze_last || n==m.cue ||
                    n==m.blocked || n==m.retired || (reversal_case(scenario) && (n==345 || n==369 || n==379))) {
                std::cout<<m.label<<" tick "<<n<<" raw time "<<curr.status.time
                         <<" previous "<<prev.status.time<<" raw z "<<curr.state.ship.position[2]
                         <<" phase "<<int(curr.status.phase[0])<<"/"<<int(curr.status.phase[1])
                         <<" frame "<<curr.status.frame<<" front "<<curr.status.front
                         <<" permission "<<passable(curr)<<" cues "<<curr.cues.size()
                         <<" contacts "<<r.contacts<<" activations "<<r.activations<<std::endl;
            }
            states.push_back(curr); reports.push_back(r); prev=curr; pr=r;
        }
        if (m.freeze_first) {
            require(frozen_count==m.freeze_last-m.freeze_first+1 && poke_entry>0 &&
                    poke_exit==m.freeze_last && poke_entry<m.freeze_first &&
                    !pr.contacts && pr.activations==1 && !prev.active,
                    "obstruction interval or actual retirement not reached");
            if (scenario==ClosingCase::EarlyObstruction) require(poke_entry<301,"early entry not reached");
            else require(poke_entry+1==m.freeze_first && states[m.freeze_first-1].status.time>0,
                         "mid-close entry not reached");
        } else {
            require(!poke_entry && !poke_exit && !frozen_count && pr.contacts==2 &&
                    pr.activations==2 && prev.active==1,"reversal without obstruction not reached");
        }
        for (unsigned target=1;target<=door_count;++target) {
            DoorRun bound(false,true,closing_start(scenario)), plain(false,false,closing_start(scenario));
            closing_setup(bound); closing_setup(plain);
            for (unsigned n=1;n<=target;++n) {
                closing_tick(bound,scenario,n); closing_tick(plain,scenario,n);
            }
            require(same(states[target-1],read_door(bound)) &&
                    same(reports[target-1],read_door_report(bound)) &&
                    same(states[target-1],read_door(plain)),
                    std::string(m.label)+": independent prefix differs at "+std::to_string(target));
        }
        if (scenario==ClosingCase::ReverseFull) {
            full_queue_states=states; full_queue_reports=reports;
        }
        run.flight.Reset();
        require(same(initial,read_door(run)) && same(initial_report,read_door_report(run)),
                "closing: public reset did not restore pre-trigger epoch");
        std::cout<<m.label<<": "<<frozen_count<<" frozen ticks, poke entry "<<poke_entry
                 <<", exit "<<poke_exit<<", "<<door_count<<" bound and "<<door_count
                 <<" unbound prefix comparisons, repeat-read and reset passed"<<std::endl;
    }
}

// Three ordinary, independent doors, never a linked multi-part door.
using DoorOrder = std::array<unsigned,3>;
constexpr unsigned multi_ticks=420;

std::shared_ptr<D1Collision> multi_world(bool distant=false)
{
    collision_fixture::Corridor corridor(4);
    for (unsigned id=0;id<3;++id)
        corridor.segments[id].walls[4]=corridor.segments[id+1].walls[5]=true;
    if (distant) for (auto& vertex:corridor.vertices) vertex[2]*=3;
    return corridor.Build();
}

std::vector<DoorDefinition> multi_definitions(bool mixed)
{
    std::vector<DoorDefinition> result;
    for (unsigned id=0;id<3;++id) {
        auto def=automatic_door(false);
        def.sides={DoorSide{static_cast<int>(id),4,16,1},
                   DoorSide{static_cast<int>(id+1),5,16,1}};
        def.duration=mixed && id!=1?2*one:one;
        def.open_sound=15+2*static_cast<int>(id);
        def.close_sound=def.open_sound+1;
        result.push_back(def);
    }
    return result;
}

// The synthetic guard has no weapon or animation resource. It can execute
// normal awareness/decision code, but cannot move or fire in this fixture.
enum class RobotFixture {
    None, Near, NearBoundary, Distant, Disabled,
    NormalRoute, StationRoute, NormalIsolated, StationIsolated,
    FireClear, FireZero, FireBlocked, FirePortalNear, FirePortalFar, FireDisabled
};
bool fire_fixture(RobotFixture fixture)
{
    return fixture==RobotFixture::FireClear || fixture==RobotFixture::FireZero ||
           fixture==RobotFixture::FireBlocked || fixture==RobotFixture::FirePortalNear ||
           fixture==RobotFixture::FirePortalFar || fixture==RobotFixture::FireDisabled;
}
bool fire_portal(RobotFixture fixture)
{
    return fixture==RobotFixture::FirePortalNear || fixture==RobotFixture::FirePortalFar;
}
descent::math::FixedVector fire_mount(RobotFixture fixture,unsigned gun)
{
    if (fixture==RobotFixture::FireBlocked && !gun) return {21*one,0,2*one};
    if (fixture==RobotFixture::FirePortalFar) return {0,0,(21+static_cast<int>(gun))*one};
    return {0,0,(2+2*static_cast<int>(gun))*one};
}
bool path_fixture(RobotFixture fixture)
{
    return fixture==RobotFixture::NormalRoute || fixture==RobotFixture::StationRoute ||
           fixture==RobotFixture::NormalIsolated || fixture==RobotFixture::StationIsolated;
}
bool route_fixture(RobotFixture fixture)
{
    return fixture==RobotFixture::NormalRoute || fixture==RobotFixture::StationRoute;
}
bool station_fixture(RobotFixture fixture)
{
    return fixture==RobotFixture::StationRoute || fixture==RobotFixture::StationIsolated;
}
using namespace descent::gameplay;

FlightState robot_pilot(RobotFixture fixture)
{
    FlightState ship{};
    ship.segment=route_fixture(fixture)?2:1;
    ship.position={0,0,(fixture==RobotFixture::Distant?120:40*ship.segment)*one};
    if (fire_fixture(fixture) && !fire_portal(fixture)) {
        ship.segment=0; ship.position={0,0,(fixture==RobotFixture::FireZero?12:13)*one};
    }
    return ship;
}

enum class ContactCase { None, Direct, Persistent, Wall, Expiry, BeforeZero };

std::shared_ptr<D1Laser> guard_laser(RobotFixture fixture,
    const std::shared_ptr<D1Collision>& world,const std::shared_ptr<D1Doors>& doors,
    const std::shared_ptr<D1Pickups>& pickups,unsigned slot,ContactCase contact=ContactCase::None)
{
    if (fixture==RobotFixture::None) return {};
    LaserDefinition definition;
    definition.wait=one/4; definition.radius=one/4; definition.length=one;
    definition.lifetime=one; definition.speed.fill(20*one);
    if (contact==ContactCase::Wall) {
        definition.impact_clip=4; definition.impact_size=one;
        definition.strength.fill(one);
    }
    std::array<LaserDefinition,4> definitions;
    definitions.fill(definition);
    auto laser=std::make_shared<D1Laser>(definitions,std::array<descent::math::FixedVector,8>{},world,pickups,doors,fire_fixture(fixture)?4:1);
    HomingRobot guard;
    guard.segment=route_fixture(fixture)?1:0; guard.position=world->Center(guard.segment);
    guard.radius=2*one; guard.strength=100*one;
    guard.death_clip=0; guard.death_time=one/2;
    guard.behavior=path_fixture(fixture)?
        (station_fixture(fixture)?RobotBehavior::Station:RobotBehavior::Normal):RobotBehavior::Still;
    if (station_fixture(fixture)) guard.station_segment=guard.segment;
    RobotSkill skill; skill.turn_time=one;
    // At 120 units use the strict FOV boundary to isolate nonurgent
    // geometric observations (visibility 1) from acquisition/urgency.
    skill.field_of_view=(fixture==RobotFixture::Distant || fixture==RobotFixture::NearBoundary)?one:one/2;
    RobotWeapons weapons;
    if (fire_fixture(fixture)) {
        if (!fire_portal(fixture)) guard.position[2]=(fixture==RobotFixture::FireZero?-2:-1)*one;
        skill.firing_wait=one/2; skill.burst=3;
        auto mount=std::make_shared<RobotGuns>();
        mount->count=2; mount->weapon=0;
        for (unsigned gun=0;gun<2;++gun) mount->points[gun]=fire_mount(fixture,gun);
        guard.guns=mount;
        RobotWeapon weapon;
        weapon.projectile=definition;
        weapon.projectile.speed.fill(2*one);
        weapon.projectile.strength.fill(one);
        weapon.projectile.lifetime=one/16;
        if (contact==ContactCase::Direct || contact==ContactCase::Persistent) {
            skill.burst=1; skill.firing_wait=2*one;
            weapon.projectile.speed.fill(40*one); weapon.projectile.lifetime=one;
            weapon.persistent=contact==ContactCase::Persistent;
        }
        if (contact==ContactCase::Expiry || contact==ContactCase::BeforeZero) {
            skill.burst=1; skill.firing_wait=2*one;
            weapon.projectile.lifetime=one/60-(contact==ContactCase::BeforeZero?1:0);
            weapon.projectile.impact_clip=4; weapon.projectile.impact_size=one;
            weapon.projectile.damage_radius=one/8;
        }
        weapon.flash_clip=3; weapon.flash_size=one;
        weapons.emplace(0,weapon);
    }
    guard.skills.fill(skill);
    HomingTargets targets(slot+1);
    targets[slot]=guard;
    laser->BindRobots(std::move(targets),std::move(weapons));
    laser->SetRobotControls({fixture!=RobotFixture::Disabled,
        fire_fixture(fixture) && fixture!=RobotFixture::FireDisabled,nullptr});
    return laser;
}

struct MultiDoorRun {
    const std::shared_ptr<D1Collision> world;
    const std::shared_ptr<D1Doors> doors;
    const std::shared_ptr<D1Pickups> pickups;
    const std::shared_ptr<D1Laser> laser;
    FlightSimulation flight;
    std::shared_ptr<descent::scene::ShipMovementReport> movement;
    std::shared_ptr<descent::app::DoorActionReport> actions;

    MultiDoorRun(bool mixed,bool bind,FlightState start={},RobotFixture fixture=RobotFixture::None,unsigned slot=0,ContactCase contact=ContactCase::None) :
        world(multi_world(fixture==RobotFixture::Distant)),
        doors(std::make_shared<D1Doors>(multi_definitions(mixed),*world)),
        pickups(fixture==RobotFixture::None?nullptr:std::make_shared<D1Pickups>(std::vector<PickupDefinition>{})),
        laser(guard_laser(fixture,world,doors,pickups,slot,contact)),
        flight(start, {3*one,one/16,12*one,one/4,0}, world,5*one,false,doors,
               nullptr,nullptr,nullptr,pickups,laser)
    {
        if (bind) {
            movement=descent::scene::ObserveShipMovement(flight);
            actions=descent::app::ObserveDoors(*doors);
        }
    }

    void setup(const DoorOrder& order)
    {
        for (const auto id:order)
            require(doors->Trigger(static_cast<int>(id),4),"multi-door setup failed");
    }

    void tick(unsigned n, FlightAxes axes={})
    {
        // Explicit common presentation-queue intervention, not observation.
        // Clear all previous opening/closing events before comparing projections.
        if (n==330) doors->ClearSounds();
        const auto before=flight.Ticks();
        flight.Advance(axes,elapsed_at(n)-elapsed_at(n-1));
        require(before==n-1 && flight.Ticks()==n,"multi: not exactly one tick");
    }

    DoorReportSample report() const
    {
        require(movement && actions,"multi: report not bound");
        return {movement->WallContacts(),movement->RejectedMoves(),actions->Activations()};
    }
};

struct MultiDoorSample {
    Sample state;
    std::array<DoorStatus,3> status;
    DoorwayPermissions permissions;
    std::size_t active;
    std::vector<DoorSound> cues;
};

MultiDoorSample read_multi(const MultiDoorRun& run)
{
    require(run.doors->Count()==3,"multi: unexpected door count");
    return {read(run.flight),{run.doors->Status(0),run.doors->Status(1),run.doors->Status(2)},
            run.doors->Permissions(),run.doors->ActiveCount(),run.doors->Sounds()};
}

bool same(const MultiDoorSample& a,const MultiDoorSample& b)
{
    if (!same(a.state,b.state) || a.permissions!=b.permissions ||
        a.active!=b.active || a.cues.size()!=b.cues.size()) return false;
    for (unsigned id=0;id<3;++id) if (!same(a.status[id],b.status[id])) return false;
    for (std::size_t i=0;i<a.cues.size();++i) if (!same(a.cues[i],b.cues[i])) return false;
    return true;
}

struct MultiCase {
    const char* name;
    bool mixed;
    DoorOrder order;
    std::array<unsigned,3> retire; // Stable definition identities A, B, C.
    std::array<std::array<unsigned,2>,3> skip;

    bool skipped(unsigned id,unsigned n) const
    {
        return skip[id][0]==n || skip[id][1]==n;
    }
};

MultiCase equal_case(const DoorOrder& order)
{
    MultiCase result{"equal",false,order,{351,351,351},{}};
    result.retire[order[1]]=352;
    result.skip[order[1]][0]=351;
    return result;
}

std::string multi_label(const MultiCase& c)
{
    std::string label=c.name;
    for (const auto id:c.order) label+=static_cast<char>('A'+id);
    return label;
}

// Per-door arithmetic oracle with explicit expected missed ticks. It does
// not implement the production active vector or a compaction algorithm.
void multi_oracle(const MultiCase& c,unsigned n,const MultiDoorSample& sample,
                  const DoorReportSample& report,const Sample& initial)
{
    require(sample.state.tick==n && sample.state.time==closing_clock(n) &&
            sample.state.ship.position==initial.ship.position &&
            sample.state.ship.velocity==initial.ship.velocity &&
            sample.state.ship.orientation==initial.ship.orientation &&
            sample.state.ship.rotational_velocity==initial.ship.rotational_velocity &&
            sample.state.ship.turnroll==initial.ship.turnroll &&
            sample.state.ship.segment==initial.ship.segment,
            "multi: unexpected clock or ship movement");
    require(report.contacts==0 && report.rejected==0 && report.activations==3,
            "multi: unexpected contact or activation total");
    DoorwayPermissions expected_permissions(4);
    std::size_t active=0;
    for (unsigned id=0;id<3;++id) {
        const auto q=(c.mixed && id!=1?2*one:one)/6;
        auto elapsed=closing_clock(n);
        auto front=DoorPhase::Opening, back=front;
        int frame=static_cast<int>(elapsed/q);
        bool clear=frame>3, live=true;
        if (frame>=5) { front=back=DoorPhase::Waiting; frame=5; }
        if (n>=301) {
            const auto capped=std::min(n,c.retire[id]);
            elapsed=closing_clock(capped)-closing_clock(301);
            for (const auto skipped:c.skip[id])
                if (skipped && capped>=skipped)
                    elapsed-=closing_clock(skipped)-closing_clock(skipped-1);
            frame=5-static_cast<int>(elapsed/q);
            front=DoorPhase::Closing;
            back=n==301?DoorPhase::Waiting:DoorPhase::Closing;
            clear=frame>=3;
            if (n>=c.retire[id]) {
                require(frame<=0,"multi: oracle retirement threshold");
                front=back=DoorPhase::Closed; frame=0; live=false;
            } else require(frame>0,"multi: oracle early retirement");
        }
        const auto& status=sample.status[id];
        require(status.time==elapsed && status.phase[0]==front && status.phase[1]==back &&
                status.frame==frame && status.front==0 && status.hit_points==0 &&
                status.flags[0]==(clear?18:16) && status.flags[1]==(clear?18:16),
                multi_label(c)+": per-door arithmetic differs at "+std::to_string(n)+
                " door "+std::to_string(id));
        expected_permissions[id][4]=expected_permissions[id+1][5]=clear;
        active+=live?1u:0u;
    }
    require(sample.active==active && sample.permissions==expected_permissions,
            "multi: active count or full permission table");
    std::vector<DoorSound> expected;
    if (n<330) {
        for (const auto id:c.order)
            expected.push_back({{static_cast<int>(id),4,16,1},15+2*static_cast<int>(id),true});
        if (n>=302)
            for (const auto id:c.order)
                expected.push_back({{static_cast<int>(id),4,16,1},16+2*static_cast<int>(id),false});
    }
    require(sample.cues.size()==expected.size(),"multi: unexpected cue count");
    for (std::size_t i=0;i<expected.size();++i)
        require(same(sample.cues[i],expected[i]),"multi: activation-order cue identity");
}

void multi_print(const MultiCase& c,unsigned n,const MultiDoorSample& sample)
{
    std::cout<<multi_label(c)<<" tick "<<n<<" raw times";
    for (const auto& status:sample.status) std::cout<<" "<<status.time;
    std::cout<<" frames";
    for (const auto& status:sample.status) std::cout<<" "<<status.frame;
    std::cout<<" active "<<sample.active<<" permission ";
    for (unsigned id=0;id<3;++id) std::cout<<sample.permissions[id][4];
    std::cout<<std::endl;
}

using descent::physics::HitType;
using descent::physics::WallHit;
using descent::physics::CollisionObject;
using descent::math::FixedVector;

struct PortalQuery {
    WallHit point, sphere;
    bool object, robot, reactor;
    std::vector<int> path;
};

using PortalQueries = std::array<PortalQuery,6>;

bool same(const WallHit& a,const WallHit& b)
{
    return a.type==b.type && a.position==b.position && a.normal==b.normal &&
           a.segment==b.segment && a.side_segment==b.side_segment &&
           a.side==b.side && a.object==b.object;
}

bool same(const PortalQueries& a,const PortalQueries& b)
{
    for (unsigned i=0;i<a.size();++i)
        if (!same(a[i].point,b[i].point) || !same(a[i].sphere,b[i].sphere) ||
            a[i].object!=b[i].object || a[i].robot!=b[i].robot ||
            a[i].reactor!=b[i].reactor || a[i].path!=b[i].path) return false;
    return true;
}

PortalQueries read_portals(const MultiDoorRun& run)
{
    PortalQueries result;
    for (unsigned id=0;id<3;++id) {
        for (unsigned reverse=0;reverse<2;++reverse) {
            const int from=static_cast<int>(id+reverse);
            const int to=static_cast<int>(id+1-reverse);
            const auto start=run.world->Center(from), target=run.world->Center(to);
            const auto* masks=&run.doors->Permissions();
            const std::vector<CollisionObject> contacts{{target,5*one,to,true}};
            auto& out=result[2*id+reverse];
            out.point=run.world->TraceSight(start,from,target,masks);
            out.object=run.world->ObjectVisible(start,from,target,masks,nullptr);
            out.robot=run.world->RobotSight(start,from,target,contacts,false,masks,nullptr);
            out.reactor=run.world->ReactorSight(start,from,target,contacts,masks,nullptr);
            out.sphere=run.world->Sweep(start,from,target,5*one,masks,&out.path);
        }
    }
    return result;
}

void portal_oracle(const MultiDoorSample& sample,const PortalQueries& q)
{
    // The full sample mask was independently calculated by multi_oracle.
    // Axis-aligned adjacent-room centers isolate exactly one reciprocal
    // doorway; no texture/transwall adapter, other objects, or AI scheduling.
    for (unsigned id=0;id<3;++id) {
        const auto plane=(20+40*static_cast<int>(id))*one;
        const bool open=sample.permissions[id][4];
        for (unsigned reverse=0;reverse<2;++reverse) {
            const int from=static_cast<int>(id+reverse),to=static_cast<int>(id+1-reverse);
            const int side=reverse?5:4;
            const auto& out=q[2*id+reverse];
            const auto target=FixedVector{0,0,40*to*one};
            const auto normal=FixedVector{0,0,reverse?one:-one};
            require(out.object==open && out.robot==open && out.reactor==open,
                    "portal: actual object/robot/reactor queries disagree");
            if (open) {
                require(out.point.type==HitType::None && out.sphere.type==HitType::None &&
                        out.point.position==target && out.sphere.position==target &&
                        out.point.segment==to && out.sphere.segment==to &&
                        out.path==std::vector<int>{from,to},"portal: reached open target/path");
            } else {
                require(out.point.type==HitType::Wall && out.sphere.type==HitType::Wall &&
                        out.point.position==FixedVector{0,0,plane} &&
                        out.sphere.position==FixedVector{0,0,plane+(reverse?5*one:-5*one)} &&
                        out.point.normal==normal && out.sphere.normal==normal &&
                        out.point.segment==from && out.sphere.segment==from &&
                        out.point.side_segment==from && out.sphere.side_segment==from &&
                        out.point.side==side && out.sphere.side==side &&
                        out.path==std::vector<int>{from},"portal: blocked plane/radius/path");
            }
        }
    }
}

void portal_print(const MultiCase& c,unsigned n,const PortalQueries& q)
{
    std::cout<<multi_label(c)<<" portal tick "<<n;
    for (unsigned id=0;id<3;++id) {
        const auto& out=q[2*id];
        std::cout<<" "<<static_cast<char>('A'+id)<<":"
                 <<(out.point.type==HitType::None?"clear":"wall")<<"/"
                 <<out.object<<out.robot<<out.reactor<<"/sphere-z="<<out.sphere.position[2];
    }
    std::cout<<std::endl;
}

void multi_noninterference()
{
    std::vector<MultiCase> cases;
    DoorOrder order{0,1,2};
    do { cases.push_back(equal_case(order)); }
    while (std::next_permutation(order.begin(),order.end()));
    // Short B completes first. Place it at index 0, 1 and 2, respectively.
    cases.push_back({"mixed-",true,{1,0,2},{402,351,401},{{{351,0},{0,0},{0,0}}}});
    cases.push_back({"mixed-",true,{0,1,2},{401,351,403},{{{0,0},{0,0},{351,401}}}});
    cases.push_back({"mixed-",true,{0,2,1},{401,351,402},{{{0,0},{0,0},{401,0}}}});
    std::vector<MultiDoorSample> equal_reference;
    std::vector<DoorReportSample> equal_reports;
    std::vector<MultiDoorSample> mixed_reference;
    std::vector<DoorReportSample> mixed_reports;
    std::array<unsigned,3> middle_outcomes{};
    unsigned shared_prefix=0, shared_reports=0, mixed_shared=0, mixed_masks=0;
    for (const auto& c:cases) {
        MultiDoorRun run(c.mixed,true);
        const auto initial=read_multi(run);
        const auto initial_report=run.report();
        run.setup(c.order);
        auto prev=read_multi(run);
        require(prev.active==3 && run.report().activations==3,"multi: setup not reached");
        std::vector<MultiDoorSample> samples;
        std::vector<DoorReportSample> reports;
        std::vector<PortalQueries> queries;
        for (unsigned n=1;n<=multi_ticks;++n) {
            run.tick(n);
            const auto sample=read_multi(run);
            const auto report=run.report();
            require(same(sample,read_multi(run)) && same(report,run.report()),"multi: repeat read");
            multi_oracle(c,n,sample,report,initial.state);
            if (c.mixed) {
                const auto q=read_portals(run);
                portal_oracle(sample,q);
                require(same(q,read_portals(run)) && same(sample,read_multi(run)) &&
                        same(report,run.report()),"portal: query changed projection or result");
                if (n==360 || n==361 || n==362) portal_print(c,n,q);
                if (n==361 && c.order==DoorOrder{1,0,2}) {
                    auto altered=q; altered[0].point.type=HitType::Invalid;
                    require(!same(altered,q),"portal: missed point hit type");
                    altered=q; ++altered[0].sphere.position[2];
                    require(!same(altered,q),"portal: missed sphere hit position");
                    altered=q; altered[0].object=!altered[0].object;
                    require(!same(altered,q),"portal: missed object sight");
                    altered=q; altered[0].robot=!altered[0].robot;
                    require(!same(altered,q),"portal: missed robot sight");
                    altered=q; altered[0].reactor=!altered[0].reactor;
                    require(!same(altered,q),"portal: missed reactor sight");
                    altered=q; altered[0].path.clear();
                    require(!same(altered,q),"portal: missed movement path");
                    altered=q; ++altered[1].point.segment;
                    require(!same(altered,q),"portal: missed reverse query");
                }
                queries.push_back(q);
            }
            for (unsigned id=0;id<3;++id) {
                if (c.skipped(id,n)) {
                    require(same(sample.status[id],prev.status[id]) &&
                            sample.permissions[id][4]==prev.permissions[id][4],
                            "multi: missed tick did not retain status");
                }
            }
            if (!c.mixed && !equal_reference.empty()) {
                // All six insertion permutations have the same complete
                // observed state before the next dispatch; not merely the
                // same multiset of statuses or the same count.
                if (n>=330 && n<=350) {
                    require(same(sample,equal_reference[n-1]) &&
                            same(report,equal_reports[n-1]),"multi: projected histories not equal");
                    ++shared_prefix; ++shared_reports;
                }
                if (n==351) {
                    const bool same_middle=c.order[1]==1; // ABC reference
                    require(same(sample,equal_reference[n-1])==same_middle &&
                            same(report,equal_reports[n-1]),"multi: successor identity not observable");
                }
                if (n>=352)
                    require(same(sample,equal_reference[n-1]) &&
                            same(report,equal_reports[n-1]),"multi: equal cases did not reconverge");
            }
            if (c.mixed && !mixed_reference.empty()) {
                if (n>=330 && n<=350) {
                    require(same(sample,mixed_reference[n-1]) &&
                            same(report,mixed_reports[n-1]),"multi: mixed input histories not projection-equal");
                    ++mixed_shared;
                }
                if (n==361) {
                    require(sample.permissions!=mixed_reference[n-1].permissions &&
                            same(report,mixed_reports[n-1]),"multi: missed tick did not change permission");
                    ++mixed_masks;
                }
            }
            if (!c.mixed && n==351) {
                const auto skipped=c.order[1];
                require(sample.active==1 && sample.status[skipped].phase[0]==DoorPhase::Closing,
                        "multi: wrong surviving door");
                ++middle_outcomes[skipped];
            }
            if (n==350 || n==351 || n==352 ||
                (c.mixed && (n==361 || n==362 || n==400 || n==401 || n==402 || n==403)))
                multi_print(c,n,sample);
            samples.push_back(sample); reports.push_back(report);
            prev=sample;
        }
        for (unsigned target=1;target<=multi_ticks;++target) {
            MultiDoorRun bound(c.mixed,true),plain(c.mixed,false);
            bound.setup(c.order); plain.setup(c.order);
            for (unsigned n=1;n<=target;++n) { bound.tick(n); plain.tick(n); }
            require(same(samples[target-1],read_multi(bound)) &&
                    same(reports[target-1],bound.report()) &&
                    same(samples[target-1],read_multi(plain)),
                    multi_label(c)+": independent prefix differs at "+std::to_string(target));
            if (c.mixed)
                require(same(queries[target-1],read_portals(bound)) &&
                        same(queries[target-1],read_portals(plain)),
                        "portal: independent endpoint query mismatch");
        }
        if (equal_reference.empty()) {
            equal_reference=samples; equal_reports=reports;
            // Deliberately mutate only local samples, not the native run.
            auto changed=samples[350];
            std::swap(changed.status[0],changed.status[1]);
            require(!same(changed,samples[350]),"multi: comparator lost stable door identity");
            changed=samples[350]; ++changed.status[2].time;
            require(!same(changed,samples[350]),"multi: comparator missed third-door timer");
            changed=samples[350]; changed.permissions[2][4]=!changed.permissions[2][4];
            require(!same(changed,samples[350]),"multi: comparator missed later portal");
            changed=samples[350]; ++changed.active;
            require(!same(changed,samples[350]),"multi: comparator missed active count");
            changed=samples[301]; std::swap(changed.cues[0],changed.cues[2]);
            require(!same(changed,samples[301]),"multi: comparator missed cue order");
        }
        if (c.mixed && mixed_reference.empty()) {
            mixed_reference=samples; mixed_reports=reports;
        }
        run.flight.Reset();
        require(same(initial,read_multi(run)) && same(initial_report,run.report()),
                "multi: reset did not return to pre-trigger state");
        std::cout<<multi_label(c)<<": "<<multi_ticks<<" bound and "<<multi_ticks
                 <<" unbound prefix comparisons, repeat-read and reset passed"<<std::endl;
    }
    require(middle_outcomes==std::array<unsigned,3>{2,2,2} &&
            shared_prefix==105 && shared_reports==105 && mixed_shared==42 && mixed_masks==2,
            "multi: missing permutation control");
    std::cout<<"portal: 2520 directed-query-set prefix comparisons, seven local mutations passed"<<std::endl;
    std::cout<<"multi: six equal permutations, three middle identities; "<<shared_prefix
             <<" matching cross-history state/report endpoints before divergence; "<<mixed_shared
             <<" matching mixed endpoints, "<<mixed_masks
             <<" different mixed masks at tick 361; five mutations passed"<<std::endl;
}

void moving_portal_consumers()
{
    const std::array<DoorOrder,3> orders{{{1,0,2},{0,1,2},{0,2,1}}};
    FlightState start{};
    // Start just shy of the radius-offset wall; no overlap during door advance.
    start.position={0,0,15*one-256};
    constexpr unsigned end_tick=362;
    for (const auto& order:orders) {
        MultiDoorRun run(true,true,start);
        const auto initial=read_multi(run);
        const auto initial_report=run.report();
        run.setup(order);
        const auto label=std::string{char('A'+order[0]),char('A'+order[1]),char('A'+order[2])};
        std::vector<MultiDoorSample> samples;
        std::vector<DoorReportSample> reports;
        for (unsigned n=1;n<=end_tick;++n) {
            FlightAxes axes{};
            if (n==361) axes.forward=1;
            run.tick(n,axes);
            const auto sample=read_multi(run);
            const auto report=run.report();
            require(same(sample,read_multi(run)) && same(report,run.report()),"move: repeat read");
            if (n<=360) {
                require(sample.state.ship.position==start.position &&
                        sample.state.ship.velocity==start.velocity && !report.contacts &&
                        !report.rejected && report.activations==3 &&
                        !run.world->SpherePokes(sample.state.ship.position,0,4,5*one),
                        "move: early motion/contact or obstruction");
            }
            if (n==361 || n==362)
                require(run.world->SpherePokes(sample.state.ship.position,0,4,5*one)==(order[0]==1),
                        "move: actual post-movement obstruction predicate");
            if (n>=360)
                std::cout<<"moving "<<label<<" tick "<<n<<" z "<<sample.state.ship.position[2]
                         <<" vz "<<sample.state.ship.velocity[2]<<" A-time "<<sample.status[0].time
                         <<" A-phase "<<static_cast<int>(sample.status[0].phase[0])
                         <<" A-permission "<<sample.permissions[0][4]<<" contacts "<<report.contacts
                         <<" rejected "<<report.rejected<<" activations "<<report.activations<<std::endl;
            samples.push_back(sample); reports.push_back(report);
        }
        const auto& hit=samples[360]; const auto& next=samples[361];
        const auto report=reports[360], next_report=reports[361];
        require(hit.state.ship.segment==0 && next.state.ship.segment==0 &&
                hit.active==2 && next.active==2 && !report.rejected && !next_report.rejected,
                "move: unexpected segment/rejection/active count");
        if (order[0]==1) {
            require(hit.permissions[0][4] && hit.permissions[1][5] &&
                    hit.state.ship.position[2]==987150 && hit.state.ship.velocity[2]==262023 &&
                    hit.status[0].time==64444 && hit.status[0].frame==3 &&
                    hit.status[0].phase[0]==DoorPhase::Closing &&
                    report.contacts==0 && report.activations==3 && hit.cues.empty(),
                    "move: reached clear radius-offset boundary");
            require(next.state.ship.position[2]==991226 && next.state.ship.velocity[2]==244619 &&
                    same(hit.status[0],next.status[0]) &&
                    next.permissions[0][4] && next.permissions[1][5] &&
                    same(report,next_report) && next.cues.empty(),
                    "move: subsequent real ship obstruction must freeze closing");
        } else {
            require(!hit.permissions[0][4] && !hit.permissions[1][5] &&
                    hit.state.ship.position[2]==15*one && hit.state.ship.velocity[2]==15363 &&
                    hit.status[0].time==65536 && hit.status[0].frame==2 &&
                    hit.status[0].phase[0]==DoorPhase::Opening &&
                    hit.status[0].phase[1]==DoorPhase::Opening &&
                    report.contacts==1 && report.activations==4 && hit.cues.size()==1 &&
                    same(hit.cues[0],DoorSound{{0,4,16,1},15,true}),
                    "move: reached blocked boundary and renewed activation");
            require(next.state.ship.position[2]==983278 && next.state.ship.velocity[2]==14283 &&
                    next.status[0].time==66628 && next.status[0].frame==3 &&
                    next.status[0].phase[0]==DoorPhase::Opening &&
                    !next.permissions[0][4] && !next.permissions[1][5] &&
                    same(report,next_report) && next.cues.size()==1 &&
                    same(hit.cues[0],next.cues[0]),
                    "move: reopened timer but portal still blocked");
        }
        for (unsigned target=1;target<=end_tick;++target) {
            MultiDoorRun bound(true,true,start),plain(true,false,start);
            bound.setup(order); plain.setup(order);
            for (unsigned n=1;n<=target;++n) {
                FlightAxes axes{}; if (n==361) axes.forward=1;
                bound.tick(n,axes); plain.tick(n,axes);
            }
            require(same(samples[target-1],read_multi(bound)) &&
                    same(reports[target-1],bound.report()) &&
                    same(samples[target-1],read_multi(plain)),
                    "move: independent prefix mismatch");
        }
        run.flight.Reset();
        require(same(initial,read_multi(run)) && same(initial_report,run.report()),
                "move: reset mismatch");
        std::cout<<"moving "<<label<<": "<<end_tick
                 <<" bound and unbound prefixes, repeat reads, reset passed"<<std::endl;
    }
}

struct GuardSample {
    MultiDoorSample doors;
    FlightState motion;
    RobotAwareness ai;
    RobotJoints joints;
    descent::math::Fixed shields,energy,pilot_shields;
    bool visible,exploding,geometric_clear;
    std::size_t bolts;
    unsigned slot;
};

GuardSample read_guard(const MultiDoorRun& run,unsigned slot=0)
{
    require(run.laser && run.laser->RobotSlots()==slot+1 && run.laser->RobotVisible(slot),"guard: slot identity");
    for (unsigned hole=0;hole<slot;++hole) require(!run.laser->RobotVisible(hole),"guard: occupied placeholder");
    const auto& player=run.pickups->Player();
    require(!player.dead && !player.ghost && !player.endlevel && !player.flags &&
            !run.laser->CloakSearch().Active() && run.laser->Rendered().Count()==0,
            "guard: unexpected pilot/renderer/cloak state");
    const auto& ship=run.flight.State();
    const auto& robot=run.laser->RobotMotion(slot);
    const std::vector<CollisionObject> contacts{{ship.position,5*one,ship.segment,true}};
    const bool clear=run.world->RobotSight(robot.position,robot.segment,ship.position,
        contacts,false,&run.doors->Permissions(),nullptr);
    return {read_multi(run),robot,run.laser->Awareness(slot),
            run.laser->Joints(slot),run.laser->RobotShields(slot),player.energy,player.shields,
            run.laser->RobotVisible(slot),run.laser->RobotExploding(slot),clear,run.laser->Bolts().size(),slot};
}

bool same(const RobotAwareness& a,const RobotAwareness& b)
{
    return a.intent==b.intent && a.path.segments==b.path.segments &&
        a.path.points==b.path.points && a.path.count==b.path.count &&
        a.path.index==b.path.index && a.path.direction==b.path.direction &&
        a.path.submode==b.path.submode && a.pursuit==b.pursuit &&
        a.goal_side==b.goal_side && a.visibility==b.visibility &&
        a.previous_visibility==b.previous_visibility && a.since_check==b.since_check &&
        a.memory==b.memory && a.alert==b.alert && a.last_seen==b.last_seen &&
        a.skip==b.skip && a.pursuing==b.pursuing && a.danger_shot==b.danger_shot &&
        a.next_fire==b.next_fire && a.gun==b.gun && a.rapid==b.rapid && a.stimulus==b.stimulus;
}

bool same(const GuardSample& a,const GuardSample& b)
{
    return same(a.doors,b.doors) && same(Sample{0,0,a.motion},Sample{0,0,b.motion}) &&
        same(a.ai,b.ai) && a.joints.angles==b.joints.angles && a.joints.goals==b.joints.goals &&
        a.joints.rates==b.joints.rates && a.joints.current==b.joints.current &&
        a.joints.goal==b.joints.goal && a.shields==b.shields && a.energy==b.energy &&
        a.pilot_shields==b.pilot_shields && a.visible==b.visible &&
        a.exploding==b.exploding && a.geometric_clear==b.geometric_clear && a.bolts==b.bolts && a.slot==b.slot;
}

void print_guard(const char* label,const MultiCase& c,unsigned n,const GuardSample& s)
{
    const auto& ai=s.ai;
    std::cout<<"guard "<<label<<" "<<multi_label(c)<<" tick "<<n
             <<" mask "<<s.doors.permissions[0][4]<<" geometry "<<s.geometric_clear<<" visibility "<<ai.visibility
             <<"/"<<ai.previous_visibility<<" since "<<ai.since_check
             <<" memory "<<ai.memory<<" alert "<<ai.alert<<" stimulus "<<int(ai.stimulus)
             <<" intent "<<int(ai.intent)<<" joints "<<int(s.joints.current)<<"/"<<int(s.joints.goal)
             <<" seen-z "<<ai.last_seen[2]<<" next-fire "<<ai.next_fire<<std::endl;
}

void scheduled_guard_consumers()
{
    const std::array<MultiCase,3> cases{{
        {"mixed-",true,{1,0,2},{402,351,401},{{{351,0},{0,0},{0,0}}}},
        {"mixed-",true,{0,1,2},{401,351,403},{{{0,0},{0,0},{351,401}}}},
        {"mixed-",true,{0,2,1},{401,351,402},{{{0,0},{0,0},{401,0}}}}
    }};
    for (const auto fixture:{RobotFixture::Near,RobotFixture::NearBoundary,RobotFixture::Distant,RobotFixture::Disabled}) {
        const auto label=fixture==RobotFixture::Near?"near":fixture==RobotFixture::NearBoundary?"near-boundary":fixture==RobotFixture::Distant?"distant":"disabled";
        for (const auto& c:cases) {
            if (fixture==RobotFixture::Disabled && c.order!=cases[0].order) continue;
            const auto start=robot_pilot(fixture);
            MultiDoorRun run(true,true,start,fixture);
            const auto initial=read_guard(run);
            const auto initial_report=run.report();
            run.setup(c.order);
            std::vector<GuardSample> samples;
            std::vector<DoorReportSample> reports;
            unsigned last_seen=0,visits=0;
            unsigned mutations=0;
            for (unsigned n=1;n<=multi_ticks;++n) {
                run.tick(n);
                const auto sample=read_guard(run);
                const auto report=run.report();
                require(same(sample,read_guard(run)) && same(report,run.report()),"guard: repeat read");
                multi_oracle(c,n,sample.doors,report,initial.doors.state);
                require(sample.motion.position==initial.motion.position &&
                        sample.motion.velocity==initial.motion.velocity &&
                        sample.motion.segment==0 &&
                        !run.laser->RobotBlocksDoor(DoorSide{0,4,16,1}) &&
                        sample.shields==initial.shields && sample.pilot_shields==initial.pilot_shields &&
                        sample.energy==initial.energy && sample.visible && !sample.exploding && !sample.bolts,
                        "guard: movement/contact/fire or obstruction contaminated fixture");
                require(sample.geometric_clear==sample.doors.permissions[0][4],
                        "guard: actual direct geometry differs from independent mask");
                const auto& ai=sample.ai;
                require(ai.pursuit==PursuitMode::Direct && !ai.pursuing && !ai.path.count &&
                        !ai.path.index && !ai.skip && !ai.danger_shot && !ai.gun && !ai.rapid,
                        "guard: unexpected path/skip or weapon action");
                if (fixture==RobotFixture::Near) {
                    if (sample.geometric_clear) last_seen=n;
                    const auto memory=last_seen?8*one-(closing_clock(n)-closing_clock(last_seen)):0;
                    require(ai.since_check==0 && ai.next_fire==-closing_clock(n) &&
                            ai.visibility==(sample.geometric_clear?2:0) &&
                            ai.previous_visibility==ai.visibility && ai.memory==memory &&
                            ai.last_seen==(last_seen?start.position:FixedVector{}) &&
                            ai.intent==(sample.geometric_clear?RobotIntent::Watch:RobotIntent::Idle),
                            "guard: near sight/memory decision oracle");
                    // The initial wake and closing anchors have Fire/Fire;
                    // transient logical pose can change on alert decay.
                    if (n==80 || n==360 || n==361 || n==362)
                        require(sample.joints.current==RobotAction::Fire &&
                                sample.joints.goal==RobotAction::Fire,
                                "guard: near logical wake/closing pose");
                    if (n==360 || n==361 || n==362) {
                        require(ai.stimulus==RobotAlert::Contact &&
                                ai.alert==(n==360?88473:n==361?87381:86289),
                                "guard: near separate alert clock");
                    }
                    if (n==362 && c.order==cases[0].order) {
                        auto changed=sample; changed.ai.visibility=2;
                        require(!same(sample,changed),"guard: missed visibility"); ++mutations;
                        changed=sample; changed.ai.previous_visibility=2;
                        require(!same(sample,changed),"guard: missed previous visibility"); ++mutations;
                        changed=sample; changed.ai.memory=522104;
                        require(!same(sample,changed),"guard: missed memory"); ++mutations;
                        changed=sample; changed.ai.last_seen={};
                        require(!same(sample,changed),"guard: missed last seen"); ++mutations;
                        changed=sample; changed.ai.intent=RobotIntent::Watch;
                        require(!same(sample,changed),"guard: missed intent"); ++mutations;
                        changed=sample; changed.joints.goal=RobotAction::Rest;
                        require(!same(sample,changed),"guard: missed goal"); ++mutations;
                    }
                } else if (fixture==RobotFixture::NearBoundary) {
                    require(ai.since_check==0 && ai.next_fire==-closing_clock(n) &&
                            ai.visibility==(sample.geometric_clear?1:0) &&
                            ai.previous_visibility==ai.visibility && !ai.memory &&
                            ai.last_seen==FixedVector{} && ai.stimulus==RobotAlert::None && !ai.alert &&
                            ai.intent==(sample.geometric_clear?RobotIntent::Watch:RobotIntent::Idle),
                            "guard: near matched field-of-view control");
                } else if (fixture==RobotFixture::Distant) {
                    // Slot zero: strict > 0.5 s, and fixed 60 Hz. Each
                    // visit is 31 ticks apart; no stimulus bypass exists.
                    const unsigned last_visit=(n/31)*31;
                    const bool visited=last_visit==n;
                    if (visited) ++visits;
                    const bool seen=last_visit && (visited?sample.geometric_clear:
                        samples.at(last_visit-1).geometric_clear);
                    require(ai.since_check==closing_clock(n)-closing_clock(last_visit) &&
                            ai.next_fire==-closing_clock(n) && ai.visibility==(seen?1:0) &&
                            ai.previous_visibility==ai.visibility && ai.memory==0 &&
                            ai.last_seen==FixedVector{} && ai.stimulus==RobotAlert::None &&
                            ai.alert==0 && ai.intent==(seen?RobotIntent::Watch:RobotIntent::Idle),
                            "guard: distant retained observation/clock oracle");
                    if (n==361 && c.order==cases[1].order) {
                        auto changed=sample; changed.ai.since_check=0;
                        require(!same(sample,changed),"guard: missed visit clock"); ++mutations;
                        changed=sample; changed.ai.next_fire=0;
                        require(!same(sample,changed),"guard: missed fire clock"); ++mutations;
                        changed=sample; changed.geometric_clear=true;
                        require(!same(sample,changed),"guard: missed actual geometry"); ++mutations;
                    }
                } else {
                    require(same(ai,initial.ai) && sample.joints.current==initial.joints.current &&
                            sample.joints.goal==initial.joints.goal,
                            "guard: disabled AI did not remain inactive");
                }
                if (n==1 || n==31 || n==62 || n==80 || n==81 || n==93 || n==341 ||
                    n==360 || n==361 || n==362 || n==363 || n==371 || n==372 || n==420)
                    print_guard(label,c,n,sample);
                samples.push_back(sample); reports.push_back(report);
            }
            if (fixture==RobotFixture::Near) {
                require(last_seen==(c.order==cases[0].order?361u:360u) &&
                        samples[79].ai.memory==8*one && samples[79].ai.stimulus==RobotAlert::Contact &&
                        samples[361].ai.memory==(c.order==cases[0].order?523196:522104) &&
                        samples[419].ai.memory==(c.order==cases[0].order?459844:458752),
                        "guard: close transition or retained memory not reached");
            }
            if (fixture==RobotFixture::NearBoundary) {
                require(samples[79].ai.visibility==1 &&
                        samples[360].ai.visibility==(c.order==cases[0].order?1:0) &&
                        samples[361].ai.visibility==0,
                        "guard: matched near visibility transition not reached");
            }
            if (fixture==RobotFixture::Distant) {
                require(visits==13 && samples[79].ai.visibility==0 && samples[92].ai.visibility==1 &&
                        samples[360].ai.visibility==1 && samples[361].ai.visibility==1 &&
                        samples[370].ai.since_check==one/2 && samples[370].ai.visibility==1 &&
                        samples[371].ai.since_check==0 && samples[371].ai.visibility==0,
                        "guard: strict time boundary not reached");
            }
            const unsigned expected_mutations=fixture==RobotFixture::Near && c.order==cases[0].order?6:
                fixture==RobotFixture::Distant && c.order==cases[1].order?3:0;
            require(mutations==expected_mutations,"guard: local mutation count");
            for (unsigned target=1;target<=multi_ticks;++target) {
                MultiDoorRun bound(true,true,start,fixture),plain(true,false,start,fixture);
                bound.setup(c.order); plain.setup(c.order);
                for (unsigned n=1;n<=target;++n) { bound.tick(n); plain.tick(n); }
                require(same(samples[target-1],read_guard(bound)) &&
                        same(reports[target-1],bound.report()) &&
                        same(samples[target-1],read_guard(plain)),
                        "guard: independent prefix mismatch");
            }
            run.flight.Reset();
            require(same(initial,read_guard(run)) && same(initial_report,run.report()),"guard: reset");
            std::cout<<"guard "<<label<<" "<<multi_label(c)<<": "<<multi_ticks
                     <<" bound and unbound prefixes, "<<visits<<" distant visit anchors, "<<mutations
                     <<" local mutations, repeat reads, reset passed"<<std::endl;
        }
    }
}


// Slot number is a sparse storage identity, not a renumbered robot index.
// Public alert ingress is explicit stimulus, not an actual collision or shot.
struct AlertFixture {
    const char* name;
    unsigned slot;
    RobotAlert event;
    int event_room;
    bool repeats;
    bool bac;
    unsigned ticks;
};

void schedule_stimulus(MultiDoorRun& run,const AlertFixture& scenario,unsigned n)
{
    if (n==361 && scenario.event!=RobotAlert::None)
        run.laser->AlertRobots(scenario.event_room,scenario.event);
    if (scenario.repeats && n==400) run.laser->AlertRobots(0,RobotAlert::Contact);
    if (scenario.repeats && n==401) run.laser->AlertRobots(0,RobotAlert::Wall);
    run.tick(n);
}

void alert_and_slot_consumers()
{
    const MultiCase abc{"mixed-",true,{0,1,2},{401,351,403},{{{0,0},{0,0},{351,401}}}};
    const MultiCase bac{"mixed-",true,{1,0,2},{402,351,401},{{{351,0},{0,0},{0,0}}}};
    const auto start=robot_pilot(RobotFixture::Distant);
    std::vector<AlertFixture> scenarios;
    for (unsigned slot=0;slot<8;++slot)
        scenarios.push_back({"no-alert",slot,RobotAlert::None,0,false,false,420});
    scenarios.insert(scenarios.end(),{
        {"shot",0,RobotAlert::Shot,0,false,false,560},
        {"wall",0,RobotAlert::Wall,0,false,false,560},
        {"contact",0,RobotAlert::Contact,0,false,false,560},
        {"hit-local",0,RobotAlert::Hit,0,false,false,560},
        {"hit-neighbour",0,RobotAlert::Hit,1,false,false,560},
        {"repeat-contact",0,RobotAlert::Contact,0,true,false,560},
        {"contact-clear",0,RobotAlert::Contact,0,false,true,560},
        {"contact-slot3",3,RobotAlert::Contact,0,false,false,560}
    });
    std::array<std::vector<unsigned>,4> visit_classes;
    std::array<std::vector<descent::math::Fixed>,4> reset_classes;
    unsigned mutation_count=0,total_visits=0,total_state=0,total_reports=0;
    for (const auto& scenario:scenarios) {
        const auto& c=scenario.bac?bac:abc;
        MultiDoorRun run(true,true,start,RobotFixture::Distant,scenario.slot);
        const auto initial=read_guard(run,scenario.slot);
        const auto initial_report=run.report();
        run.setup(c.order);
        std::vector<GuardSample> samples;
        std::vector<DoorReportSample> reports;
        std::vector<unsigned> visit_ticks;
        std::vector<descent::math::Fixed> reset_values;
        // Independent absolute deadline formulation of the visit clock:
        // a visit due only when T(n)>T(k)+skew(k)+Q/2, or after a strong alert.
        unsigned last_visit=0,last_acquired=0;
        Timestamp skew=0,alarm_deadline=0;
        int level=0,visibility=0;
        RobotIntent intent=RobotIntent::Idle;
        for (unsigned n=1;n<=scenario.ticks;++n) {
            const auto time=closing_clock(n),previous=closing_clock(n-1);
            // Level at delivery in this simple topology. A Hit in the
            // adjacent room is a Contact by the time it reaches slot room 0.
            int delivered=0;
            if (n==361) delivered=static_cast<int>(scenario.event)-
                (scenario.event==RobotAlert::Hit && scenario.event_room==1?1:0);
            if (scenario.repeats && n==400) delivered=int(RobotAlert::Contact);
            if (scenario.repeats && n==401) delivered=int(RobotAlert::Wall);
            if (delivered>level) { level=delivered; alarm_deadline=previous+3*one; }
            if (level && time>=alarm_deadline) { --level; alarm_deadline=time+2*one; }
            const bool urgent=level>=int(RobotAlert::Contact);
            const bool visit=urgent || time>closing_clock(last_visit)+skew+one/2;
            schedule_stimulus(run,scenario,n);
            const auto sample=read_guard(run,scenario.slot);
            const auto report=run.report();
            multi_oracle(c,n,sample.doors,report,initial.doors.state);
            require(same(sample,read_guard(run,scenario.slot)) && same(report,run.report()),"alert-slot: repeat read");
            require(sample.geometric_clear==sample.doors.permissions[0][4] &&
                sample.motion.position==initial.motion.position &&
                sample.motion.velocity==initial.motion.velocity && sample.motion.segment==0 &&
                !run.laser->RobotBlocksDoor(DoorSide{0,4,16,1}) &&
                sample.shields==initial.shields && sample.pilot_shields==initial.pilot_shields &&
                sample.energy==initial.energy && sample.visible && !sample.exploding && !sample.bolts,
                "alert-slot: unrelated motion or obstruction");
            if (visit) {
                last_visit=n;
                skew=static_cast<Timestamp>(scenario.slot&3u)*(time-previous)/2;
                visit_ticks.push_back(n);
                reset_values.push_back(static_cast<descent::math::Fixed>(-skew));
                visibility=sample.geometric_clear?1:0;
                intent=visibility?RobotIntent::Watch:RobotIntent::Idle;
                if (visibility && level) last_acquired=n;
                // Local Hit is consumed by the ordinary reached AI branch,
                // rearming the now-Contact timer at the completed visit.
                if (level==int(RobotAlert::Hit)) {
                    level=int(RobotAlert::Contact); alarm_deadline=time+3*one;
                }
            }
            const auto& ai=sample.ai;
            const auto elapsed=time-closing_clock(last_visit)-skew;
            const auto memory=last_acquired?std::max<Timestamp>(0,8*one-(time-closing_clock(last_acquired))):0;
            const auto alert=level?alarm_deadline-time:(alarm_deadline?2*one:0);
            require(ai.since_check==elapsed && ai.visibility==visibility &&
                ai.previous_visibility==visibility && ai.intent==intent &&
                ai.memory==memory && ai.last_seen==(last_acquired?start.position:FixedVector{}) &&
                int(ai.stimulus)==level && ai.alert==alert &&
                ai.next_fire==std::max<Timestamp>(-8*one,-time),
                std::string("alert-slot deadline oracle: ")+scenario.name+" slot "+std::to_string(scenario.slot)+" tick "+std::to_string(n));
            require(ai.pursuit==PursuitMode::Direct && !ai.pursuing && !ai.path.count &&
                !ai.path.index && !ai.skip && !ai.danger_shot && !ai.gun && !ai.rapid,
                "alert-slot: unexpected path or weapon action");
            if (n==31 || n==63 || n==95 || n==341 || n==349 || n==351 ||
                n==360 || n==361 || n==362 || n==371 || n==372 || n==381 || n==383 ||
                n==399 || n==400 || n==401 || n==539 || n==540 || n==541 || n==542 || n==560)
                std::cout<<"alert-slot "<<scenario.name<<" slot "<<scenario.slot<<" tick "<<n
                    <<" geometry "<<sample.geometric_clear<<" visibility "<<ai.visibility
                    <<" visit "<<visit<<" since "<<ai.since_check<<" stimulus "<<int(ai.stimulus)
                    <<" alert "<<ai.alert<<" memory "<<ai.memory<<" next-fire "<<ai.next_fire<<std::endl;
            if (scenario.slot==2 && scenario.event==RobotAlert::None && n==31) {
                auto changed=sample; changed.slot=6;
                require(!same(sample,changed),"alert-slot: missed stable slot"); ++mutation_count;
                changed=sample; changed.ai.since_check=0;
                require(!same(sample,changed),"alert-slot: missed negative reset"); ++mutation_count;
            }
            if (scenario.event==RobotAlert::Hit && scenario.event_room==0 && n==361) {
                auto changed=sample; changed.ai.stimulus=RobotAlert::Hit;
                require(!same(sample,changed),"alert-slot: missed consumed Hit"); ++mutation_count;
                changed=sample; changed.ai.alert-=time-previous;
                require(!same(sample,changed),"alert-slot: missed rearm"); ++mutation_count;
            }
            if (scenario.repeats && n==400) {
                auto changed=sample; changed.ai.alert=3*one-(time-previous);
                require(!same(sample,changed),"alert-slot: missed same-level timer retention"); ++mutation_count;
            }
            samples.push_back(sample); reports.push_back(report);
        }
        if (scenario.event==RobotAlert::None) {
            const auto klass=scenario.slot&3u;
            if (scenario.slot<4) { visit_classes[klass]=visit_ticks; reset_classes[klass]=reset_values; }
            else require(visit_classes[klass]==visit_ticks && reset_classes[klass]==reset_values,
                "alert-slot: modulo-four visit class mismatch");
            const auto likely_next=klass<2?372u:klass==2?381u:383u;
            require(samples[likely_next-2].ai.visibility==1 && samples[likely_next-1].ai.visibility==0,
                "alert-slot: staggered blocked observation not reached");
            require(visit_ticks.front()==31,"alert-slot: first check not shared");
        } else {
            const bool strong=scenario.event>=RobotAlert::Contact;
            require(samples[359].ai.visibility==1 &&
                samples[360].ai.visibility==(strong && !scenario.bac?0:1),
                "alert-slot: matched blocked event contrast");
            if (strong) {
                const unsigned expiry=scenario.event==RobotAlert::Hit && scenario.event_room==0?541:540;
                require(samples[expiry-2].ai.stimulus==RobotAlert::Contact &&
                    samples[expiry-1].ai.stimulus==RobotAlert::Wall &&
                    samples[expiry-1].ai.alert==2*one,
                    "alert-slot: urgency expiry not reached");
            }
            if (scenario.bac) require(samples[360].ai.memory==8*one && samples[361].ai.memory==8*one-1092,
                "alert-slot: common strong alert/door order memory contrast");
        }
        for (unsigned target=1;target<=scenario.ticks;++target) {
            MultiDoorRun bound(true,true,start,RobotFixture::Distant,scenario.slot),
                plain(true,false,start,RobotFixture::Distant,scenario.slot);
            bound.setup(c.order); plain.setup(c.order);
            for (unsigned n=1;n<=target;++n) { schedule_stimulus(bound,scenario,n); schedule_stimulus(plain,scenario,n); }
            require(same(samples[target-1],read_guard(bound,scenario.slot)) &&
                same(reports[target-1],bound.report()) &&
                same(samples[target-1],read_guard(plain,scenario.slot)),
                "alert-slot: independent prefix mismatch");
        }
        run.flight.Reset();
        require(same(initial,read_guard(run,scenario.slot)) && same(initial_report,run.report()),"alert-slot: reset");
        total_visits+=static_cast<unsigned>(visit_ticks.size());
        total_state+=2*scenario.ticks; total_reports+=scenario.ticks;
        std::cout<<"alert-slot "<<scenario.name<<" slot "<<scenario.slot<<": "<<visit_ticks.size()
            <<" visit anchors, "<<scenario.ticks<<" bound and unbound prefixes, reset passed"<<std::endl;
    }
    require(mutation_count==5 && total_state==15680 && total_reports==7840,
        "alert-slot: totals");
    std::cout<<"alert-slot totals: "<<total_visits<<" visit anchors, "<<total_state
        <<" state, "<<total_reports<<" report prefix comparisons, "<<mutation_count<<" mutations"<<std::endl;
}


// Observe an actual public action callback, independently of the retained
// route snapshot. Never invoke the private planner or force an AI mode.
struct PathEvents final : RobotActionObserver {
    unsigned plans=0,unexpected=0;
    void OnPursuitPath(std::size_t slot) noexcept override { ++plans; if (slot) ++unexpected; }
    void OnEvasion(std::size_t,std::uint64_t) noexcept override { ++unexpected; }
    void OnRobotDoorOpened(int) noexcept override { ++unexpected; }
    void OnShipContact(int) noexcept override { ++unexpected; }
    void OnClawHit(int) noexcept override { ++unexpected; }
    void OnCloakDrift() noexcept override { ++unexpected; }
    void OnCloakReveal() noexcept override { ++unexpected; }
    void OnRobotShot(int,bool) noexcept override { ++unexpected; }
    void OnPlayerHit() noexcept override { ++unexpected; }
    void OnRobotHit(int) noexcept override { ++unexpected; }
    void OnRobotMovement(std::size_t,descent::physics::MovementResult) noexcept override {}
    void OnRobotSlotsReset() noexcept override { plans=unexpected=0; }
};

void path_stimulus(MultiDoorRun& run,RobotFixture fixture,unsigned n)
{
    // Both behaviors receive the same explicit contact alert to ensure
    // Station is pursuing. No physical hit and no post-construction AI writes.
    const bool route=route_fixture(fixture);
    if (n==100) run.laser->AlertRobots(route?1:0,RobotAlert::Contact);
    if (n==(route?352u:404u)) {
        const auto id=route?1:0;
        require(run.doors->Status(id).phase[0]==DoorPhase::Closed,"path: reopen requires retired door");
        require(run.doors->Trigger(id,4),"path: explicit reopen");
    }
    run.tick(n);
}

void path_consumers()
{
    const DoorOrder order{0,1,2};
    constexpr unsigned end=500;
    unsigned mutations=0,states=0,reports_compared=0,plan_events=0;
    for (const auto fixture:{RobotFixture::NormalRoute,RobotFixture::StationRoute,
                            RobotFixture::NormalIsolated,RobotFixture::StationIsolated}) {
        const bool route=route_fixture(fixture),station=station_fixture(fixture);
        const bool keep=route && station;
        const unsigned first=route?40:80,loss=route?331:361,reopen=route?352:404,
            regained=route?391:483;
        const int room=route?1:0;
        const std::string name=std::string(station?"station":"normal")+(route?"-route":"-isolated");
        MultiDoorRun run(true,true,robot_pilot(fixture),fixture);
        auto events=std::make_shared<PathEvents>();
        run.laser->SetRobotActionObserver(events);
        const auto initial=read_guard(run);
        const auto initial_report=run.report();
        run.setup(order);
        std::vector<GuardSample> samples;
        std::vector<DoorReportSample> reports;
        auto previous=initial;
        // Independent expected route for a linear corridor: the goal room
        // is cut off; only the start or the other immediate neighbour is
        // reachable. No BFS duplicate of the production planner.
        RobotPath expected;
        expected.count=route?3:1;
        expected.submode=0;
        expected.segments[0]=room;
        expected.points[0]={0,0,40*room*one};
        if (route) {
            expected.segments[1]=expected.segments[2]=0;
            // z=20, approached from centre z=40. Insert point
            // 20 - (40-20)/16 = 18.75, on destination side.
            expected.points[1]={0,0,one*75/4};
        }
        for (unsigned n=1;n<=end;++n) {
            path_stimulus(run,fixture,n);
            const auto s=read_guard(run);
            const auto report=run.report();
            const auto& a=s.ai;
            const auto where=name+" tick "+std::to_string(n);
            const bool clear=(n>=first && n<loss) || n>=regained;
            require(s.geometric_clear==clear &&
                s.doors.permissions[room][4]==clear &&
                s.doors.permissions[room+1][5]==clear &&
                a.visibility==(clear?2:0) && a.previous_visibility==a.visibility,
                "path: portal/sight oracle "+where);
            require(s.doors.state.tick==n && s.doors.state.time==closing_clock(n) &&
                same(Sample{0,0,s.doors.state.ship},Sample{0,0,initial.doors.state.ship}) &&
                s.motion.position==initial.motion.position && s.motion.segment==room &&
                s.motion.velocity==initial.motion.velocity && s.shields==initial.shields &&
                s.pilot_shields==initial.pilot_shields && s.energy==initial.energy &&
                !s.bolts && !s.exploding && !a.skip && !a.since_check &&
                report.contacts==0 && report.rejected==0 && report.activations==(n<reopen?3:4),
                "path: unrelated motion or action "+where);
            const auto expected_memory=clear || n==loss?8*one:
                n<first?0:8*one-(closing_clock(n)-closing_clock(loss));
            require(a.memory==expected_memory &&
                a.last_seen==(n<first?FixedVector{}:initial.doors.state.ship.position),
                "path: retained observation clock "+where);
            require(events->plans==(n<loss?0u:1u) && !events->unexpected,
                "path: actual planner callback count "+where);
            // During the single live branch, inspect actual slots, count
            // and cursor separately from the retained storage. Inactive
            // bytes are projected for equality, not treated as an active
            // traversal obligation or a proposed save-file layout.
            if (n<loss) {
                require(a.pursuit==PursuitMode::Direct && !a.path.count && !a.path.index,
                    "path: premature transition "+where);
            } else {
                const auto mode=n==loss?PursuitMode::Follow:
                    keep?(n<regained?PursuitMode::Follow:PursuitMode::Direct):
                    n<=regained?PursuitMode::Still:PursuitMode::Direct;
                const int points=n==loss || keep?expected.count:0;
                const int cursor=n>loss && keep?1:0;
                const bool pursuing=n==loss || keep || n>regained;
                require(a.pursuit==mode && a.pursuing==pursuing &&
                    a.path.count==points && a.path.index==cursor &&
                    a.path.direction==1 && a.path.submode==0 &&
                    a.path.segments==expected.segments && a.path.points==expected.points,
                    "path: mode/route/cursor oracle "+where);
                if (n==loss) {
                    require(a.intent==RobotIntent::FollowPath && a.stimulus==RobotAlert::None,
                        "path: creation did not acknowledge lost sight "+where);
                    if (route) require(s.doors.permissions[0][4] && !s.doors.permissions[1][4],
                        "path: fallback neighbour not unique");
                    else require(!s.doors.permissions[0][4],
                        "path: isolated fixture not reached");
                }
            }
            if (keep && n>=361 && n<regained)
                require(!s.doors.permissions[0][4] && !s.doors.permissions[1][4] &&
                    a.path.count==3 && a.path.index==1,"path: previously planned edge now closed");
            if (n==regained && keep) require(a.stimulus==RobotAlert::Shot,
                "path: direct reacquisition of retained route");
            if (n==regained && !keep) require(a.stimulus==RobotAlert::Contact,
                "path: reacquisition from still");
            require(same(s,read_guard(run)) && same(report,run.report()),
                "path: repeat read "+where);
            if (n==loss && keep) {
                auto changed=s; changed.ai.path.count=0;
                require(!same(s,changed),"path: missed count"); ++mutations;
                changed=s; ++changed.ai.path.points[1][2];
                require(!same(s,changed),"path: missed portal point"); ++mutations;
                changed=s; changed.ai.path.segments[1]=1;
                require(!same(s,changed),"path: missed point segment"); ++mutations;
                changed=s; changed.ai.path.direction=-1;
                require(!same(s,changed),"path: missed direction"); ++mutations;
            }
            if (n==loss+1 && keep) {
                auto changed=s; changed.ai.path.index=0;
                require(!same(s,changed),"path: missed cursor"); ++mutations;
            }
            if (n==regained && keep) {
                auto changed=s; changed.ai.pursuit=PursuitMode::Follow;
                require(!same(s,changed),"path: missed inactive route mode"); ++mutations;
            }
            if (n==1 || n==100 || n==loss-1 || n==loss || n==loss+1 ||
                n==361 || n==362 || n==reopen || n==regained || n==regained+1 || n==end ||
                a.pursuit!=previous.ai.pursuit || a.visibility!=previous.ai.visibility) {
                std::cout<<"path "<<name<<" tick "<<n<<" geo "<<s.geometric_clear<<" vis "<<a.visibility
                    <<" mode "<<int(a.pursuit)<<" pursuing "<<a.pursuing<<" alert "<<int(a.stimulus)
                    <<" memory "<<a.memory<<" count "<<a.path.count<<" cursor "<<a.path.index
                    <<" events "<<events->plans<<" positions";
                for (int i=0;i<a.path.count;++i)
                    std::cout<<" "<<a.path.segments[i]<<":"<<a.path.points[i][2];
                std::cout<<" pos "<<s.motion.position[2]<<" facing "<<s.motion.orientation[2][2]<<std::endl;
            }
            previous=s; samples.push_back(s); reports.push_back(report);
        }
        for (unsigned target=1;target<=end;++target) {
            MultiDoorRun bound(true,true,robot_pilot(fixture),fixture),
                         plain(true,false,robot_pilot(fixture),fixture);
            auto count=std::make_shared<PathEvents>();
            bound.laser->SetRobotActionObserver(count);
            bound.setup(order); plain.setup(order);
            for (unsigned n=1;n<=target;++n) {
                path_stimulus(bound,fixture,n); path_stimulus(plain,fixture,n);
            }
            require(same(samples[target-1],read_guard(bound)) &&
                same(reports[target-1],bound.report()) &&
                same(samples[target-1],read_guard(plain)) &&
                count->plans==(target<loss?0u:1u) && !count->unexpected,
                "path: independent prefix mismatch "+name);
        }
        ++plan_events;
        run.flight.Reset();
        require(same(initial,read_guard(run)) && same(initial_report,run.report()) &&
            !events->plans && !events->unexpected,"path: reset");
        states+=2*end; reports_compared+=end;
        std::cout<<"path "<<name<<": "<<end
            <<" bound and unbound prefixes, one plan action, reset passed"<<std::endl;
    }
    require(mutations==6 && states==4000 && reports_compared==2000 && plan_events==4,
        "path: totals");
    std::cout<<"path totals: "<<plan_events<<" plan callbacks, "<<states
        <<" state, "<<reports_compared<<" report prefix comparisons, "<<mutations<<" mutations"<<std::endl;
}


// Actual native robot shot callback and public projectile/effect projection.
// No mutation of world, AI counters, gun cursor or projectile after setup.
struct FireEvents final : RobotActionObserver {
    unsigned shots=0,unexpected=0,player_hits=0;
    bool allow_player_hit=false;
    void OnRobotShot(int slot,bool cloaked) noexcept override { ++shots; if (slot || cloaked) ++unexpected; }
    void OnEvasion(std::size_t,std::uint64_t) noexcept override { ++unexpected; }
    void OnRobotDoorOpened(int) noexcept override { ++unexpected; }
    void OnShipContact(int) noexcept override { ++unexpected; }
    void OnClawHit(int) noexcept override { ++unexpected; }
    void OnCloakDrift() noexcept override { ++unexpected; }
    void OnCloakReveal() noexcept override { ++unexpected; }
    void OnPlayerHit() noexcept override { ++player_hits; if (!allow_player_hit) ++unexpected; }
    void OnRobotHit(int) noexcept override { ++unexpected; }
    void OnPursuitPath(std::size_t) noexcept override { ++unexpected; }
    void OnRobotMovement(std::size_t,descent::physics::MovementResult) noexcept override { ++unexpected; }
    void OnRobotSlotsReset() noexcept override { shots=unexpected=player_hits=0; }
};

const char* fire_name(RobotFixture f)
{
    switch(f) {
        case RobotFixture::FireClear:return "clear";
        case RobotFixture::FireZero:return "origin";
        case RobotFixture::FireBlocked:return "blocked-mount";
        case RobotFixture::FirePortalNear:return "portal-sight";
        case RobotFixture::FirePortalFar:return "portal-muzzle";
        case RobotFixture::FireDisabled:return "fire-disabled";
        default:throw std::runtime_error("not a fire fixture");
    }
}

struct FireSample {
    GuardSample guard;
    std::vector<LaserBolt> bolts;
    std::vector<LaserImpact> impacts;
    std::array<MuzzleLight,8> lights;
};

FireSample read_fire(const MultiDoorRun& run)
{
    return {read_guard(run),run.laser->Bolts(),run.laser->Impacts(),run.laser->MuzzleLights()};
}

bool same(const LaserBolt& a,const LaserBolt& b)
{
    return a.position==b.position && a.velocity==b.velocity && a.orientation==b.orientation &&
        a.life==b.life && a.radius==b.radius && a.segment==b.segment && a.level==b.level &&
        a.weapon==b.weapon && a.damage_multiplier==b.damage_multiplier && a.slot==b.slot &&
        a.goal==b.goal && a.tracking==b.tracking && a.age==b.age && a.bouncing==b.bouncing &&
        a.last_hit==b.last_hit && a.shields==b.shields && a.owner_robot==b.owner_robot &&
        a.pilot_distance==b.pilot_distance && a.silent==b.silent &&
        a.stuck_segment==b.stuck_segment && a.stuck_side==b.stuck_side && a.pilot_shot==b.pilot_shot;
}

bool same(const LaserImpact& a,const LaserImpact& b)
{
    return a.position==b.position && a.age==b.age && a.size==b.size &&
        a.segment==b.segment && a.clip==b.clip && a.slot==b.slot && a.velocity==b.velocity &&
        a.drag==b.drag && a.move_time==b.move_time && a.attached_to==b.attached_to;
}

bool same(const MuzzleLight& a,const MuzzleLight& b)
{
    return a.position==b.position && a.segment==b.segment && a.remaining==b.remaining;
}

bool same(const FireSample& a,const FireSample& b)
{
    if (!same(a.guard,b.guard) || a.bolts.size()!=b.bolts.size() ||
        a.impacts.size()!=b.impacts.size()) return false;
    for (std::size_t i=0;i<a.bolts.size();++i) if (!same(a.bolts[i],b.bolts[i])) return false;
    for (std::size_t i=0;i<a.impacts.size();++i) if (!same(a.impacts[i],b.impacts[i])) return false;
    for (std::size_t i=0;i<a.lights.size();++i) if (!same(a.lights[i],b.lights[i])) return false;
    return true;
}

struct ExpectedShot {
    unsigned tick;
    unsigned gun;
    int room;
    FixedVector muzzle;
};

void fire_consumers()
{
    const DoorOrder order{0,1,2};
    constexpr unsigned end=120;
    unsigned total_states=0,total_reports=0,total_shots=0,mutations=0;
    for (const auto f:{RobotFixture::FireClear,RobotFixture::FireZero,RobotFixture::FireBlocked,
                       RobotFixture::FirePortalNear,RobotFixture::FirePortalFar,RobotFixture::FireDisabled}) {
        MultiDoorRun run(true,true,robot_pilot(f),f);
        auto events=std::make_shared<FireEvents>();
        run.laser->SetRobotActionObserver(events);
        const auto initial=read_fire(run);
        const auto initial_report=run.report();
        run.setup(order);
        std::vector<FireSample> samples;
        std::vector<DoorReportSample> reports;
        std::vector<ExpectedShot> births;
        unsigned gun=0,rapid=0;
        Timestamp deadline=0;  // absolute firing deadline, not decrementing clock
        for (unsigned n=1;n<=end;++n) {
            const auto time=closing_clock(n);
            const auto prior=read_guard(run);
            const bool clear=!fire_portal(f) || n>=80;
            // Expected fixture geometry, independent of production FVI:
            // a wall beyond x=20 blocks mount 0, and a long mount crosses
            // A at z=20 only when its permission opens.
            const int expected_room=(f==RobotFixture::FireBlocked && !gun) ||
                (f==RobotFixture::FirePortalFar && !clear)?-1:
                f==RobotFixture::FirePortalFar?1:0;
            const auto mount=fire_mount(f,gun);
            const auto muzzle=descent::math::Add(initial.guard.motion.position,mount); // identity orientation
            const bool ready=f!=RobotFixture::FireDisabled && time>=deadline;
            const bool shoot=ready && clear && expected_room>=0 && f!=RobotFixture::FireZero;
            const unsigned selected=gun;
            if (ready && (!clear || expected_room<0 || shoot)) gun^=1u;
            if (shoot) {
                births.push_back({n,selected,expected_room,muzzle});
                if (++rapid==3) { rapid=0; deadline=time+one/2; }
                else deadline=time+one/8;
            }
            run.tick(n);
            const auto s=read_fire(run);
            const auto report=run.report();
            const auto& g=s.guard; const auto& a=g.ai;
            const auto& ship=g.doors.state.ship;
            const std::string where=std::string(fire_name(f))+" tick "+std::to_string(n);
            const std::vector<CollisionObject> contacts{{ship.position,5*one,ship.segment,true}};
            const auto projected=descent::math::Add(prior.motion.position,
                descent::math::LocalToWorld(mount,prior.motion.orientation));
            const auto room=run.world->RobotMuzzle(prior.motion.position,prior.motion.segment,projected,
                contacts,&run.doors->Permissions(),nullptr);
            // Direct candidate query at endpoint: actual AI uses this muzzle
            // only when ready; during cooldown it observes from its body.
            const bool muzzle_sight=room>=0 && run.world->RobotSight(projected,room,ship.position,
                contacts,false,&run.doors->Permissions(),nullptr);
            require(projected==muzzle && room==expected_room &&
                muzzle_sight==(room>=0 && clear) && g.geometric_clear==clear &&
                a.visibility==(clear?2:0) && a.previous_visibility==a.visibility,
                "fire: geometry/sight oracle "+where);
            require(g.doors.state.tick==n && g.doors.state.time==time &&
                same(Sample{0,0,ship},Sample{0,0,initial.guard.doors.state.ship}) &&
                same(Sample{0,0,g.motion},Sample{0,0,initial.guard.motion}) &&
                g.shields==initial.guard.shields && g.pilot_shields==initial.guard.pilot_shields &&
                g.energy==initial.guard.energy && !g.exploding && !a.skip && !a.since_check &&
                !a.path.count && a.pursuit==PursuitMode::Direct &&
                report.contacts==0 && report.rejected==0 && report.activations==3,
                "fire: unrelated motion or damage "+where);
            require(a.next_fire==deadline-time && a.gun==gun && a.rapid==rapid &&
                events->shots==births.size() && !events->unexpected,
                "fire: callback/cooldown/cursor oracle "+where);
            if (shoot) require(g.joints.goal==RobotAction::Recoil,"fire: no recoil "+where);
            if (f==RobotFixture::FireZero || f==RobotFixture::FireDisabled)
                require(g.joints.goal==RobotAction::Fire && !events->shots,
                    "fire: logical Fire is not an emission "+where);
            // Each bolt lives for less than a burst gap; no actual contact.
            // Age includes the birth tick. On the clear axial trajectory
            // use an independent integer displacement/velocity recurrence.
            // Every step reconstructs speed from rounded displacement,
            // not a constant-speed integration or a floating comparison.
            unsigned active=0,flashes=0;
            std::array<MuzzleLight,8> lights{};
            for (std::size_t i=0;i<births.size();++i) {
                const auto& b=births[i];
                const auto age=time-closing_clock(b.tick-1);
                const auto life=one/16-age;
                if (life>=0) {
                    require(active<s.bolts.size(),"fire: missing projectile "+where);
                    const auto& actual=s.bolts[active++];
                    Timestamp z=b.muzzle[2]+one/2,velocity=2*one;
                    for (unsigned k=b.tick;k<=n;++k) {
                        const auto dt=closing_clock(k)-closing_clock(k-1);
                        const auto displacement=velocity*dt/one;
                        z+=displacement;
                        velocity=displacement*(Timestamp(one)*one/dt)/one;
                    }
                    require(actual.position[0]==0 && actual.position[1]==0 &&
                        actual.position[2]==z &&
                        actual.velocity[0]==0 && actual.velocity[1]==0 &&
                        actual.velocity[2]==velocity &&
                        actual.life==life && actual.segment==b.room && actual.owner_robot==0 &&
                        actual.Hostile() && actual.weapon==WeaponKind::Robot && actual.level==0 &&
                        actual.radius==one/4 && actual.shields==one && actual.slot==0 &&
                        actual.age==0 && actual.goal==-1 && actual.tracking==-1 && !actual.bouncing,
                        "fire: projectile birth/motion oracle "+where);
                }
                if (age<2*one) {
                    require(flashes<s.impacts.size(),"fire: missing flash "+where);
                    const auto& flash=s.impacts[flashes++];
                    require(flash.position==b.muzzle && flash.segment==b.room && flash.clip==3 &&
                        flash.age==age && flash.size==one && flash.attached_to==-1,
                        "fire: flash oracle "+where);
                }
                lights[i%8]={b.muzzle,b.room,
                    static_cast<descent::math::Fixed>(std::max<Timestamp>(0,MuzzleLight::duration-age))};
            }
            require(active==s.bolts.size() && active==g.bolts && flashes==s.impacts.size(),
                "fire: unexpected projectile or impact "+where);
            for (unsigned i=0;i<lights.size();++i)
                require(same(lights[i],s.lights[i]),"fire: light ring oracle "+where);
            require(same(s,read_fire(run)) && same(report,run.report()),"fire: repeat read "+where);
            if (f==RobotFixture::FireClear && n==1) {
                auto changed=s; ++changed.bolts[0].position[2];
                require(!same(s,changed),"fire: missed bolt position"); ++mutations;
                changed=s; changed.bolts[0].owner_robot=-1;
                require(!same(s,changed),"fire: missed owner"); ++mutations;
                changed=s; --changed.bolts[0].life;
                require(!same(s,changed),"fire: missed lifetime"); ++mutations;
                changed=s; ++changed.impacts[0].age;
                require(!same(s,changed),"fire: missed flash"); ++mutations;
                changed=s; --changed.lights[0].remaining;
                require(!same(s,changed),"fire: missed light"); ++mutations;
            }
            if (f==RobotFixture::FireZero && n==end) {
                auto changed=s; changed.guard.ai.gun=1;
                require(!same(s,changed),"fire: missed stuck cursor"); ++mutations;
            }
            if (n<=3 || n==79 || n==80 || n==81 || n==end || shoot) {
                std::cout<<"fire "<<fire_name(f)<<" tick "<<n<<" body-clear "<<clear
                    <<" muzzle-room "<<room<<" from "<<selected<<" muzzle "<<muzzle[0]<<","<<muzzle[2]
                    <<" sight "<<a.visibility<<" current "<<int(g.joints.current)<<" goal "<<int(g.joints.goal)
                    <<" next "<<a.next_fire<<" gun "<<a.gun<<" rapid "<<a.rapid<<" events "<<events->shots
                    <<" bolts "<<s.bolts.size()<<" impacts "<<s.impacts.size();
                if (!s.bolts.empty()) {
                    const auto& b=s.bolts.back();
                    std::cout<<" bolt z "<<b.position[2]<<" life "<<b.life<<" slot "<<b.slot<<" room "<<b.segment;
                }
                std::cout<<" light "<<s.lights[0].remaining<<std::endl;
            }
            samples.push_back(s); reports.push_back(report);
        }
        // Fixed independent anchor sequences, in addition to absolute-deadline
        // checks. The translated comparison's mount/ship relative geometry is
        // identical: the origin sentinel is the only differing admission.
        std::vector<unsigned> ticks;
        for (const auto& b:births) ticks.push_back(b.tick);
        const std::vector<unsigned> expected=f==RobotFixture::FireClear?
            std::vector<unsigned>{1,9,17,47,55,63,93,101,109}:
            f==RobotFixture::FireBlocked?std::vector<unsigned>{2,11,20,51,60,69,100,109,118}:
            fire_portal(f)?std::vector<unsigned>{80,88,96}:std::vector<unsigned>{};
        require(ticks==expected,"fire: anchor sequence");
        for (unsigned target=1;target<=end;++target) {
            MultiDoorRun bound(true,true,robot_pilot(f),f),plain(true,false,robot_pilot(f),f);
            auto count=std::make_shared<FireEvents>();
            bound.laser->SetRobotActionObserver(count);
            bound.setup(order); plain.setup(order);
            for (unsigned n=1;n<=target;++n) { bound.tick(n); plain.tick(n); }
            const auto count_at=std::count_if(ticks.begin(),ticks.end(),[&](unsigned tick){return tick<=target;});
            require(same(samples[target-1],read_fire(bound)) &&
                same(reports[target-1],bound.report()) &&
                same(samples[target-1],read_fire(plain)) &&
                count->shots==count_at && !count->unexpected,"fire: independent prefix mismatch");
        }
        run.flight.Reset();
        require(same(initial,read_fire(run)) && same(initial_report,run.report()) &&
            !events->shots && !events->unexpected,"fire: reset");
        total_states+=2*end; total_reports+=end; total_shots+=births.size();
        std::cout<<"fire "<<fire_name(f)<<": "<<end
            <<" bound and unbound prefixes, "<<births.size()<<" actual shots, reset passed"<<std::endl;
    }
    require(total_states==1440 && total_reports==720 && total_shots==24 && mutations==6,"fire: totals");
    std::cout<<"fire totals: "<<total_shots<<" actual shot callbacks, "<<total_states
        <<" state, "<<total_reports<<" report prefix comparisons, "<<mutations<<" mutations"<<std::endl;
}

// Contact callbacks copy values synchronously; do not retain a bolt reference.
// Fixed capacity avoids allocation inside noexcept callbacks.
struct ContactEvents final : ProjectileObserver {
    struct Impact { LaserBolt bolt; ImpactSurface surface; };
    std::array<Impact,16> impacts{};
    unsigned count=0,salvos=0,unexpected=0;
    void OnPrimaryFire(unsigned n) noexcept override { salvos+=n; }
    void OnBlockedMuzzle() noexcept override { ++unexpected; }
    void OnGuidance(const LaserBolt&) noexcept override { ++unexpected; }
    void OnImpact(const LaserBolt& b,ImpactSurface s) noexcept override {
        if (count<impacts.size()) impacts[count++]={b,s}; else ++unexpected;
    }
    void OnChildSpawned(const LaserBolt&) noexcept override { ++unexpected; }
    void OnBounce(const LaserBolt&) noexcept override { ++unexpected; }
    void OnMineDrop(int) noexcept override { ++unexpected; }
    void OnRobotSlotsReset() noexcept override {}
    void OnProjectilesReset() noexcept override { count=salvos=unexpected=0; }
};
struct ContactReport {
    DoorReportSample doors;
    ContactEvents shots;
    unsigned enemy,player_hits,unexpected;
};
bool same(const ContactReport& a,const ContactReport& b)
{
    if (!same(a.doors,b.doors) || a.enemy!=b.enemy || a.player_hits!=b.player_hits ||
        a.unexpected!=b.unexpected || a.shots.count!=b.shots.count ||
        a.shots.salvos!=b.shots.salvos || a.shots.unexpected!=b.shots.unexpected) return false;
    for (unsigned i=0;i<a.shots.count;++i)
        if (a.shots.impacts[i].surface!=b.shots.impacts[i].surface ||
            !same(a.shots.impacts[i].bolt,b.shots.impacts[i].bolt)) return false;
    return true;
}
struct ContactSample {
    FireSample fire;
    std::array<int,3> palette;
    std::int32_t score;
    unsigned kills;
};
ContactSample contact_sample(const MultiDoorRun& run)
{
    const auto& p=run.pickups->Player();
    return {read_fire(run),run.laser->Palette(),p.score,p.total_kills};
}
bool same(const ContactSample& a,const ContactSample& b)
{
    return same(a.fire,b.fire) && a.palette==b.palette && a.score==b.score && a.kills==b.kills;
}
bool enemy_case(ContactCase c) { return c!=ContactCase::Wall && c!=ContactCase::None; }
const char* contact_name(ContactCase c)
{
    switch(c) {
        case ContactCase::Direct:return "enemy-direct";
        case ContactCase::Persistent:return "enemy-persistent";
        case ContactCase::Wall:return "wall";
        case ContactCase::Expiry:return "zero-life";
        case ContactCase::BeforeZero:return "negative-life";
        default:throw std::runtime_error("invalid contact case");
    }
}
struct ContactRun {
    MultiDoorRun run;
    std::shared_ptr<ContactEvents> shots;
    std::shared_ptr<FireEvents> enemy;
    ContactCase scenario;
    ContactRun(ContactCase c,bool bind):run(true,bind,robot_pilot(RobotFixture::FireClear),
        enemy_case(c)?RobotFixture::FireClear:RobotFixture::FireDisabled,0,c),scenario(c) {
        if (bind) {
            shots=std::make_shared<ContactEvents>(); enemy=std::make_shared<FireEvents>();
            enemy->allow_player_hit=true;
            run.laser->SetProjectileObserver(shots); run.laser->SetRobotActionObserver(enemy);
        }
    }
    void tick(unsigned n) {
        FlightAxes axes{}; axes.fire=!enemy_case(scenario) && n==1; run.tick(n,axes);
    }
    ContactReport report() const { return {run.report(),*shots,enemy->shots,enemy->player_hits,enemy->unexpected}; }
};
void contact_consumers()
{
    constexpr unsigned end=60;
    unsigned states=0,reports=0,mutations=0;
    for (auto c:{ContactCase::Direct,ContactCase::Persistent,ContactCase::Wall,ContactCase::Expiry,ContactCase::BeforeZero}) {
        ContactRun observed(c,true);
        const auto initial=contact_sample(observed.run); const auto initial_report=observed.report();
        std::vector<ContactSample> samples;
        std::vector<ContactReport> measured;
        for (unsigned n=1;n<=end;++n) {
            observed.tick(n);
            const auto curr=contact_sample(observed.run); const auto report=observed.report();
            const auto& f=curr.fire; const auto& ship=f.guard.doors.state.ship;
            require(same(curr,contact_sample(observed.run)) && same(report,observed.report()),"contact: repeat read");
            require(!report.unexpected && !report.shots.unexpected && !curr.score && !curr.kills &&
                f.guard.shields==100*one,"contact: unrelated damage/credit/action");
            require(report.enemy==(enemy_case(c)?1u:0u) && report.shots.salvos==(enemy_case(c)?0u:1u),
                "contact: one launch");
            if (n<=4 || (n>1 && (report.player_hits!=measured.back().player_hits ||
                report.shots.count!=measured.back().shots.count || f.bolts.size()!=samples.back().fire.bolts.size())) || n==end) {
                std::cout<<"contact "<<contact_name(c)<<" tick "<<n<<" hits "<<report.player_hits
                    <<" impacts "<<report.shots.count<<" bolts "<<f.bolts.size()
                    <<" shields "<<f.guard.pilot_shields<<" ship-z "<<ship.position[2]<<" vz "<<ship.velocity[2];
                for (const auto& b:f.bolts) std::cout<<" bolt z "<<b.position[2]<<" v "<<b.velocity[2]<<" life "<<b.life<<" last "<<b.last_hit;
                for (const auto& e:f.impacts) std::cout<<" effect "<<e.clip<<":"<<e.position[2]<<":"<<e.age;
                std::cout<<std::endl;
            }
            // Independent event anchors and interval arithmetic, separate
            // from the bound/unbound comparisons. In particular a direct
            // player hit does not go through the general Impact callback.
            const auto time=closing_clock(n);
            const auto dt=time-closing_clock(n-1);
            const unsigned hit_tick=10;
            const bool long_flight=c==ContactCase::Direct || c==ContactCase::Persistent;
            const unsigned retire=c==ContactCase::Direct?10:c==ContactCase::Persistent?28:
                c==ContactCase::Wall?15:c==ContactCase::Expiry?2:1;
            const unsigned expected_hits=long_flight && n>=hit_tick?1:0;
            const unsigned expected_dispatches=n<retire || c==ContactCase::Direct?0:
                c==ContactCase::Persistent?1:2;
            const unsigned expected_bolts=n>=retire?0:c==ContactCase::Wall?2:1;
            require(report.player_hits==expected_hits && report.shots.count==expected_dispatches &&
                f.bolts.size()==expected_bolts &&
                f.guard.pilot_shields==(100-expected_hits)*one,"contact: terminal dispatch/damage anchor");
            require(f.impacts.size()==(enemy_case(c)?1:0)+expected_hits+
                (c==ContactCase::Persistent?0:expected_dispatches),"contact: stored effects");
            if (enemy_case(c)) {
                const auto& flash=f.impacts.front();
                require(flash.clip==3 && flash.position==FixedVector{0,0,one} &&
                    flash.age==time,"contact: retained muzzle flash");
            }
            if (expected_hits) {
                const auto& effect=f.impacts[1];
                require(effect.clip==D1Laser::player_hit_clip && effect.position==FixedVector{0,0,8*one+1} &&
                    effect.age==time-closing_clock(hit_tick) && effect.size==5*one,
                    "contact: player flash position/age");
            }
            for (const auto& b:f.bolts) {
                require(b.owner_robot==(enemy_case(c)?0:-1) && b.segment==0 &&
                    b.radius==one/4 && b.shields==one &&
                    b.last_hit==(c==ContactCase::Persistent && n>=hit_tick?-2:-1),
                    "contact: owner/last target");
                const auto lifetime=c==ContactCase::Expiry?one/60:one;
                require(b.life==lifetime-time+(c==ContactCase::Wall?closing_clock(1):0),
                    "contact: exact live lifetime");
            }
            if (long_flight && n==hit_tick) {
                const auto& prev=samples.back().fire.bolts.front();
                const Timestamp v=c==ContactCase::Persistent?40*one:prev.velocity[2];
                // 2*m_weapon*m_ship/(m_weapon+m_ship)=3/2;
                // quarter force, then Q16.16 reciprocal of ship mass 3.
                const Timestamp quarter=(v*3/2)/4;
                const Timestamp expected_v=quarter*(one/3)/one;
                require(ship.position[2]==13*one && ship.velocity[2]==expected_v &&
                    ship.velocity[0]==0 && ship.velocity[1]==0,
                    "contact: same-tick impulse without ship translation");
                auto changed=curr; ++changed.fire.guard.pilot_shields;
                require(!same(curr,changed),"contact: missed shield mutation"); ++mutations;
                changed=curr; ++changed.fire.impacts[1].age;
                require(!same(curr,changed),"contact: missed effect age mutation"); ++mutations;
                auto altered=report; --altered.player_hits;
                require(!same(report,altered),"contact: missed hit count mutation"); ++mutations;
            }
            if (c==ContactCase::Persistent && n==hit_tick)
                require(f.bolts.front().position[2]==535184 && f.bolts.front().life==54614,
                    "contact: persistent contact consumes residual motion");
            if (n==retire && c!=ContactCase::Direct) {
                for (unsigned k=0;k<report.shots.count;++k) {
                    const auto& event=report.shots.impacts[k];
                    const bool wall=c==ContactCase::Wall || c==ContactCase::Persistent;
                    require(event.surface==(wall?ImpactSurface::Wall:ImpactSurface::None) &&
                        event.bolt.owner_robot==(enemy_case(c)?0:-1),
                        "contact: callback cause/owner");
                    if (wall) {
                        const auto& prior=samples.back().fire.bolts[k];
                        require(event.bolt.position==prior.position && event.bolt.life==prior.life-dt &&
                            event.bolt.slot==prior.slot && event.bolt.life>0,
                            "contact: wall callback carries pre-contact bolt, not hit point");
                        if (c==ContactCase::Wall) {
                            const auto& effect=f.impacts[k];
                            require(effect.clip==4 && effect.position==FixedVector{0,0,20*one-one/4} &&
                                effect.age==0 && effect.size==one,
                                "contact: actual wall point");
                        }
                    } else {
                        const auto z=c==ContactCase::Expiry?100488:98304;
                        require(event.bolt.position==FixedVector{0,0,z} &&
                            event.bolt.life==(c==ContactCase::Expiry?-1092:-1) &&
                            same(event.bolt,report.shots.impacts[0].bolt),
                            "contact: expiry has two dispatches with same bolt identity");
                        const auto& effect=f.impacts[k+1];
                        require(effect.position==event.bolt.position && effect.clip==4 &&
                            effect.age==0 && effect.size==one,
                            "contact: two allocated effects at expiry");
                    }
                }
                if (c==ContactCase::Expiry)
                    require(f.impacts[1].slot!=f.impacts[2].slot,"contact: distinct expiry allocations");
                auto altered=report; altered.shots.impacts[0].surface=
                    report.shots.impacts[0].surface==ImpactSurface::Wall?ImpactSurface::None:ImpactSurface::Wall;
                require(!same(report,altered),"contact: missed dispatch cause"); ++mutations;
                altered=report; ++altered.shots.impacts[0].bolt.life;
                require(!same(report,altered),"contact: missed dispatch lifetime"); ++mutations;
            }
            if (c==ContactCase::Expiry && n==1)
                require(f.bolts[0].life==0 && f.bolts[0].position[2]==100488,
                    "contact: equality still moves, no dispatch");
            samples.push_back(curr); measured.push_back(report);
        }
        for (unsigned n=1;n<=end;++n) {
            ContactRun bound(c,true),plain(c,false);
            for (unsigned k=1;k<=n;++k) { bound.tick(k); plain.tick(k); }
            require(same(samples[n-1],contact_sample(bound.run)) &&
                same(samples[n-1],contact_sample(plain.run)) &&
                same(measured[n-1],bound.report()),"contact: prefix");
        }
        observed.run.flight.Reset();
        require(same(initial,contact_sample(observed.run)) && same(initial_report,observed.report()),"contact: reset");
        states+=2*end; reports+=end;
    }
    require(states==600 && reports==300 && mutations==14,"contact: totals");
    std::cout<<"contact totals: "<<states<<" state, "<<reports<<" report prefix comparisons, "
        <<mutations<<" mutations"<<std::endl;
}

// Radial expiry witnesses: fixed artificial recipients, no direct damage or
// contact injection. The callback reads a bounded snapshot after each actual
// Impact call, including the first call before the next dispatch.
using descent::math::Fixed;
enum class RadialCase { Closed, Open, Nonradial, NoClip };
constexpr unsigned radial_slots=8;
const char* radial_name(RadialCase c)
{
    return c==RadialCase::Closed?"closed":c==RadialCase::Open?"open":c==RadialCase::NoClip?"no-clip":"nonradial";
}
std::shared_ptr<D1Collision> radial_world(RadialCase c)
{
    collision_fixture::Corridor corridor(2);
    if (c!=RadialCase::Open) corridor.segments[0].walls[4]=corridor.segments[1].walls[5]=true;
    return corridor.Build();
}
HomingTargets radial_targets(Fixed firing_wait=2*one)
{
    HomingTargets t(radial_slots);
    auto make=[](FixedVector point,int segment,unsigned type,Fixed strength,bool movable) {
        HomingRobot r;
        r.position=point; r.segment=segment; r.type_id=type; r.strength=strength;
        r.radius=one/2; r.mass=2*one; r.drag=one/16;
        r.movable=movable; r.death_clip=5; r.death_time=one/2; r.score_value=100;
        return r;
    };
    constexpr Fixed z=3*one/2;
    t[0]=make({0,0,-one},0,1,100*one,true);
    auto& owner=*t[0]; owner.radius=2*one; owner.behavior=RobotBehavior::Still;
    RobotSkill skill; skill.field_of_view=one/2; skill.turn_time=one;
    skill.firing_wait=firing_wait; skill.burst=1; owner.skills.fill(skill);
    auto guns=std::make_shared<RobotGuns>(); guns->weapon=0; guns->count=1; guns->points[0]={0,0,2*one}; owner.guns=guns;
    t[1]=make({4*one,0,z},0,1,100*one,true);  // same type, not source
    t[2]=make({-4*one,0,z},0,2,100*one,true); // durable, receives both pushes
    t[3]=make({8*one,0,z},0,2,8*one,false);  // exact zero after first damage
    t[4]=make({-8*one,0,z},0,2,4*one,true); // killed by first, still present for second push
    t[5]=make({18*one,0,z-16*one},0,2,100*one,false); // quick distance exactly 24
    t[6]=make({0,0,z+21*one},1,2,100*one,false); // inside range, portal-dependent
    t[7]=make({12*one,0,z},0,2,12*one,false); // exact zero after second damage
    return t;
}
std::shared_ptr<D1Laser> radial_laser(RadialCase c,const std::shared_ptr<D1Collision>& world,
    const std::shared_ptr<D1Pickups>& pickups,Fixed firing_wait=2*one)
{
    LaserDefinition d; d.wait=one/4; d.radius=one/4; d.length=one;
    d.lifetime=one; d.speed.fill(20*one);
    std::array<LaserDefinition,4> definitions; definitions.fill(d);
    auto laser=std::make_shared<D1Laser>(definitions,std::array<FixedVector,8>{},world,pickups,nullptr,4);
    RobotWeapon enemy; enemy.projectile=d;
    enemy.projectile.speed.fill(2*one); enemy.projectile.strength.fill(12*one);
    enemy.projectile.lifetime=one/60-1; enemy.projectile.damage_radius=c==RadialCase::Nonradial?0:24*one;
    enemy.projectile.impact_clip=c==RadialCase::NoClip?-1:4; enemy.projectile.impact_size=one;
    enemy.flash_clip=3; enemy.flash_size=one;
    RobotWeapons weapons; weapons.emplace(0,enemy);
    laser->BindRobots(radial_targets(firing_wait),std::move(weapons));
    return laser;
}
struct RadialRecipient {
    Fixed shields;
    FlightState motion;
    RobotAwareness ai;
    RobotJoints joints;
    bool visible,exploding;
};
bool same(const RadialRecipient& a,const RadialRecipient& b)
{
    return a.shields==b.shields && same(Sample{0,0,a.motion},Sample{0,0,b.motion}) && same(a.ai,b.ai) &&
        a.joints.angles==b.joints.angles && a.joints.goals==b.joints.goals && a.joints.rates==b.joints.rates &&
        a.joints.current==b.joints.current && a.joints.goal==b.joints.goal && a.visible==b.visible &&
        a.exploding==b.exploding;
}
struct RadialState {
    Sample ship;
    Fixed shields,energy;
    std::uint32_t flags;
    std::int32_t score;
    unsigned kills,level_kills;
    bool dead,ghost,endlevel;
    std::array<int,3> palette;
    std::array<RadialRecipient,radial_slots> robots;
    std::vector<LaserBolt> bolts;
    std::vector<LaserImpact> impacts;
    std::array<MuzzleLight,8> lights;
};
RadialState read_radial(const FlightSimulation& flight,const D1Laser& laser,const D1Pickups& pickups)
{
    const auto& p=pickups.Player();
    require(laser.RobotSlots()==radial_slots,"radial: stable slot prefix");
    require(!flight.Finished() && flight.Exit()==MineExit::None,"radial: unexpected level transition");
    RadialState s{{flight.Ticks(),flight.GameTime(),flight.State()},p.shields,p.energy,p.flags,p.score,p.total_kills,laser.RobotKills(),
        p.dead,p.ghost,p.endlevel,laser.Palette(),{},laser.Bolts(),laser.Impacts(),laser.MuzzleLights()};
    for (unsigned i=0;i<radial_slots;++i)
        s.robots[i]={laser.RobotShields(i),laser.RobotMotion(i),laser.Awareness(i),laser.Joints(i),
            laser.RobotVisible(i),laser.RobotExploding(i)};
    return s;
}
bool same(const RadialState& a,const RadialState& b)
{
    if (!same(a.ship,b.ship) || a.shields!=b.shields || a.energy!=b.energy || a.flags!=b.flags ||
        a.score!=b.score || a.kills!=b.kills || a.level_kills!=b.level_kills || a.dead!=b.dead ||
        a.ghost!=b.ghost || a.endlevel!=b.endlevel || a.palette!=b.palette ||
        a.bolts.size()!=b.bolts.size() || a.impacts.size()!=b.impacts.size()) return false;
    for (unsigned i=0;i<radial_slots;++i) if (!same(a.robots[i],b.robots[i])) return false;
    for (std::size_t i=0;i<a.bolts.size();++i) if (!same(a.bolts[i],b.bolts[i])) return false;
    for (std::size_t i=0;i<a.impacts.size();++i) if (!same(a.impacts[i],b.impacts[i])) return false;
    for (std::size_t i=0;i<a.lights.size();++i) if (!same(a.lights[i],b.lights[i])) return false;
    return true;
}
using descent::physics::DeathStage;
struct RadialDispatch {
    LaserBolt bolt;
    ImpactSurface surface;
    Fixed shields;
    FixedVector ship_velocity;
    std::array<Fixed,radial_slots> robot_shields;
    std::array<FixedVector,radial_slots> robot_velocity;
    std::array<bool,radial_slots> visible;
    unsigned kills,level_kills,effects;
    std::uint32_t flags;
    bool dead,ghost;
    std::array<int,3> palette;
    DeathStage stage;
    Fixed elapsed,remaining;
};
bool same(const RadialDispatch& a,const RadialDispatch& b)
{
    return same(a.bolt,b.bolt) && a.surface==b.surface && a.shields==b.shields &&
        a.ship_velocity==b.ship_velocity && a.robot_shields==b.robot_shields &&
        a.robot_velocity==b.robot_velocity && a.visible==b.visible &&
        a.kills==b.kills && a.level_kills==b.level_kills && a.effects==b.effects &&
        a.flags==b.flags && a.dead==b.dead && a.ghost==b.ghost && a.palette==b.palette &&
        a.stage==b.stage && a.elapsed==b.elapsed && a.remaining==b.remaining;
}
struct RadialEvents final : ProjectileObserver, RobotActionObserver {
    const FlightSimulation& flight;
    const D1Laser& laser;
    const D1Pickups& pickups;
    std::array<RadialDispatch,2> dispatch{};
    std::array<int,2*radial_slots> hits{};
    unsigned count=0,hit_count=0,shots=0,unexpected=0;
    RadialEvents(const FlightSimulation& f,const D1Laser& l,const D1Pickups& p):flight(f),laser(l),pickups(p){}
    void OnImpact(const LaserBolt& b,ImpactSurface s) noexcept override {
        if (count>=dispatch.size()) { ++unexpected; return; }
        auto& d=dispatch[count++];
        d.bolt=b; d.surface=s; d.shields=pickups.Player().shields;
        d.ship_velocity=flight.State().velocity; d.kills=pickups.Player().total_kills;
        d.level_kills=laser.RobotKills(); d.effects=static_cast<unsigned>(laser.Impacts().size());
        d.flags=pickups.Player().flags; d.dead=pickups.Player().dead; d.ghost=pickups.Player().ghost;
        d.palette=laser.Palette(); d.stage=flight.Death().Stage(); d.elapsed=flight.Death().Elapsed();
        d.remaining=pickups.InvulnerabilityRemaining();
        for (unsigned i=0;i<radial_slots;++i) {
            d.robot_shields[i]=laser.RobotShields(i); d.robot_velocity[i]=laser.RobotMotion(i).velocity;
            d.visible[i]=laser.RobotVisible(i);
        }
    }
    void OnRobotHit(int i) noexcept override { if (hit_count<hits.size()) hits[hit_count++]=i; else ++unexpected; }
    void OnRobotShot(int i,bool cloaked) noexcept override { ++shots; if (i || cloaked) ++unexpected; }
    void OnPrimaryFire(unsigned) noexcept override { ++unexpected; }
    void OnBlockedMuzzle() noexcept override { ++unexpected; }
    void OnGuidance(const LaserBolt&) noexcept override { ++unexpected; }
    void OnChildSpawned(const LaserBolt&) noexcept override { ++unexpected; }
    void OnBounce(const LaserBolt&) noexcept override { ++unexpected; }
    void OnMineDrop(int) noexcept override { ++unexpected; }
    void OnEvasion(std::size_t,std::uint64_t) noexcept override { ++unexpected; }
    void OnPursuitPath(std::size_t) noexcept override { ++unexpected; }
    void OnRobotDoorOpened(int) noexcept override { ++unexpected; }
    void OnShipContact(int) noexcept override { ++unexpected; }
    void OnClawHit(int) noexcept override { ++unexpected; }
    void OnCloakDrift() noexcept override { ++unexpected; }
    void OnCloakReveal() noexcept override { ++unexpected; }
    void OnPlayerHit() noexcept override { ++unexpected; }
    void OnRobotMovement(std::size_t,descent::physics::MovementResult) noexcept override { ++unexpected; }
    void OnRobotSlotsReset() noexcept override { hit_count=shots=unexpected=0; }
    void OnProjectilesReset() noexcept override { count=0; }
};
struct RadialReport {
    std::array<RadialDispatch,2> dispatch;
    std::array<int,2*radial_slots> hits;
    unsigned count,hit_count,shots,unexpected,wall,rejected;
};
bool same(const RadialReport& a,const RadialReport& b)
{
    if (a.count!=b.count || a.hit_count!=b.hit_count || a.shots!=b.shots ||
        a.unexpected!=b.unexpected || a.wall!=b.wall || a.rejected!=b.rejected) return false;
    for (unsigned i=0;i<a.count;++i) if (!same(a.dispatch[i],b.dispatch[i])) return false;
    for (unsigned i=0;i<a.hit_count;++i) if (a.hits[i]!=b.hits[i]) return false;
    return true;
}
struct RadialRun {
    std::shared_ptr<D1Collision> world;
    std::shared_ptr<D1Pickups> pickups;
    std::shared_ptr<D1Laser> laser;
    FlightSimulation flight;
    std::shared_ptr<RadialEvents> events;
    std::shared_ptr<descent::scene::ShipMovementReport> movement;
    RadialRun(RadialCase c,bool bind,PlayerResources initial={},DropTypes types={},
              descent::physics::DeathEffectParameters effects={},Fixed firing_wait=2*one):
        world(radial_world(c)),
        pickups(std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},initial,1,types)),
        laser(radial_laser(c,world,pickups,firing_wait)),
        flight(robot_pilot(RobotFixture::FireClear),{3*one,one/16,12*one,one/4,0},
            world,5*one,false,nullptr,nullptr,nullptr,nullptr,pickups,laser,effects) {
        if (bind) {
            events=std::make_shared<RadialEvents>(flight,*laser,*pickups);
            laser->SetRobotActionObserver(events); laser->SetProjectileObserver(events);
            movement=descent::scene::ObserveShipMovement(flight);
        }
    }
    void tick(unsigned n) {
        flight.Advance({},elapsed_at(n)-elapsed_at(n-1));
        require(flight.Ticks()==n,"radial: exactly one tick");
    }
    RadialState state() const { return read_radial(flight,*laser,*pickups); }
    RadialReport report() const { return {events->dispatch,events->hits,events->count,
        events->hit_count,events->shots,events->unexpected,
        static_cast<unsigned>(movement->WallContacts()),static_cast<unsigned>(movement->RejectedMoves())}; }
};
void radial_consumers()
{
    constexpr unsigned end=38;
    unsigned states=0,reports=0,mutations=0,clip_controls=0;
    std::vector<RadialState> closed;
    for (auto c:{RadialCase::Closed,RadialCase::Open,RadialCase::Nonradial,RadialCase::NoClip}) {
        RadialRun observed(c,true);
        const auto initial=observed.state(); const auto initial_report=observed.report();
        std::vector<RadialState> samples; std::vector<RadialReport> measured;
        for (unsigned n=1;n<=end;++n) {
            observed.tick(n);
            const auto curr=observed.state(); const auto report=observed.report();
            require(same(curr,observed.state()) && same(report,observed.report()),"radial: repeated read");
            require(!report.unexpected && !report.wall && !report.rejected && report.shots==1 &&
                curr.bolts.empty() && !curr.dead && !curr.ghost && !curr.endlevel && curr.score==0,
                "radial: unexpected action");
            if (n==1) {
                for (unsigned k=0;k<report.count;++k) {
                    const auto& p=report.dispatch[k];
                    std::cout<<"radial "<<radial_name(c)<<" dispatch "<<k+1<<" shield "<<p.shields
                        <<" velocity "<<p.ship_velocity[2]<<" kills "<<p.kills<<" effects "<<p.effects;
                    for (unsigned i=0;i<radial_slots;++i)
                        std::cout<<" r"<<i<<":"<<p.robot_shields[i]<<"/"<<p.robot_velocity[i][0];
                    std::cout<<std::endl;
                }
                std::cout<<"radial "<<radial_name(c)<<" hit order";
                for (unsigned i=0;i<report.hit_count;++i) std::cout<<" "<<report.hits[i];
                std::cout<<std::endl;
            }
            if (n==1 || n==14 || n==15 || n==16 || n==29 || n==30 || n==31 || n==end) {
                std::cout<<"radial "<<radial_name(c)<<" tick "<<n<<" effects "<<curr.impacts.size()
                    <<" shields "<<curr.shields<<" kills "<<curr.kills;
                for (unsigned i:{3u,4u,7u}) std::cout<<" r"<<i<<" "<<curr.robots[i].visible<<"/"<<curr.robots[i].exploding;
                std::cout<<" r4x "<<curr.robots[4].motion.position[0]<<std::endl;
            }
            // Independent analytic fixtures: all affected offsets are axial.
            // Slot 5 has quick distance 18+3*16/8=24 exactly.
            const bool radial=c!=RadialCase::Nonradial, show=radial && c!=RadialCase::NoClip;
            const std::array<Fixed,radial_slots> start{100*one,100*one,100*one,8*one,4*one,100*one,100*one,12*one};
            const std::array<Fixed,radial_slots> damage{0,0,10*one,8*one,8*one,0,
                c==RadialCase::Open?3*one/2:0,6*one};
            const auto peak=12*one;
            const Timestamp player_distance=23*one/2;
            const Timestamp player_damage=peak-player_distance*peak/(24*one);
            const Timestamp push=player_damage*(one/3)/one;
            const FixedVector origin{0,0,3*one/2};
            require(observed.world->ObjectVisible(origin,0,initial.robots[6].motion.position,nullptr,nullptr)
                ==(c==RadialCase::Open),"radial: independent portal visibility control");
            require(report.count==(radial?2u:0u) && curr.kills==(radial?2u:0u) &&
                curr.level_kills==curr.kills && curr.shields==100*one-(radial?2*player_damage:0),
                "radial: dispatch/shield/kill count");
            std::vector<int> expected;
            for (unsigned k=0;k<report.count;++k) {
                for (unsigned i:{2u,3u,4u,6u,7u})
                    if (damage[i] && !(k && i==4)) expected.push_back(static_cast<int>(i));
                const auto& d=report.dispatch[k];
                require(d.surface==ImpactSurface::None && d.bolt.owner_robot==0 && d.bolt.life==-1 &&
                    d.bolt.position==origin && same(d.bolt,report.dispatch[0].bolt) &&
                    d.kills==k+1 && d.level_kills==k+1 && d.effects==1+(show?k+1:0) &&
                    d.shields==100*one-(k+1)*player_damage && d.ship_velocity==FixedVector{0,0,static_cast<Fixed>((k+1)*push)},
                    "radial: synchronous dispatch identity/impulse");
                for (unsigned i=0;i<radial_slots;++i) {
                    const auto h=start[i]-(i==4?1:k+1)*damage[i];
                    const Fixed vx=i==2?-static_cast<Fixed>(k+1)*5*one:
                        i==4?-static_cast<Fixed>(k+1)*4*one:0;
                    require(d.robot_shields[i]==h && d.robot_velocity[i]==FixedVector{vx,0,0} && d.visible[i],
                        "radial: per-dispatch recipient damage/push/visibility");
                }
            }
            require(report.hit_count==expected.size() && std::equal(expected.begin(),expected.end(),report.hits.begin()),
                "radial: exact damage callback order");
            for (unsigned i=0;i<radial_slots;++i) {
                const bool killed=radial && (i==3 || i==4);
                require(curr.robots[i].shields==start[i]-(radial?(i==4?1:2)*damage[i]:0) &&
                    curr.robots[i].visible==(!killed || n<30) &&
                    curr.robots[i].exploding==(killed && n>=15),
                    "radial: delayed death and exact zero alive");
            }
            const unsigned effect_count=1+(show?2:0)+(radial && n>=15?2:0);
            require(curr.impacts.size()==effect_count && curr.impacts[0].clip==3 &&
                curr.impacts[0].age==closing_clock(n),"radial: independent effect lifecycle");
            if (show) for (unsigned k=1;k<=2;++k)
                require(curr.impacts[k].position==origin && curr.impacts[k].clip==4 &&
                    curr.impacts[k].age==closing_clock(n)-closing_clock(1),
                    "radial: distinct blast effect");
            if (show) require(curr.impacts[1].slot!=curr.impacts[2].slot,"radial: distinct stored blast identities");
            if (radial && n>=15) {
                for (unsigned k=effect_count-2;k<effect_count;++k)
                    require(curr.impacts[k].clip==5 && curr.impacts[k].age==closing_clock(n)-closing_clock(15),
                        "radial: death effect timing");
            }
            if (n==1) {
                require(curr.ship.ship.position==initial.ship.ship.position &&
                    curr.ship.ship.velocity==FixedVector{0,0,static_cast<Fixed>(radial?2*push:0)},
                    "radial: first endpoint impulse not translation");
                auto changed=curr; ++changed.shields;
                require(!same(curr,changed),"radial: missed pilot shield"); ++mutations;
                changed=curr; changed.robots[7].visible=!changed.robots[7].visible;
                require(!same(curr,changed),"radial: missed hull visibility"); ++mutations;
                changed=curr; ++changed.impacts[0].age;
                require(!same(curr,changed),"radial: missed effect age"); ++mutations;
                if (radial) {
                    auto altered=report; altered.dispatch[0].bolt.owner_robot=-1;
                    require(!same(report,altered),"radial: missed owner"); ++mutations;
                    altered=report; ++altered.dispatch[0].robot_shields[3];
                    require(!same(report,altered),"radial: missed intermediate zero"); ++mutations;
                    altered=report; ++altered.dispatch[1].robot_velocity[4][0];
                    require(!same(report,altered),"radial: missed dead hull impulse"); ++mutations;
                    altered=report; std::swap(altered.hits[0],altered.hits[1]);
                    require(!same(report,altered),"radial: missed ordered damage callbacks"); ++mutations;
                }
            }
            if (c==RadialCase::NoClip) {
                auto projected=curr,reference=closed[n-1];
                projected.impacts.clear(); reference.impacts.clear();
                require(same(projected,reference),"radial: absence of blast clip changed remaining projection");
                ++clip_controls;
            }
            samples.push_back(curr); measured.push_back(report);
        }
        if (c==RadialCase::Closed) closed=samples;
        for (unsigned n=1;n<=end;++n) {
            RadialRun bound(c,true),plain(c,false);
            for (unsigned k=1;k<=n;++k) { bound.tick(k); plain.tick(k); }
            require(same(samples[n-1],bound.state()) && same(samples[n-1],plain.state()) &&
                same(measured[n-1],bound.report()),"radial: independent prefix");
        }
        observed.flight.Reset();
        require(same(initial,observed.state()) && same(initial_report,observed.report()),"radial: reset");
        states+=2*end; reports+=end;
    }
    require(states==304 && reports==152 && mutations==24 && clip_controls==38,"radial: totals");
    std::cout<<"radial totals: "<<states<<" state, "<<reports<<" report prefix comparisons, "
        <<mutations<<" mutations, "<<clip_controls<<" no-clip controls"<<std::endl;
}

struct PilotRadialState {
    RadialState radial;
    DeathStage stage;
    Fixed elapsed,explosion_age,remaining;
    FixedVector eye;
    int segment;
    unsigned lives,flashes,debris;
    Timestamp invulnerable_time;
};
PilotRadialState read_pilot(const RadialRun& run)
{
    const auto& d=run.flight.Death();
    return {run.state(),d.Stage(),d.Elapsed(),d.ExplosionAge(),run.pickups->InvulnerabilityRemaining(),
        d.Eye(),d.Segment(),run.pickups->Player().lives,static_cast<unsigned>(d.Effects().Flashes().size()),
        static_cast<unsigned>(d.Effects().Debris().size()),run.pickups->Player().invulnerable_time};
}
bool same(const PilotRadialState& a,const PilotRadialState& b)
{
    return same(a.radial,b.radial) && a.stage==b.stage && a.elapsed==b.elapsed &&
        a.explosion_age==b.explosion_age && a.remaining==b.remaining && a.eye==b.eye &&
        a.segment==b.segment && a.lives==b.lives && a.flashes==b.flashes &&
        a.debris==b.debris && a.invulnerable_time==b.invulnerable_time;
}
void pilot_radial_consumers()
{
    constexpr unsigned end=16;
    constexpr Fixed damage=25*one/4;
    constexpr Fixed push=static_cast<Fixed>(Timestamp(damage)*(one/3)/one);
    struct Case { const char* name; Fixed shields; bool invulnerable; Timestamp start; };
    const std::array<Case,7> cases{{
        {"zero-final",2*damage,false,0},
        {"negative-final",2*damage-1,false,0},
        {"zero-first",damage,false,0},
        {"negative-first",damage-1,false,0},
        {"protected-zero",0,true,0},
        {"expiry-equal",0,true,closing_clock(1)-timed_powerup_duration},
        {"expiry-past",0,true,closing_clock(1)-timed_powerup_duration-1}
    }};
    unsigned states=0,reports=0,mutations=0;
    for (const auto& c:cases) {
        PlayerResources initial; initial.shields=c.shields;
        initial.flags=c.invulnerable?invulnerable_flag:0;
        initial.invulnerable_time=c.start;
        RadialRun observed(RadialCase::Closed,true,initial);
        const auto initial_state=read_pilot(observed); const auto initial_report=observed.report();
        std::vector<PilotRadialState> samples; std::vector<RadialReport> measured;
        for (unsigned n=1;n<=end;++n) {
            observed.tick(n);
            const auto curr=read_pilot(observed); const auto report=observed.report();
            require(same(curr,read_pilot(observed)) && same(report,observed.report()),"pilot radial: repeated read");
            require(report.count==2 && report.hit_count==7 && report.shots==1 &&
                !report.unexpected && !report.wall && !report.rejected && curr.radial.bolts.empty(),
                "pilot radial: dispatch identities and no other contact");
            Fixed shields=c.shields;
            unsigned hits=0;
            for (unsigned k=0;k<2;++k) {
                if (!c.invulnerable && shields>=0) { shields-=damage; ++hits; }
                const auto& d=report.dispatch[k];
                const auto rem=c.invulnerable?std::max<Timestamp>(-1,timed_powerup_duration+c.start-closing_clock(1)):-1;
                require(d.surface==ImpactSurface::None && d.bolt.owner_robot==0 && d.bolt.life==-1 &&
                    same(d.bolt,report.dispatch[0].bolt) && d.bolt.position==FixedVector{0,0,3*one/2} &&
                    d.shields==shields && d.dead==(shields<0) && !d.ghost && d.flags==initial.flags &&
                    d.ship_velocity==FixedVector{0,0,static_cast<Fixed>((k+1)*push)} &&
                    d.stage==DeathStage::Flying && d.elapsed==0 && d.remaining==rem &&
                    d.palette==std::array<int,3>{std::min(30,static_cast<int>(24*hits)),
                        -static_cast<int>(3*hits),-static_cast<int>(3*hits)},
                    "pilot radial: phase, damage, impulse, palette and timer boundary");
            }
            const auto rem=c.invulnerable?std::max<Timestamp>(-1,timed_powerup_duration+c.start-closing_clock(n)):-1;
            const bool dead=shields<0;
            require(curr.radial.shields==shields && curr.radial.dead==dead && !curr.radial.ghost &&
                curr.radial.flags==(rem>=0?invulnerable_flag:0) && curr.remaining==rem &&
                curr.invulnerable_time==c.start && curr.lives==initial.lives && !curr.radial.endlevel &&
                curr.radial.kills==2 && curr.radial.score==0 && curr.stage==(dead?DeathStage::Tumbling:DeathStage::Flying) &&
                curr.elapsed==(dead?closing_clock(n)-closing_clock(1):0) && !curr.explosion_age &&
                !curr.flashes && !curr.debris,"pilot radial: endpoint stage, expiry, shield persistence and lives");
            if (dead) {
                require(observed.world->Contains(curr.eye,curr.segment) &&
                    observed.world->TraceSight(curr.radial.ship.ship.position,curr.radial.ship.ship.segment,
                        curr.eye,nullptr).type==HitType::None,"pilot radial: clear death camera");
            } else require(curr.segment==-1 && curr.eye==FixedVector{},"pilot radial: no death camera");
            if (n==1) {
                require(curr.radial.ship.ship.position==initial_state.radial.ship.ship.position &&
                    curr.radial.ship.ship.velocity==FixedVector{0,0,2*push} &&
                    curr.radial.palette==report.dispatch[1].palette,"pilot radial: birth tick endpoint");
                if (dead) require(curr.radial.ship.ship.rotational_velocity==FixedVector{one/2,one,2*one/3},
                    "pilot radial: initialize death rotation after blast");
                auto changed=curr; ++changed.elapsed;
                require(!same(curr,changed),"pilot radial: elapsed mutation"); ++mutations;
                changed=curr; changed.stage=dead?DeathStage::Flying:DeathStage::Tumbling;
                require(!same(curr,changed),"pilot radial: stage mutation"); ++mutations;
                changed=curr; ++changed.remaining;
                require(!same(curr,changed),"pilot radial: remaining mutation"); ++mutations;
                auto altered=report; altered.dispatch[0].dead=!altered.dispatch[0].dead;
                require(!same(report,altered),"pilot radial: intermediate death mutation"); ++mutations;
                altered=report; altered.dispatch[1].flags^=invulnerable_flag;
                require(!same(report,altered),"pilot radial: intermediate flag mutation"); ++mutations;
                altered=report; ++altered.dispatch[1].palette[0];
                require(!same(report,altered),"pilot radial: palette mutation"); ++mutations;
                altered=report; ++altered.dispatch[1].remaining;
                require(!same(report,altered),"pilot radial: intermediate timer mutation"); ++mutations;
                altered=report; ++altered.dispatch[1].ship_velocity[2];
                require(!same(report,altered),"pilot radial: post-lethal impulse mutation"); ++mutations;
                altered=report; altered.dispatch[1].stage=DeathStage::Tumbling;
                require(!same(report,altered),"pilot radial: phase mutation"); ++mutations;
            }
            if (n==1 || n==2 || n==end) {
                std::cout<<"pilot radial "<<c.name<<" tick "<<n<<" shields "<<curr.radial.shields
                    <<" flags "<<curr.radial.flags<<" remaining "<<curr.remaining<<" stage "
                    <<static_cast<int>(curr.stage)<<" elapsed "<<curr.elapsed<<" lives "<<curr.lives;
                if (n==1) for (const auto& d:report.dispatch)
                    std::cout<<" dispatch "<<d.shields<<"/"<<d.dead<<"/"<<d.ship_velocity[2]
                        <<"/"<<d.palette[0]<<","<<d.palette[1]<<","<<d.palette[2]<<"/"<<d.remaining;
                std::cout<<std::endl;
            }
            samples.push_back(curr); measured.push_back(report);
        }
        for (unsigned n=1;n<=end;++n) {
            RadialRun bound(RadialCase::Closed,true,initial),plain(RadialCase::Closed,false,initial);
            for (unsigned k=1;k<=n;++k) { bound.tick(k); plain.tick(k); }
            require(same(samples[n-1],read_pilot(bound)) && same(samples[n-1],read_pilot(plain)) &&
                same(measured[n-1],bound.report()),"pilot radial: independent prefix");
        }
        observed.flight.Reset();
        require(same(initial_state,read_pilot(observed)) && same(initial_report,observed.report()),"pilot radial: reset");
        states+=2*end; reports+=end;
    }
    require(states==224 && reports==112 && mutations==63,"pilot radial: totals");
    std::cout<<"pilot radial totals: "<<states<<" state, "<<reports<<" report prefix comparisons, "
        <<mutations<<" mutations"<<std::endl;
}


// Observe the naturally reached pilot explosion, not a direct death-controller
// or equipment-drop call. Separate scenario options are fixed at construction.
struct DropSample {
    descent::physics::CollisionObject sphere;
    bool present;
    PowerupDrop item;
};
bool same(const DropSample& a,const DropSample& b)
{
    return a.sphere.position==b.sphere.position && a.sphere.radius==b.sphere.radius &&
        a.sphere.segment==b.sphere.segment && a.sphere.active==b.sphere.active &&
        a.present==b.present && a.item.id==b.item.id && a.item.count==b.item.count &&
        a.item.velocity==b.item.velocity && a.item.lifetime==b.item.lifetime &&
        a.item.animation.time_left==b.item.animation.time_left &&
        a.item.animation.frame==b.item.animation.frame;
}
using descent::physics::DeathFlash;
using descent::physics::DebrisPiece;
bool same(const DeathFlash& a,const DeathFlash& b)
{
    return a.position==b.position && a.radius==b.radius && a.segment==b.segment &&
        a.left==b.left && a.attached==b.attached;
}
bool same(const DebrisPiece& a,const DebrisPiece& b)
{
    return a.position==b.position && a.radius==b.radius && a.segment==b.segment &&
        a.index==b.index && a.velocity==b.velocity && a.orientation==b.orientation &&
        a.left==b.left && a.robot_slot==b.robot_slot;
}
bool same_inventory(const WeaponInventory& a,const WeaponInventory& b)
{
    return a.primary_flags==b.primary_flags && a.secondary_flags==b.secondary_flags &&
        a.laser_level==b.laser_level && a.primary_ammo==b.primary_ammo &&
        a.secondary_ammo==b.secondary_ammo && a.primary==b.primary && a.secondary==b.secondary;
}
struct DeathRunState {
    PilotRadialState pilot;
    WeaponInventory inventory;
    unsigned hostages;
    std::vector<PickupResult> messages;
    std::vector<DropSample> drops;
    std::vector<DeathFlash> flashes;
    std::vector<DebrisPiece> debris;
};
DeathRunState death_sample(const RadialRun& run)
{
    const auto& p=run.pickups->Player();
    const auto& effects=run.flight.Death().Effects();
    DeathRunState s{read_pilot(run),p.inventory,p.hostages_on_board,run.pickups->Messages(),{},
        effects.Flashes(),effects.Debris()};
    require(run.pickups->FirstDrop()==0,"death continuation: no placed pickups");
    for (std::size_t i=0;i<run.pickups->Objects().size();++i)
        s.drops.push_back({run.pickups->Objects()[i],run.pickups->Present(i),run.pickups->Drop(i)});
    return s;
}
template<class T> bool equal_death_vector(const std::vector<T>& a,const std::vector<T>& b)
{
    if (a.size()!=b.size()) return false;
    for (std::size_t i=0;i<a.size();++i) if (!same(a[i],b[i])) return false;
    return true;
}
bool same(const DeathRunState& a,const DeathRunState& b)
{
    return same(a.pilot,b.pilot) && same_inventory(a.inventory,b.inventory) &&
        a.hostages==b.hostages && a.messages==b.messages &&
        equal_death_vector(a.drops,b.drops) && equal_death_vector(a.flashes,b.flashes) &&
        equal_death_vector(a.debris,b.debris);
}
enum class DeathCase { Armed, AmmoOnly, Suppressed, ExtraLife };
bool death_drops(DeathCase c) { return c==DeathCase::Armed || c==DeathCase::AmmoOnly; }
const char* death_name(DeathCase c)
{
    return c==DeathCase::Armed?"armed":c==DeathCase::AmmoOnly?"ammo-only":c==DeathCase::Suppressed?"suppressed":"extra-life";
}
PlayerResources dying_pilot(DeathCase c)
{
    PlayerResources p;
    p.shields=25*one/2-1; p.energy=70*one; p.flags=2|quad_lasers_flag;
    p.lives=death_drops(c)?2:1; p.hostages_on_board=2; p.score=c==DeathCase::ExtraLife?49900:1234;
    p.inventory.primary_flags=c==DeathCase::AmmoOnly?29:31; p.inventory.secondary_flags=31;
    p.inventory.laser_level=3; p.inventory.primary_ammo[1]=200;
    p.inventory.secondary_ammo={9,6,9,4,5};
    return p;
}
DropTypes death_types()
{
    DropTypes t{};
    for (unsigned id:{3u,10u,11u,12u,13u,14u,15u,16u,17u,18u,19u,20u,21u,22u})
        t[id]={one/4,one/8,4,-1};
    return t;
}
descent::physics::DeathEffectParameters death_parameters()
{
    descent::physics::DeathEffectParameters e;
    e.flash_time=one/8; e.radii[0]=one/4; e.radii[1]=one/2;
    return e;
}
struct DeathRun : RadialRun {
    DeathRun(DeathCase c,bool bind):RadialRun(RadialCase::Closed,bind,dying_pilot(c),
        death_types(),death_parameters(),30*one) {
        flight.SetDeathRules({nullptr,death_drops(c)});
    }
};
std::vector<unsigned> death_ids(DeathCase c)
{
    if (!death_drops(c)) return {};
    std::vector<unsigned> ids{3,3,3,12};
    if (c==DeathCase::Armed) ids.push_back(13);
    for (unsigned id:{14u,15u,16u,17u,17u,20u,20u,20u,21u,21u,21u,19u,18u,18u})
        ids.push_back(id);
    if (c==DeathCase::AmmoOnly) for (unsigned i=0;i<3;++i) ids.push_back(22);
    ids.push_back(11);
    return ids;
}
void pilot_death_consumers()
{
    constexpr unsigned end=138, blast=122;
    unsigned states=0,reports=0,mutations=0;
    for (auto c:{DeathCase::Armed,DeathCase::AmmoOnly,DeathCase::Suppressed,DeathCase::ExtraLife}) {
        DeathRun observed(c,true);
        const auto initial=death_sample(observed); const auto initial_report=observed.report();
        const auto expected=death_ids(c);
        std::vector<DeathRunState> samples; std::vector<RadialReport> measured;
        for (unsigned n=1;n<=end;++n) {
            observed.tick(n);
            const auto curr=death_sample(observed); const auto report=observed.report();
            const auto& p=curr.pilot; const auto& radial=p.radial;
            require(same(curr,death_sample(observed)) && same(report,observed.report()),"death continuation: repeat read");
            require(p.stage==(n<blast?DeathStage::Tumbling:DeathStage::Exploded) &&
                p.elapsed==closing_clock(n)-closing_clock(1) &&
                p.explosion_age==(n<blast?0:closing_clock(n)-closing_clock(blast)) &&
                radial.dead && radial.ghost==(n>=blast) && radial.shields==-1 &&
                p.lives==dying_pilot(c).lives+(n>=blast && c==DeathCase::ExtraLife?1u:0u) && curr.hostages==2 &&
                same_inventory(curr.inventory,initial.inventory) && radial.score==dying_pilot(c).score+(n>=blast?100:0) &&
                radial.energy==70*one && radial.flags==initial.pilot.radial.flags &&
                report.count==2 && report.shots==1 && report.hit_count==(n>=blast?12u:7u) &&
                radial.kills==(n>=blast?3u:2u) && radial.level_kills==radial.kills, "death continuation: exact transition and player credit");
            require(observed.world->Contains(p.eye,p.segment) &&
                observed.world->TraceSight(radial.ship.ship.position,radial.ship.ship.segment,p.eye,nullptr).type==HitType::None,
                "death continuation: camera validity");
            require(curr.drops.size()==(n<blast?0:expected.size()),"death continuation: drop count and one-shot gate");
            if (n<blast) require(curr.debris.empty(),"death continuation: no breakup before blast");
            if (n>=blast) {
                require(radial.ship.ship.velocity==FixedVector{} &&
                    radial.ship.ship.rotational_velocity==FixedVector{} &&
                    radial.ship.ship.position==samples[blast-2].pilot.radial.ship.ship.position,
                    "death continuation: ghost anchored");
                require(std::count(curr.messages.begin(),curr.messages.end(),PickupResult{0,false,2,PickupKind::Hostage})==1,
                    "death continuation: one hostage loss notification");
                for (std::size_t i=0;i<curr.drops.size();++i) {
                    const auto& d=curr.drops[i]; const auto id=expected[i];
                    require(d.item.id==id && d.item.count==(id==13?200:1) &&
                        d.present && d.sphere.active && d.sphere.radius==one/4 &&
                        observed.world->Contains(d.sphere.position,d.sphere.segment),
                        "death continuation: stable dropped item identity and geometry");
                    if (id==11) {
                        require(d.item.lifetime>0 && d.item.lifetime<PowerupDrop::immortal,
                            "death continuation: finite concussion packet");
                        if (n>blast) require(d.item.lifetime==samples.back().drops[i].item.lifetime-
                            (closing_clock(n)-closing_clock(n-1)),"death continuation: packet countdown");
                    } else require(d.item.lifetime==PowerupDrop::immortal,"death continuation: immortal equipment");
                    if (n==blast) require(d.item.animation.frame==0 &&
                        d.item.animation.time_left==one/8-(closing_clock(n)-closing_clock(n-1)),
                        "death continuation: creation tick animation update");
                }
            }
            if (n==blast) {
                // A zero-shield, unmoving, other-type robot was already exposed
                // to the original two blasts. The restored player-owned blast
                // now reaches this recipient without the robot type exclusion.
                const auto& target=radial.robots[7];
                const auto& before=samples.back().pilot.radial.robots[7];
                const auto origin=radial.ship.ship.position;
                const auto distance=descent::math::QuickMagnitude(descent::math::Subtract(target.motion.position,origin));
                require(origin==FixedVector{0,0,915163} &&
                    target.motion.position==FixedVector{12*one,0,3*one/2} &&
                    distance==915163-3*one/2+3*(12*one)/8 &&
                    distance>0 && distance<40*one && target.visible && target.shields==-1887087 &&
                    before.shields==0 && !target.exploding && target.motion.velocity==before.motion.velocity &&
                    observed.world->ObjectVisible(origin,radial.ship.ship.segment,target.motion.position,nullptr,nullptr),
                    "death continuation: exposed zero-shield recipient killed by player explosion");
                require(radial.robots[0].shields<100*one && radial.robots[1].shields<100*one &&
                    radial.robots[6].shields==100*one && radial.robots[0].motion.velocity!=FixedVector{} &&
                    radial.robots[1].motion.velocity!=FixedVector{} &&
                    radial.robots[6].motion.velocity==FixedVector{},
                    "death continuation: player-owned range and type filter");
                const std::array<int,12> hits{2,3,4,7,2,3,7,0,1,2,5,7};
                require(std::equal(hits.begin(),hits.end(),report.hits.begin()),
                    "death continuation: exact ordered robot damage callbacks");
                if (c==DeathCase::ExtraLife) require(radial.score==50000 && p.lives==2,
                    "death continuation: extra life credited during breakup");
                require(curr.debris.size()==2 && curr.debris[0].index==0 && curr.debris[1].index==1,
                    "death continuation: two fragments at blast");
                const auto dt=closing_clock(n)-closing_clock(n-1);
                for (std::size_t i=0;i<curr.debris.size();++i) {
                    const auto& d=curr.debris[i];
                    require(d.left==2*one-dt && d.radius==(i?one/2:one/4) && d.robot_slot==-1 &&
                        d.position!=origin && observed.world->Contains(d.position,d.segment),
                        "death continuation: birth tick debris motion");
                }
                if (!expected.empty()) require(std::any_of(curr.drops.begin(),curr.drops.end(),
                    [&](const DropSample& d){return d.sphere.position!=origin;}),
                    "death continuation: drops already move at blast endpoint");
                std::cout<<"death "<<death_name(c)<<" exposed robot7 distance "<<distance
                    <<" historical damage "<<50*one-Timestamp(distance)*50*one/(40*one)
                    <<" shield "<<target.shields<<" stationary velocity "<<target.motion.velocity[0]
                    <<"/"<<target.motion.velocity[1]<<"/"<<target.motion.velocity[2]<<std::endl;
                auto changed=curr; ++changed.hostages;
                require(!same(curr,changed),"death continuation: hostage mutation"); ++mutations;
                changed=curr; ++changed.inventory.secondary_ammo[0];
                require(!same(curr,changed),"death continuation: inventory mutation"); ++mutations;
                changed=curr; ++changed.debris[0].left;
                require(!same(curr,changed),"death continuation: debris lifetime mutation"); ++mutations;
                changed=curr; ++changed.debris[0].velocity[0];
                require(!same(curr,changed),"death continuation: debris velocity mutation"); ++mutations;
                changed=curr; changed.messages.clear();
                require(!same(curr,changed),"death continuation: loss notification mutation"); ++mutations;
                if (!expected.empty()) {
                    changed=curr; ++changed.drops[0].item.count;
                    require(!same(curr,changed),"death continuation: cargo mutation"); ++mutations;
                    changed=curr; ++changed.drops[0].sphere.position[0];
                    require(!same(curr,changed),"death continuation: drop motion mutation"); ++mutations;
                    changed=curr; ++changed.drops[0].item.animation.time_left;
                    require(!same(curr,changed),"death continuation: drop animation mutation"); ++mutations;
                }
            }
            if (n==1 || n==121 || n==blast || n==blast+1 || n==end) {
                std::cout<<"death "<<death_name(c)<<" tick "<<n<<" elapsed "<<p.elapsed<<" age "<<p.explosion_age
                    <<" ghost "<<radial.ghost<<" drops "<<curr.drops.size()<<" debris "<<curr.debris.size()
                    <<" flashes "<<curr.flashes.size()<<" lives "<<p.lives<<" ship-z "<<radial.ship.ship.position[2]
                    <<" robot7 "<<radial.robots[7].shields<<" kills "<<radial.kills<<" score "<<radial.score
                    <<" callbacks "<<report.count<<"/"<<report.hit_count<<"/"<<report.shots
                    <<" other "<<report.unexpected<<"/"<<report.wall<<"/"<<report.rejected<<std::endl;
            }
            samples.push_back(curr); measured.push_back(report);
        }
        // Public continuation is a separate action, never used to advance a
        // prefix. The final normal flight is compared before this action.
        // Audio queues are consumptive, so use a separate disposable run;
        // never drain the bound/unbound state-comparison runs.
        DeathRun sound_run(c,false);
        unsigned explosion_cues=0,fireball_cues=0,kill_events=0;
        for (unsigned n=1;n<=end;++n) {
            sound_run.tick(n);
            const auto kills=sound_run.laser->TakeRobotKills();
            if (n==1) {
                require(kills.size()==2 && kills[0].slot==4 && kills[1].slot==3,
                    "death continuation: enemy kills order");
                for (const auto& k:kills) require(k.cause==RobotKillCause::Blast &&
                    k.source_robot==0 && !k.credited && !k.points && k.score==dying_pilot(c).score &&
                    !k.extra_lives,"death continuation: enemy kill not credited");
            } else if (n==blast) {
                require(kills.size()==1 && kills[0].slot==7 && kills[0].cause==RobotKillCause::Blast &&
                    kills[0].source_robot==-1 && kills[0].credited && kills[0].points==100 &&
                    kills[0].score==dying_pilot(c).score+100 &&
                    kills[0].extra_lives==(c==DeathCase::ExtraLife?1:0),
                    "death continuation: player blast kill record");
                std::cout<<"death "<<death_name(c)<<" credit slot "<<kills[0].slot<<" owner "
                    <<kills[0].source_robot<<" points "<<kills[0].points<<" score "<<kills[0].score
                    <<" extra lives "<<kills[0].extra_lives<<std::endl;
            } else require(kills.empty(),"death continuation: no repeat kill");
            kill_events+=static_cast<unsigned>(kills.size());
            for (const auto& sound:sound_run.laser->TakeCombatSounds(sound_run.flight.State())) {
                if (sound.cue==CombatCue::ShipExplosion) {
                    require(n==blast && sound.id==CombatSound::ship_explosion &&
                        sound.position==sound_run.flight.State().position &&
                        sound.segment==sound_run.flight.State().segment,
                        "death continuation: one positional explosion cue at transition");
                    ++explosion_cues;
                }
                if (sound.cue==CombatCue::ShipFireball) {
                    require(n<blast && sound.id==CombatSound::ship_fireball,
                        "death continuation: tumble cue precedes explosion");
                    ++fireball_cues;
                }
            }
        }
        require(explosion_cues==1 && fireball_cues>0 && kill_events==3 &&
            same(samples.back(),death_sample(sound_run)),
            "death continuation: independent sound drain witness");
        std::cout<<"death "<<death_name(c)<<" audio cues "<<fireball_cues<<"/"<<explosion_cues<<std::endl;
        const auto continued=[&](DeathRun& run) {
            const auto before=death_sample(run);
            require(run.flight.ContinueAfterDeath() && !run.flight.ContinueAfterDeath(),
                "death continuation: exactly one accepted continuation");
            const auto& p=run.pickups->Player();
            require(static_cast<unsigned>(p.lives)+1==before.pilot.lives && p.score==dying_pilot(c).score+100 && !p.hostages_on_board &&
                run.flight.Ticks()==end,"death continuation: life decrement and clock");
            if (c==DeathCase::Suppressed) {
                require(run.flight.Finished() && run.flight.Exit()==MineExit::GameOver &&
                    run.flight.Death().Stage()==DeathStage::GameOver,"death continuation: last life");
            } else {
                const auto after=death_sample(run);
                require(!run.flight.Finished() && after.pilot.stage==DeathStage::Flying &&
                    !p.dead && !p.ghost && p.energy==100*one && p.shields==100*one && p.flags==2 &&
                    same_inventory(p.inventory,NewShipInventory(1)) &&
                    same(Sample{0,0,after.pilot.radial.ship.ship},Sample{0,0,initial.pilot.radial.ship.ship}) &&
                    after.flashes.empty() && after.debris.empty() &&
                    equal_death_vector(before.drops,after.drops) &&
                    after.pilot.radial.kills==before.pilot.radial.kills,
                    "death continuation: new ship and retained world drops");
            }
        };
        for (unsigned n=1;n<=end;++n) {
            DeathRun bound(c,true),plain(c,false);
            for (unsigned k=1;k<=n;++k) { bound.tick(k); plain.tick(k); }
            require(same(samples[n-1],death_sample(bound)) && same(samples[n-1],death_sample(plain)) &&
                same(measured[n-1],bound.report()),"death continuation: independent prefix");
            if (n==121) {
                const auto before=death_sample(plain);
                require(!plain.flight.ContinueAfterDeath() && same(before,death_sample(plain)),
                    "death continuation: reject premature continue");
            }
            if (n==end) {
                continued(bound); continued(plain);
                if (c!=DeathCase::Suppressed) require(same(death_sample(bound),death_sample(plain)),
                    "death continuation: independent respawn");
            }
        }
        continued(observed);
        observed.flight.Reset();
        require(same(initial,death_sample(observed)) && same(initial_report,observed.report()),
            "death continuation: full reset after terminal action");
        states+=2*end; reports+=end;
    }
    require(states==1104 && reports==552 && mutations==26,"death continuation: totals");
    std::cout<<"death continuation totals: "<<states<<" state, "<<reports<<" report prefix comparisons, "
        <<mutations<<" mutations"<<std::endl;
}


// Different capacity owners: a reserved logical slot gate at pilot breakup,
// and bounded visual impact storage, which is not the historical object pool.
void death_capacity_controls()
{
    unsigned cases=0;
    for (unsigned reserved:{347u,348u,349u}) for (bool drop:{false,true}) {
        const auto world=collision_fixture::Corridor(1).Build();
        PlayerResources pilot; pilot.dead=true; pilot.shields=-1; pilot.flags=quad_lasers_flag;
        DropTypes types{}; types[12]={one/4,one/8,4,-1};
        auto items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},pilot,1,types);
        LaserDefinition d; d.wait=one/4; d.radius=one/4; d.length=one;
        d.lifetime=one; d.speed.fill(20*one);
        std::array<LaserDefinition,4> definitions; definitions.fill(d);
        auto gun=std::make_shared<D1Laser>(definitions,std::array<FixedVector,8>{},world,items);
        // Sparse reserved level indices, NOT 348 live objects or a real DOS
        // exhausted allocator. One eligible movable recipient, no AI/weapon.
        HomingTargets targets(reserved);
        HomingRobot target; target.position={0,0,8*one}; target.segment=0;
        target.radius=one/2; target.strength=100*one; target.mass=2*one;
        target.movable=true; target.type_id=1; target.score_value=100; target.death_clip=5; target.death_time=one/2;
        targets[0]=target; gun->BindRobots(std::move(targets));
        FlightSimulation flight({}, {3*one,one/16,12*one,one/4,0},world,one,false,
            nullptr,nullptr,nullptr,nullptr,items,gun);
        flight.SetDeathRules({nullptr,drop});
        for (unsigned n=1;n<=120;++n) flight.Advance({},elapsed_at(n)-elapsed_at(n-1));
        require(flight.Death().Elapsed()==2*one && !items->Player().ghost &&
            items->Objects().empty() && gun->RobotShields(0)==100*one,
            "death capacity: opening boundary");
        flight.Advance({},elapsed_at(121)-elapsed_at(120));
        const auto occupied=reserved+1+(drop?1u:0u);
        const bool admitted=occupied<D1Pickups::max_objects;
        require(flight.Death().Exploded() && items->Player().ghost &&
            items->Objects().size()==(drop?1u:0u) &&
            gun->RobotShields(0)==(admitted?60:100)*one &&
            (gun->RobotMotion(0).velocity!=FixedVector{})==admitted &&
            !gun->RobotKills() && !items->Player().score,
            "death capacity: allocation admission and recipient effect");
        const auto cues=gun->TakeCombatSounds(flight.State());
        require(std::count_if(cues.begin(),cues.end(),[](const auto& cue) {
            return cue.cue==CombatCue::ShipExplosion;
        })==1,"death capacity: independent explosion cue");
        const auto shields=gun->RobotShields(0); const auto count=items->Objects().size();
        flight.Advance({},elapsed_at(122)-elapsed_at(121));
        require(gun->RobotShields(0)==shields && items->Objects().size()==count &&
            gun->TakeCombatSounds(flight.State()).empty(),"death capacity: not retried");
        std::cout<<"death capacity reserved "<<reserved<<" drop "<<drop<<" occupied estimate "<<occupied
            <<" admitted "<<admitted<<" shield "<<shields<<" drops "<<count<<std::endl;
        ++cases;
    }
    require(cases==6,"death capacity: totals");
}
struct ImpactPoolRun {
    std::shared_ptr<D1Collision> world=collision_fixture::Corridor(1).Build();
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    static PlayerResources pilot() {
        PlayerResources p; p.flags=invulnerable_flag; p.inventory.secondary_ammo[0]=2; return p;
    }
    static std::shared_ptr<D1Laser> laser(bool visual,const std::shared_ptr<D1Collision>& world,
                                        const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition d; d.wait=one/60; d.radius=one/4; d.length=one;
        d.lifetime=one; d.speed.fill(1024*one); d.strength.fill(one);
        d.impact_clip=visual?4:-1; d.impact_size=one;
        std::array<LaserDefinition,4> definitions; definitions.fill(d);
        auto missile=d; missile.wait=one/4; missile.speed.fill(2*one);
        missile.strength.fill(12*one); missile.damage_radius=10*one;
        missile.lifetime=one/60-1; missile.ammo_usage=1; missile.impact_clip=5;
        auto g=std::make_shared<D1Laser>(definitions,std::array<FixedVector,8>{},
            world,items,nullptr,1,nullptr,std::nullopt,std::nullopt,std::nullopt,std::nullopt,missile);
        HomingRobot target; target.position={0,0,8*one}; target.segment=0;
        target.radius=one/2; target.strength=one; target.mass=2*one;
        target.movable=false; target.type_id=1; target.score_value=100; target.death_clip=5; target.death_time=one/2;
        g->BindRobots({target}); return g;
    }
    ImpactPoolRun(bool visual):items(std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},pilot())),
        gun(laser(visual,world,items)),flight(robot_pilot(RobotFixture::FireClear),
            {3*one,one/16,12*one,one/4,0},world,one,false,nullptr,nullptr,nullptr,nullptr,items,gun) {}
    void tick(unsigned n,bool primary,bool missile) {
        FlightAxes axes{}; axes.fire=primary; axes.fire_secondary=missile;
        flight.Advance(axes,elapsed_at(n)-elapsed_at(n-1));
    }
};
void visual_capacity_controls()
{
    ImpactPoolRun full(true),empty(false);
    // Primary impacts do not have a radial effect. Fill the actual visual
    // pool through live wall contacts, with matched negative-clip control.
    for (unsigned n=1;n<=75;++n) {
        full.tick(n,true,false); empty.tick(n,true,false);
        require(full.gun->Impacts().size()<=128 && empty.gun->Impacts().empty() &&
            full.gun->RobotShields(0)==one && empty.gun->RobotShields(0)==one &&
            same(Sample{n,full.flight.GameTime(),full.flight.State()},
                 Sample{n,empty.flight.GameTime(),empty.flight.State()}),
            "visual capacity: matched live primary filling");
    }
    // Stop firing for one tick, retire the pending primary pair.
    full.tick(76,false,false); empty.tick(76,false,false);
    require(full.gun->Bolts().empty() && empty.gun->Bolts().empty() &&
        full.gun->Impacts().size()==128 && empty.gun->Impacts().empty(),
        "visual capacity: full versus empty before secondary");
    const auto prior=full.gun->Impacts();
    full.tick(77,false,true); empty.tick(77,false,true);
    const auto& impacts=full.gun->Impacts();
    const auto& clear=empty.gun->Impacts();
    require(impacts.size()==128 && clear.size()==2 && full.gun->Bolts().empty() &&
        empty.gun->Bolts().empty() && full.gun->RobotShields(0)==empty.gun->RobotShields(0) &&
        full.gun->RobotShields(0)<0 && full.gun->RobotKills()==1 && empty.gun->RobotKills()==1 &&
        full.items->Player().score==100 && empty.items->Player().score==100 &&
        full.items->Player().shields==100*one && empty.items->Player().shields==100*one &&
        same(Sample{77,full.flight.GameTime(),full.flight.State()},
             Sample{77,empty.flight.GameTime(),empty.flight.State()}),
        "visual capacity: radial damage/credit independent of visual pool");
    for (unsigned i=0;i<126;++i) {
        auto expected=prior[i+2]; expected.age+=static_cast<Fixed>(closing_clock(77)-closing_clock(76));
        require(same(impacts[i],expected),"visual capacity: oldest two evicted only");
    }
    for (unsigned i=0;i<2;++i) {
        auto expected=clear[i]; expected.slot=prior[i].slot;
        require(same(impacts[126+i],expected) && impacts[126+i].clip==5,
            "visual capacity: exact recycled effect slot and identical new blast");
    }
    for (auto* run:{&full,&empty}) {
        const auto kills=run->gun->TakeRobotKills();
        require(kills.size()==1 && kills[0].slot==0 && kills[0].source_robot==-1 &&
            kills[0].cause==RobotKillCause::Blast && kills[0].credited && kills[0].points==100,
            "visual capacity: one credited kill record");
    }
    std::cout<<"visual capacity prior "<<prior.size()<<" new "<<impacts.size()<<"/"<<clear.size()
        <<" evicted "<<prior[0].slot<<"/"<<prior[1].slot<<" shield "<<full.gun->RobotShields(0)
        <<" score "<<full.items->Player().score<<std::endl;
}


// Continuation, not prefix replay: the saved source is destroyed; new owners
// are constructed from the same immutable synthetic fixture before loading.
template<class F> void reject_checkpoint(F&& f,const char* message)
{
    bool rejected=false;
    try { f(); } catch (const std::invalid_argument&) { rejected=true; }
    require(rejected,message);
}
void ordered_door_restore()
{
    unsigned endpoints=0,loads=0,rejections=0,order_controls=0;
    for (const DoorOrder order:{DoorOrder{0,1,2},DoorOrder{2,0,1}}) {
        const auto start=robot_pilot(RobotFixture::Near);
        MultiDoorRun uninterrupted(false,false,start,RobotFixture::Near);
        auto source=std::make_unique<MultiDoorRun>(false,true,start,RobotFixture::Near);
        uninterrupted.setup(order); source->setup(order);
        for (unsigned n=1;n<=350;++n) { uninterrupted.tick(n); source->tick(n); }
        const auto before=read_guard(*source);
        const auto previous_report=source->report();
        const auto saved=source->flight.CaptureCheckpoint();
        require(same(before,read_guard(*source)) && same(previous_report,source->report()) &&
                same(before,read_guard(uninterrupted)), "door restore: capture changes state");
        require(saved.ticks==350 && saved.doors && saved.doors->active==
                std::vector<std::size_t>(order.begin(),order.end()) &&
                saved.doors->changed.size()==3 && saved.launcher.targets.size()==1,
                "door restore: active identities or live robot missing");
        source.reset();
        auto fresh=[&](){return std::make_unique<MultiDoorRun>(false,true,start,RobotFixture::Near);};
        auto once=fresh(), repeated=fresh();
        const auto empty=read_guard(*once);
        const auto empty_report=once->report();
        auto bad=saved;
        bad.remainder=1'000'000'000;
        reject_checkpoint([&]{once->flight.RestoreCheckpoint(bad);},"door restore: accepted invalid remainder");
        require(same(empty,read_guard(*once)) && same(empty_report,once->report()),"door restore: remainder contaminates candidate");
        ++rejections;
        bad=saved; bad.doors->active[1]=bad.doors->active[0];
        reject_checkpoint([&]{once->flight.RestoreCheckpoint(bad);},"door restore: accepted duplicate active ID");
        require(same(empty,read_guard(*once)) && same(empty_report,once->report()),"door restore: active duplicate contaminates candidate");
        ++rejections;
        bad=saved; bad.launcher.free_slots[1]=bad.launcher.free_slots[0];
        reject_checkpoint([&]{once->flight.RestoreCheckpoint(bad);},"door restore: accepted duplicate pool slot");
        require(same(empty,read_guard(*once)) && same(empty_report,once->report()),"door restore: slot duplicate contaminates candidate");
        ++rejections;
        bad=saved; ++bad.launcher.targets[0].slot;
        reject_checkpoint([&]{once->flight.RestoreCheckpoint(bad);},"door restore: accepted mismatched robot slot");
        require(same(empty,read_guard(*once)) && same(empty_report,once->report()),"door restore: wrong robot contaminates candidate");
        ++rejections;
        // The rejected candidate is usable for the original record.
        once->flight.RestoreCheckpoint(saved); repeated->flight.RestoreCheckpoint(saved);
        loads+=2;
        require(same(empty_report,once->report()) && same(empty_report,repeated->report()),
                "door restore: historical callbacks replayed");
        // A different, valid permutation of the exact same three active IDs
        // represents a distinct logical state even when all public door fields match.
        auto alternate=fresh();
        auto permuted=saved; std::swap(permuted.doors->active[0],permuted.doors->active[1]);
        alternate->flight.RestoreCheckpoint(permuted); ++loads;
        require(same(read_guard(*alternate),before),"door restore: permutation changed pre-tick public projection");
        for (unsigned n=350;n<=356;++n) {
            if (n>350) {
                for (auto* run:{&uninterrupted,once.get(),repeated.get(),alternate.get()}) run->tick(n);
            }
            const auto expected=read_guard(uninterrupted);
            require(same(expected,read_guard(*once)) && same(expected,read_guard(*repeated)),
                    "door restore: public state differs at "+std::to_string(n));
            endpoints+=2;
            if (n==351) {
                require(expected.doors.active==1 && expected.doors.status[order[1]].phase[0]==DoorPhase::Closing &&
                    alternate->doors->ActiveCount()==1 && alternate->doors->Status(order[0]).phase[0]==DoorPhase::Closing &&
                    !same(expected,read_guard(*alternate)),"door restore: active order not causally effective");
                ++order_controls;
                std::cout<<"door restore tick 351 survivor "<<order[1]<<" alternate "<<order[0]
                         <<" robot visibility "<<expected.ai.visibility<<" alternate "<<alternate->laser->Awareness(0).visibility<<'\n';
            }
            if (n==352) require(expected.doors.active==0,"door restore: late retirement");
            // Repeatedly replace the entire instance, including its observers.
            if (n<356) {
                const auto snapshot=read_guard(*repeated); const auto report=repeated->report();
                const auto next=repeated->flight.CaptureCheckpoint();
                require(same(snapshot,read_guard(*repeated)) && same(report,repeated->report()),
                        "door restore: recapture changed state");
                repeated.reset(); repeated=fresh();
                repeated->flight.RestoreCheckpoint(next); ++loads;
                require(same(expected,read_guard(*repeated)) && same(empty_report,repeated->report()),
                        "door restore: repeated boundary or report");
                ++endpoints;
            }
        }
        reject_checkpoint([&]{once->flight.RestoreCheckpoint(saved);},"door restore: accepted non-fresh runtime");
        ++rejections;
    }
    require(endpoints==40 && loads==18 && rejections==10 && order_controls==2,"door restore: totals");
    std::cout<<"door restore totals: "<<endpoints<<" comparisons, "<<loads<<" loads, "
             <<rejections<<" rejected, "<<order_controls<<" alternate orders\n";
}
bool same(const PlayerResources& a,const PlayerResources& b)
{
    const auto& x=a.inventory; const auto& y=b.inventory;
    return a.energy==b.energy && a.shields==b.shields && a.flags==b.flags && a.lives==b.lives &&
        a.dead==b.dead && a.ghost==b.ghost && a.endlevel==b.endlevel && a.cloak_time==b.cloak_time &&
        a.invulnerable_time==b.invulnerable_time && a.signature==b.signature && a.total_kills==b.total_kills &&
        a.score==b.score && a.hostages_on_board==b.hostages_on_board && x.primary_flags==y.primary_flags &&
        x.secondary_flags==y.secondary_flags && x.laser_level==y.laser_level && x.primary_ammo==y.primary_ammo &&
        x.secondary_ammo==y.secondary_ammo && x.primary==y.primary && x.secondary==y.secondary;
}
struct BufferedRun {
    std::shared_ptr<D1Collision> world=collision_fixture::Corridor(2).Build();
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{});
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<ContactEvents> events;
    static auto launcher(const std::shared_ptr<D1Collision>& world,const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition d; d.wait=one/4; d.energy=2*one; d.radius=one/4; d.length=one;
        d.lifetime=2*one; d.speed.fill(2*one); d.strength.fill(one); d.flash_sound=10;
        std::array<LaserDefinition,4> levels; levels.fill(d);
        auto missile=d; missile.energy=0; missile.ammo_usage=1; missile.damage_radius=one;
        missile.impact_clip=4; missile.impact_size=one; missile.flash_sound=12;
        auto flare=d; flare.energy=one; flare.lifetime=4*one; flare.light=one; flare.flash_sound=13;
        return std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},world,items,nullptr,1,nullptr,
            std::nullopt,std::nullopt,std::nullopt,std::nullopt,missile,std::nullopt,std::nullopt,
            std::nullopt,std::nullopt,flare);
    }
    explicit BufferedRun(bool bound):gun(launcher(world,items)),
        flight({}, {3*one,one/16,12*one,one/4,0},world,one,false,nullptr,nullptr,nullptr,nullptr,items,gun) {
        if (bound) { events=std::make_shared<ContactEvents>(); gun->SetProjectileObserver(events); }
    }
    void prefix() {
        FlightAxes first{}; first.fire=true; first.pitch=1; first.heading=-1;
        flight.Advance(first,20'000'000);
        FlightAxes taps{}; taps.fire=true; taps.fire_secondary=true; taps.fire_flare=true;
        flight.Advance(taps,2'000'000);
        require(flight.Ticks()==1 && gun->Bolts().size()==2,"buffered: missing first live pair");
    }
};
struct BufferedSample {
    Sample pose;
    PlayerResources pilot;
    D1Flash palette;
    std::vector<LaserBolt> bolts;
    std::vector<LaserImpact> impacts;
    std::array<MuzzleLight,8> lights;
};
BufferedSample read_buffered(const BufferedRun& r)
{
    return {read(r.flight),r.items->Player(),r.items->Palette(),r.gun->Bolts(),r.gun->Impacts(),r.gun->MuzzleLights()};
}
bool same(const BufferedSample& a,const BufferedSample& b)
{
    if (!same(a.pose,b.pose) || !same(a.pilot,b.pilot) || a.palette.Colors()!=b.palette.Colors() ||
        a.bolts.size()!=b.bolts.size() || a.impacts.size()!=b.impacts.size()) return false;
    for (std::size_t i=0;i<a.bolts.size();++i) if (!same(a.bolts[i],b.bolts[i])) return false;
    for (std::size_t i=0;i<a.impacts.size();++i) if (!same(a.impacts[i],b.impacts[i])) return false;
    for (std::size_t i=0;i<a.lights.size();++i) if (!same(a.lights[i],b.lights[i])) return false;
    return true;
}
bool same(const CombatSound& a,const CombatSound& b)
{
    return a.id==b.id && a.segment==b.segment && a.position==b.position &&
        a.left==b.left && a.right==b.right && a.cue==b.cue;
}
void buffered_restore()
{
    BufferedRun control(false);
    auto source=std::make_unique<BufferedRun>(true);
    control.prefix(); source->prefix();
    const auto state=read_buffered(*source);
    const auto saved=source->flight.CaptureCheckpoint();
    require(same(state,read_buffered(*source)) && same(state,read_buffered(control)) &&
        saved.ticks==1 && saved.remainder==320'000'000 && saved.fire && saved.secondary && saved.flare &&
        saved.pitch!=0 && saved.heading!=0 && saved.launcher.bolts.size()==2,
        "buffered: missing retained inputs or capture changed state");
    source.reset();
    auto once=std::make_unique<BufferedRun>(true);
    auto repeated=std::make_unique<BufferedRun>(true);
    auto stripped=std::make_unique<BufferedRun>(true);
    once->flight.RestoreCheckpoint(saved); repeated->flight.RestoreCheckpoint(saved);
    auto no_taps=saved; no_taps.fire=no_taps.secondary=no_taps.flare=false;
    stripped->flight.RestoreCheckpoint(no_taps);
    require(!once->events->salvos && !once->events->count && !repeated->events->salvos &&
        same(state,read_buffered(*once)) && same(state,read_buffered(*repeated)) &&
        same(state,read_buffered(*stripped)),"buffered: restore replay or pre-tick mismatch");
    unsigned endpoints=2,loads=3;
    auto compare=[&] {
        const auto expected=read_buffered(control);
        require(same(expected,read_buffered(*once)) && same(expected,read_buffered(*repeated)),
                "buffered: restored projection mismatch");
        endpoints+=2;
    };
    for (auto* r:{&control,once.get(),repeated.get(),stripped.get()}) r->flight.Advance({},11'333'333);
    compare();
    require(control.flight.Ticks()==1 && stripped->flight.Ticks()==1,
            "buffered: one nanosecond early");
    auto just_before=repeated->flight.CaptureCheckpoint();
    require(just_before.remainder==999'999'980 && just_before.secondary && just_before.flare,
            "buffered: exact pre-tick accumulator");
    repeated.reset(); repeated=std::make_unique<BufferedRun>(true);
    repeated->flight.RestoreCheckpoint(just_before); ++loads;
    for (auto* r:{&control,once.get(),repeated.get(),stripped.get()}) r->flight.Advance({},1);
    compare();
    const auto after=read_buffered(control), without=read_buffered(*stripped);
    std::cout<<"buffered restore tick 2 bolts "<<after.bolts.size()<<"/"<<without.bolts.size()
             <<" ammo "<<after.pilot.inventory.secondary_ammo[0]<<"/"<<without.pilot.inventory.secondary_ammo[0]
             <<" energy "<<after.pilot.energy<<"/"<<without.pilot.energy<<'\n';
    require(after.pose.tick==2 && after.bolts.size()==4 && without.bolts.size()==2 &&
        after.pilot.inventory.secondary_ammo[0]+1==without.pilot.inventory.secondary_ammo[0] &&
        after.pilot.energy==without.pilot.energy-3*one/4 && !same(after,without),
        "buffered: stripped taps did not affect next tick");
    for (unsigned n=3;n<=30;++n) {
        FlightAxes axes{}; axes.fire=n==20; axes.forward=n<=8;
        for (auto* r:{&control,once.get(),repeated.get()}) r->flight.Advance(axes,elapsed_at(n)-elapsed_at(n-1));
        require(control.flight.Ticks()==n,"buffered: wrong continuation tick");
        compare();
        const auto next=repeated->flight.CaptureCheckpoint();
        repeated.reset(); repeated=std::make_unique<BufferedRun>(true);
        repeated->flight.RestoreCheckpoint(next); ++loads;
        require(same(read_buffered(control),read_buffered(*repeated)) && !repeated->events->salvos &&
                !repeated->events->count,"buffered: repeated load replay or mismatch");
        ++endpoints;
    }
    const auto drain=[](BufferedRun& r){return r.gun->TakeCombatSounds(r.flight.State());};
    auto a=drain(control),b=drain(*once),c=drain(*repeated);
    require(!a.empty() && a.size()==b.size() && a.size()==c.size(),"buffered: missing pending cue sequence");
    for (std::size_t i=0;i<a.size();++i) require(same(a[i],b[i]) && same(a[i],c[i]),"buffered: cue identity");
    require(drain(control).empty() && drain(*once).empty() && drain(*repeated).empty(),"buffered: repeated cue");
    compare();
    require(endpoints==92 && loads==32,"buffered: totals");
    std::cout<<"buffered restore totals: "<<endpoints<<" comparisons, "<<loads<<" loads, "<<a.size()<<" cues\n";
}

void capture_exclusion_controls()
{
    BufferedRun fresh(true);
    const auto empty=read_buffered(fresh);
    reject_checkpoint([&]{(void)fresh.flight.CaptureCheckpoint();},"capture exclusion: accepted before completed tick");
    require(same(empty,read_buffered(fresh)) && !fresh.events->salvos && !fresh.events->count,
            "capture exclusion: fresh capture changed runtime");
    DeathRun death(DeathCase::Suppressed,false);
    for (unsigned n=1;n<=122;++n) {
        death.tick(n);
        if (n!=1 && n!=122) continue;
        const auto before=death_sample(death);
        require(death.flight.Death().Active(),"capture exclusion: death not reached");
        reject_checkpoint([&]{(void)death.flight.CaptureCheckpoint();},"capture exclusion: accepted death");
        require(same(before,death_sample(death)),"capture exclusion: death capture changed runtime");
    }
    require(death.flight.Death().Exploded(),"capture exclusion: ghost not reached");
    std::cout<<"capture exclusions: initial, tumbling, ghost rejected without changing projections\n";
}


// Independent continuation of a blast wall. Contact events are controlled
// inputs at a completed boundary, not a reconstruction of weapon flight.
struct WallBlastRun {
    std::shared_ptr<D1Collision> world;
    std::shared_ptr<D1Doors> doors;
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{});
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<ContactEvents> shots;
    std::shared_ptr<descent::app::DoorActionReport> openings;
    static auto mine(unsigned count) {
        collision_fixture::Corridor corridor(3);
        for (unsigned i=0;i<count;++i) corridor.segments[i].walls[4]=corridor.segments[i+1].walls[5]=true;
        return corridor.Build();
    }
    static auto walls(unsigned count) {
        std::vector<DoorDefinition> result;
        for (unsigned i=0;i<count;++i) {
            const auto room=static_cast<int>(i);
            result.push_back({{{{room,4},{room+1,5}}},one,5,true,true,100*one});
        }
        return result;
    }
    static auto launcher(const std::shared_ptr<D1Collision>& world,const std::shared_ptr<D1Doors>& doors,
                         const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition d; d.wait=one/4; d.energy=2*one; d.radius=one/4; d.length=one;
        d.lifetime=one; d.speed.fill(20*one); d.strength.fill(one);
        std::array<LaserDefinition,4> levels; levels.fill(d);
        return std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},world,items,doors);
    }
    static FlightState start() {
        FlightState state;
        state.position={3*one,0,28*one}; state.segment=1;
        return state;
    }
    explicit WallBlastRun(unsigned count,bool bound):world(mine(count)),
        doors(std::make_shared<D1Doors>(walls(count),*world)),gun(launcher(world,doors,items)),
        flight(start(),{3*one,one/16,12*one,one/4,0},world,one,false,doors,nullptr,nullptr,nullptr,items,gun) {
        if (bound) {
            shots=std::make_shared<ContactEvents>(); gun->SetProjectileObserver(shots);
            openings=descent::app::ObserveDoors(*doors);
        }
    }
    void tick(unsigned n) {
        flight.Advance({},elapsed_at(n)-elapsed_at(n-1));
        require(flight.Ticks()==n,"wall blast: wrong tick");
    }
    void damage(unsigned id,Fixed amount) {
        require(doors->Contact(static_cast<int>(id+1),5,0,amount)==descent::physics::WallContactResult::Blastable,
                "wall blast: missing contact");
    }
    bool no_replay() const {
        return shots && openings && !shots->count && !shots->salvos && !shots->unexpected && !openings->Activations();
    }
};
struct WallBlastSample {
    BufferedSample gameplay;
    std::vector<DoorStatus> walls;
    DoorwayPermissions permissions;
    std::vector<bool> release;
};
WallBlastSample wall_blast_sample(const WallBlastRun& run)
{
    WallBlastSample s{{read(run.flight),run.items->Player(),run.items->Palette(),
        run.gun->Bolts(),run.gun->Impacts(),run.gun->MuzzleLights()},{},run.doors->Permissions(),{}};
    for (unsigned id=0;id<run.doors->Count();++id) {
        s.walls.push_back(run.doors->Status(id));
        s.release.push_back(run.doors->ReleasesAttachment(id,4));
        s.release.push_back(run.doors->ReleasesAttachment(id+1,5));
    }
    return s;
}
bool same(const WallBlastSample& a,const WallBlastSample& b)
{
    if (!same(a.gameplay,b.gameplay) || a.walls.size()!=b.walls.size() ||
        a.permissions!=b.permissions || a.release!=b.release) return false;
    for (unsigned id=0;id<a.walls.size();++id) if (!same(a.walls[id],b.walls[id])) return false;
    return true;
}
bool same_wall_sounds(const std::vector<WallExplosion>& a,const std::vector<WallExplosion>& b)
{
    if (a.size()!=b.size()) return false;
    for (unsigned i=0;i<a.size();++i)
        if (a[i].left!=b[i].left || a[i].right!=b[i].right) return false;
    return true;
}
// Integer arithmetic independent of the production Multiply/Size helpers.
unsigned wall_count(Timestamp age)
{
    const auto t=std::min<Timestamp>(age,one);
    return static_cast<unsigned>(32*(t*t/one)/one);
}
void wall_effect_oracle(const WallBlastRun& run,unsigned n,const std::vector<unsigned>& order)
{
    // All controlled break events happened after tick 1. The first
    // wall timer update and the first sound are on tick 2.
    const auto& effects=run.gun->Impacts();
    unsigned at=0;
    for (unsigned birth=2;birth<=std::min(n,61u);++birth) {
        const auto age=closing_clock(n)-closing_clock(birth-1);
        if (age>=2*one) continue;
        const auto first=wall_count(closing_clock(birth-1)-closing_clock(1));
        const auto last=wall_count(closing_clock(birth)-closing_clock(1));
        for (const auto id:order) for (unsigned i=first;i<last;++i) {
            require(at<effects.size(),"wall blast oracle: lost effect");
            const auto& e=effects[at++];
            require(e.segment==static_cast<int>(id+1) && e.clip==2 && e.age==age &&
                    e.size==0x48000+static_cast<Fixed>((0x90000u*i)/32) &&
                    e.velocity==FixedVector{} && e.attached_to==-1,
                    "wall blast oracle: wrong ordered birth, size or age");
        }
    }
    require(at==effects.size(),"wall blast oracle: extra effect");
}
void wall_picture_history_restore()
{
    auto fresh=[](){return std::make_unique<WallBlastRun>(1,true);};
    WallBlastRun staged(1,false),direct(1,false);
    auto source=fresh();
    for (auto* run:{&staged,&direct,source.get()}) run->tick(1);
    staged.damage(0,80*one); source->damage(0,80*one);
    const auto partial=wall_blast_sample(*source);
    const auto saved=source->flight.CaptureCheckpoint();
    require(same(partial,wall_blast_sample(*source)) && same(partial,wall_blast_sample(staged)) &&
            saved.doors && saved.doors->walls.size()==1 && !saved.doors->walls[0].elapsed &&
            saved.doors->exploding.empty() && partial.walls[0].hit_points==20*one && partial.walls[0].frame==3 &&
            !partial.permissions[0][4] && !partial.permissions[1][5] &&
            !partial.release[0] && !partial.release[1],"wall picture: damaged but not broken");
    source.reset();
    auto loaded=fresh();
    loaded->flight.RestoreCheckpoint(saved);
    require(same(partial,wall_blast_sample(*loaded)) && loaded->no_replay(),"wall picture: partial restore");
    unsigned loads=1,comparisons=1;
    staged.damage(0,1); loaded->damage(0,1); direct.damage(0,80*one+1);
    auto at_break=loaded->flight.CaptureCheckpoint();
    require(at_break.doors->walls[0].elapsed==0 && at_break.doors->walls[0].held_frame==3 &&
            at_break.doors->exploding==std::vector<std::size_t>{0},"wall picture: missing held frame");
    require(staged.doors->Status(0).hit_points==direct.doors->Status(0).hit_points &&
            staged.doors->Status(0).frame==3 && direct.doors->Status(0).frame==-1 &&
            staged.doors->Status(0).front==1 && direct.doors->Status(0).front==1 &&
            staged.doors->Permissions()==direct.doors->Permissions() &&
            staged.doors->Permissions()[0][4] && staged.doors->Permissions()[1][5] &&
            staged.doors->ReleasesAttachment(0,4) && staged.doors->ReleasesAttachment(1,5),
            "wall picture: prior picture independent of break and passage");
    loaded.reset(); loaded=fresh(); loaded->flight.RestoreCheckpoint(at_break); ++loads;
    for (unsigned n=1;n<=182;++n) {
        if (n>1) for (auto* run:{&staged,&direct,loaded.get()}) run->tick(n);
        const auto expected=wall_blast_sample(staged),other=wall_blast_sample(direct);
        require(same(expected,wall_blast_sample(*loaded)) && loaded->no_replay(),
                "wall picture: restore differs at "+std::to_string(n));
        ++comparisons;
        require(same(expected.gameplay,other.gameplay) && expected.permissions==other.permissions &&
            expected.release==other.release && expected.walls[0].hit_points==other.walls[0].hit_points &&
            expected.walls[0].time==other.walls[0].time,"wall picture: cosmetic history affected gameplay");
        const auto age=std::min<Timestamp>(one,closing_clock(n)-closing_clock(1));
        require(expected.walls[0].time==age &&
                expected.walls[0].frame==(age<=3*one/4?3:4) &&
                other.walls[0].frame==(age<=3*one/4?-1:4),"wall picture: strict threshold");
        wall_effect_oracle(staged,n,{0});
        if (n==46 || n==47 || n==61 || n==120 || n==180) {
            const auto checkpoint=loaded->flight.CaptureCheckpoint();
            loaded.reset(); loaded=fresh(); loaded->flight.RestoreCheckpoint(checkpoint); ++loads;
            require(same(expected,wall_blast_sample(*loaded)) && loaded->no_replay(),"wall picture: repeat restore");
            ++comparisons;
        }
        if (n==1 || n==12 || n==46 || n==47 || n==61 || n==180)
            std::cout<<"wall picture tick "<<n<<" age "<<age<<" HP "<<expected.walls[0].hit_points
                     <<" frames "<<expected.walls[0].frame<<"/"<<other.walls[0].frame
                     <<" effects "<<expected.gameplay.impacts.size()<<" shields "<<expected.gameplay.pilot.shields<<'\n';
    }
    require(staged.gun->Impacts().empty() && staged.items->Player().shields<100*one,
            "wall picture: missing effects expiry or actual pressure damage");
    const auto a=staged.gun->TakeWallSounds(),b=loaded->gun->TakeWallSounds(),c=direct.gun->TakeWallSounds();
    require(a.size()==1 && same_wall_sounds(a,b) && same_wall_sounds(a,c) && loaded->gun->TakeWallSounds().empty(),
            "wall picture: sound delivery");
    require(loads==7 && comparisons==188,"wall picture: totals");
    std::cout<<"wall picture totals: "<<comparisons<<" comparisons, "<<loads<<" loads, one sound\n";
}
void wall_explosion_order_restore()
{
    auto fresh=[](){return std::make_unique<WallBlastRun>(2,true);};
    WallBlastRun control(2,false);
    auto source=fresh();
    for (auto* run:{&control,source.get()}) {
        run->tick(1);
        // Far wall first, then near wall. Both breaks have the same age.
        run->damage(1,80*one+1); run->damage(0,80*one+1);
    }
    const auto saved=source->flight.CaptureCheckpoint();
    const auto before=wall_blast_sample(*source);
    require(saved.doors->exploding==std::vector<std::size_t>{1,0} &&
            saved.doors->walls.size()==2 && !saved.doors->walls[0].elapsed.value() &&
            !saved.doors->walls[1].elapsed.value() && same(before,wall_blast_sample(control)),
            "wall order: equal-age start");
    source.reset();
    auto once=fresh(),repeated=fresh(),reversed=fresh();
    const auto empty=wall_blast_sample(*once);
    unsigned rejects=0;
    for (unsigned which=0;which<4;++which) {
        auto bad=saved;
        if (which==0) bad.doors->exploding.pop_back();
        if (which==1) bad.doors->exploding[1]=bad.doors->exploding[0];
        if (which==2) bad.doors->walls[0].held_frame=4;
        if (which==3) bad.launcher.wall_sounds.emplace_back();
        reject_checkpoint([&]{once->flight.RestoreCheckpoint(bad);},"wall order: invalid checkpoint admitted");
        require(same(empty,wall_blast_sample(*once)) && once->no_replay(),"wall order: invalid checkpoint contaminated baseline");
        ++rejects;
    }
    once->flight.RestoreCheckpoint(saved); repeated->flight.RestoreCheckpoint(saved);
    auto alternate=saved; std::reverse(alternate.doors->exploding.begin(),alternate.doors->exploding.end());
    reversed->flight.RestoreCheckpoint(alternate);
    require(same(before,wall_blast_sample(*reversed)) && reversed->no_replay(),
            "wall order: pre-tick projections differ");
    unsigned comparisons=0,loads=3,first_effect=0,first_motion=0,first_damage=0;
    for (unsigned n=1;n<=182;++n) {
        if (n>1) for (auto* run:{&control,once.get(),repeated.get(),reversed.get()}) run->tick(n);
        const auto expected=wall_blast_sample(control),other=wall_blast_sample(*reversed);
        require(same(expected,wall_blast_sample(*once)) && same(expected,wall_blast_sample(*repeated)) &&
                once->no_replay() && repeated->no_replay(),"wall order: restore differs at "+std::to_string(n));
        comparisons+=2;
        wall_effect_oracle(control,n,{1,0});
        wall_effect_oracle(*reversed,n,{0,1});
        if (!first_effect && !expected.gameplay.impacts.empty()) {
            require(expected.gameplay.impacts.size()==2 && other.gameplay.impacts.size()==2 &&
                    expected.gameplay.impacts[0].segment==2 && other.gameplay.impacts[0].segment==1 &&
                    expected.gameplay.impacts[1].position!=other.gameplay.impacts[0].position,
                    "wall order: reassigning random draws did not change near-wall birth");
            first_effect=n;
        }
        if (!first_motion && !same(expected.gameplay.pose,other.gameplay.pose)) first_motion=n;
        if (!first_damage && expected.gameplay.pilot.shields!=other.gameplay.pilot.shields) first_damage=n;
        if (n==12) {
            // One raw unit of age is not a valid completed fixed-clock span.
            const auto snapshot=repeated->flight.CaptureCheckpoint();
            auto bad=snapshot; ++*bad.doors->walls[0].elapsed;
            auto retry=fresh();
            reject_checkpoint([&]{retry->flight.RestoreCheckpoint(bad);},"wall order: invalid age accepted");
            require(same(empty,wall_blast_sample(*retry)) && retry->no_replay(),"wall order: invalid age contaminated baseline");
            ++rejects;
            retry->flight.RestoreCheckpoint(snapshot); ++loads;
            require(same(expected,wall_blast_sample(*retry)) && retry->no_replay(),"wall order: valid age retry");
            ++comparisons;
        }
        if (n<182) {
            const auto checkpoint=repeated->flight.CaptureCheckpoint();
            require(same(expected,wall_blast_sample(*repeated)),"wall order: capture changed live state");
            repeated.reset(); repeated=fresh(); repeated->flight.RestoreCheckpoint(checkpoint); ++loads;
            require(same(expected,wall_blast_sample(*repeated)) && repeated->no_replay(),"wall order: repeat restore");
            ++comparisons;
        }
        if (n==12 || n==46 || n==47 || n==61 || n==180)
            std::cout<<"wall order tick "<<n<<" effects "<<expected.gameplay.impacts.size()
                     <<" shields "<<expected.gameplay.pilot.shields<<"/"<<other.gameplay.pilot.shields
                     <<" z "<<expected.gameplay.pose.ship.position[2]<<"/"<<other.gameplay.pose.ship.position[2]<<'\n';
    }
    require(first_effect==12 && first_motion && first_damage &&
            control.gun->Impacts().empty() && repeated->gun->Impacts().empty(),
            "wall order: missing causal pressure divergence or expiry");
    const auto a=control.gun->TakeWallSounds(),b=once->gun->TakeWallSounds(),c=repeated->gun->TakeWallSounds();
    require(a.size()==2 && same_wall_sounds(a,b) && same_wall_sounds(a,c) &&
            repeated->gun->TakeWallSounds().empty(),"wall order: pending sounds");
    const auto drained=repeated->flight.CaptureCheckpoint();
    repeated.reset(); repeated=fresh(); repeated->flight.RestoreCheckpoint(drained); ++loads;
    require(repeated->gun->TakeWallSounds().empty() && same(wall_blast_sample(control),wall_blast_sample(*repeated)),
            "wall order: consumed sounds replayed"); ++comparisons;
    require(comparisons==547 && loads==186 && rejects==5,"wall order: totals");
    std::cout<<"wall order first effect "<<first_effect<<" first motion "<<first_motion<<" first shield "<<first_damage
             <<"; "<<comparisons<<" comparisons, "<<loads<<" loads, "<<rejects<<" rejected, two sounds\n";
}

// Independent external fixture: two real flares hit a door beyond a thin
// portal while both centres still belong to the preceding room.
struct FlareRun {
    std::shared_ptr<D1Collision> world;
    std::shared_ptr<D1Doors> doors;
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{});
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<ContactEvents> shots=std::make_shared<ContactEvents>();
    std::shared_ptr<descent::app::DoorActionReport> openings;
    static auto mine() {
        collision_fixture::Corridor corridor(4);
        for (unsigned i=8;i<12;++i) corridor.vertices[i][2]=20*one+one/8;
        corridor.segments[1].walls[4]=corridor.segments[2].walls[5]=true;
        corridor.segments[2].walls[4]=corridor.segments[3].walls[5]=true;
        return corridor.Build();
    }
    static auto pairs() {
        return std::vector<DoorDefinition>{
            {{{{1,4,0,2},{2,5,0,2}}},one,6,false,false,0,31,32},
            {{{{2,4,0,2},{3,5,0,2}}},one,6,false,false,0,33,34}};
    }
    static auto launcher(const std::shared_ptr<D1Collision>& world,const std::shared_ptr<D1Doors>& doors,
                         const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition d; d.wait=one/4; d.energy=2*one; d.radius=one/4; d.length=one;
        d.lifetime=2*one; d.speed.fill(20*one); d.strength.fill(one); d.flash_sound=10;
        std::array<LaserDefinition,4> levels; levels.fill(d);
        auto flare=d; flare.energy=one; flare.lifetime=4*one; flare.light=2*one;
        flare.flash_sound=23; flare.wall_sound=18; flare.impact_clip=3; flare.impact_size=one;
        flare.speed.fill(96*one);
        return std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},world,items,doors,1,nullptr,
            std::nullopt,std::nullopt,std::nullopt,std::nullopt,std::nullopt,std::nullopt,
            std::nullopt,std::nullopt,std::nullopt,flare);
    }
    static FlightState start() {
        FlightState state;
        state.position={3*one,0,2*one};
        return state;
    }
    FlareRun():world(mine()),doors(std::make_shared<D1Doors>(pairs(),*world)),
        gun(launcher(world,doors,items)),
        flight(start(),{3*one,one/16,12*one,one/4,0},world,one,false,doors,nullptr,nullptr,nullptr,items,gun) {
        gun->SetProjectileObserver(shots); openings=descent::app::ObserveDoors(*doors);
    }
    void tick(unsigned n,bool flare=false,bool primary=false) {
        FlightAxes axes{}; axes.fire_flare=flare; axes.fire=primary;
        flight.Advance(axes,elapsed_at(n)-elapsed_at(n-1));
        require(flight.Ticks()==n,"flare continuation: wrong tick");
    }
    void open(bool far=false) {
        require(doors->Trigger(far?3:2,5),"flare continuation: missing reverse trigger");
    }
    bool no_replay() const {
        return !shots->count && !shots->salvos && !shots->unexpected && !openings->Activations();
    }
};
WallBlastSample flare_sample(const FlareRun& run)
{
    WallBlastSample sample{{read(run.flight),run.items->Player(),run.items->Palette(),
        run.gun->Bolts(),run.gun->Impacts(),run.gun->MuzzleLights()},{},run.doors->Permissions(),{}};
    for (unsigned id=0;id<2;++id) {
        sample.walls.push_back(run.doors->Status(id));
        sample.release.push_back(run.doors->ReleasesAttachment(id+1,4));
        sample.release.push_back(run.doors->ReleasesAttachment(id+2,5));
    }
    return sample;
}
Fixed flare_light_oracle(const LaserBolt& b,Timestamp time)
{
    // Independent integer calculation from historical LIGHTING.C (231-236,
    // 311-315); no assumption of identical DOS and native slot allocation.
    constexpr std::array<unsigned,16> phase{0x1234,0x3321,0x2468,0x1735,
        0x0123,0x19af,0x3f03,0x232a,0x2123,0x39af,0x0f03,0x132a,0x3123,0x29af,0x1f03,0x032a};
    return b.life<0 ? 0 : 2*(std::min(2*one,b.life)+
        static_cast<Fixed>((static_cast<std::uint64_t>(time)^phase[b.slot%16])%16384));
}
void flare_lights(const FlareRun& run)
{
    for (const auto& b:run.gun->Bolts()) if (b.weapon==WeaponKind::Flare)
        require(run.gun->ProjectileLight(b,run.flight.GameTime())==flare_light_oracle(b,run.flight.GameTime()),
                "flare continuation: light does not match independent oracle");
}
bool same_flare_sounds(const std::vector<CombatSound>& a,const std::vector<CombatSound>& b)
{
    if (a.size()!=b.size()) return false;
    for (unsigned i=0;i<a.size();++i) if (!same(a[i],b[i])) return false;
    return true;
}
void flare_two_live_restore()
{
    auto fresh=[](){return std::make_unique<FlareRun>();};
    FlareRun control;
    auto source=fresh();
    unsigned hit=0,comparisons=0,loads=0,rejected=0,cues=0,second_hit=0,repeated_hits=0,repeated_opens=0;
    for (unsigned n=1;n<22;++n) {
        for (auto* run:{&control,source.get()}) run->tick(n,n==1);
        require(same(flare_sample(control),flare_sample(*source)),"flare continuation: separate prefix differs");
        if (control.shots->count) { hit=n; break; }
    }
    require(hit>1 && control.shots->count==1 && control.gun->Bolts().size()==1 &&
        control.gun->Bolts()[0].stuck_segment==1 && control.gun->Bolts()[0].segment==0,
        "flare continuation: contact is not beyond centre segment");
    const auto saved=source->flight.CaptureCheckpoint();
    source.reset();
    auto once=fresh(),repeat=fresh();
    for (auto* run:{once.get(),repeat.get()}) {
        run->flight.RestoreCheckpoint(saved); ++loads;
        require(run->no_replay(),"flare continuation: contact replayed");
    }
    for (unsigned n=hit;n<=155;++n) {
        if (n>hit) for (auto* run:{&control,once.get(),repeat.get()}) run->tick(n,n==22);
        const auto expected=flare_sample(control);
        require(same(expected,flare_sample(*once)) && same(expected,flare_sample(*repeat)),
                "flare continuation: divergent state at "+std::to_string(n));
        comparisons+=2;
        for (auto* run:{&control,once.get(),repeat.get()}) flare_lights(*run);
        const auto& bolts=control.gun->Bolts();
        if (control.shots->count==2 && !second_hit) {
            second_hit=n;
            require(bolts.size()==2 && bolts[0].slot!=bolts[1].slot && bolts[0].life!=bolts[1].life &&
                bolts[0].pilot_shot!=bolts[1].pilot_shot && control.gun->Impacts().size()==2 &&
                control.gun->ProjectileLight(bolts[0],control.flight.GameTime())!=
                    control.gun->ProjectileLight(bolts[1],control.flight.GameTime()),
                "flare continuation: two identities and separate flashes missing");
            const auto checkpoint=repeat->flight.CaptureCheckpoint();
            const auto initial=fresh();
            const auto empty=flare_sample(*initial);
            for (unsigned m=0;m<5;++m) {
                auto bad=checkpoint;
                auto& b=bad.launcher.bolts[1];
                if (m==0) b.stuck_segment=b.segment; // Centre is on the other side of a permanently open portal.
                if (m==1) b.stuck_segment=-1; // An attached flare cannot yet have the long released lifetime.
                if (m==2) b.stuck_side=-1;
                if (m==3) b.velocity[2]=1;
                if (m==4) b.slot=bad.launcher.bolts[0].slot;
                reject_checkpoint([&]{initial->flight.RestoreCheckpoint(bad);},"flare continuation: impossible association accepted");
                require(same(empty,flare_sample(*initial)) && initial->no_replay(),
                        "flare continuation: rejected restore changed candidate");
                ++rejected;
            }
            initial->flight.RestoreCheckpoint(checkpoint); ++loads;
            require(same(expected,flare_sample(*initial)) && initial->no_replay(),"flare continuation: retry failed");
            ++comparisons;
        }
        if (second_hit && n<=58) {
            require(bolts.size()==2,"flare continuation: premature deletion");
            for (const auto& b:bolts) require(b.segment==0 && b.stuck_segment==1 && b.stuck_side==4 &&
                b.velocity==FixedVector{} && b.life>one/4,"flare continuation: unrelated door released flare");
        }
        if (n>=59 && n<=74) {
            require(bolts.size()==2,"flare continuation: premature released expiry");
            const auto expected_life=one/4-(closing_clock(n)-closing_clock(59));
            for (const auto& b:bolts) require(b.stuck_segment==-1 && b.stuck_side==4 &&
                b.life==expected_life && b.velocity==FixedVector{},"flare continuation: released timer or side");
        }
        if (n>=75) require(bolts.empty(),"flare continuation: survived negative lifetime");
        // Contact flashes are independent owners. Their age starts at zero
        // on the actual impact boundary, not on projectile birth or release.
        unsigned effect_index=0;
        for (const auto birth:{hit,second_hit}) {
            if (!birth || n<birth || closing_clock(n)-closing_clock(birth)>=2*one) continue;
            require(effect_index<control.gun->Impacts().size(),"flare continuation: lost contact flash");
            const auto& effect=control.gun->Impacts()[effect_index++];
            require(effect.clip==3 && effect.size==one && effect.segment==0 &&
                effect.position[2]==1302528 && effect.age==closing_clock(n)-closing_clock(birth) &&
                effect.velocity==FixedVector{} && effect.attached_to==-1,"flare continuation: flash age or ownership");
        }
        require(effect_index==control.gun->Impacts().size(),"flare continuation: extra contact flash");
        if (n==hit || n==second_hit || n==45 || n==58 || n==59 || n==74 || n==75 || n==132 || n==153) {
            std::cout<<"two flares tick "<<n<<" count "<<bolts.size()<<" flashes "<<control.gun->Impacts().size();
            for (const auto& b:bolts) std::cout<<" slot "<<b.slot<<" shot "<<b.pilot_shot<<" centre "<<b.segment
                <<" face "<<b.stuck_segment<<'/'<<b.stuck_side<<" z "<<b.position[2]<<" life "<<b.life
                <<" light "<<control.gun->ProjectileLight(b,control.flight.GameTime());
            std::cout<<'\n';
        }
        if (n==44 || n==60) {
            const auto a=control.gun->TakeCombatSounds(control.flight.State());
            const auto b=once->gun->TakeCombatSounds(once->flight.State());
            const auto c=repeat->gun->TakeCombatSounds(repeat->flight.State());
            require(same_flare_sounds(a,b) && same_flare_sounds(a,c) &&
                a.size()==(n==44?4u:2u) && repeat->gun->TakeCombatSounds(repeat->flight.State()).empty(),
                "flare continuation: pending/consumed cue sequence");
            if (n==44) require(a[0].id==23 && a[1].id==CombatSound::locked &&
                a[2].id==23 && a[3].id==CombatSound::locked,"flare continuation: launch/contact cues");
            else require(a[0].id==33 && a[1].id==31 && a[0].Door() && a[1].Door(),
                         "flare continuation: door cues");
            cues+=static_cast<unsigned>(a.size());
        }
        if (n==44 || n==58) {
            // Trigger after the completed boundary. This saves an opening
            // door and two still-bound projectiles before their next update.
            for (auto* run:{&control,once.get(),repeat.get()}) run->open(n==44);
            const auto after=flare_sample(control);
            require(same(after,flare_sample(*once)) && same(after,flare_sample(*repeat)) &&
                after.release[n==44?2:0] && after.gameplay.bolts[0].stuck_segment==1 &&
                after.gameplay.bolts[1].stuck_segment==1 &&
                (n!=58 || !after.permissions[1][4]),"flare continuation: trigger boundary");
            comparisons+=2;
        }
        repeated_hits+=repeat->shots->count;
        repeated_opens+=static_cast<unsigned>(repeat->openings->Activations());
        require(!repeat->shots->unexpected && !once->shots->unexpected,"flare continuation: unexpected callback");
        if (n<155) {
            const auto before=flare_sample(*repeat);
            const auto next=repeat->flight.CaptureCheckpoint();
            require(same(before,flare_sample(*repeat)),"flare continuation: capture changed state");
            repeat.reset(); repeat=fresh(); repeat->flight.RestoreCheckpoint(next); ++loads;
            require(same(before,flare_sample(*repeat)) && repeat->no_replay(),"flare continuation: repeat restore");
            ++comparisons;
            if (n==60) require(repeat->gun->TakeCombatSounds(repeat->flight.State()).empty(),
                               "flare continuation: drained cue replay");
        }
    }
    require(second_hit>hit && second_hit<44 && control.shots->count==2 && once->shots->count==1 &&
        repeated_hits==1 && repeated_opens==2 && once->openings->Activations()==2 &&
        rejected==5 && cues==6 && comparisons==436 && loads==146 && control.gun->Impacts().empty(),
        "flare continuation: totals or callback coverage");
    std::cout<<"two flare restore totals: "<<comparisons<<" comparisons, "<<loads<<" loads, "
             <<rejected<<" rejected, "<<cues<<" cues, contacts "<<hit<<'/'<<second_hit<<'\n';
}
void flare_expiry_slot_restore()
{
    auto fresh=[](){return std::make_unique<FlareRun>();};
    FlareRun normal,late;
    auto source=fresh();
    unsigned boundary=0,comparisons=0,loads=0;
    for (unsigned n=1;n<=360;++n) {
        for (auto* run:{&normal,&late,source.get()}) run->tick(n,n==1);
        require(same(flare_sample(normal),flare_sample(*source)) &&
                same(flare_sample(normal),flare_sample(late)),"flare expiry: prefix differs");
        const auto& bolts=normal.gun->Bolts();
        if (bolts.size()==1 && bolts[0].stuck_segment==1 && bolts[0].life>0 && bolts[0].life<=one/8) {
            boundary=n; break;
        }
    }
    require(boundary && normal.gun->Impacts().empty(),"flare expiry: missing dying flare");
    const auto old=normal.gun->Bolts()[0];
    const auto checkpoint=source->flight.CaptureCheckpoint();
    source.reset();
    auto last=fresh(),reuse=fresh();
    for (auto* run:{last.get(),reuse.get()}) {
        run->flight.RestoreCheckpoint(checkpoint); ++loads;
        require(same(flare_sample(normal),flare_sample(*run)) && run->no_replay(),"flare expiry: restore");
        ++comparisons;
    }
    late.open(); last->open();
    auto opening=last->flight.CaptureCheckpoint();
    last.reset(); last=fresh(); last->flight.RestoreCheckpoint(opening); ++loads;
    require(same(flare_sample(late),flare_sample(*last)) && last->no_replay(),"flare expiry: pending short release");
    ++comparisons;
    unsigned expiry=0;
    for (unsigned n=boundary+1;n<=boundary+12;++n) {
        const auto remaining=old.life-(closing_clock(n)-closing_clock(boundary));
        const bool fire=remaining<0;
        normal.tick(n,false,fire); reuse->tick(n,false,fire);
        late.tick(n); last->tick(n);
        require(same(flare_sample(normal),flare_sample(*reuse)) &&
                same(flare_sample(late),flare_sample(*last)),"flare expiry: continuation diverged");
        comparisons+=2;
        if (!fire) {
            require(late.gun->Bolts().size()==1 && late.gun->Bolts()[0].life==remaining &&
                late.gun->Bolts()[0].stuck_segment==-1 && normal.gun->Bolts()[0].life==remaining &&
                normal.gun->Bolts()[0].stuck_segment==1,"flare expiry: short lifetime extended");
            flare_lights(late); flare_lights(*last);
        } else {
            expiry=n;
            require(late.gun->Bolts().empty() && normal.gun->Bolts().size()==2 &&
                normal.gun->Bolts()[0].slot==old.slot &&
                normal.gun->Bolts()[0].pilot_shot!=old.pilot_shot &&
                normal.gun->Bolts()[0].weapon==WeaponKind::Laser &&
                normal.gun->Bolts()[0].stuck_side==-1,"flare expiry: real slot handover not reached");
            break;
        }
    }
    require(expiry,"flare expiry: never expired");
    const auto shot=normal.gun->Bolts()[0];
    const auto reused=reuse->flight.CaptureCheckpoint();
    reuse.reset(); reuse=fresh(); reuse->flight.RestoreCheckpoint(reused); ++loads;
    require(same(flare_sample(normal),flare_sample(*reuse)) && reuse->no_replay(),"flare expiry: reused slot load");
    ++comparisons;
    reuse->open();
    const auto after_open=flare_sample(*reuse);
    auto opened=reuse->flight.CaptureCheckpoint();
    reuse.reset(); reuse=fresh(); reuse->flight.RestoreCheckpoint(opened); ++loads;
    require(reuse->no_replay() && same(after_open,flare_sample(*reuse)) &&
        after_open.release[0] && after_open.release[1],"flare expiry: door event replay or changed state");
    ++comparisons;
    for (unsigned n=expiry+1;n<=expiry+12;++n) {
        normal.tick(n); reuse->tick(n);
        const auto& a=normal.gun->Bolts(); const auto& b=reuse->gun->Bolts();
        require(a.size()==2 && b.size()==2 && same(a[0],b[0]) && same(a[1],b[1]) &&
                b[0].stuck_side==-1,"flare expiry: old door changed replacement owner");
        ++comparisons;
    }
    require(comparisons==31 && loads==5,"flare expiry: totals");
    std::cout<<"flare expiry tick "<<boundary<<" life "<<old.life<<" old slot "<<old.slot<<" old shot "<<old.pilot_shot
             <<" expiry "<<expiry<<" replacement shot "<<shot.pilot_shot<<" life "<<shot.life<<" after 12 "
             <<reuse->gun->Bolts()[0].life<<"; "<<comparisons<<" comparisons, "<<loads<<" loads\n";
}

// Independent opaque monitor adapter. Geometry and projectile contact are
// native; coverage is deliberately constant (no scene/UV/texture sampling).
using descent::animation::D1Effects;
using descent::animation::EffectDefinition;
using descent::animation::EffectState;
using descent::animation::Destruction;
struct MonitorFace {
    unsigned room,side;
    std::uint16_t initial,final;
};
constexpr std::array<MonitorFace,3> monitor_faces{{
    {0,4,0x8008,0x8002}, {1,5,0x8009,0x8003}, {1,4,0xc00a,0xc004}}};
class MonitorAdapter final : public descent::physics::ProjectileWallTest {
public:
    explicit MonitorAdapter(std::shared_ptr<D1Effects> effects):effects_(std::move(effects)) {}
    mutable unsigned accepted=0;
    bool Allows(const D1Collision&,unsigned,unsigned,unsigned,FixedVector) const override { return false; }
    const D1Effects* Effects() const noexcept override { return effects_.get(); }
    std::uint16_t OriginalMonitor(unsigned room,unsigned side) const override {
        for (auto f:monitor_faces) if (f.room==room && f.side==side) return f.initial;
        return 0;
    }
    const Destruction* HitOverlay(const D1Collision&,unsigned room,unsigned side,FixedVector) const override {
        const auto initial=OriginalMonitor(room,side);
        if (!initial || effects_->Overlay(room,side,initial)!=initial) return nullptr;
        const auto* d=effects_->BreakOverlay(room,side,initial);
        if (d) ++accepted;
        return d;
    }
    std::vector<Destruction> Destructions() const override {
        std::vector<Destruction> result;
        for (const auto f:monitor_faces) result.push_back(*effects_->Breakable(f.initial));
        return result;
    }
private:
    std::shared_ptr<D1Effects> effects_;
};
struct PhaseSample { unsigned frame; Fixed left; };
PhaseSample phase_oracle(Timestamp age,Fixed period,unsigned initial,unsigned frames)
{
    // At an exact multiple of the period, the old frame still has time zero.
    const auto steps=age?(age-1)/period:0;
    return {static_cast<unsigned>((initial+steps)%frames),
            static_cast<Fixed>(period-age+steps*period)};
}
struct MonitorRun {
    std::shared_ptr<D1Collision> world;
    std::shared_ptr<D1Effects> effects;
    std::shared_ptr<MonitorAdapter> adapter;
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{});
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<ContactEvents> shots=std::make_shared<ContactEvents>();
    static auto mine() {
        collision_fixture::Corridor corridor(3);
        corridor.segments[0].walls[4]=corridor.segments[1].walls[5]=true;
        corridor.segments[1].walls[4]=corridor.segments[2].walls[5]=true;
        return corridor.Build();
    }
    static auto definitions() {
        return std::vector<EffectDefinition>{
            {one/8,2,{301,302,303,304},7,5,{},0},
            {16000,0,{201,202},8,-1,{2,3,0,81,3*one},0},
            {18000,1,{211,212},9,-1,{3,12,0,82,4*one},0},
            {20000,0,{221,222},10,-1,{4,6,0,83,5*one},0},
            {9137,1,{401,402,403},11,6,{},0}};
    }
    static auto textures() {
        std::vector<std::uint16_t> result;
        for (unsigned i=0;i<16;++i) result.push_back(static_cast<std::uint16_t>(100+i));
        return result;
    }
    static FlightState start(bool back) {
        FlightState state;
        state.position={3*one,0,back?40*one:0};
        if (back) {
            state.segment=1;
            state.orientation[0]={-one,0,0};
            state.orientation[2]={0,0,-one};
        }
        return state;
    }
    static auto launcher(const std::shared_ptr<D1Collision>& world,const std::shared_ptr<D1Pickups>& items,
                         const std::shared_ptr<MonitorAdapter>& adapter) {
        LaserDefinition d; d.wait=one/4; d.energy=2*one; d.radius=one/4; d.length=one;
        d.lifetime=2*one; d.speed.fill(60*one); d.strength.fill(one); d.impact_clip=1; d.impact_size=one;
        std::array<LaserDefinition,4> levels; levels.fill(d);
        return std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},world,items,nullptr,1,adapter);
    }
    explicit MonitorRun(bool back=false):world(mine()),effects(std::make_shared<D1Effects>(definitions(),textures())),
        adapter(std::make_shared<MonitorAdapter>(effects)),gun(launcher(world,items,adapter)),
        flight(start(back),{3*one,one/16,12*one,one/4,0},world,one,false,nullptr,effects,nullptr,nullptr,items,gun) {
        gun->SetProjectileObserver(shots);
    }
    void tick(unsigned n,bool fire=false) {
        FlightAxes axes{}; axes.fire=fire;
        flight.Advance(axes,elapsed_at(n)-elapsed_at(n-1));
        require(flight.Ticks()==n,"monitor: wrong tick");
    }
    std::uint16_t overlay(unsigned id) const {
        const auto f=monitor_faces[id];
        return effects->Overlay(f.room,f.side,f.initial);
    }
    bool hit(unsigned id) const {
        const auto f=monitor_faces[id];
        return adapter->HitOverlay(*world,f.room,f.side,world->SideCenter(f.room,f.side))!=nullptr;
    }
    bool no_replay() const {
        return !adapter->accepted && !shots->count && !shots->salvos && !shots->unexpected;
    }
};
struct MonitorSample {
    BufferedSample flight;
    std::array<EffectState,5> states;
    std::array<std::uint16_t,3> overlays;
    std::array<std::uint16_t,16> textures;
    std::array<std::uint16_t,2> objects;
};
MonitorSample monitor_sample(const MonitorRun& run)
{
    MonitorSample s{{read(run.flight),run.items->Player(),run.items->Palette(),
        run.gun->Bolts(),run.gun->Impacts(),run.gun->MuzzleLights()},{},{},{},{}};
    for (unsigned i=0;i<s.states.size();++i) s.states[i]=run.effects->State(i);
    for (unsigned i=0;i<s.overlays.size();++i) s.overlays[i]=run.overlay(i);
    for (unsigned i=0;i<s.textures.size();++i) s.textures[i]=run.effects->Bitmap(i);
    s.objects={run.effects->ObjectBitmap(5,0),run.effects->ObjectBitmap(6,0)};
    return s;
}
bool same(const MonitorSample& a,const MonitorSample& b)
{
    if (!same(a.flight,b.flight) || a.overlays!=b.overlays || a.textures!=b.textures || a.objects!=b.objects)
        return false;
    for (unsigned i=0;i<a.states.size();++i) {
        const auto& x=a.states[i]; const auto& y=b.states[i];
        if (x.frame!=y.frame || x.time_left!=y.time_left || x.stopped!=y.stopped || x.segment!=y.segment ||
            (x.segment>=0 && (x.side!=y.side || x.final_overlay!=y.final_overlay))) return false;
    }
    return true;
}
void monitor_phase(const D1Effects& effects,unsigned id,PhaseSample p)
{
    const auto& d=effects.Definitions()[id]; const auto& s=effects.State(id);
    require(s.frame==p.frame && s.time_left==p.left,"monitor: independent frame/residue");
    if (d.wall_texture>=0) require(effects.Bitmap(d.wall_texture)==d.bitmaps[p.frame],"monitor: wall bitmap");
    if (d.object_texture>=0) require(effects.ObjectBitmap(d.object_texture,0)==d.bitmaps[p.frame],"monitor: object bitmap");
}
void monitor_ordinary_clocks(const MonitorRun& run,unsigned n)
{
    for (unsigned id=1;id<5;++id) {
        const auto& d=run.effects->Definitions()[id];
        monitor_phase(*run.effects,id,phase_oracle(closing_clock(n),d.frame_time,d.initial_frame,d.bitmaps.size()));
        require(run.effects->State(id).segment<0 && !run.effects->State(id).stopped,"monitor: ordinary clip owner");
    }
}
void monitor_live_restore()
{
    unsigned total_comparisons=0,total_loads=0,total_rejects=0,total_cues=0;
    for (const bool back:{false,true}) {
        const unsigned first=back?1:0,other=1-first;
        auto fresh=[&](){return std::make_unique<MonitorRun>(back);};
        MonitorRun control(back);
        auto source=fresh();
        unsigned hit=0,comparisons=0,loads=0,rejected=0,cues=0,repeated_breaks=0;
        for (unsigned n=1;n<40;++n) {
            control.tick(n,n==1); source->tick(n,n==1);
            require(same(monitor_sample(control),monitor_sample(*source)),"monitor: source prefix");
            monitor_ordinary_clocks(control,n);
            if (control.adapter->accepted) { hit=n; break; }
            const auto idle=source->flight.CaptureCheckpoint();
            require(idle.effects && idle.effects->changed.empty() && idle.effects->completed.empty(),
                    "monitor: unchanged loops enter delta");
        }
        require(hit && control.adapter->accepted==1 && control.shots->count==2 && control.gun->Bolts().empty() &&
                control.gun->Impacts().size()==3 && control.overlay(first)==0x8007 &&
                control.overlay(other)==monitor_faces[other].initial,"monitor: first physical hit missing");
        auto saved=source->flight.CaptureCheckpoint();
        require(saved.effects && saved.effects->changed.size()==1 && saved.effects->completed.empty() &&
            saved.launcher.sounds.size()==1,"monitor: initial delta or pending cue");
        source.reset();
        auto once=fresh(),repeat=fresh();
        for (auto* run:{once.get(),repeat.get()}) {
            run->flight.RestoreCheckpoint(saved); ++loads;
            require(run->no_replay(),"monitor: replayed initial contact");
        }
        for (unsigned n=hit;n<=hit+122;++n) {
            if (n>hit) for (auto* run:{&control,once.get(),repeat.get()}) run->tick(n);
            if (n==hit+4) {
                for (auto* run:{&control,once.get(),repeat.get()})
                    require(run->hit(other) && !run->hit(other),"monitor: busy second hit or repeated damage");
            }
            if (n==hit+31) {
                for (auto* run:{&control,once.get(),repeat.get()})
                    require(run->overlay(first)==monitor_faces[first].final &&
                            run->effects->State(0).segment<0 && run->hit(2),"monitor: clip reuse after wrap");
            }
            const auto expected=monitor_sample(control);
            require(same(expected,monitor_sample(*once)) && same(expected,monitor_sample(*repeat)),
                    "monitor: divergent public state at "+std::to_string(n));
            comparisons+=2;
            monitor_ordinary_clocks(control,n);
            const auto birth=n<hit+31?hit:hit+31;
            const auto age=closing_clock(n)-closing_clock(birth);
            const auto owner=n<=hit+30?static_cast<int>(first):n<=hit+61?2:-1;
            const auto& s=control.effects->State(0);
            monitor_phase(*control.effects,0,phase_oracle(age,one/8,0,4));
            require(s.segment==(owner<0?-1:static_cast<int>(monitor_faces[static_cast<unsigned>(owner)].room)) &&
                (owner<0 || (s.side==monitor_faces[static_cast<unsigned>(owner)].side &&
                    s.final_overlay==monitor_faces[static_cast<unsigned>(owner)].final)),
                    "monitor: independent active owner");
            require(control.overlay(first)==(n<=hit+30?0x8007:monitor_faces[first].final) &&
                control.overlay(other)==(n<hit+4?monitor_faces[other].initial:monitor_faces[other].final) &&
                control.overlay(2)==(n<hit+31?monitor_faces[2].initial:n<=hit+61?0xc007:monitor_faces[2].final),
                "monitor: wrong oriented destination");
            if (n<hit+120) {
                const auto& impacts=control.gun->Impacts();
                require(impacts.size()==3 && impacts[0].clip==(back?12:3) &&
                    impacts[0].size==(back?4:3)*one && impacts[0].segment==static_cast<int>(first),
                    "monitor: unique actual monitor flash");
                for (const auto& f:impacts) require(f.age==closing_clock(n)-closing_clock(hit) &&
                    f.segment==static_cast<int>(first) && f.velocity==FixedVector{},"monitor: flash clock or room");
                require(impacts[1].clip==1 && impacts[2].clip==1 && impacts[1].size==one &&
                    impacts[2].size==one,"monitor: weapon flash distinction");
            } else require(control.gun->Impacts().empty(),"monitor: persistent expired flash");
            if (n==hit+4) {
                const auto good=repeat->flight.CaptureCheckpoint();
                require(good.effects->changed.size()==1 && good.effects->completed.size()==1,
                        "monitor: busy second face needs completed delta");
                auto candidate=fresh(); const auto empty=monitor_sample(*candidate);
                for (unsigned m=0;m<7;++m) {
                    auto bad=good;
                    auto& state=bad.effects->changed[0].state;
                    const auto f=monitor_faces[first];
                    if (m==0) state.final_overlay&=0x3fff;
                    if (m==1) state.final_overlay=monitor_faces[other].final;
                    if (m==2) ++state.time_left;
                    if (m==3) bad.effects->completed[{f.room,f.side}]=f.final;
                    if (m==4) { bad.effects->changed.clear(); bad.launcher.sounds.clear(); } // live flash lacks a source
                    if (m==5) bad.launcher.sounds[0].id=back?81:82;
                    if (m==6) bad.effects->changed[0].clip=4;
                    reject_checkpoint([&]{candidate->flight.RestoreCheckpoint(bad);},("monitor: invalid delta admitted: "+std::to_string(first)+"/"+std::to_string(m)).c_str());
                    require(same(empty,monitor_sample(*candidate)) && candidate->no_replay() &&
                        candidate->gun->TakeCombatSounds(candidate->flight.State()).empty(),"monitor: failed restore changed candidate");
                    ++rejected;
                }
                candidate->flight.RestoreCheckpoint(good); ++loads;
                require(same(expected,monitor_sample(*candidate)) && candidate->no_replay(),"monitor: valid retry");
                ++comparisons;
            }
            if (n==hit+8) {
                const auto a=control.gun->TakeCombatSounds(control.flight.State());
                const auto b=once->gun->TakeCombatSounds(once->flight.State());
                const auto c=repeat->gun->TakeCombatSounds(repeat->flight.State());
                require(a.size()==1 && a[0].id==(back?82:81) && a[0].cue==CombatCue::Monitor &&
                    a[0].segment==static_cast<int>(first) && same_flare_sounds(a,b) && same_flare_sounds(a,c) &&
                    repeat->gun->TakeCombatSounds(repeat->flight.State()).empty(),"monitor: actual hit cue");
                ++cues;
            }
            if (n==hit || n==hit+4 || n==hit+30 || n==hit+31 || n==hit+61 || n==hit+62 || n==hit+120)
                std::cout<<"monitor "<<first<<" tick "<<n<<" overlays "<<control.overlay(0)<<'/'<<control.overlay(1)
                    <<'/'<<control.overlay(2)<<" owner "<<s.segment<<'/'<<(s.segment<0?-1:static_cast<int>(s.side))
                    <<" frame "<<s.frame<<" left "<<s.time_left<<" bitmap "<<control.effects->Bitmap(7)
                    <<" flashes "<<control.gun->Impacts().size()<<'\n';
            repeated_breaks+=repeat->adapter->accepted;
            require(!once->shots->count && !repeat->shots->count && !once->shots->salvos &&
                    !repeat->shots->salvos,"monitor: replayed projectile");
            if (n<hit+122) {
                const auto before=monitor_sample(*repeat);
                const auto next=repeat->flight.CaptureCheckpoint();
                require(same(before,monitor_sample(*repeat)),"monitor: capture changed runtime");
                if (n==hit+30) require(next.effects->completed.size()==1 && next.effects->changed.size()==1 &&
                    !next.effects->changed[0].state.time_left,"monitor: capture at exact zero");
                if (n==hit+31) require(next.effects->completed.size()==2 && next.effects->changed.size()==1 &&
                    next.effects->changed[0].state.segment==1 && next.effects->changed[0].state.side==4,
                    "monitor: capture reused clip");
                if (n>=hit+62) require(next.effects->completed.size()==3,"monitor: completed faces lost");
                repeat.reset(); repeat=fresh(); repeat->flight.RestoreCheckpoint(next); ++loads;
                require(same(before,monitor_sample(*repeat)) && repeat->no_replay(),"monitor: repeated restore");
                ++comparisons;
                if (n==hit+8) require(repeat->gun->TakeCombatSounds(repeat->flight.State()).empty(),
                    "monitor: replayed consumed cue");
            }
        }
        require(control.adapter->accepted==3 && once->adapter->accepted==2 && repeated_breaks==2 &&
                !control.hit(0) && !control.hit(1) && !control.hit(2) && rejected==7 && cues==1,
                "monitor: acceptance count or completed face");
        repeat->flight.Reset();
        auto reset=fresh();
        require(same(monitor_sample(*reset),monitor_sample(*repeat)),"monitor: reset left material changes");
        require(comparisons==369 && loads==125,"monitor: comparison totals");
        std::cout<<"monitor "<<first<<" totals "<<comparisons<<" comparisons, "<<loads<<" loads, "
                 <<rejected<<" rejected, "<<cues<<" cue\n";
        total_comparisons+=comparisons; total_loads+=loads; total_rejects+=rejected; total_cues+=cues;
    }
    std::cout<<"monitor live totals "<<total_comparisons<<" comparisons, "<<total_loads<<" loads, "
             <<total_rejects<<" rejected, "<<total_cues<<" cues\n";
}
void monitor_idle_restore()
{
    MonitorRun control;
    auto source=std::make_unique<MonitorRun>();
    unsigned comparisons=0,loads=0;
    PhaseSample p{1,9137};
    bool stopped=false;
    for (unsigned n=1;n<=7;++n) {
        control.tick(n); source->tick(n);
        p=phase_oracle(closing_clock(n),9137,1,3);
        require(same(monitor_sample(control),monitor_sample(*source)),"monitor idle: prefix difference");
    }
    const auto idle=source->flight.CaptureCheckpoint();
    require(idle.effects && idle.effects->changed.empty() && idle.effects->completed.empty(),"monitor idle: base delta");
    // Algebraic reconstruction across 2^32 raw units, not an actual 65,536 s run.
    for (const auto tick:{65536u*60u-1,65536u*60u,65536u*60u+1}) {
        const auto restored=source->effects->RestoredEffects(*idle.effects,tick,source->adapter.get());
        for (unsigned id=0;id<5;++id) {
            const auto& d=restored.Definitions()[id];
            monitor_phase(restored,id,phase_oracle(closing_clock(tick),d.frame_time,d.initial_frame,d.bitmaps.size()));
        }
        std::cout<<"monitor idle clock "<<tick<<" raw "<<closing_clock(tick)
                 <<" loop "<<restored.State(4).frame<<'/'<<restored.State(4).time_left<<'\n';
    }
    control.effects->Stop(4); source->effects->Stop(4); p.frame=0; stopped=true;
    const auto saved=source->flight.CaptureCheckpoint();
    require(saved.effects->changed.size()==1 && saved.effects->changed[0].clip==4 &&
            saved.effects->changed[0].state.stopped,"monitor idle: stopped delta");
    source.reset();
    auto loaded=std::make_unique<MonitorRun>(); loaded->flight.RestoreCheckpoint(saved); ++loads;
    for (unsigned n=7;n<=40;++n) {
        if (n>7) {
            control.tick(n); loaded->tick(n);
            if (!stopped) {
                p.left-=static_cast<Fixed>(closing_clock(n)-closing_clock(n-1));
                while (p.left<0) { p.left+=9137; p.frame=(p.frame+1)%3; }
            }
        }
        if (n==12) { control.effects->Restart(4); loaded->effects->Restart(4); stopped=false; }
        monitor_phase(*control.effects,4,p);
        require(control.effects->State(4).stopped==stopped && same(monitor_sample(control),monitor_sample(*loaded)),
                "monitor idle: stopped/restarted clock");
        ++comparisons;
        if (n==7 || n==12 || n==13 || n==40) std::cout<<"monitor idle tick "<<n<<" stopped "<<stopped
            <<" frame "<<p.frame<<" left "<<p.left<<" bitmap "<<control.effects->Bitmap(11)<<'\n';
        if (n<40) {
            const auto expected=monitor_sample(*loaded);
            const auto next=loaded->flight.CaptureCheckpoint();
            loaded.reset(); loaded=std::make_unique<MonitorRun>(); loaded->flight.RestoreCheckpoint(next); ++loads;
            require(same(expected,monitor_sample(*loaded)) && loaded->no_replay(),"monitor idle: repeat restore");
            ++comparisons;
        }
    }
    require(comparisons==67 && loads==34,"monitor idle: totals");
    std::cout<<"monitor idle totals "<<comparisons<<" comparisons, "<<loads<<" loads, three direct long-clock reconstructions\n";
}

// Independent reactor fixture: a real open portal separates the ship and
// control centre; the two ordered locked links lie beyond the centre.
using descent::gameplay::ReactorTarget;
using descent::gameplay::ReactorGuns;
using descent::physics::D1Triggers;
using descent::physics::D1WallType;
using descent::physics::ReactorCountdown;
using descent::physics::TriggerLink;
using descent::physics::TriggerWall;
using descent::physics::TriggerDefinition;
struct ReactorEvents final : ReactorObserver {
    unsigned volleys=0,shots=0,hits=0,sparks=0,rumbles=0,blocked=0;
    int last_mount=-1;
    void OnReactorVolley(int mount,unsigned n) noexcept override { ++volleys; shots+=n; last_mount=mount; }
    void OnBlockedVolley(unsigned n) noexcept override { blocked+=n; }
    void OnReactorHit() noexcept override { ++hits; }
    void OnWreckFlash(bool sound) noexcept override { ++sparks; rumbles+=sound; }
    void OnReactorReset() noexcept override { *this={}; }
    bool empty() const { return !(volleys || shots || hits || sparks || rumbles || blocked) && last_mount==-1; }
};
struct ReactorRun {
    std::shared_ptr<D1Collision> world;
    std::shared_ptr<D1Doors> doors;
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<ReactorEvents> events=std::make_shared<ReactorEvents>();
    std::shared_ptr<descent::app::DoorActionReport> openings;
    static auto mine() {
        collision_fixture::Corridor corridor(4);
        for (unsigned i:{1u,2u}) corridor.segments[i].walls[4]=corridor.segments[i+1].walls[5]=true;
        return corridor.Build();
    }
    static auto walls() {
        DoorDefinition a{{{{1,4,8,1},{2,5,8,1}}},one/2,4};
        DoorDefinition b{{{{2,4,8,1},{3,5,8,1}}},one+one/4,7};
        a.open_sound=61; b.open_sound=62;
        return std::vector<DoorDefinition>{a,b};
    }
    static auto switchboard(const D1Collision& world) {
        return std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{{16,one/3,{}}},
            std::vector<TriggerWall>{{1,4,1,-1,D1WallType::Door},{2,5,0,-1,D1WallType::Door},
                {2,4,3,-1,D1WallType::Door},{3,5,2,-1,D1WallType::Door}},
            world,std::vector<TriggerLink>{{3,5},{1,4}},1);
    }
    static auto weapon() {
        LaserDefinition d; d.wait=one/4; d.energy=2*one; d.radius=one/4; d.length=one;
        d.lifetime=2*one; d.speed.fill(90*one); d.strength.fill(150*one);
        d.impact_clip=1; d.impact_size=one;
        return d;
    }
    static auto launcher(const std::shared_ptr<D1Collision>& world,const std::shared_ptr<D1Doors>& doors,
                         const std::shared_ptr<D1Pickups>& items,unsigned skill) {
        std::array<LaserDefinition,4> levels; levels.fill(weapon());
        std::array<FixedVector,8> mounts{};
        mounts[0]={-one/2,0,0}; mounts[1]={one/2,0,0};
        return std::make_shared<D1Laser>(levels,mounts,world,items,doors,skill);
    }
    static FlightState start() {
        FlightState state;
        state.position={3*one,0,8*one};
        return state;
    }
    explicit ReactorRun(unsigned skill,bool wreck):world(mine()),doors(std::make_shared<D1Doors>(walls(),*world)),
        triggers(switchboard(*world)),items(std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},PlayerResources{},skill)),
        gun(launcher(world,doors,items,skill)),flight(start(),{3*one,one/16,12*one,one/4,0},
            world,one,false,doors,nullptr,triggers,nullptr,items,gun) {
        RobotWeapon enemy{weapon(),2,one/2};
        enemy.projectile.speed.fill(8*one); enemy.projectile.strength.fill(one);
        enemy.projectile.length=0; enemy.projectile.flash_sound=75;
        gun->BindRobots({},{{ReactorGuns::weapon,enemy}});
        ReactorGuns mounts;
        mounts.count=2;
        mounts.points[0]={0,0,3*one}; mounts.directions[0]={0,0,one};
        mounts.points[1]={0,0,-3*one}; mounts.directions[1]={0,0,-one};
        gun->BindReactor({{3*one,0,36*one},2*one,1},2,wreck,mounts);
        gun->SetReactorObserver(events); openings=descent::app::ObserveDoors(*doors);
    }
    void tick(unsigned n) {
        FlightAxes axes{};
        const auto skill=gun->Difficulty();
        axes.fire=n==(skill==4?11u:13u) || n==(skill==4?52u:57u);
        flight.Advance(axes,elapsed_at(n)-elapsed_at(n-1));
        require(flight.Ticks()==n,"reactor: lost flight tick");
    }
    bool no_replay() const { return events->empty() && !openings->Activations(); }
};
bool same(const ReactorCountdown::Audio& a,const ReactorCountdown::Audio& b)
{
    return a.voice==b.voice && a.sirens==b.sirens && a.detonated==b.detonated;
}
bool same(const ReactorCountdown& a,const ReactorCountdown& b)
{
    return same(a.audio,b.audio) && a.destroyed==b.destroyed && a.timer==b.timer &&
        a.seconds==b.seconds && a.white==b.white && a.flash_size==b.flash_size && a.random==b.random;
}
bool same(const ReactorTarget& a,const ReactorTarget& b)
{
    return a.shields==b.shields && a.strength==b.strength && a.body.active==b.body.active &&
        a.body.position==b.body.position && a.body.radius==b.body.radius && a.body.segment==b.body.segment &&
        a.wreck==b.wreck && a.fire.hit==b.fire.hit && a.fire.seen==b.fire.seen &&
        a.fire.next==b.fire.next && a.fire.random==b.fire.random && a.random==b.random &&
        a.guns.count==b.guns.count && a.guns.points==b.guns.points && a.guns.directions==b.guns.directions &&
        a.shot_sound==b.shot_sound && a.up==b.up;
}
struct ReactorSample {
    BufferedSample gameplay;
    ReactorTarget target;
    ReactorCountdown clock;
    std::array<DoorStatus,2> walls;
    DoorwayPermissions permissions;
    std::size_t active;
    std::vector<DoorSound> cues;
    Fixed switch_timer;
    unsigned switch_flags;
    MineExit exit;
    bool finished,death;
};
ReactorSample reactor_sample(const ReactorRun& r)
{
    const auto& f=r.flight;
    return {{{f.Ticks(),f.GameTime(),f.State()},r.items->Player(),r.items->Palette(),
        r.gun->Bolts(),r.gun->Impacts(),r.gun->MuzzleLights()},*r.gun->Reactor(),r.triggers->Reactor(),
        {r.doors->Status(0),r.doors->Status(1)},r.doors->Permissions(),r.doors->ActiveCount(),
        r.doors->Sounds(),r.triggers->State(0).time,r.triggers->State(0).flags,f.Exit(),f.Finished(),f.Death().Active()};
}
bool same(const ReactorSample& a,const ReactorSample& b)
{
    if (!same(a.gameplay,b.gameplay) || !same(a.target,b.target) || !same(a.clock,b.clock) ||
        a.permissions!=b.permissions || a.active!=b.active || a.switch_timer!=b.switch_timer ||
        a.switch_flags!=b.switch_flags || a.exit!=b.exit || a.finished!=b.finished || a.death!=b.death ||
        a.cues.size()!=b.cues.size()) return false;
    for (unsigned i=0;i<2;++i) if (!same(a.walls[i],b.walls[i])) return false;
    for (unsigned i=0;i<a.cues.size();++i) if (!same(a.cues[i],b.cues[i])) return false;
    return true;
}
using ReactorCue=std::array<int,4>; // channel, id, left/gain, right/gain
using ReactorCues=std::vector<ReactorCue>;
template<class Run>
ReactorCues take_reactor_audio(Run& r)
{
    ReactorCues cues;
    for (const auto& s:r.gun->TakeCombatSounds(r.flight.State())) cues.push_back({0,s.id,s.left,s.right});
    r.gun->PlayReactorSounds([&](int id,Fixed left,Fixed right){cues.push_back({1,id,left,right});});
    return cues;
}
ReactorCues take_countdown_audio(ReactorRun& r)
{
    ReactorCues cues;
    r.triggers->PlayCountdown([&](int id,Fixed gain){cues.push_back({2,id,gain,gain});},
        [&](int id,Fixed gain){cues.push_back({3,id,gain,gain});});
    return cues;
}
struct CountdownOracle {
    ReactorCountdown::Audio audio{};
    std::uint32_t random=1;
    Fixed timer=-1;
    int seconds=0,white=0;
    Fixed flash=0;
    unsigned zero_tick=0,white64_tick=0;
    void tick(unsigned n,unsigned birth,unsigned skill) {
        const auto old=timer;
        timer=static_cast<Fixed>(closing_clock(n)-closing_clock(birth-1)-1);
        const auto limit=(50-5*static_cast<int>(skill))*one;
        seconds=(limit-timer+one-1)/one;
        if (timer>limit) seconds=limit/one-timer/one;
        // The latest threshold reached determines the retained voice, not
        // whether it has already been delivered to an external consumer.
        audio.voice=timer>=limit?100:timer>=limit-9*one?100+seconds:
            timer>=limit-51*one/4?113:timer>=one?114:0;
        flash=0;
        constexpr Fixed spacing=65*one/100;
        const auto i=timer/spacing;
        if (timer<limit && i>=8 && old<static_cast<Fixed>(i*spacing)) {
            ++audio.sirens; flash=i*10;
        }
        audio.detonated=timer>=limit;
        if (audio.detonated) {
            if (!zero_tick) zero_tick=n;
            white=static_cast<int>(16ll*(timer-limit)/one);
            if (white==64 && !white64_tick) white64_tick=n;
        }
        // Independent two-draw affine composition, unsigned arithmetic.
        random=static_cast<std::uint32_t>(std::uint64_t(random)*1103515245u*1103515245u+
            std::uint64_t(12345u)*(1103515245u+1u));
    }
    void check(const ReactorRun& run) const {
        const auto& c=run.triggers->Reactor();
        require(c.destroyed && c.timer==timer && c.seconds==seconds && c.white==white &&
            c.flash_size==flash && same(c.audio,audio) && c.random==random,"reactor: independent countdown clock");
        if (flash) {
            require(!run.gun->Impacts().empty(),"reactor: missing siren flash");
            const auto& f=run.gun->Impacts().back();
            require(f.segment==1 && f.position==run.world->Center(1) && f.age==0 &&
                f.size==flash && f.clip==descent::physics::small_explosion_clip && f.attached_to==-1,
                "reactor: siren's own centre flash");
        }
    }
    ReactorCues pending(const ReactorCountdown::Audio& delivered) const {
        ReactorCues result;
        if (audio.voice!=delivered.voice && audio.voice) result.push_back({2,audio.voice,3*one,3*one});
        if (audio.sirens>delivered.sirens) result.push_back({3,32,3*one,3*one});
        if (audio.detonated && !delivered.detonated) result.push_back({3,33,one,one});
        return result;
    }
};
void reactor_live_restore()
{
    unsigned total_comparisons=0,total_loads=0,total_rejects=0,total_voices=0,total_sirens=0,total_blasts=0;
    for (const unsigned skill:{4u,2u}) {
        const bool wreck=skill==4;
        auto fresh=[&](){return std::make_unique<ReactorRun>(skill,wreck);};
        ReactorRun control(skill,wreck);
        auto source=fresh();
        unsigned boundary=0,comparisons=0,loads=0,rejected=0;
        for (unsigned n=1;n<12;++n) {
            control.tick(n); source->tick(n);
            require(same(reactor_sample(control),reactor_sample(*source)),"reactor: initial prefix");
            const auto& f=control.gun->Reactor()->fire;
            if (f.seen && f.next<0) { boundary=n; break; }
            require(take_reactor_audio(control)==take_reactor_audio(*source),"reactor: prefix audio");
        }
        require(boundary && !control.events->shots,"reactor: no imminent actual volley");
        auto saved=source->flight.CaptureCheckpoint();
        source.reset();
        auto once=fresh(),repeat=fresh();
        for (auto* run:{once.get(),repeat.get()}) {
            run->flight.RestoreCheckpoint(saved); ++loads;
            require(run->no_replay(),"reactor: prefix replay");
        }
        unsigned hit=0,zero_shield=0,finish=0,first_spark=0,first_voice=0,first_siren=0;
        unsigned voices=0,sirens=0,blasts=0,alternative=0;
        unsigned shots=0,hits=0,sparks=0,openings=0,delayed=0;
        bool first_volley=false,rocked=false,opened=false;
        CountdownOracle oracle;
        ReactorCountdown::Audio delivered{};
        std::vector<int> speech;
        const auto initial_lives=control.items->Player().lives;
        auto reload=[&](const descent::physics::FlightCheckpoint& cp) {
            const auto before=reactor_sample(*repeat);
            repeat.reset(); repeat=fresh(); repeat->flight.RestoreCheckpoint(cp); ++loads;
            require(same(before,reactor_sample(*repeat)) && repeat->no_replay(),"reactor: reconstruction or replay");
            ++comparisons;
        };
        for (unsigned n=boundary;n<3700;++n) {
            if (n>boundary) for (auto* run:{&control,once.get(),repeat.get()}) run->tick(n);
            const auto expected=reactor_sample(control);
            require(same(expected,reactor_sample(*once)) && same(expected,reactor_sample(*repeat)),
                "reactor: divergent public state at "+std::to_string(n));
            comparisons+=2;
            const auto& r=*control.gun->Reactor(); const auto& c=control.triggers->Reactor();
            if (!first_volley && control.events->shots) {
                first_volley=true;
                require(n==boundary+1 && control.events->last_mount==1 &&
                    control.gun->Bolts().size()==1 && control.gun->Bolts()[0].owner_robot==LaserBolt::reactor_owner,
                    "reactor: actual first hostile projectile");
                std::cout<<"reactor "<<skill<<" volley tick "<<n<<" mount "<<control.events->last_mount
                    <<" slot "<<control.gun->Bolts()[0].slot<<'\n';
            }
            if (!r.shields && !zero_shield) {
                zero_shield=n;
                require(r.body.active && !r.Destroyed() && !c.destroyed && !control.items->Player().score,
                    "reactor: exact zero is live");
                std::cout<<"reactor "<<skill<<" zero shields tick "<<n<<'\n';
            }
            if (r.Destroyed() && !hit) {
                hit=n;
                require(zero_shield && n>zero_shield && c.destroyed && r.body.active==wreck &&
                    control.items->Player().score==ReactorTarget::points && control.openings->Activations()==2 &&
                    control.doors->ActiveCount()==2 && control.doors->Status(1).front==1 &&
                    control.doors->Sounds().size()==2 && control.doors->Sounds()[0].id==62 &&
                    control.doors->Sounds()[1].id==61,"reactor: first destruction/ordered links");
                std::cout<<"reactor "<<skill<<" destroyed tick "<<n<<" shields "<<r.shields<<" score "
                    <<control.items->Player().score<<" timer "<<c.timer<<" door sounds 62/61\n";
            }
            if (!hit) require(!c.destroyed && c.timer==-1 && !c.audio.voice && !c.audio.sirens &&
                !c.audio.detonated && !control.openings->Activations(),"reactor: premature countdown");
            else {
                oracle.tick(n,hit,skill); oracle.check(control);
                rocked=rocked || control.flight.State().rotational_velocity!=FixedVector{};
                if (n==hit+90) {
                    const auto& masks=control.doors->Permissions();
                    require(!control.doors->ActiveCount() && masks[1][4] && masks[2][5] && masks[2][4] && masks[3][5] &&
                        control.doors->Status(0).frame==3 && control.doors->Status(1).frame==6,
                        "reactor: linked doors did not reach their final frames and passage");
                    opened=true;
                }
                require(control.items->Player().score==ReactorTarget::points && control.openings->Activations()==2 &&
                    control.events->hits>=3 && !control.items->Player().total_kills,"reactor: repeated award or links");
                if (!first_spark && control.events->sparks) {
                    first_spark=n;
                    require(wreck && std::any_of(control.gun->Impacts().begin(),control.gun->Impacts().end(),
                        [](const auto& f){return f.attached_to==LaserImpact::reactor_attachment;}),
                        "reactor: actual attached wreck effect");
                    std::cout<<"reactor "<<skill<<" first spark "<<n<<" rng "<<r.random<<'\n';
                }
                if (!wreck) require(!control.events->sparks && !r.body.active,"reactor: ghost wreck");
            }
            // The repeat lane is replaced at every admissible boundary,
            // including the ticks between a new cue and its later delivery.
            const bool terminal=control.flight.Finished();
            if (!terminal) {
                auto cp=repeat->flight.CaptureCheckpoint();
                require(cp.doors && cp.launcher.reactor && cp.triggers && cp.triggers->countdown &&
                    same(expected,reactor_sample(*repeat)) && same(cp.triggers->countdown->delivered,delivered),
                    "reactor: capture changed public state or cursor");
                if (n==hit) {
                    require(cp.doors->active==std::vector<std::size_t>{1,0},"reactor: link order not captured");
                    auto candidate=fresh(); const auto blank=reactor_sample(*candidate);
                    for (unsigned m=0;m<8;++m) {
                        auto bad=cp;
                        auto& cd=*bad.triggers->countdown; auto& rc=*bad.launcher.reactor;
                        if (m==0) ++rc.position[0];
                        if (m==1) ++rc.mounts;
                        if (m==2) rc.shields=0;
                        if (m==3) std::swap(cd.links[0],cd.links[1]);
                        if (m==4) ++cd.timer;
                        if (m==5) cd.delivered.voice=112;
                        if (m==6) cd.delivered.sirens=1;
                        if (m==7) cd.delivered.detonated=true;
                        reject_checkpoint([&]{candidate->flight.RestoreCheckpoint(bad);},"reactor: invalid state admitted");
                        require(same(blank,reactor_sample(*candidate)) && candidate->no_replay() &&
                            take_reactor_audio(*candidate).empty() && take_countdown_audio(*candidate).empty(),
                            "reactor: rejection changed fresh runtime");
                        ++rejected;
                    }
                    candidate->flight.RestoreCheckpoint(cp); ++loads;
                    require(same(expected,reactor_sample(*candidate)) && candidate->no_replay(),"reactor: valid retry");
                    ++comparisons;
                }
                if (oracle.audio.voice==114 && !delivered.voice && !alternative) {
                    auto alt=cp;
                    // A valid different history: mark the first voice as
                    // already played. All public world state stays equal.
                    alt.triggers->countdown->delivered=oracle.audio;
                    auto candidate=fresh(); candidate->flight.RestoreCheckpoint(alt); ++loads;
                    require(same(expected,reactor_sample(*candidate)) && candidate->no_replay() &&
                        take_countdown_audio(*candidate).empty() &&
                        oracle.pending(delivered)==ReactorCues{{2,114,3*one,3*one}},"reactor: delivery cursor counterfactual");
                    ++comparisons; ++alternative;
                }
                shots+=repeat->events->shots; hits+=repeat->events->hits;
                sparks+=repeat->events->sparks; openings+=repeat->openings->Activations();
                reload(cp);
            }
            const auto cues=take_reactor_audio(control);
            require(cues==take_reactor_audio(*once) && cues==take_reactor_audio(*repeat),
                "reactor: combat or reactor stereo cue mismatch");
            if (n==hit) {
                const auto a=std::find_if(cues.begin(),cues.end(),[](auto x){return x[1]==62;});
                require(a!=cues.end() && std::distance(a,cues.end())>=4 && (a+1)->at(1)==61 &&
                    (a+2)->at(1)==ReactorTarget::hit_sound && (a+3)->at(1)==ReactorTarget::death_sound,
                    "reactor: actual cue order");
            }
            if (hit && !oracle.pending(delivered).empty() && n%5 && !terminal) ++delayed;
            // Deliberately imitate an external consumer visiting every five
            // ticks, independent of the simulation and capture cadence.
            if (n%5==0 || terminal) {
                const auto want=oracle.pending(delivered);
                const auto got=take_countdown_audio(control);
                require(want==got && got==take_countdown_audio(*once) && got==take_countdown_audio(*repeat),
                    "reactor: pending/consumed countdown record");
                for (const auto& cue:got) {
                    if (cue[0]==2) {
                        if (!first_voice) first_voice=n;
                        speech.push_back(cue[1]); ++voices;
                        std::cout<<"reactor "<<skill<<" voice "<<cue[1]<<" delivered "<<n<<" timer "<<c.timer<<'\n';
                    }
                    if (cue[0]==3 && cue[1]==32) {
                        if (!first_siren) first_siren=n;
                        ++sirens;
                    }
                    if (cue[0]==3 && cue[1]==33) {
                        require(!speech.empty() && speech.back()==100,"reactor: blast before zero");
                        ++blasts;
                        std::cout<<"reactor "<<skill<<" detonation delivered "<<n<<" timer "<<c.timer<<'\n';
                    }
                }
                delivered=oracle.audio;
                if (!terminal && !got.empty()) {
                    auto consumed=repeat->flight.CaptureCheckpoint();
                    require(same(consumed.triggers->countdown->delivered,delivered),"reactor: consumed cursor");
                    reload(consumed);
                    require(take_countdown_audio(*repeat).empty() && take_reactor_audio(*repeat).empty(),
                        "reactor: consumed cues replayed");
                }
            }
            if (terminal) {
                finish=n;
                require(c.white>64 && oracle.white64_tick && control.flight.Exit()==MineExit::Failed &&
                    control.items->Player().lives==initial_lives-1 && !control.items->Player().energy &&
                    !control.items->Player().shields,"reactor: terminal whiteout");
                reject_checkpoint([&]{(void)repeat->flight.CaptureCheckpoint();},"reactor: admitted terminal capture");
                const auto end=reactor_sample(*repeat);
                repeat->flight.Advance({},elapsed_at(n+1)-elapsed_at(n));
                require(same(end,reactor_sample(*repeat)),"reactor: terminal repeated tick");
                break;
            }
        }
        require(first_volley && hit && zero_shield && finish && first_voice && first_siren && alternative==1 &&
            bool(first_spark)==wreck && rocked && opened && delayed && shots==control.events->shots && hits==control.events->hits &&
            sparks==control.events->sparks && openings==2 && rejected==8 && voices==12 && blasts==1 &&
            sirens==oracle.audio.sirens && speech==std::vector<int>{114,113,109,108,107,106,105,104,103,102,101,100},
            "reactor: incomplete continuation witness");
        std::cout<<"reactor "<<skill<<" totals: start "<<boundary<<" destruction "<<hit<<" first voice "<<first_voice
            <<" first siren "<<first_siren<<" zero "<<oracle.zero_tick<<" white64 "<<oracle.white64_tick<<" terminal "<<finish
            <<"; "<<comparisons<<" comparisons, "<<loads<<" loads, "<<rejected<<" rejected, "<<voices<<" voices, "
            <<sirens<<" sirens, "<<blasts<<" blast; delayed "<<delayed<<" ticks; "<<sparks<<" wreck sparks\n";
        total_comparisons+=comparisons; total_loads+=loads; total_rejects+=rejected;
        total_voices+=voices; total_sirens+=sirens; total_blasts+=blasts;
    }
    std::cout<<"reactor live totals "<<total_comparisons<<" comparisons, "<<total_loads<<" loads, "<<total_rejects
        <<" rejected, "<<total_voices<<" voices, "<<total_sirens<<" sirens, "<<total_blasts<<" blasts\n";
}

// Independent directed crossings: two initially different visibility
// baselines, a remote automatic locked door and an unpaired portal wall.
using descent::physics::TriggerCheckpoint;
struct SwitchEvents final : descent::physics::TriggerActionObserver {
    unsigned activations=0,deferred=0;
    void OnTriggerActivated() noexcept override { ++activations; }
    void OnActionDeferred() noexcept override { ++deferred; }
    void OnTriggersReset() noexcept override { activations=deferred=0; }
};
constexpr std::array<Fixed,7> switch_times{{3300,0,2*one/3,
    std::numeric_limits<Fixed>::max(),one/2,-17,one}};
constexpr std::array<unsigned,7> switch_flags{{1|16|32|128|512,16|512,16|32|512,
    0x8000|16|32,16,16,16}};
struct SwitchRun {
    std::shared_ptr<D1Collision> world;
    std::shared_ptr<D1Doors> doors;
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{});
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<SwitchEvents> actions=std::make_shared<SwitchEvents>();
    std::shared_ptr<descent::app::DoorActionReport> openings;
    static auto mine() {
        collision_fixture::Corridor corridor(5);
        // Only this door blocks physical passage. The switch portals are
        // open in geometry regardless of their separate illusion flags.
        corridor.segments[2].walls[4]=corridor.segments[3].walls[5]=true;
        return corridor.Build();
    }
    static auto walls() {
        DoorDefinition d{{{{2,4,24,2},{3,5,24,2}}},one/2,4};
        d.open_sound=54; d.close_sound=55;
        return std::vector<DoorDefinition>{d};
    }
    static auto switchboard(const D1Collision& world) {
        std::vector<TriggerDefinition> defs;
        for (unsigned i=0;i<switch_times.size();++i)
            defs.push_back({static_cast<std::uint16_t>(switch_flags[i]),switch_times[i],{}});
        // Link the higher wall IDs. The two illusion commands on 0 are
        // deliberately simultaneous: reveal runs before hide. The unpaired
        // portal target comes first, so later valid pairs must still change.
        defs[0].links={{3,4},{2,4},{1,4}};
        defs[1].links=defs[2].links={{2,4},{1,4}};
        std::vector<TriggerWall> faces{
            {1,5,1,1,D1WallType::Illusion,0},{0,4,0,0,D1WallType::Illusion,0},
            {2,5,3,-1,D1WallType::Illusion,32},{1,4,2,2,D1WallType::Illusion,32},
            {3,5,5,-1,D1WallType::Door,24},{2,4,4,-1,D1WallType::Door,24},
            {3,4,-1,3,D1WallType::Illusion,0}};
        return std::make_shared<D1Triggers>(defs,faces,world);
    }
    static auto launcher(const std::shared_ptr<D1Collision>& world,const std::shared_ptr<D1Doors>& doors,
                         const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition d; d.wait=one/4; d.energy=2*one; d.radius=one/4; d.length=one;
        d.lifetime=2*one; d.speed.fill(20*one); d.strength.fill(one);
        std::array<LaserDefinition,4> levels; levels.fill(d);
        return std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},world,items,doors);
    }
    static FlightState start(bool single) {
        FlightState state;
        state.position={3*one,0,(single?134:15)*one};
        if (single) { state.segment=3; state.velocity={0,0,10*one}; }
        return state;
    }
    explicit SwitchRun(bool single=false):world(mine()),doors(std::make_shared<D1Doors>(walls(),*world)),
        triggers(switchboard(*world)),gun(launcher(world,doors,items)),
        flight(start(single),{3*one,one/16,6*one,one/4,0},world,one,false,doors,nullptr,triggers,nullptr,items,gun) {
        triggers->SetObserver(actions); openings=descent::app::ObserveDoors(*doors);
    }
    void tick(unsigned n,bool single=false) {
        FlightAxes axes{};
        if (single) axes.forward=n<=60?1:0;
        else axes.forward=n<=125?1:n<=280?-1:n<=450?0:n<=600?1:0;
        flight.Advance(axes,elapsed_at(n)-elapsed_at(n-1));
        require(flight.Ticks()==n,"trigger: lost tick");
    }
    bool no_replay() const { return !actions->activations && !actions->deferred && !openings->Activations(); }
};
struct SwitchSample {
    BufferedSample gameplay;
    std::array<unsigned,7> flags{},wall_flags{};
    std::array<Fixed,7> times{};
    DoorStatus door;
    DoorwayPermissions masks;
    std::size_t active;
    std::vector<DoorSound> cues;
};
SwitchSample switch_sample(const SwitchRun& r)
{
    SwitchSample s{{read(r.flight),r.items->Player(),r.items->Palette(),
        r.gun->Bolts(),r.gun->Impacts(),r.gun->MuzzleLights()},{},{},{},
        r.doors->Status(0),r.doors->Permissions(),r.doors->ActiveCount(),r.doors->Sounds()};
    for (unsigned i=0;i<7;++i) {
        s.flags[i]=r.triggers->State(i).flags; s.times[i]=r.triggers->State(i).time;
        s.wall_flags[i]=r.triggers->WallFlags(i);
    }
    return s;
}
bool same(const SwitchSample& a,const SwitchSample& b)
{
    if (!same(a.gameplay,b.gameplay) || a.flags!=b.flags || a.wall_flags!=b.wall_flags ||
        a.times!=b.times || !same(a.door,b.door) || a.masks!=b.masks || a.active!=b.active ||
        a.cues.size()!=b.cues.size()) return false;
    for (unsigned i=0;i<a.cues.size();++i) if (!same(a.cues[i],b.cues[i])) return false;
    return true;
}
// Independent search over completed boundaries, not the native TimerAt
// closed form. The last subtraction occurs strictly after the zero boundary.
Fixed trigger_timer(Fixed initial,std::uint64_t ticks)
{
    if (initial<0) return initial;
    const auto t=[](std::uint64_t n){return n*one/60;};
    if (t(ticks)<=static_cast<std::uint64_t>(initial))
        return static_cast<Fixed>(initial-static_cast<Timestamp>(t(ticks)));
    std::uint64_t lo=0,hi=ticks;
    while (lo+1<hi) {
        const auto m=lo+(hi-lo)/2;
        if (t(m)>static_cast<std::uint64_t>(initial)) hi=m;
        else lo=m;
    }
    return static_cast<Fixed>(initial-static_cast<Timestamp>(t(hi)));
}
void switch_timers(const D1Triggers& triggers,std::uint64_t n)
{
    for (unsigned i=0;i<switch_times.size();++i)
        require(triggers.State(i).time==trigger_timer(switch_times[i],n),"trigger: independent residual timer");
}
struct SwitchOracle {
    unsigned activations=0,deferred=0;
    std::vector<std::size_t> cleared;
    bool door_hidden=false,portal_hidden=true;
    std::vector<std::pair<int,int>> route;
    void cross(int from,int to) {
        if (from==to) return;
        route.emplace_back(from,to);
        if (from==0 && to==1) {
            ++activations; deferred+=2;
            if (cleared.empty()) cleared={0,1};
            door_hidden=portal_hidden=true;
        } else if (from==1 && to==2) {
            ++activations;
            if (cleared.size()==2) cleared.push_back(2);
            door_hidden=portal_hidden=false;
        } else if (from==1 && to==0) {
            ++activations; door_hidden=portal_hidden=false;
        } else require(from==2 && to==1,"trigger: route left planned crossing fixture");
    }
    void check(const SwitchRun& run) const {
        for (unsigned i=0;i<7;++i) {
            const bool clear=std::find(cleared.begin(),cleared.end(),i)!=cleared.end();
            require(run.triggers->State(i).flags==(clear?switch_flags[i]&~16u:switch_flags[i]),
                "trigger: ON or other flag");
        }
        const unsigned p=portal_hidden?32:0,d=24|(door_hidden?32:0);
        require(run.triggers->WallFlags(0)==0 && run.triggers->WallFlags(1)==0 &&
            run.triggers->WallFlags(2)==p && run.triggers->WallFlags(3)==p &&
            run.triggers->WallFlags(4)==d && run.triggers->WallFlags(5)==d &&
            run.triggers->WallFlags(6)==0,"trigger: paired or unpaired flags");
        const auto pass=run.doors->Permissions()[2][4];
        require(run.doors->Permissions()[3][5]==pass &&
            run.doors->Status(0).flags[0]==(d|(pass?2:0)) &&
            run.doors->Status(0).flags[1]==(d|(pass?2:0)),
            "trigger: independently owned passage bit");
        require(run.actions->activations==activations && run.actions->deferred==deferred,
            "trigger: actual dispatch or deferred count");
    }
    void delta(const TriggerCheckpoint& saved) const {
        require(saved.count==7 && saved.walls==7 && !saved.countdown &&
            saved.cleared==cleared && saved.illusions.size()==unsigned(!portal_hidden)+unsigned(door_hidden),
            "trigger: minimal delta cardinality");
        unsigned at=0;
        if (!portal_hidden) {
            const auto& c=saved.illusions[at++];
            require(c.wall==2 && c.segment==2 && c.side==5 && !c.hidden,
                "trigger: canonical portal pair identity");
        }
        if (door_hidden) {
            const auto& c=saved.illusions[at];
            require(c.wall==4 && c.segment==3 && c.side==5 && c.hidden,
                "trigger: canonical remote door pair identity");
        }
    }
};
void switch_live_restore()
{
    auto fresh=[](){return std::make_unique<SwitchRun>();};
    SwitchRun control;
    auto source=fresh();
    SwitchOracle oracle;
    unsigned boundary=0,comparisons=0,loads=0,rejected=0;
    for (unsigned n=1;n<80;++n) {
        const auto previous=control.flight.State().segment;
        control.tick(n); source->tick(n);
        oracle.cross(previous,control.flight.State().segment); oracle.check(control);
        switch_timers(*control.triggers,n);
        require(same(switch_sample(control),switch_sample(*source)),"trigger: independent prefix");
        if (oracle.activations) { boundary=n; break; }
        require(take_reactor_audio(control)==take_reactor_audio(*source),"trigger: prefix cue");
    }
    require(boundary && oracle.route==std::vector<std::pair<int,int>>{{0,1}},
        "trigger: no actual first crossing");
    auto first=source->flight.CaptureCheckpoint();
    require(first.triggers && first.doors,"trigger: missing first owners");
    oracle.delta(*first.triggers);
    source.reset();
    auto once=fresh(),repeat=fresh();
    for (auto* run:{once.get(),repeat.get()}) {
        run->flight.RestoreCheckpoint(first); ++loads;
        require(run->no_replay(),"trigger: replay on first load");
    }
    const auto initial=switch_sample(control);
    auto candidate=fresh(); const auto blank=switch_sample(*candidate);
    for (unsigned m=0;m<13;++m) {
        auto bad=first;
        auto& t=*bad.triggers;
        if (m==0) bad.triggers.reset();
        if (m==1) ++t.count;
        if (m==2) t.cleared={0};
        if (m==3) t.cleared={1};
        if (m==4) t.cleared={1,0};
        if (m==5) t.cleared={0,0};
        if (m==6) t.cleared.push_back(4);
        if (m==7) t.illusions[0]={5,2,4,true};
        if (m==8) t.illusions[0]={0,1,5,true};
        if (m==9) t.illusions.insert(t.illusions.begin(),{2,2,5,true});
        if (m==10) t.illusions[0].hidden=false;
        if (m==11) ++t.illusions[0].segment;
        if (m==12) bad.launcher.free_slots.pop_back();
        reject_checkpoint([&]{candidate->flight.RestoreCheckpoint(bad);},
            ("trigger: invalid delta admitted "+std::to_string(m)).c_str());
        require(same(blank,switch_sample(*candidate)) && candidate->no_replay() &&
            take_reactor_audio(*candidate).empty(),"trigger: rejection changed owners");
        ++rejected;
    }
    candidate->flight.RestoreCheckpoint(first); ++loads;
    require(same(initial,switch_sample(*candidate)) && candidate->no_replay(),"trigger: valid retry");
    ++comparisons;
    unsigned actions=0,deferred=0,openings=0,open_cues=0,close_cues=0;
    bool hidden_closed=false,hidden_open=false,visible_open=false;
    for (unsigned n=boundary;n<=640;++n) {
        const auto previous=control.flight.State().segment;
        if (n>boundary) {
            for (auto* run:{&control,once.get(),repeat.get()}) run->tick(n);
            oracle.cross(previous,control.flight.State().segment);
        }
        oracle.check(control); switch_timers(*control.triggers,n);
        const auto expected=switch_sample(control);
        require(same(expected,switch_sample(*once)) && same(expected,switch_sample(*repeat)),
            "trigger: divergent public state at "+std::to_string(n));
        comparisons+=2;
        const bool pass=control.doors->Permissions()[2][4];
        hidden_closed|=oracle.door_hidden && !pass;
        hidden_open|=oracle.door_hidden && pass;
        visible_open|=!oracle.door_hidden && pass;
        if (n==boundary || previous!=control.flight.State().segment)
            std::cout<<"trigger crossing "<<n<<" "<<(n==boundary?0:previous)<<"->"<<control.flight.State().segment
                <<" cleared "<<oracle.cleared.size()<<" door "<<oracle.door_hidden<<" portal "<<oracle.portal_hidden
                <<" pass "<<pass<<" actions "<<oracle.activations<<" deferred "<<oracle.deferred<<'\n';
        actions+=repeat->actions->activations; deferred+=repeat->actions->deferred;
        openings+=repeat->openings->Activations();
        auto reload=[&](const descent::physics::FlightCheckpoint& cp) {
            require(cp.triggers && cp.doors,"trigger: missing checkpoint owners");
            oracle.delta(*cp.triggers);
            const auto before=switch_sample(*repeat);
            repeat.reset(); repeat=fresh(); repeat->flight.RestoreCheckpoint(cp); ++loads;
            require(same(before,switch_sample(*repeat)) && repeat->no_replay(),"trigger: fresh restore or replay");
            ++comparisons;
        };
        auto cp=repeat->flight.CaptureCheckpoint();
        require(same(expected,switch_sample(*repeat)),"trigger: capture changed public state");
        reload(cp);
        const auto cues=take_reactor_audio(control);
        require(cues==take_reactor_audio(*once) && cues==take_reactor_audio(*repeat),
            "trigger: pending door cue mismatch");
        if (!cues.empty()) {
            require(cues.size()==1 && (cues[0][1]==54 || cues[0][1]==55),"trigger: unexpected cue");
            if (cues[0][1]==54) ++open_cues; else ++close_cues;
            std::cout<<"trigger cue "<<n<<" "<<cues[0][1]<<" pass "<<pass<<'\n';
            reload(repeat->flight.CaptureCheckpoint());
            require(take_reactor_audio(*repeat).empty(),"trigger: consumed door cue replayed");
        }
    }
    require(oracle.route==std::vector<std::pair<int,int>>{{0,1},{1,2},{2,1},{1,0},{0,1},{1,2}} &&
        hidden_closed && hidden_open && visible_open && oracle.activations==5 && oracle.deferred==4 &&
        control.openings->Activations()==2 && actions==4 && deferred==2 && openings==1 &&
        open_cues==2 && close_cues==1,"trigger: incomplete or unexpected crossing itinerary");
    require(once->actions->activations==4 && once->actions->deferred==2 && once->openings->Activations()==1,
        "trigger: once-only observer count");
    // A changed timer or material copy outside the supported joint state
    // must not be captured. Use separate disposable lanes, not control.
    repeat->triggers->Advance(one/60+1);
    // All the short timers are stopped; the INT_MAX clock still advances.
    reject_checkpoint([&]{(void)repeat->flight.CaptureCheckpoint();},"trigger: invalid timer captured");
    auto material=fresh(); material->flight.RestoreCheckpoint(first); ++loads;
    material->doors->SetIllusionVisibility(2,4,true);
    reject_checkpoint([&]{(void)material->flight.CaptureCheckpoint();},"trigger: inconsistent door copy captured");
    repeat->flight.Reset();
    auto reset=fresh();
    require(same(switch_sample(*repeat),switch_sample(*reset)) && repeat->no_replay(),
        "trigger: reset retained mutable state");
    std::cout<<"trigger live totals: start "<<boundary<<"; "<<comparisons<<" comparisons, "<<loads
        <<" loads, "<<rejected<<" rejected, "<<open_cues<<" open cues, "<<close_cues
        <<" close cues, 2 excluded captures\n";
}
void switch_unpaired_restore()
{
    auto fresh=[](){return std::make_unique<SwitchRun>(true);};
    SwitchRun control(true); auto source=fresh();
    unsigned hit=0,comparisons=0,loads=0;
    const auto idle=source->triggers->CaptureTriggers(0);
    // Large clock reconstruction directly on the trigger owner, no long
    // running flight is claimed. Binary-search oracle is independent.
    constexpr std::uint64_t stop=32768u*60;
    for (const auto n:{stop-1,stop,stop+1,2*stop,stop*1000}) {
        const auto state=source->triggers->RestoredTriggers(idle,n,1);
        switch_timers(state,n);
        require(state.State(3).flags==switch_flags[3],"trigger: long clock changed unknown bit");
        std::cout<<"trigger direct clock "<<n<<" INT_MAX residue "<<state.State(3).time<<'\n';
    }
    // A neutral final room suppresses the complete supplied route. This
    // is a direct dispatch control, not a physical out-and-back flight.
    auto dispatch=fresh();
    const auto before=switch_sample(*dispatch);
    dispatch->triggers->Crossed({3,4,3},3,3,dispatch->doors.get());
    require(same(before,switch_sample(*dispatch)) && dispatch->no_replay(),"trigger: same-room dispatch");
    for (unsigned n=1;n<60;++n) {
        control.tick(n,true); source->tick(n,true);
        require(same(switch_sample(control),switch_sample(*source)),"trigger: single-sided prefix");
        switch_timers(*control.triggers,n);
        if (control.flight.State().segment==4) { hit=n; break; }
    }
    require(hit && control.actions->activations==1 && !control.actions->deferred &&
        control.triggers->State(3).flags==(switch_flags[3]&~16u),"trigger: missing opposite wall case not reached");
    auto saved=source->flight.CaptureCheckpoint(); source.reset();
    auto repeat=fresh(); repeat->flight.RestoreCheckpoint(saved); ++loads;
    require(repeat->no_replay(),"trigger: single-sided restoration replay");
    for (unsigned n=hit;n<=80;++n) {
        if (n>hit) { control.tick(n,true); repeat->tick(n,true); }
        require(same(switch_sample(control),switch_sample(*repeat)) &&
            control.actions->activations==1 && !control.actions->deferred,"trigger: one-sided continuation");
        switch_timers(*control.triggers,n); ++comparisons;
        auto cp=repeat->flight.CaptureCheckpoint();
        require(cp.triggers && cp.triggers->cleared==std::vector<std::size_t>{3} &&
            cp.triggers->illusions.empty(),"trigger: one-sided delta or unrelated state");
        const auto expected=switch_sample(*repeat);
        repeat.reset(); repeat=fresh(); repeat->flight.RestoreCheckpoint(cp); ++loads;
        require(same(expected,switch_sample(*repeat)) && repeat->no_replay(),"trigger: one-sided fresh restore");
        ++comparisons;
    }
    std::cout<<"trigger single-sided totals: crossing "<<hit<<"; "<<comparisons<<" comparisons, "<<loads
        <<" loads, five direct clock reconstructions, one same-room dispatch control\n";
}

struct FactoryEvents final : MatcenObserver {
    using Event=std::array<int,3>; // 0 activation, 1 grid, 2 blocked, 3 birth
    std::vector<Event> log;
    void OnMatcenActivated(std::size_t s) noexcept override { log.push_back({0,int(s),-1}); }
    void OnMatcenGrid(std::size_t s) noexcept override { log.push_back({1,int(s),-1}); }
    void OnMatcenBlocked(std::size_t s) noexcept override { log.push_back({2,int(s),-1}); }
    void OnMatcenCreated(std::size_t s,int slot) noexcept override { log.push_back({3,int(s),slot}); }
    void OnMatcensReset() noexcept override { log.clear(); }
};
constexpr unsigned factory_prefix=6;
constexpr std::array<int,3> factory_rooms{{4,3,5}};
constexpr std::array<unsigned,3> factory_masks{{(1u<<2)|(1u<<5),1u<<4,1u<<10}};
constexpr Fixed factory_duration=one;
constexpr unsigned factory_skill=2;
using GridCues=std::vector<std::array<int,3>>;
GridCues factory_cues(D1Laser& gun)
{
    GridCues result;
    gun.PlayMatcenSounds([&](std::size_t id,Fixed left,Fixed right){result.push_back({int(id),left,right});});
    return result;
}
// Axis-only targets permit an independent closed-form raw point oracle,
// with a root half-box and two siblings plus a grandchild.
Fixed factory_root(unsigned type) { return (type==5?3:type==10?1:2)*one; }
RobotMorph factory_model(unsigned type)
{
    RobotMorph model;
    model.radius=one; model.parts.resize(4);
    model.parts[0].points={{{factory_root(type),0,0}},{{-factory_root(type),0,0}},{{0,0,0}}};
    model.parts[1].parent=0;
    model.parts[1].points={{{0,one,0}},{{0,0,0}}};
    model.parts[2].parent=0;
    model.parts[2].points={{{0,0,-one/2}}};
    model.parts[3].parent=1;
    model.parts[3].points={{{-one/2,0,0}}};
    model.Prepare();
    return model;
}
struct FactoryRun {
    std::shared_ptr<D1Collision> world=collision_fixture::Corridor(7).Build();
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},PlayerResources{},factory_skill);
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<FactoryEvents> events=std::make_shared<FactoryEvents>();
    std::shared_ptr<SwitchEvents> actions=std::make_shared<SwitchEvents>();
    static auto switchboard(const D1Collision& world) {
        // Link request order 1,0 differs from physical station update order 0,1.
        std::vector<TriggerDefinition> defs{{16|64,one/2,{{3,0},{4,0}}},
                                            {16|64,-1,{{5,0}}}};
        std::vector<TriggerWall> walls{{0,4,-1,0,D1WallType::Illusion,0},
                                       {1,4,-1,1,D1WallType::Illusion,0}};
        return std::make_shared<D1Triggers>(defs,walls,world);
    }
    static auto launcher(const std::shared_ptr<D1Collision>& world,const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition d; d.wait=one/4; d.energy=2*one; d.radius=one/4; d.length=one;
        d.lifetime=one/4; d.speed.fill(2*one); d.strength.fill(one); d.flash_sound=83;
        std::array<LaserDefinition,4> levels; levels.fill(d);
        auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},world,items,nullptr,factory_skill);
        HomingRobot guard;
        guard.segment=6; guard.position=world->Center(6); guard.radius=one; guard.strength=100*one;
        guard.death_time=one/2; guard.death_clip=0; guard.movable=false;
        HomingTargets level(factory_prefix); level[2]=guard;
        HomingTargets children(11);
        for (auto id:{2u,4u,5u,10u}) {
            HomingRobot type=guard;
            type.type_id=id; type.segment=0; type.position=world->Center(0);
            type.strength=(100+id)*one; type.movable=true; type.mass=3*one; type.drag=one/16;
            RobotSkill skill; skill.turn_time=one; skill.max_speed=2*one;
            type.skills.fill(skill);
            type.factory_model=std::make_shared<RobotMorph>(factory_model(id));
            children[id]=std::move(type);
        }
        gun->BindRobots(std::move(level),{},std::move(children));
        std::vector<Matcen> sites;
        for (unsigned i=0;i<factory_rooms.size();++i) sites.push_back({factory_rooms[i],factory_masks[i]});
        gun->BindMatcens(std::move(sites),factory_duration);
        gun->SetRobotControls({true,false,nullptr});
        return gun;
    }
    static FlightState start() { FlightState s; s.position={0,0,15*one}; return s; }
    FactoryRun():triggers(switchboard(*world)),gun(launcher(world,items)),
        flight(start(),{3*one,one/16,6*one,one/4,0},world,one,false,nullptr,nullptr,triggers,nullptr,items,gun) {
        gun->SetMatcenObserver(events); triggers->SetObserver(actions);
    }
    bool no_replay() const { return events->log.empty() && !actions->activations && !actions->deferred; }
    void tick(unsigned n) {
        FlightAxes axes{};
        axes.forward=n<=125?1:n<=280?-1:0;
        axes.fire=n==143;
        flight.Advance(axes,elapsed_at(n)-elapsed_at(n-1));
        require(flight.Ticks()==n,"factory: lost tick");
        // Explicit presentation-order input, not a rendered picture.
        if (n==65 || n==145) {
            gun->Rendered().Clear();
            for(unsigned slot=unsigned(gun->RobotSlots());slot>factory_prefix;--slot)
                gun->Rendered().Record(slot-1);
            gun->Rendered().Record(2);
        }
    }
};
auto factory_site(const Matcen& s)
{
    return std::make_tuple(s.segment,s.types,s.enabled,s.forming,s.lives,s.capacity,s.remaining,s.timer);
}
bool same(const RobotMorph& a,const RobotMorph& b)
{
    if (a.radius!=b.radius || a.cloaked!=b.cloaked || a.parts.size()!=b.parts.size()) return false;
    for (unsigned i=0;i<a.parts.size();++i) {
        const auto& x=a.parts[i]; const auto& y=b.parts[i];
        if (x.phase!=y.phase || x.parent!=y.parent || x.points.size()!=y.points.size()) return false;
        for (unsigned j=0;j<x.points.size();++j) {
            const auto& p=x.points[j]; const auto& q=y.points[j];
            if (p.position!=q.position || p.target!=q.target || p.velocity!=q.velocity || p.remaining!=q.remaining) return false;
        }
    }
    return true;
}
struct FactoryActor {
    unsigned slot,type;
    int origin;
    FixedVector placement;
    descent::math::FixedMatrix initial;
    RobotBehavior behavior;
    FlightState motion;
    RobotAwareness ai;
    RobotJoints joints;
    Fixed radius,shields;
    bool exploding;
    std::optional<RobotMorph> morph;
};
struct FactorySample {
    BufferedSample gameplay;
    std::vector<Matcen> sites;
    std::size_t slots,children;
    std::vector<FactoryActor> actors;
    std::vector<int> rendered;
    std::array<bool,350> drawn{};
    std::array<Fixed,2> trigger_time{};
    std::array<unsigned,2> trigger_flags{};
};
template<class Run> FactorySample factory_sample(const Run& r)
{
    FactorySample s{{read(r.flight),r.items->Player(),r.items->Palette(),
        r.gun->Bolts(),r.gun->Impacts(),r.gun->MuzzleLights()},r.gun->Matcens(),r.gun->RobotSlots(),
        r.gun->ChildrenCreated(),{},{}};
    for (unsigned i=0;i<s.slots;++i) {
        if (!r.gun->RobotVisible(i)) continue;
        const auto& t=r.gun->RobotTarget(i); const auto* morph=r.gun->Morph(i);
        s.actors.push_back({i,t.type_id,t.segment,t.position,t.orientation,t.behavior,r.gun->RobotMotion(i),
            r.gun->Awareness(i),r.gun->Joints(i),t.radius,r.gun->RobotShields(i),r.gun->RobotExploding(i),
            morph?std::optional<RobotMorph>(*morph):std::nullopt});
    }
    for (unsigned i=0;i<r.gun->Rendered().Count();++i) s.rendered.push_back(r.gun->Rendered().Slot(i));
    for (unsigned i=0;i<s.drawn.size();++i) s.drawn[i]=r.gun->Rendered().WasDrawn(i);
    for (unsigned i=0;i<2;++i) {
        s.trigger_time[i]=r.triggers->State(i).time;
        s.trigger_flags[i]=r.triggers->State(i).flags;
    }
    return s;
}
bool same(const FactorySample& a,const FactorySample& b)
{
    if (!same(a.gameplay,b.gameplay) || a.slots!=b.slots || a.children!=b.children ||
        a.sites.size()!=b.sites.size() || a.actors.size()!=b.actors.size() || a.rendered!=b.rendered ||
        a.drawn!=b.drawn || a.trigger_time!=b.trigger_time || a.trigger_flags!=b.trigger_flags) return false;
    for (unsigned i=0;i<a.sites.size();++i) if (factory_site(a.sites[i])!=factory_site(b.sites[i])) return false;
    for (unsigned i=0;i<a.actors.size();++i) {
        const auto& x=a.actors[i]; const auto& y=b.actors[i];
        if (x.slot!=y.slot || x.type!=y.type || x.origin!=y.origin || x.placement!=y.placement ||
            x.initial!=y.initial || x.behavior!=y.behavior || x.radius!=y.radius || x.shields!=y.shields ||
            x.exploding!=y.exploding || !same(Sample{0,0,x.motion},Sample{0,0,y.motion}) ||
            !same(x.ai,y.ai) || x.joints.angles!=y.joints.angles || x.joints.goals!=y.joints.goals ||
            x.joints.rates!=y.joints.rates || x.joints.goal!=y.joints.goal || x.joints.current!=y.joints.current ||
            bool(x.morph)!=bool(y.morph) || (x.morph && !same(*x.morph,*y.morph))) return false;
    }
    return true;
}
std::uint64_t factory_time(unsigned n) { return std::uint64_t(n)*one/60; }
struct FactoryBirth { unsigned station,type,tick,slot; };
struct FactoryOracle {
    struct Clock { unsigned activation=0,grid=0,birth=0; unsigned capacity=0; Fixed timer=-1; };
    std::array<Clock,3> clocks{};
    std::vector<FactoryBirth> births;
    std::vector<FactoryEvents::Event> log;
    std::vector<std::pair<int,int>> route;
    std::uint32_t random=1;
    unsigned draw() {
        random=static_cast<std::uint32_t>((std::uint64_t(random)*1103515245+12345)%4294967296ULL);
        return (random/65536)%32768;
    }
    void advance(unsigned n,int previous,const FactoryRun& r) {
        const auto& ship=r.flight.State();
        require(!ship.position[0] && !ship.position[1],"factory: nonaxial oracle input");
        if (previous!=ship.segment) {
            route.emplace_back(previous,ship.segment);
            if (previous==0 && ship.segment==1) {
                for (auto i:{1u,0u}) {
                    clocks[i].activation=n; clocks[i].capacity=factory_skill+3;
                    log.push_back({0,int(i),-1});
                }
            } else if (previous==1 && ship.segment==2) {
                clocks[2].activation=n; clocks[2].capacity=factory_skill+3;
                log.push_back({0,2,-1});
            } else require(previous==2 && ship.segment==1,"factory: unexpected room change");
        }
        for (unsigned i=0;i<clocks.size();++i) {
            auto& c=clocks[i]; if (!c.activation) continue;
            if (c.grid && !c.birth) {
                // Initial grid tick has zero timer. The strict comparison is
                // against elapsed cumulative raw time, not a second dt loop.
                c.timer=Fixed(factory_time(n)-factory_time(c.grid));
                if (c.timer>factory_duration/2) {
                    const unsigned type=i==0?(draw()<16384?2u:5u):i==1?4u:10u;
                    const auto slot=factory_prefix+unsigned(births.size());
                    births.push_back({i,type,n,slot}); log.push_back({3,int(i),int(slot)});
                    c.birth=n; --c.capacity; c.timer=0;
                    std::cout<<"factory birth "<<n<<" station "<<i<<" slot "<<slot<<" type "<<type
                             <<" random "<<random<<'\n';
                }
            } else {
                const auto distance=std::abs(ship.position[2]-factory_rooms[i]*40*one);
                Fixed threshold=distance/64+2*one+2*Fixed(draw());
                if (threshold>5*one) threshold=5*one+Fixed(draw());
                if (threshold<2*one) threshold=3*one/2+2*Fixed(draw());
                const auto age=c.birth?factory_time(n)-factory_time(c.birth):1000*one+1;
                c.timer=Fixed(age);
                if (age>static_cast<unsigned>(threshold)) {
                    require(!c.grid,"factory: fixture reached a second manufacturing cycle");
                    c.grid=n; c.timer=0; log.push_back({1,int(i),-1});
                    std::cout<<"factory grid "<<n<<" station "<<i<<" random "<<random<<'\n';
                }
            }
        }
        require(r.events->log==log,"factory: station request, grid or append order");
        for (unsigned i=0;i<clocks.size();++i) {
            const auto& c=clocks[i]; const auto& actual=r.gun->Matcens()[i];
            const Fixed remaining=c.activation?Fixed((30-2*factory_skill)*one-
                (factory_time(n)-factory_time(c.activation-1))):0;
            require(factory_site(actual)==std::make_tuple(factory_rooms[i],factory_masks[i],bool(c.activation),
                bool(c.grid && !c.birth),c.activation?2u:3u,c.capacity,remaining,c.timer),
                "factory: independent station clock at "+std::to_string(n));
        }
        require(r.gun->RobotSlots()==factory_prefix+births.size() && r.gun->ChildrenCreated()==births.size() &&
             r.gun->RobotKills()==0,"factory: manufactured identity count");
        for (unsigned s=0;s<factory_prefix;++s) require(r.gun->RobotVisible(s)==(s==2),"factory: sparse immutable prefix");
    }
};
// Compute each hierarchy start/finish tick from cumulative clock, not
// RobotMorph::Advance; axis-only velocity permits exact position arithmetic.
struct PartOracle {
    unsigned start,finish;
    std::vector<FixedVector> targets,initial;
};
std::array<PartOracle,4> factory_parts(const FactoryBirth& b)
{
    const Fixed x=factory_root(b.type);
    std::array<PartOracle,4> parts{{
        {b.tick+1,0,{{x,0,0},{-x,0,0},{0,0,0}},{{x/2,0,0},{-x/2,0,0},{0,0,0}}},
        {0,0,{{0,one,0},{0,0,0}},{{0,0,0},{0,0,0}}},
        {0,0,{{0,0,-one/2}},{{0,0,0}}},
        {0,0,{{-one/2,0,0}},{{0,0,0}}}}};
    constexpr unsigned parents[]={0,0,0,1};
    for (unsigned i=0;i<parts.size();++i) {
        auto& p=parts[i]; if (i) p.start=parts[parents[i]].finish;
        Fixed longest=0;
        for (unsigned j=0;j<p.targets.size();++j)
            for(unsigned c=0;c<3;++c) longest=std::max(longest,std::abs(p.targets[j][c]-p.initial[j][c])/3);
        p.finish=p.start;
        while (factory_time(p.finish)-factory_time(p.start-1)<static_cast<unsigned>(longest)) ++p.finish;
    }
    return parts;
}
unsigned factory_morph_finish(const FactoryBirth& b) {
    unsigned last=0;
    for(const auto& part:factory_parts(b)) last=std::max(last,part.finish);
    return last;
}
void factory_robot_oracle(const FactoryRun& r,const FactoryBirth& b,unsigned n)
{
    const auto& t=r.gun->RobotTarget(b.slot);
    const auto& state=r.gun->RobotMotion(b.slot);
    require(r.gun->RobotVisible(b.slot) && !r.gun->RobotExploding(b.slot) && t.type_id==b.type &&
        t.segment==factory_rooms[b.station] && t.position==r.world->Center(t.segment) &&
        t.radius==one && r.gun->RobotShields(b.slot)==Fixed((100+b.type)*one) &&
        t.behavior==(b.type==10?RobotBehavior::RunFrom:RobotBehavior::Normal),
        "factory: station, type, placement, hull or slot");
    const auto plans=factory_parts(b);
    const auto finish=factory_morph_finish(b);
    const auto* morph=r.gun->Morph(b.slot);
    require(bool(morph)==(n<finish),"factory: independent hierarchy completion tick");
    if (n==b.tick)
        require(state.position==t.position && state.segment==t.segment && state.orientation==t.orientation &&
            state.velocity==FixedVector{} && state.rotational_velocity==RobotMorph::rotation &&
            r.gun->Awareness(b.slot).pursuit==PursuitMode::Follow &&
            r.gun->Awareness(b.slot).memory==8*one && r.gun->Awareness(b.slot).path.count>=2,
            "factory: newborn already moved or missing initial route");
    if (n==finish) std::cout<<"factory morph complete "<<n<<" slot "<<b.slot<<'\n';
    if (!morph) return;
    require(morph->parts.size()==plans.size(),"factory: hierarchy size");
    constexpr unsigned parents[]={0,0,0,1};
    for (unsigned i=0;i<plans.size();++i) {
        const auto& plan=plans[i]; const auto& part=morph->parts[i];
        const auto phase=n>=plan.finish?RobotMorph::Part::Complete:
            (i && n<plan.start?RobotMorph::Part::Hidden:RobotMorph::Part::Growing);
        require(part.phase==phase && part.parent==parents[i] && part.points.size()==plan.targets.size(),
            "factory: hierarchy phase");
        const auto age=n<plan.start?0u:unsigned(factory_time(n)-factory_time(plan.start-1));
        for(unsigned j=0;j<part.points.size();++j) {
            const auto& p=part.points[j];
            Fixed total=0; FixedVector velocity{},position{};
            for(unsigned k=0;k<3;++k) {
                const Fixed d=plan.targets[j][k]-plan.initial[j][k];
                total=std::max(total,std::abs(d)/3);
                velocity[k]=d>0?3*one:d<0?-3*one:0;
            }
            const auto rem=std::max<std::int64_t>(0,std::int64_t(total)-age);
            for(unsigned k=0;k<3;++k) position[k]=rem?plan.initial[j][k]+(velocity[k]/one)*Fixed(age):plan.targets[j][k];
            require(p.target==plan.targets[j] && p.velocity==velocity && p.remaining==rem && p.position==position,
                "factory: independent raw point at "+std::to_string(n)+" slot "+std::to_string(b.slot));
        }
    }
}
void factory_delta(const descent::physics::FlightCheckpoint& cp,const FactoryOracle& oracle,const FactoryRun& run,unsigned n)
{
    const auto& f=cp.launcher.factories;
    require(f.count==3 && f.duration==factory_duration && f.random==oracle.random &&
        f.robots.size()==oracle.births.size() && cp.launcher.level_slots==factory_prefix &&
        cp.launcher.targets.size()==1 && cp.launcher.targets[0].slot==2,"factory: delta owner, count or RNG");
    unsigned next=0;
    for(unsigned i=0;i<oracle.clocks.size();++i) if(oracle.clocks[i].activation) {
        require(next<f.changed.size() && f.changed[next].station==i &&
            factory_site(f.changed[next].state)==factory_site(run.gun->Matcens()[i]),"factory: changed station identity");
        ++next;
    }
    require(next==f.changed.size(),"factory: redundant station delta");
    for(unsigned i=0;i<f.robots.size();++i) {
        const auto& b=oracle.births[i]; const auto& r=f.robots[i];
        require(r.station==b.station && r.type==b.type && r.initial_orientation==run.gun->RobotTarget(b.slot).orientation,
            "factory: append order in delta");
        const auto* morph=run.gun->Morph(b.slot);
        require(r.parts.size()==(morph?morph->parts.size():0),"factory: omitted completed morph");
        if(morph) for(unsigned j=0;j<r.parts.size();++j) {
            const auto& p=r.parts[j]; const auto& source=morph->parts[j];
            require(p.phase==source.phase && p.points.size()==
                (source.phase==RobotMorph::Part::Growing?source.points.size():0),"factory: minimal point delta");
            for(unsigned k=0;k<p.points.size();++k) require(p.points[k].position==source.points[k].position &&
                p.points[k].remaining==source.points[k].remaining,"factory: growing point record");
        }
    }
    unsigned grid=0;
    for(unsigned i=0;i<oracle.clocks.size();++i) {
        const auto t=oracle.clocks[i].grid;
        if(!t || factory_time(n)-factory_time(t)>=2*one) continue;
        require(grid<cp.launcher.impacts.size(),"factory: missing grid");
        const auto& g=cp.launcher.impacts[grid++];
        require(std::holds_alternative<std::size_t>(g.source) && std::get<std::size_t>(g.source)==i &&
            g.age==Fixed(factory_time(n)-factory_time(t)) && g.slot==i,"factory: grid identity, age or effect order");
    }
    require(grid==cp.launcher.impacts.size(),"factory: unexpected impact in fixture");
}
void factory_live_restore()
{
    auto fresh=[](){return std::make_unique<FactoryRun>();};
    FactoryRun control; auto source=fresh();
    FactoryOracle oracle;
    unsigned boundary=0,comparisons=0,loads=0,rejected=0,old_cues=0,new_cues=0;
    for(unsigned n=1;n<80;++n) {
        const auto old=control.flight.State().segment;
        control.tick(n); source->tick(n);
        oracle.advance(n,old,control);
        require(same(factory_sample(control),factory_sample(*source)) &&
            source->events->log==control.events->log,"factory: independent prefix");
        if(!oracle.log.empty()){boundary=n;break;}
        require(factory_cues(*control.gun).empty() && factory_cues(*source->gun).empty(),"factory: premature cue");
    }
    require(boundary==21 && oracle.log==std::vector<FactoryEvents::Event>{{0,1,-1},{0,0,-1},{1,0,-1},{1,1,-1}},
        "factory: actual first crossing and ordered grids");
    const auto first=source->flight.CaptureCheckpoint();
    factory_delta(first,oracle,*source,boundary);
    // Capture is non-destructive, but restoration intentionally discards
    // old factory presentation cues according to the pinned port policy.
    const auto cues=factory_cues(*source->gun);
    require(cues==factory_cues(*control.gun) && cues.size()==2 && cues[0][0]==0 && cues[1][0]==1 &&
        cues[0][1]>0 && cues[1][1]>0,"factory: initial pending cues");
    old_cues+=unsigned(cues.size());
    std::cout<<"factory initial cues "<<boundary<<" stations "<<cues[0][0]<<","<<cues[1][0]
        <<" stereo "<<cues[0][1]<<","<<cues[0][2]<<"; "<<cues[1][1]<<","<<cues[1][2]<<'\n';
    source.reset();
    auto once=fresh(),repeat=fresh();
    for(auto* r:{once.get(),repeat.get()}) {
        r->flight.RestoreCheckpoint(first); ++loads;
        require(r->no_replay() && factory_cues(*r->gun).empty(),"factory: old cue or event replay");
    }
    auto candidate=fresh(); const auto blank=factory_sample(*candidate);
    auto reject=[&](const descent::physics::FlightCheckpoint& bad,const char* label) {
        reject_checkpoint([&]{candidate->flight.RestoreCheckpoint(bad);},label);
        require(same(blank,factory_sample(*candidate)) && candidate->no_replay() &&
            factory_cues(*candidate->gun).empty(),"factory: failed restore changed candidate");
        ++rejected;
    };
    for(unsigned m=0;m<8;++m) {
        auto bad=first; auto& f=bad.launcher.factories;
        if(m==0) ++f.count;
        if(m==1) ++f.duration;
        if(m==2) f.changed[1].station=0;
        if(m==3) f.changed[0].state.types^=1u;
        if(m==4) f.changed[0].state.capacity=0;
        if(m==5) {bad.launcher.free_slots.push_back(bad.launcher.impacts[0].slot);
                  bad.launcher.impacts.erase(bad.launcher.impacts.begin());}
        if(m==6) ++bad.launcher.impacts[0].age;
        if(m==7) bad.launcher.impacts[0].slot=bad.launcher.impacts[1].slot;
        const auto label="factory: invalid grid "+std::to_string(m); reject(bad,label.c_str());
    }
    candidate->flight.RestoreCheckpoint(first);++loads;
    require(same(factory_sample(*candidate),factory_sample(control)) && candidate->no_replay(),"factory: valid grid retry");
    ++comparisons; candidate=fresh();
    std::vector<FactoryEvents::Event> repeated_events;
    bool alternative=false, moved_forming=false,reused=false, later_cue_control=false;
    for(unsigned n=boundary;n<=195;++n) {
        if(n>boundary) {
            const auto old=control.flight.State().segment;
            control.tick(n);once->tick(n);repeat->tick(n);
            oracle.advance(n,old,control);
        }
        for(const auto& b:oracle.births) {
            factory_robot_oracle(control,b,n);
            if(control.gun->Morph(b.slot) && control.gun->RobotMotion(b.slot).position!=control.gun->RobotTarget(b.slot).position)
                moved_forming=true;
        }
        const auto expected=factory_sample(control);
        require(same(expected,factory_sample(*once)) && same(expected,factory_sample(*repeat)),
            "factory: public divergence at "+std::to_string(n));
        comparisons+=2;
        const auto cp=repeat->flight.CaptureCheckpoint();
        require(same(expected,factory_sample(*repeat)),"factory: capture changed live morph or state");
        factory_delta(cp,oracle,*repeat,n);
        if(n==52) {
            require(oracle.births.size()==2 && cp.launcher.factories.robots[0].parts.size()==4,
                "factory: two actual simultaneous births");
            for(unsigned m=0;m<9;++m) {
                auto bad=cp; auto& robots=bad.launcher.factories.robots; auto& r=robots[0];
                if(m==0) r.station=2;
                if(m==1) r.type=31;
                if(m==2) r.type=10;
                if(m==3) r.parts.pop_back();
                if(m==4) r.parts[1].phase=RobotMorph::Part::Complete;
                if(m==5) r.parts[0].points.pop_back();
                if(m==6) ++r.parts[0].points[0].remaining;
                if(m==7) r.parts[0].points[0].remaining=-1;
                if(m==8) bad.launcher.rendered.Record(5);
                const auto label="factory: invalid generated robot "+std::to_string(m);reject(bad,label.c_str());
            }
            candidate->flight.RestoreCheckpoint(cp); ++loads;
            require(same(expected,factory_sample(*candidate)) && candidate->no_replay(),"factory: valid birth retry");
            ++comparisons; candidate=fresh();
            // The append order supplies slot identity. Reversing otherwise
            // admissible records is not a checksum-authenticated history.
            auto swapped=cp; std::swap(swapped.launcher.factories.robots[0],swapped.launcher.factories.robots[1]);
            auto other=fresh(); other->flight.RestoreCheckpoint(swapped); ++loads;
            require(other->gun->RobotTarget(6).type_id==control.gun->RobotTarget(7).type_id &&
                other->gun->RobotTarget(7).type_id==control.gun->RobotTarget(6).type_id &&
                !same(expected,factory_sample(*other)) && other->no_replay(),"factory: append order alternative");
            ++comparisons; alternative=true;
        }
        const auto sound=factory_cues(*control.gun);
        require(sound==factory_cues(*once->gun) && sound==factory_cues(*repeat->gun),"factory: new grid cue differs");
        if(!sound.empty()) {
            require(sound.size()==1 && sound[0][0]==2 && sound[0][1]>0,"factory: unexpected later cue");
            new_cues+=unsigned(sound.size());
            // cp was captured before consuming this newly pending cue.
            auto late=fresh();late->flight.RestoreCheckpoint(cp);++loads;
            require(same(expected,factory_sample(*late)) && late->no_replay() &&
                factory_cues(*late->gun).empty(),"factory: later old cue policy");
            ++comparisons; later_cue_control=true;
            std::cout<<"factory new cue "<<n<<" station "<<sound[0][0]<<" stereo "<<sound[0][1]<<","<<sound[0][2]<<'\n';
        }
        const auto audio=take_reactor_audio(control);
        require(audio==take_reactor_audio(*once) && audio==take_reactor_audio(*repeat),"factory: combat cue difference");
        if(n==143) {
            require(control.gun->Bolts().size()==2 && control.gun->Impacts().size()==1 &&
                 control.gun->Impacts()[0].slot==2,"factory: first grids not retired before bolt birth");
            const auto x=control.gun->Bolts()[0].slot,y=control.gun->Bolts()[1].slot;
            require(x==1 && y==0,"factory: retired grid slots not reused in order");
            std::cout<<"factory shared pool "<<n<<" bolt slots "<<x<<","<<y<<" grid slot 2\n";reused=true;
        }
        repeated_events.insert(repeated_events.end(),repeat->events->log.begin(),repeat->events->log.end());
        const auto after=repeat->flight.CaptureCheckpoint();
        const auto after_sound=factory_sample(*repeat);
        // Model pointers belong to the baseline of the fresh run, not the
        // departing factory robot. A weak pointer must expire on destruction.
        std::weak_ptr<const RobotMorph> old_model;
        if(repeat->gun->ChildrenCreated()) old_model=repeat->gun->RobotTarget(factory_prefix).factory_model;
        repeat.reset();
        require(old_model.expired(),"factory: discarded baseline retained its model");
        repeat=fresh();repeat->flight.RestoreCheckpoint(after);++loads;
        require(same(after_sound,factory_sample(*repeat)) && repeat->no_replay() &&
            factory_cues(*repeat->gun).empty() && take_reactor_audio(*repeat).empty(),"factory: fresh restore or replay");
        ++comparisons;
    }
    require(oracle.births.size()==3 && oracle.route==std::vector<std::pair<int,int>>{{0,1},{1,2},{2,1}} &&
        oracle.births[0].tick==52 && oracle.births[1].tick==52 && oracle.births[2].tick==135 &&
        control.gun->RobotSlots()==9 && !control.gun->Morph(6) && !control.gun->Morph(7) && !control.gun->Morph(8) &&
        alternative && moved_forming && reused && later_cue_control && old_cues==2 && new_cues==1,
        "factory: incomplete identity, motion or morph itinerary");
    const auto future=std::vector<FactoryEvents::Event>(oracle.log.begin()+4,oracle.log.end());
    require(once->events->log==future && repeated_events==future,"factory: restored observer event sequence");
    repeat->flight.Reset();auto reset=fresh();
    require(same(factory_sample(*repeat),factory_sample(*reset)) && repeat->no_replay(),"factory: reset retained append state");
    std::cout<<"factory continuation totals: "<<comparisons<<" comparisons, "<<loads<<" loads, "<<rejected
        <<" rejected, "<<old_cues<<" old grid cues deliberately discarded, "<<new_cues
        <<" new grid cue and one alternate append order\n";
}

// Separate allocation domains: generated slots, five morph contexts and
// the shared logical object budget (including the independently aged grid).
struct FactoryLimitRun {
    unsigned prefix,stations;
    std::shared_ptr<D1Collision> world;
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<FactoryEvents> events=std::make_shared<FactoryEvents>();
    static auto launcher(const std::shared_ptr<D1Collision>& world,const std::shared_ptr<D1Pickups>& items,
                         unsigned prefix,unsigned stations) {
        LaserDefinition d; d.wait=one/4; d.energy=2*one; d.radius=one/4; d.length=one;
        d.lifetime=one/4; d.speed.fill(2*one); d.strength.fill(one);
        std::array<LaserDefinition,4> levels; levels.fill(d);
        auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},world,items,nullptr,factory_skill);
        HomingRobot type;
        type.type_id=2; type.segment=0; type.position=world->Center(0); type.radius=one;
        type.strength=102*one; type.death_time=one/2; type.death_clip=0; type.movable=false;
        type.mass=3*one; type.drag=one/16;
        type.factory_model=std::make_shared<RobotMorph>(factory_model(2));
        HomingTargets children(3); children[2]=type;
        gun->BindRobots(HomingTargets(prefix),{},std::move(children));
        std::vector<Matcen> sites;
        for(unsigned i=0;i<stations;++i) sites.push_back({int(i+1),1u<<2});
        gun->BindMatcens(std::move(sites),factory_duration);
        gun->SetRobotControls({true,false,nullptr});
        return gun;
    }
    FactoryLimitRun(unsigned p,unsigned s):prefix(p),stations(s),
        world(collision_fixture::Corridor(std::max(7u,s+2)).Build()),
        items(std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},PlayerResources{},factory_skill)),
        triggers(FactoryRun::switchboard(*world)),gun(launcher(world,items,p,s)),
        flight(FactoryRun::start(),{3*one,one/16,6*one,one/4,0},world,one,false,nullptr,nullptr,triggers,nullptr,items,gun) {
        gun->SetMatcenObserver(events);
    }
    void tick(unsigned n) {
        // Explicit public activation input. Actual crossing was qualified in
        // factory_live_restore; these synthetic rooms isolate allocation.
        if(n==1) for(unsigned i=std::min(stations,6u);i>0;--i) gun->TriggerMatcen(int(i));
        if(n==49 && stations>6) for(unsigned i=stations;i>6;--i) gun->TriggerMatcen(int(i));
        flight.Advance({},elapsed_at(n)-elapsed_at(n-1));
        require(flight.Ticks()==n && flight.State().segment==0,"factory limits: fixed flight");
    }
};
struct FactoryLimitOracle {
    struct Clock { unsigned activation=0,grid=0,birth=0,attempt=0,capacity=0; Fixed timer=-1; };
    std::vector<Clock> sites;
    std::vector<FactoryBirth> births;
    std::vector<FactoryEvents::Event> log;
    std::vector<unsigned> morphing;
    std::uint32_t random=1;
    unsigned prefix;
    explicit FactoryLimitOracle(unsigned p,unsigned n):sites(n),prefix(p) {}
    Fixed draw() {
        random=std::uint32_t((std::uint64_t(random)*1103515245+12345)%4294967296ULL);
        return Fixed((random/65536)%32768);
    }
    void activate(unsigned n,unsigned first,unsigned end) {
        for(unsigned i=end;i>first;--i) {
            sites[i-1].activation=n; sites[i-1].capacity=5; log.push_back({0,int(i-1),-1});
        }
    }
    void advance(unsigned n,const FactoryLimitRun& run) {
        if(n==1) activate(n,0,std::min(6u,unsigned(sites.size())));
        if(n==49 && sites.size()>6) activate(n,6,unsigned(sites.size()));
        morphing.erase(std::remove_if(morphing.begin(),morphing.end(),[&](unsigned i){
            return factory_morph_finish(births[i])==n;
        }),morphing.end());
        unsigned live_grids=0;
        for(const auto& site:sites) if(site.grid && factory_time(n)-factory_time(site.grid)<2*one) ++live_grids;
        for(unsigned i=0;i<sites.size();++i) {
            auto& s=sites[i]; if(!s.activation) continue;
            const auto time=factory_time(n)-factory_time(s.activation-1);
            // The crossing deadline tick still executes, but quota freezes
            // both the waiting and formation clocks before any random draw.
            if(factory_time(n-1)-factory_time(s.activation-1)>=26*one || births.size()==15) continue;
            if(s.grid && s.grid>s.attempt) {
                s.timer=Fixed(factory_time(n)-factory_time(s.grid));
                if(s.timer<=one/2) continue;
                s.attempt=n; --s.capacity; s.timer=0;
                if(prefix+1+births.size()+live_grids>=350) continue;
                s.birth=n;
                births.push_back({i,2,n,prefix+unsigned(births.size())});
                log.push_back({3,int(i),int(births.back().slot)});
                if(morphing.size()<5) morphing.push_back(unsigned(births.size()-1));
            } else {
                const Fixed distance=(40*Fixed(i+1)-15)*one;
                Fixed delay=distance/64+2*one+2*draw();
                if(delay>5*one) delay=5*one+draw();
                if(delay<2*one) delay=3*one/2+2*draw();
                s.timer=s.attempt?Fixed(factory_time(n)-factory_time(s.attempt)):Fixed(1000*one+time);
                if(s.timer>delay) {
                    require(!s.grid,"factory limits: unexpected second grid in bounded experiment");
                    s.grid=n; s.timer=0; ++live_grids; log.push_back({1,int(i),-1});
                }
            }
        }
        require(run.events->log==log,"factory limits: independent event order at "+std::to_string(n));
        require(run.gun->ChildrenCreated()==births.size() && run.gun->RobotSlots()==prefix+births.size() &&
            !run.gun->RobotKills(),"factory limits: manufactured count");
        for(unsigned i=0;i<sites.size();++i) {
            const auto& s=sites[i]; const auto time=s.activation?factory_time(n)-factory_time(s.activation-1):0;
            const Fixed remaining=s.activation?Fixed(26*one-std::min(time,std::uint64_t(26*one))):0;
            const bool enabled=s.activation && time<26*one;
            require(factory_site(run.gun->Matcens()[i])==std::make_tuple(int(i+1),1u<<2,enabled,
                bool(s.grid && s.grid>s.attempt),s.activation?2u:3u,s.capacity,remaining,s.timer),
                "factory limits: station clock "+std::to_string(i)+" tick "+std::to_string(n));
        }
        for(unsigned j=0;j<births.size();++j) {
            const auto& b=births[j]; const auto* m=run.gun->Morph(b.slot);
            const bool active=std::find(morphing.begin(),morphing.end(),j)!=morphing.end();
            require(run.gun->RobotVisible(b.slot) && !run.gun->RobotExploding(b.slot) &&
                run.gun->RobotTarget(b.slot).type_id==2 && run.gun->RobotTarget(b.slot).segment==int(b.station+1) &&
                run.gun->RobotShields(b.slot)==102*one && bool(m)==active,"factory limits: intact slot or context");
        }
        unsigned j=0;
        for(unsigned i=0;i<sites.size();++i) {
            const auto g=sites[i].grid;
            if(!g || factory_time(n)-factory_time(g)>=2*one) continue;
            require(j<run.gun->Impacts().size(),"factory limits: missing grid");
            const auto& e=run.gun->Impacts()[j++];
            require(e.segment==int(i+1) && e.clip==Matcen::clip && e.slot==i &&
                e.age==Fixed(factory_time(n)-factory_time(g)),"factory limits: independent grid age or slot");
        }
        require(j==run.gun->Impacts().size(),"factory limits: extra grid");
    }
    void checkpoint(const descent::physics::FlightCheckpoint& cp) const {
        const auto& f=cp.launcher.factories;
        require(f.count==sites.size() && f.random==random && f.robots.size()==births.size() &&
                cp.launcher.level_slots==prefix,"factory limits: saved identity or RNG");
        for(unsigned j=0;j<births.size();++j)
            require(f.robots[j].station==births[j].station && f.robots[j].type==2 &&
                (!f.robots[j].parts.empty())==(std::find(morphing.begin(),morphing.end(),j)!=morphing.end()),
                "factory limits: saved context membership");
    }
};
void factory_limit_case(unsigned prefix,unsigned stations,unsigned end)
{
    auto fresh=[&](){return std::make_unique<FactoryLimitRun>(prefix,stations);};
    auto control=fresh(),once=fresh(),repeat=fresh();
    FactoryLimitOracle oracle(prefix,stations);
    unsigned comparisons=0,loads=0,rejected=0;
    std::vector<FactoryEvents::Event> repeated;
    for(unsigned n=1;n<=end;++n) {
        control->tick(n); once->tick(n); repeat->tick(n); oracle.advance(n,*control);
        const auto expected=factory_sample(*control);
        require(same(expected,factory_sample(*once)) && same(expected,factory_sample(*repeat)),
            "factory limits: trajectory "+std::to_string(n));
        comparisons+=2;
        const auto sound=factory_cues(*control->gun);
        require(sound==factory_cues(*once->gun) && sound==factory_cues(*repeat->gun),"factory limits: fresh cue");
        const auto& e=repeat->events->log;
        // Drain the diagnostic observer even between sparse late loads.
        repeated.insert(repeated.end(),e.begin(),e.end());
        repeat->events->log.clear();
        const bool boundary=n<=170 || n==1559 || n==1560 || n==1607 || n==1608 || n==end;
        if(!boundary) continue;
        const auto cp=repeat->flight.CaptureCheckpoint();
        oracle.checkpoint(cp);
        if(n==1) {
            once=fresh(); once->flight.RestoreCheckpoint(cp); ++loads; ++comparisons;
            require(same(expected,factory_sample(*once)) && once->events->log.empty() &&
                factory_cues(*once->gun).empty(),"factory limits: one fresh load");
        }
        auto reject=[&](auto bad,const std::string& reason) {
            auto candidate=fresh(); const auto before=factory_sample(*candidate);
            bool failed=false;
            try {candidate->flight.RestoreCheckpoint(bad);}
            catch(const std::invalid_argument& ex) {failed=std::string(ex.what()).find(reason)!=std::string::npos;}
            require(failed && same(before,factory_sample(*candidate)) && candidate->events->log.empty(),
                "factory limits: rejected "+reason);
            ++rejected;
            candidate->flight.RestoreCheckpoint(cp); ++loads; ++comparisons;
            require(same(expected,factory_sample(*candidate)) && candidate->events->log.empty(),"factory limits: retry");
        };
        if(stations==16 && n==32) {
            auto bad=cp;
            bad.launcher.factories.robots[5].parts=bad.launcher.factories.robots[0].parts;
            reject(bad,"Too many active formations");
        }
        if(stations==16 && n==80) {
            auto bad=cp;
            bad.launcher.factories.robots.push_back(bad.launcher.factories.robots.back());
            reject(bad,"production count");
        }
        if(n==1 || n==31 || n==32 || n==49 || n==79 || n==80 || n==121 || n==128 || n==169 ||
           n==1559 || n==1560 || n==1607 || n==1608 || n==end) {
            const auto& last=control->gun->Matcens().back();
            std::cout<<"factory limit "<<stations<<" prefix "<<prefix<<" tick "<<n<<" births "<<oracle.births.size()<<" morphs "<<oracle.morphing.size()
                <<" grids "<<control->gun->Impacts().size()<<" last "<<last.enabled<<","<<last.forming<<","<<last.capacity<<","
                <<last.timer<<","<<last.remaining<<" rng "<<oracle.random<<'\n';
        }
        repeat=fresh(); repeat->flight.RestoreCheckpoint(cp); ++loads; ++comparisons;
        require(same(expected,factory_sample(*repeat)) && repeat->events->log.empty() &&
            factory_cues(*repeat->gun).empty(),"factory limits: repeated fresh load");
        if(stations==16 && (n==32 || n==80)) {
            const unsigned start=n==32?0:6;
            for(unsigned i=start;i<start+5;++i) require(control->gun->Morph(prefix+i),"factory limits: first five contexts");
            require(!control->gun->Morph(prefix+start+5),"factory limits: sixth birth without context");
        }
    }
    if(stations==16) {
        require(oracle.births.size()==15 && oracle.births[0].tick==32 && oracle.births[5].tick==32 &&
            oracle.births[6].tick==80 && oracle.births[14].tick==80 &&
            factory_morph_finish(oracle.births[0])==80 && control->gun->Impacts().empty() &&
            !control->gun->Matcens().back().enabled && control->gun->Matcens().back().forming &&
            control->gun->Matcens().back().timer==one/2 && control->gun->Matcens().back().capacity==5,
            "factory limits: saturated itinerary");
    } else if(prefix==348) {
        require(oracle.births.empty() && oracle.sites[0].attempt==32 && control->gun->Impacts().empty() &&
            control->gun->Matcens()[0].capacity==4,"factory limits: failed allocation debits capacity");
    } else {
        require(oracle.births.size()==1 && oracle.births[0].tick==32 && !control->gun->Morph(prefix) &&
            control->gun->RobotVisible(prefix) && control->gun->Matcens()[0].capacity==4 &&
            control->gun->Impacts().empty(),"factory limits: adjacent available allocation");
    }
    require(repeated==oracle.log,"factory limits: repeated observer event sequence");
    require(once->events->log==std::vector<FactoryEvents::Event>(oracle.log.begin()+2*std::min(stations,6u),oracle.log.end()),
        "factory limits: one-load event sequence");
    std::cout<<"factory limits totals "<<stations<<" prefix "<<prefix<<": "<<comparisons<<" comparisons, "<<loads<<" loads, "
        <<rejected<<" rejected\n";
}
void factory_limit_restore()
{
    factory_limit_case(6,16,1608);
    factory_limit_case(348,1,121);
    factory_limit_case(347,1,121);
}

// Occupancy, reactivation and quota release are distinct from the intact
// factory-owner checkpoint domain. Only public activation and flight inputs
// are used, including the actual primary projectile on the quota traces.
enum class FactoryLifeMode { Quota, Robot, Pilot, SealedRobot, SealedPilot, PilotEmpty };
struct FactoryLifeRun {
    FactoryLifeMode mode;
    std::shared_ptr<D1Collision> world;
    std::shared_ptr<D1Pickups> items=std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},PlayerResources{},factory_skill);
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<FactoryEvents> events=std::make_shared<FactoryEvents>();
    static bool sealed(FactoryLifeMode m) { return m==FactoryLifeMode::SealedRobot || m==FactoryLifeMode::SealedPilot; }
    static bool robot(FactoryLifeMode m) { return m==FactoryLifeMode::Robot || m==FactoryLifeMode::SealedRobot; }
    static int room(FactoryLifeMode m) { return m==FactoryLifeMode::Robot?1:0; }
    static auto mine(FactoryLifeMode m) {
        collision_fixture::Corridor c(m==FactoryLifeMode::Quota?18:7);
        if(sealed(m)) { c.segments[0].children[4]=-1; c.segments[1].children[5]=-1; }
        return c.Build();
    }
    static FlightState start(FactoryLifeMode m) {
        auto s=FactoryRun::start();
        if(m==FactoryLifeMode::SealedRobot) { s.segment=1; s.position={0,0,40*one}; }
        if(!robot(m) && m!=FactoryLifeMode::Quota) s.position={};
        return s;
    }
    static auto launcher(FactoryLifeMode m,const std::shared_ptr<D1Collision>& world,const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition d; d.wait=one/4; d.energy=2*one; d.radius=one/4; d.length=one;
        d.lifetime=one/6; d.speed.fill(240*one); d.strength.fill(4*one); d.flash_sound=83;
        std::array<LaserDefinition,4> levels; levels.fill(d);
        auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},world,items,nullptr,factory_skill);
        HomingRobot type;
        type.type_id=2; type.segment=0; type.position=world->Center(0); type.radius=one;
        type.strength=2*one; type.death_time=one/2; type.death_clip=0; type.hit_clip=1;
        type.movable=false; type.mass=4096*one; type.drag=0; type.score_value=123;
        type.factory_model=std::make_shared<RobotMorph>(factory_model(2));
        HomingTargets children(3); children[2]=type;
        HomingTargets level(6);
        if(robot(m)) {
            type.segment=room(m); type.position=world->Center(type.segment);
            type.position[0]=-6*one; type.strength=10*one; level[1]=type;
            type.position[0]=6*one; type.strength=2*one; level[4]=type;
        } else if(m!=FactoryLifeMode::Quota && m!=FactoryLifeMode::PilotEmpty) {
            type.segment=6; type.position=world->Center(6); level[1]=type; // unrelated intact level owner
        }
        gun->BindRobots(std::move(level),{},std::move(children));
        std::vector<Matcen> sites;
        if(m==FactoryLifeMode::Quota) for(unsigned i=0;i<16;++i) sites.push_back({int(i+1),1u<<2});
        else sites.push_back({room(m),1u<<2});
        gun->BindMatcens(std::move(sites),factory_duration);
        gun->SetRobotControls({true,false,nullptr});
        return gun;
    }
    explicit FactoryLifeRun(FactoryLifeMode m):mode(m),world(mine(m)),triggers(FactoryRun::switchboard(*world)),
        gun(launcher(m,world,items)),flight(start(m),{3*one,one/16,6*one,one/4,0},world,one,false,
                                          nullptr,nullptr,triggers,nullptr,items,gun) {
        gun->SetMatcenObserver(events);
    }
    void tick(unsigned n,unsigned fire=0,bool late=false) {
        if(n==1) {
            if(mode==FactoryLifeMode::Quota) for(int i=16;i>=1;--i) gun->TriggerMatcen(i);
            else gun->TriggerMatcen(room(mode));
        }
        if(mode==FactoryLifeMode::Quota) {
            if(n==2 || (late && (n==1561 || n==1562 || n==3121 || n==4681))) gun->TriggerMatcen(16);
        } else if(n==2) gun->TriggerMatcen(room(mode)); // already enabled: no second life or reset
        FlightAxes axes{}; axes.fire=n==fire;
        flight.Advance(axes,elapsed_at(n)-elapsed_at(n-1));
        require(flight.Ticks()==n,"factory life: completed tick");
    }
};
auto factory_kills(D1Laser& gun)
{
    std::vector<std::tuple<int,RobotKillCause,int,bool,std::int32_t,std::int32_t,int>> result;
    for(const auto& k:gun.TakeRobotKills()) result.emplace_back(k.slot,k.cause,k.source_robot,k.credited,k.points,k.score,k.extra_lives);
    return result;
}
void factory_life_compare(FactoryLifeRun& a,FactoryLifeRun& b,unsigned& comparisons)
{
    require(same(factory_sample(a),factory_sample(b)) && a.gun->RobotKills()==b.gun->RobotKills(),
            "factory life: native trajectory differs");
    require(a.events->log==b.events->log,"factory life: event order differs");
    ++comparisons;
}
void factory_capture_excluded(FactoryLifeRun& r,const char* expected)
{
    const auto before=factory_sample(r); const auto count=r.gun->RobotKills(); const auto log=r.events->log;
    bool rejected=false;
    try { (void)r.flight.CaptureCheckpoint(); }
    catch(const std::invalid_argument& ex) { rejected=std::string(ex.what())==expected; }
    require(rejected && same(before,factory_sample(r)) && count==r.gun->RobotKills() && log==r.events->log,
            "factory life: expected non-mutating capture rejection");
}
void factory_occupancy(FactoryLifeMode mode,unsigned end)
{
    auto fresh=[&](){return std::make_unique<FactoryLifeRun>(mode);};
    auto control=fresh(),repeat=fresh();
    const bool robot=FactoryLifeRun::robot(mode), sealed=FactoryLifeRun::sealed(mode);
    const auto name=robot?(sealed?"sealed robot":"robot"):(sealed?"sealed pilot":"pilot");
    FactoryLimitOracle rng(6,1);
    unsigned comparisons=0,loads=0,excluded=0,blocks=0,death_tick=0;
    Fixed timer=1000*one;
    for(unsigned n=1;n<=end;++n) {
        control->tick(n); repeat->tick(n);
        factory_life_compare(*control,*repeat,comparisons);
        const auto kills=factory_kills(*control->gun);
        require(kills==factory_kills(*repeat->gun),"factory occupancy: kill event");
        const auto cues=take_reactor_audio(*control);
        require(cues==take_reactor_audio(*repeat) && factory_cues(*control->gun).empty() && factory_cues(*repeat->gun).empty(),
                "factory occupancy: cue or unexpected grid");
        const auto& site=control->gun->Matcens()[0];
        auto events=control->events->log;
        if(n==1 || (robot && !death_tick)) {
            // Fixed axial pilot-to-center distance, one threshold draw per
            // waiting tick; the initial pilot block has one exit or none.
            const auto distance=robot?(sealed?40:25)*one:0;
            timer+=Fixed(factory_time(n)-factory_time(n-1));
            const Fixed delay=distance/64+2*one+2*rng.draw();
            const bool block=timer>delay;
            if(block) {timer=delay/2; if(!robot && !sealed) for(int j=0;j<3;++j) (void)rng.draw();}
            std::vector<FactoryEvents::Event> expected;
            if(n==1) expected.push_back({0,0,-1});
            if(block) expected.push_back({2,0,-1});
            require(events==expected && site.timer==timer && !site.forming && site.capacity==5 && site.lives==2 &&
                site.remaining==26*one-Fixed(factory_time(n)),"factory occupancy: independent waiting transition");
        }
        for(const auto& event:events) if(event[0]==2) {
            ++blocks;
            if(robot && !death_tick) {
                require(control->gun->RobotShields(1)==10*one && control->gun->RobotShields(4)==(2-int(blocks))*one,
                        "factory occupancy: selected last active robot and exact damage");
                if(blocks==3) {
                    require(kills.size()==1 && kills[0]==std::make_tuple(4,RobotKillCause::Matcen,-1,false,0,0,0) &&
                        control->gun->RobotKills()==1 && control->items->Player().total_kills==1 && control->items->Player().score==0,
                        "factory occupancy: matcen kill and no score");
                    death_tick=n;
                }
            }
            if(n==1) {
                const auto velocity=robot?control->gun->RobotMotion(4).velocity:control->flight.State().velocity;
                require((velocity==FixedVector{})==sealed,"factory occupancy: zero vs nonzero impulse");
                require(control->items->Player().shields==(robot?100:96)*one,"factory occupancy: pilot damage");
                require(control->gun->Impacts().size()==1 && cues.size()==1,"factory occupancy: hit effect and cue");
            }
            std::cout<<"factory occupied "<<name<<" tick "<<n<<" block "<<blocks<<" timer "<<site.timer<<" shields "
                <<(robot?control->gun->RobotShields(4):control->items->Player().shields)<<" kills "<<control->gun->RobotKills()<<'\n';
        }
        if(!death_tick) {
            const auto cp=repeat->flight.CaptureCheckpoint();
            if(robot || n==1) require(cp.launcher.factories.random==rng.random,"factory occupancy: saved RNG");
            const auto expected=factory_sample(*repeat);
            repeat=fresh(); repeat->flight.RestoreCheckpoint(cp); ++loads; ++comparisons;
            require(same(expected,factory_sample(*repeat)) && repeat->events->log.empty() &&
                factory_cues(*repeat->gun).empty() && take_reactor_audio(*repeat).empty(),"factory occupancy: fresh restore");
        } else if(n==death_tick || n==end) {
            factory_capture_excluded(*repeat,"Unsupported launcher state for flight checkpoint."); ++excluded;
        }
        control->events->log.clear(); repeat->events->log.clear();
    }
    require(robot?(blocks>=3 && death_tick && excluded==2):(blocks==1 && !death_tick),"factory occupancy: incomplete itinerary");
    std::cout<<"factory occupied totals "<<name<<": "<<comparisons<<" comparisons, "<<loads<<" loads, "
        <<excluded<<" excluded captures\n";
}
void factory_pilot_only_capture()
{
    FactoryLifeRun live(FactoryLifeMode::PilotEmpty);
    live.tick(1);
    require(live.events->log==std::vector<FactoryEvents::Event>{{0,0,-1},{2,0,-1}} &&
        live.items->Player().shields==96*one && live.gun->Impacts().size()==1,"factory pilot-only: actual hit");
    factory_capture_excluded(live,"Invalid wall effect.");
    std::cout<<"factory pilot-only occupied: one reachable capture rejection (Invalid wall effect.)\n";
}
void factory_quota_release(bool late)
{
    auto fresh=[](){return std::make_unique<FactoryLifeRun>(FactoryLifeMode::Quota);};
    auto control=fresh(),repeat=fresh();
    const unsigned fire=late?1563:130, end=late?4681:220;
    unsigned comparisons=0,loads=0,excluded=0,invalid=0,kill_tick=0;
    std::optional<descent::physics::FlightCheckpoint> good;
    for(unsigned n=1;n<=end;++n) {
        control->tick(n,fire,late); repeat->tick(n,fire,late);
        factory_life_compare(*control,*repeat,comparisons);
        const auto kills=factory_kills(*control->gun);
        require(kills==factory_kills(*repeat->gun) && take_reactor_audio(*control)==take_reactor_audio(*repeat) &&
            factory_cues(*control->gun)==factory_cues(*repeat->gun),"factory quota release: output sequence");
        const auto& last=control->gun->Matcens().back();
        unsigned expected_lives=late && n>=3121?0:late && n>=1561?1:2;
        require(last.lives==expected_lives,"factory quota release: life counter");
        std::vector<FactoryEvents::Event> expected;
        if(n==1) {
            for(int i=15;i>=0;--i) expected.push_back({0,i,-1});
            for(int i=0;i<16;++i) expected.push_back({1,i,-1});
        }
        if(n==32) for(int i=0;i<15;++i) expected.push_back({3,i,6+i});
        if(late && (n==1561 || n==3121)) expected.push_back({0,15,-1});
        if(!kills.empty()) {
            require(!kill_tick && n>fire && kills.size()==1 && kills[0]==std::make_tuple(6,RobotKillCause::Direct,-1,true,123,123,0),
                "factory quota release: actual projectile kill");
            kill_tick=n; expected.push_back({3,15,21});
            require(control->gun->ChildrenCreated()==16 && control->gun->RobotKills()==1 &&
                control->gun->RobotShields(6)<0 && control->gun->RobotVisible(6) &&
                control->gun->RobotVisible(21) && control->gun->RobotTarget(21).segment==16 &&
                control->gun->Morph(21) && last.capacity==4 && !last.forming && !last.timer,
                "factory quota release: birth in same killing tick, old dying owner still present");
            for(const auto& impact:control->gun->Impacts()) require(impact.clip!=Matcen::clip,"factory quota release: grid replay");
            std::cout<<"factory quota release "<<(late?"reactivated":"enabled")<<" shot "<<fire<<" kill/birth "<<n
                <<" slot 6 -> appended 21, children 16 kills 1 capacity 4\n";
        }
        require(control->events->log==expected,"factory quota release: independent event order");
        require(control->gun->ChildrenCreated()==(n<32?0:kill_tick?16:15),"factory quota release: manufactured count");
        if(n>=32 && !kill_tick) {
            const auto activation=late && n>=1561?1561u:1u;
            const auto remaining=std::max<std::int64_t>(0,26*one-std::int64_t(factory_time(n)-factory_time(activation-1)));
            require(last.forming && last.capacity==5 && last.timer==(activation==1?one/2:1000*one) &&
                last.remaining==remaining && last.enabled==(remaining>0),"factory quota release: frozen timer and deadline");
        }
        if(kill_tick) {
            const auto activation=late && n>=3121?3121u:late?1561u:1u;
            const auto remaining=std::max<std::int64_t>(0,26*one-std::int64_t(factory_time(n)-factory_time(activation-1)));
            require(!last.forming && last.capacity==(activation==3121?5u:4u) && last.timer==(activation==3121?1000*one:0) &&
                last.remaining==remaining && last.enabled==(remaining>0),"factory quota release: renewed frozen deadline");
        }
        const bool boundary=n<=34 || n==121 || n==fire || n==1559 || n==1560;
        if(boundary && !kill_tick && (!late || n<=1560)) {
            auto cp=repeat->flight.CaptureCheckpoint();
            const auto sample=factory_sample(*repeat);
            repeat=fresh(); repeat->flight.RestoreCheckpoint(cp); ++loads; ++comparisons;
            require(same(sample,factory_sample(*repeat)) && repeat->events->log.empty() &&
                factory_cues(*repeat->gun).empty() && take_reactor_audio(*repeat).empty(),"factory quota release: fresh resume");
            good=std::move(cp);
        }
        if(late && (n==1561 || n==1562)) {
            // This is a genuine captured runtime state, not a damaged input.
            const auto cp=repeat->flight.CaptureCheckpoint();
            const auto& saved=cp.launcher.factories.changed.back().state;
            require(factory_site(saved)==factory_site(last) && saved.forming && saved.timer==1000*one &&
                cp.launcher.factories.robots.size()==15 && cp.launcher.impacts.empty(),"factory quota release: captured sentinel");
            auto candidate=fresh(); const auto before=factory_sample(*candidate);
            bool rejected=false;
            try {candidate->flight.RestoreCheckpoint(cp);}
            catch(const std::invalid_argument& ex) {rejected=std::string(ex.what())=="Invalid factory state.";}
            require(rejected && same(before,factory_sample(*candidate)) && candidate->events->log.empty(),
                "factory quota release: reachable state rejected without publishing");
            ++invalid;
            candidate->flight.RestoreCheckpoint(*good); ++loads; ++comparisons;
            require(candidate->flight.Ticks()==1560 && candidate->gun->Matcens().back().timer==one/2,
                "factory quota release: last valid boundary retry");
            std::cout<<"factory quota reactivation tick "<<n<<" captured forming timer "<<saved.timer
                <<" remaining "<<saved.remaining<<"; restore rejects Invalid factory state.\n";
        }
        if(kill_tick && (n==kill_tick || n==end)) {
            factory_capture_excluded(*repeat,"Unsupported launcher state for flight checkpoint."); ++excluded;
        }
        control->events->log.clear();repeat->events->log.clear();
    }
    require(kill_tick && excluded==2 && invalid==(late?2u:0u) && !control->gun->RobotVisible(6) &&
        control->gun->RobotVisible(21) && control->gun->RobotSlots()==22,"factory quota release: completed itinerary");
    if(late) require(!control->gun->Matcens().back().lives && !control->gun->Matcens().back().enabled &&
        control->gun->Matcens().back().remaining==0,"factory quota release: exhausted fourth activation");
    std::cout<<"factory quota release totals "<<(late?"reactivated":"enabled")<<": "<<comparisons<<" comparisons, "
        <<loads<<" loads, "<<excluded<<" excluded captures, "<<invalid<<" rejected reachable restores\n";
}
void factory_lifecycle_restore()
{
    factory_occupancy(FactoryLifeMode::Pilot,31);
    factory_occupancy(FactoryLifeMode::SealedPilot,31);
    factory_occupancy(FactoryLifeMode::Robot,200);
    factory_occupancy(FactoryLifeMode::SealedRobot,200);
    factory_pilot_only_capture();
    factory_quota_release(false);
    factory_quota_release(true);
}

} // namespace

int main()
{
    try {
        scheduler_controls();
        noninterference();
        corridor_noninterference();
        door_noninterference();
        closing_noninterference();
        multi_noninterference();
        moving_portal_consumers();
        scheduled_guard_consumers();
        alert_and_slot_consumers();
        path_consumers();
        fire_consumers();
        contact_consumers();
        radial_consumers();
        pilot_radial_consumers();
        pilot_death_consumers();
        death_capacity_controls();
        visual_capacity_controls();
        ordered_door_restore();
        buffered_restore();
        capture_exclusion_controls();
        wall_picture_history_restore();
        wall_explosion_order_restore();
        flare_two_live_restore();
        flare_expiry_slot_restore();
        monitor_live_restore();
        monitor_idle_restore();
        reactor_live_restore();
        switch_live_restore();
        switch_unpaired_restore();
        factory_live_restore();
        factory_limit_restore();
        factory_lifecycle_restore();
        std::cout << "NATIVE TICK OBSERVER PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "NATIVE TICK OBSERVER FAIL: " << e.what() << '\n';
        return 1;
    }
}
