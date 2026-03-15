#pragma once

#include "wf/commands.hpp"
#include "wf/engine.hpp"
#include "wf/weather.hpp"

#include <vector>

namespace wf::fixtures {

EngineConfig makeBaseConfig(float cell_size_m = 20.0f, std::size_t tile_cells = 32);
LandscapeStatic makeSyntheticLandscape(std::size_t width, std::size_t height, float cell_size_m);
WeatherTimeline makeSyntheticWeather(
    std::size_t width,
    std::size_t height,
    float cell_size_m,
    float wind_scale = 1.0f,
    float humidity_bias_pct = 0.0f);
std::vector<Ignition> makeInitialIgnitions(const WorldGridSpec& spec);
std::vector<CommandPayload> makeInterventionSchedule(const WorldGridSpec& spec);

} // namespace wf::fixtures
