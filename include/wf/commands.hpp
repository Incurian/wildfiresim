#pragma once

#include "wf/geometry.hpp"
#include "wf/types.hpp"

#include <cstdint>
#include <string>
#include <variant>

namespace wf {

struct Ignition {
    Vec2f world_position_m{};
    float radius_m = 10.0f;
    double time_s = 0.0;
};

struct Perimeter {
    Polygon polygon;
};

struct IgnitePointCommand {
    double apply_time_s = 0.0;
    Vec2f center_m{};
    float radius_m = 20.0f;
    std::string label;
};

struct IgniteLineCommand {
    double apply_time_s = 0.0;
    Polyline line;
    std::string label;
};

struct DozerLineCommand {
    double apply_time_s = 0.0;
    Polyline line;
    float barrier_strength = 0.95f;
    float effectiveness_decay_s = 8.0f * 3600.0f;
    std::string label;
};

struct RetardantDropCommand {
    double apply_time_s = 0.0;
    Polyline track;
    float coverage_level = 0.8f;
    float decay_half_life_s = 12.0f * 3600.0f;
    std::string label;
};

struct HoseLineCommand {
    double apply_time_s = 0.0;
    Polyline line;
    float water_load = 1.0f;
    float decay_half_life_s = 20.0f * 60.0f;
    std::string label;
};

using CommandPayload = std::variant<
    IgnitePointCommand,
    IgniteLineCommand,
    DozerLineCommand,
    RetardantDropCommand,
    HoseLineCommand>;

struct Command {
    // Sequence breaks ties when multiple commands target the same apply_time_s.
    std::uint64_t sequence = 0;
    CommandPayload payload;
};

inline double commandTime(const CommandPayload& payload) {
    return std::visit([](const auto& cmd) { return cmd.apply_time_s; }, payload);
}

inline std::string commandLabel(const CommandPayload& payload) {
    return std::visit([](const auto& cmd) { return cmd.label; }, payload);
}

} // namespace wf
