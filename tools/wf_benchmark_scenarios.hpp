#pragma once

#include "wf/commands.hpp"
#include "wf/engine.hpp"
#include "wf/weather.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wf {

struct BenchmarkScenario {
    std::string name;
    std::string description;
    EngineConfig config{};
    LandscapeStatic landscape;
    WeatherTimeline weather;
    std::vector<Ignition> ignitions;
    std::vector<CommandPayload> commands;
    double advance_to_s = 0.0;
};

[[nodiscard]] std::vector<BenchmarkScenario> makeDefaultBenchmarkScenarios();
[[nodiscard]] std::optional<BenchmarkScenario> findBenchmarkScenario(std::string_view name);

} // namespace wf
