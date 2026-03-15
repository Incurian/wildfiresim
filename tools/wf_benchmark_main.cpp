#include "wf_benchmark_scenarios.hpp"

#include "wf/validation.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct ParsedArgs {
    bool list = false;
    bool phases = false;
    std::string scenario_name;
    int repeat = 1;
};

ParsedArgs parseArgs(int argc, char** argv) {
    ParsedArgs args;
    for (int i = 1; i < argc; ++i) {
        const std::string_view token = argv[i];
        if (token == "--list") {
            args.list = true;
        } else if (token == "--phases") {
            args.phases = true;
        } else if (token == "--scenario") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--scenario requires a scenario name");
            }
            args.scenario_name = argv[++i];
        } else if (token == "--repeat") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--repeat requires an integer value");
            }
            args.repeat = std::max(1, std::atoi(argv[++i]));
        } else {
            throw std::runtime_error("unknown benchmark argument: " + std::string(token));
        }
    }
    return args;
}

void printPhaseTiming(std::string_view scenario_name, const wf::EnginePhaseTimingStats& stats) {
    std::cout
        << std::fixed << std::setprecision(2)
        << "BENCHMARK_PHASES"
        << " scenario=" << scenario_name
        << " steps=" << stats.step_count
        << " apply_due_ms=" << stats.apply_due_commands_ms
        << " rebuild_active_ms=" << stats.rebuild_active_tiles_ms
        << " build_front_work_ms=" << stats.build_active_front_work_ms
        << " stable_dt_ms=" << stats.compute_stable_dt_ms
        << " decay_ms=" << stats.decay_overlays_ms
        << " moisture_ms=" << stats.update_moisture_ms
        << " advance_front_ms=" << stats.advance_front_ms
        << " spotting_ms=" << stats.generate_spotting_ms
        << " reinit_phi_ms=" << stats.reinitialize_phi_ms
        << " publish_ms=" << stats.publish_frame_ms
        << '\n';
}

int runScenario(const wf::BenchmarkScenario& scenario, int repeat, bool phases) {
    std::vector<double> wall_times_ms;
    wall_times_ms.reserve(static_cast<std::size_t>(repeat));
    std::optional<wf::StateDigest> expected_digest;

    for (int pass = 0; pass < repeat; ++pass) {
        auto config = scenario.config;
        config.enable_phase_timing = phases;

        wf::WildfireEngine engine(config);
        engine.loadLandscape(scenario.landscape);
        engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
        engine.setWeatherTimeline(scenario.weather);
        engine.initializeFromIgnitions(scenario.ignitions);
        for (const auto& command : scenario.commands) {
            engine.submit(command);
        }

        const auto wall_begin = std::chrono::steady_clock::now();
        engine.advanceTo(scenario.advance_to_s);
        const auto wall_end = std::chrono::steady_clock::now();
        const auto wall_ms = std::chrono::duration<double, std::milli>(wall_end - wall_begin).count();

        const auto frame = engine.buildFrameDelta(false);
        const wf::BenchmarkMetrics metrics{
            .scenario_name = scenario.name,
            .wall_time_ms = wall_ms,
            .summary = engine.summary(),
            .front_sample_count = frame.front_samples.size(),
            .state_digest = wf::computeStateDigest(engine)
        };
        std::cout << wf::formatBenchmarkMetrics(metrics) << '\n';

        if (!expected_digest.has_value()) {
            expected_digest = metrics.state_digest;
        } else if (expected_digest->value != metrics.state_digest.value) {
            std::cerr
                << "Determinism failure for scenario " << scenario.name
                << ": repeat digest " << wf::formatDigest(metrics.state_digest)
                << " did not match baseline digest " << wf::formatDigest(*expected_digest) << '\n';
            return 1;
        }

        wall_times_ms.push_back(wall_ms);
        if (phases) {
            printPhaseTiming(scenario.name, engine.phaseTimingStats());
        }
    }

    if (repeat > 1 && !wall_times_ms.empty() && expected_digest.has_value()) {
        const auto [min_it, max_it] = std::minmax_element(wall_times_ms.begin(), wall_times_ms.end());
        const double avg_ms = std::accumulate(wall_times_ms.begin(), wall_times_ms.end(), 0.0)
            / static_cast<double>(wall_times_ms.size());

        std::cout
            << std::fixed << std::setprecision(2)
            << "BENCHMARK_SUMMARY"
            << " scenario=" << scenario.name
            << " repeat=" << repeat
            << " wall_ms_min=" << *min_it
            << " wall_ms_avg=" << avg_ms
            << " wall_ms_max=" << *max_it
            << " digest=" << wf::formatDigest(*expected_digest)
            << '\n';
    }
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    try {
        const ParsedArgs args = parseArgs(argc, argv);
        if (args.list) {
            for (const auto& scenario : wf::makeDefaultBenchmarkScenarios()) {
                std::cout << scenario.name << " - " << scenario.description << '\n';
            }
            return 0;
        }

        if (!args.scenario_name.empty()) {
            const auto scenario = wf::findBenchmarkScenario(args.scenario_name);
            if (!scenario) {
                std::cerr << "Unknown scenario: " << args.scenario_name << '\n';
                return 1;
            }
            return runScenario(*scenario, args.repeat, args.phases);
        }

        for (const auto& scenario : wf::makeDefaultBenchmarkScenarios()) {
            const int result = runScenario(scenario, args.repeat, args.phases);
            if (result != 0) {
                return result;
            }
        }
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Benchmark failed: " << ex.what() << '\n';
        return 1;
    }
}

