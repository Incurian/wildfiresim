#pragma once

#include "wf/types.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace wf {

struct FrontSample {
    Vec2f world_position_m{};
    float intensity_kwpm = 0.0f;
    float ros_mps = 0.0f;
};

struct TilePayload {
    TileCoord tile{};
    std::size_t width = 0;
    std::size_t height = 0;
    std::vector<float> phi;
    std::vector<float> burn_fraction;
    std::vector<float> intensity_kwpm;
    std::vector<float> retardant_load;
    std::vector<float> water_load;
    std::vector<float> barrier_strength;
};

struct AppliedCommandInfo {
    double time_s = 0.0;
    std::string label;
};

struct FrameDelta {
    double sim_time_s = 0.0;
    Bounds2f active_bounds_m;
    std::vector<FrontSample> front_samples;
    std::vector<TilePayload> tiles;
    // buildFrameDelta() reports commands applied since the previous consumptive call.
    std::vector<AppliedCommandInfo> applied_commands;
};

struct SnapshotSummary {
    double sim_time_s = 0.0;
    std::size_t active_tile_count = 0;
    std::size_t burning_cell_count = 0;
    std::size_t burned_cell_count = 0;
    float burned_area_acres = 0.0f;
    float active_fireline_length_m = 0.0f;
    std::size_t queued_command_count = 0;
};

} // namespace wf
