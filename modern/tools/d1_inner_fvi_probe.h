#pragma once
// Research-only event sink for a detached, byte-checked collision translation unit.
// No gameplay data, clocks, additional geometry or I/O in the traced calls.
#include "d1_collision.h"
#include <array>
#include <cstdint>
#include <initializer_list>
#include <iostream>

namespace dmr_fvi {
using I = std::int64_t;
struct Event {
    const char* name = nullptr;
    std::array<I, 16> values{};
    std::size_t count = 0;
};
inline std::array<Event, 8192> events{};
inline std::size_t count = 0;
inline bool overflow = false;

inline void emit(const char* name, std::initializer_list<I> values) noexcept
{
    if (count == events.size() || values.size() > events[0].values.size()) {
        overflow = true;
        return;
    }
    auto& e = events[count++];
    e.name = name;
    e.count = values.size();
    std::size_t i = 0;
    for (auto v : values) e.values[i++] = v;
}
inline void hit(const char* name, const descent::physics::WallHit& h, I visited,
    bool exhausted, I path) noexcept
{
    emit(name, {static_cast<I>(h.type), h.position[0], h.position[1], h.position[2],
        h.normal[0], h.normal[1], h.normal[2], h.segment, h.side_segment, h.side,
        h.object, visited, exhausted, path});
}
inline void reset() noexcept { count = 0; overflow = false; }
inline void dump(const char* name)
{
    for (std::size_t i = 0; i < count; ++i) {
        const auto& e = events[i];
        std::cerr << name << '\t' << e.name;
        for (std::size_t j = 0; j < e.count; ++j) std::cerr << '\t' << e.values[j];
        std::cerr << '\n';
    }
    if (overflow) std::cerr << name << "\toverflow\n";
}
}
