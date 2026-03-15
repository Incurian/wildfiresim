#include "wf_benchmark_scenarios.hpp"

#include "wf/validation.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct ParsedArgs {
    bool list = false;
    std::string scenario_name;
    int repeat = 1;
};

ParsedArgs parseArgs(int argc, char** argv) {
    ParsedArgs args;
    for (int i = 1; i < argc; ++i) {
        const std::string_view token = argv[i];
        if (token == "--list") {
            args.list = true;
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

int runScenario(const wf::BenchmarkScenario& scenario, int repeat) {
    for (int pass = 0; pass < repeat; ++pass) {
        wf::WildfireEngine engine(scenario.config);
        engine.loadLandscape(scenario.landscape);
        engine.loadFuelCatalog(wf::FuelCatalog::makeApproximateFBFM40Catalog());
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
            return runScenario(*scenario, args.repeat);
        }

        for (const auto& scenario : wf::makeDefaultBenchmarkScenarios()) {
            const int result = runScenario(scenario, args.repeat);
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
