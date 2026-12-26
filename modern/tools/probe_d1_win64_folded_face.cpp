// Independent synthetic test of the pinned Win64 collision core, no game data.
#include "d1_collision.h"
#include <iostream>
#include <stdexcept>

using namespace descent::physics;
using descent::math::FixedVector;
constexpr int q = 65536;

void require(bool ok, const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

int main()
{
    const std::vector<FixedVector> points{
        {0,0,0}, {4*q,0,0}, {4*q,4*q,0}, {0,4*q,-q},
        {0,0,4*q}, {4*q,0,4*q}, {4*q,4*q,4*q}, {0,4*q,4*q},
        {0,0,-4*q}, {4*q,0,-4*q}, {4*q,4*q,-4*q}, {0,4*q,-4*q}
    };
    CollisionSegment upper, lower;
    upper.vertices = {4,5,6,7,0,1,2,3};
    lower.vertices = {0,1,2,3,8,9,10,11};
    upper.children[4] = 1; lower.children[5] = 0;
    upper.walls[4] = true; lower.walls[5] = true;
    const D1Collision mine(points, {upper,lower});
    const auto& side = mine.GetSide(0,4);
    require(side.faces == 2 && side.first_corner == 0 && side.anchor == 0,
            "actual folded face construction");
    require(side.neighbour == 1 && side.child == -1 && side.back == 5,
            "reciprocal closed portal");
    require(side.normals[0] == FixedVector{0,0,q}, "flat triangle normal");
    const FixedVector a{3*q/2,2*q,2*q}, b{3*q/2,2*q,7*q/16};
    require(mine.Contains(a,0) && mine.Contains(b,0), "both centers inside");
    const auto hit = mine.Sweep(a,0,b,q/2);
    require(hit.type == HitType::Wall && hit.side == 4 && hit.side_segment == 0 &&
            hit.segment == 0 && hit.position == FixedVector{3*q/2,2*q,q/2},
            "pinned historical false wall hit");
    const auto point = mine.TraceSight(a,0,b);
    require(point.type == HitType::None && point.position == b, "zero-radius control");
    const FixedVector higher{3*q/2,2*q,3*q/4};
    const auto nohit = mine.Sweep(a,0,higher,q/2);
    require(nohit.type == HitType::None && nohit.position == higher, "clear mask control");
    const FixedVector true_a{5*q/2,2*q,2*q}, true_b{5*q/2,2*q,7*q/16};
    const auto real = mine.Sweep(true_a,0,true_b,q/2);
    require(real.type == HitType::Wall && real.side == 4 &&
            real.position == FixedVector{5*q/2,2*q,q/2}, "true interior-face control");
    std::cout << "port folded normals (" << side.normals[1][0] << ","
              << side.normals[1][1] << "," << side.normals[1][2]
              << "); hit (" << hit.position[0] << "," << hit.position[1] << ","
              << hit.position[2] << ")\n";
    std::cout << "PASS: actual port false hit and three controls\n";
}
