#include "wf_benchmark_scenarios.hpp"

#include "wf_fixture_builders.hpp"

#include <algorithm>
#include <array>

namespace wf {

namespace {

BenchmarkScenario makeScenario(
    std::string name,
    std::string description,
    std::size_t width,
    std::size_t height,
    float cell_size_m,
    std::size_t tile_cells,
    float wind_scale,
    float humidity_bias_pct,
    double advance_to_s) {
    BenchmarkScenario scenario;
    scenario.name = std::move(name);
    scenario.description = std::move(description);
    scenario.config = fixtures::makeBaseConfig(cell_size_m, tile_cells);
    scenario.landscape = fixtures::makeSyntheticLandscape(width, height, cell_size_m);
    scenario.weather = fixtures::makeSyntheticWeather(width, height, cell_size_m, wind_scale, humidity_bias_pct);
    scenario.ignitions = fixtures::makeInitialIgnitions(scenario.landscape.fuel_model_id.spec());
    for (const auto& command : fixtures::makeInterventionSchedule(scenario.landscape.fuel_model_id.spec())) {
        if (commandTime(command) <= advance_to_s + 1.0e-9) {
            scenario.commands.push_back(command);
        }
    }
    scenario.advance_to_s = advance_to_s;
    return scenario;
}

} // namespace

std::vector<BenchmarkScenario> makeDefaultBenchmarkScenarios() {
    return {
        makeScenario(
            "small_smoke",
            "Small sanity scenario for smoke and baseline digest coverage.",
            96,
            96,
            20.0f,
            24,
            0.90f,
            4.0f,
            240.0),
        makeScenario(
            "interactive_medium",
            "Medium interactive baseline modeled after the demo-scale scenario.",
            240,
            240,
            20.0f,
            48,
            1.00f,
            0.0f,
            720.0),
        makeScenario(
            "acreage_stress",
            "Larger acreage stress scenario for active-tile and wall-clock monitoring.",
            360,
            360,
            20.0f,
            48,
            1.15f,
            -4.0f,
            900.0)
    };
}

std::optional<BenchmarkScenario> findBenchmarkScenario(std::string_view name) {
    auto scenarios = makeDefaultBenchmarkScenarios();
    const auto it = std::find_if(scenarios.begin(), scenarios.end(), [&](const BenchmarkScenario& scenario) {
        return scenario.name == name;
    });
    if (it == scenarios.end()) {
        return std::nullopt;
    }
    return *it;
}

} // namespace wf
