// Independent synthetic test fixture. No original level or savegame data.
#include "d1_inner_fvi_probe.h"
#include "collision_fixtures.h"
#include <cstdlib>
#include <vector>

using namespace descent::math;
using namespace descent::physics;
using collision_fixture::Corridor;
using dmr_fvi::I;
namespace {
struct Walls final : ProjectileWallTest {
    bool transparent = false, texel = false;
    mutable int transparency_calls = 0, texel_calls = 0;
    bool Allows(const D1Collision&, unsigned, unsigned, unsigned,
        FixedVector) const override { ++texel_calls; return texel; }
    bool Transparent(unsigned, unsigned) const override {
        ++transparency_calls; return transparent;
    }
};
void write(const char* label, const WallHit& h, const std::vector<int>& path,
    const Walls& walls)
{
    std::cout << label << "\thit\t" << static_cast<int>(h.type)
        << '\t' << h.position[0] << '\t' << h.position[1] << '\t' << h.position[2]
        << '\t' << h.normal[0] << '\t' << h.normal[1] << '\t' << h.normal[2]
        << '\t' << h.segment << '\t' << h.side_segment << '\t' << h.side
        << '\t' << h.object << '\t' << walls.transparency_calls << '\t' << walls.texel_calls
        << '\t' << path.size();
    for (auto seg : path) std::cout << '\t' << seg;
    std::cout << '\n';
}
void write(const char* label, int value, const Walls& walls)
{
    std::cout << label << "\tvalue\t" << value << '\t'
        << walls.transparency_calls << '\t' << walls.texel_calls << '\n';
}
template<class F> void run(const char* label, F f)
{
    dmr_fvi::reset();
    f();
    dmr_fvi::dump(label);
    if (dmr_fvi::overflow) std::exit(2);
}
FixedVector v(int x, int y, int z) { return {x*one,y*one,z*one}; }
}
int main()
{
    const auto open = Corridor(3).Build();
    const auto single = Corridor(1).Build();
    Corridor closed_geometry(3);
    closed_geometry.segments[0].walls[4] = true;
    closed_geometry.segments[1].walls[5] = true;
    const auto closed = closed_geometry.Build();
    const auto p0 = v(0,0,0), p1 = v(0,0,40);
    const CollisionObject pilot{v(0,0,35),2*one,1,true};
    const CollisionObject far_pilot{v(10,0,35),2*one,1,true};
    const CollisionObject blocker{v(0,0,10),2*one,0,true};
    const CollisionObject equal_blocker{pilot.position,pilot.radius,pilot.segment,true};

    run("empty_contacts", [&] { const Walls w; write("empty_contacts",
        open->RobotSight(p0,0,p1,{},false,nullptr,&w),w); });
    run("inactive_pilot", [&] { const Walls w; auto inactive=pilot; inactive.active=false;
        write("inactive_pilot",open->RobotSight(p0,0,p1,{inactive},false,nullptr,&w),w); });
    run("clear_guess", [&] { const Walls w; write("clear_guess",
        open->RobotSight(p0,0,p1,{far_pilot},false,nullptr,&w),w); });
    run("pilot_hit", [&] { const Walls w; write("pilot_hit",
        open->RobotSight(p0,0,p1,{pilot},false,nullptr,&w),w); });
    run("blocker", [&] { const Walls w; write("blocker",
        open->RobotSight(p0,0,p1,{pilot,blocker},false,nullptr,&w),w); });
    run("tied_blocker", [&] { const Walls w; write("tied_blocker",
        open->RobotSight(p0,0,p1,{pilot,equal_blocker},false,nullptr,&w),w); });
    run("tied_inactive", [&] { const Walls w; auto inactive=equal_blocker; inactive.active=false;
        write("tied_inactive",open->RobotSight(p0,0,p1,{pilot,inactive},false,nullptr,&w),w); });
    run("closed", [&] { const Walls w; write("closed",
        closed->RobotSight(p0,0,p1,{pilot},false,nullptr,&w),w); });
    run("transparent", [&] { Walls w; w.transparent=true; write("transparent",
        closed->RobotSight(p0,0,p1,{pilot},false,nullptr,&w),w); });
    run("homing_transparent", [&] { Walls w; w.transparent=true; write("homing_transparent",
        closed->ObjectVisible(p0,0,p1,nullptr,&w),w); });
    run("muzzle_closed", [&] { const Walls w; write("muzzle_closed",
        closed->RobotMuzzle(p0,0,p1,{},nullptr,&w),w); });
    run("muzzle_open", [&] { const Walls w; write("muzzle_open",
        open->RobotMuzzle(p0,0,p1,{},nullptr,&w),w); });
    run("invalid_start", [&] { const Walls w; write("invalid_start",
        open->RobotSight(v(0,0,40),0,p1,{pilot},false,nullptr,&w),w); });
    run("reactor", [&] { const Walls w; write("reactor",
        open->ReactorSight(p0,0,p1,{pilot,blocker},nullptr,&w),w); });
    run("transparent_pixel", [&] { Walls w; w.texel=true; const auto h=
        closed->SweepProjectile(p0,0,p1,one/4,nullptr,&w);
        write("transparent_pixel",h,{},w); });
    run("physical_clear_path", [&] { const Walls w; std::vector<int> path;
        const auto h=open->Sweep(p0,0,v(0,0,80),one/4,nullptr,&path);
        write("physical_clear_path",h,path,w); });
    run("physical_wall_path", [&] { const Walls w; std::vector<int> path;
        const auto h=open->Sweep(p0,0,v(0,0,130),one/4,nullptr,&path);
        write("physical_wall_path",h,path,w); });
    run("invalid_physical_path", [&] { const Walls w; std::vector<int> path{77,78};
        const auto h=open->Sweep(v(0,0,40),0,p1,one/4,nullptr,&path);
        write("invalid_physical_path",h,path,w); });
    run("large_radius_retry", [&] { const Walls w; std::vector<int> path;
        const auto h=single->Sweep(p0,0,v(0,0,40),60*one,nullptr,&path);
        write("large_radius_retry",h,path,w); });
    run("mixed_retry", [&] { const Walls w; std::vector<int> path;
        const auto h=single->Sweep(p0,0,v(0,0,10),60*one,nullptr,&path);
        write("mixed_retry",h,path,w); });
    // A and B have identical query geometry, but distinct fixture identities.
    // The logical identity of index 1 changes when their order changes.
    run("tie_order_ab", [&] { const Walls w; const std::vector<CollisionObject> contacts{pilot,equal_blocker};
        write("tie_order_ab",open->Sweep(p0,0,p1,one/4,nullptr,nullptr,&contacts),{},w); });
    run("tie_order_ba", [&] { const Walls w; const std::vector<CollisionObject> contacts{equal_blocker,pilot};
        write("tie_order_ba",open->Sweep(p0,0,p1,one/4,nullptr,nullptr,&contacts),{},w); });
    run("visit_cap", [&] { const Walls w; const auto long_mine=Corridor(100).Build();
        write("visit_cap",long_mine->TraceSight(p0,0,v(0,0,3960)),{},w); });
    run("point_trace", [&] { const Walls w;
        write("point_trace",open->TraceSight(p0,0,v(0,0,80)),{},w); });
    return 0;
}
