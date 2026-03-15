#include "wf/bridge.hpp"

#include "wf_benchmark_scenarios.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>

namespace {

struct ParsedArgs {
    std::string scenario_name = "small_smoke";
    std::uint16_t port = 0;
    double sim_rate = 20.0;
    double run_for_s = 0.0;
};

ParsedArgs parseArgs(int argc, char** argv) {
    ParsedArgs args;
    for (int i = 1; i < argc; ++i) {
        const std::string_view token = argv[i];
        if (token == "--scenario") {
            if (i + 1 >= argc) throw std::runtime_error("--scenario requires a value");
            args.scenario_name = argv[++i];
        } else if (token == "--port") {
            if (i + 1 >= argc) throw std::runtime_error("--port requires a value");
            args.port = static_cast<std::uint16_t>(std::atoi(argv[++i]));
        } else if (token == "--sim-rate") {
            if (i + 1 >= argc) throw std::runtime_error("--sim-rate requires a value");
            args.sim_rate = std::atof(argv[++i]);
        } else if (token == "--run-for-ms") {
            if (i + 1 >= argc) throw std::runtime_error("--run-for-ms requires a value");
            args.run_for_s = 0.001 * static_cast<double>(std::atoi(argv[++i]));
        } else {
            throw std::runtime_error("unknown bridge argument: " + std::string(token));
        }
    }
    return args;
}

} // namespace

int main(int argc, char** argv) {
    try {
        const ParsedArgs args = parseArgs(argc, argv);
        const auto scenario = wf::findBenchmarkScenario(args.scenario_name);
        if (!scenario) {
            std::cerr << "Unknown bridge scenario: " << args.scenario_name << '\n';
            return 1;
        }

        wf::BridgeSimulationSetup setup;
        setup.engine_config = scenario->config;
        setup.fuel_catalog = wf::FuelCatalog::makeScottBurgan40Catalog();
        setup.landscape = scenario->landscape;
        setup.weather = scenario->weather;
        setup.ignitions = scenario->ignitions;
        setup.scheduled_commands = scenario->commands;

        wf::BridgeConfig config;
        config.port = args.port;
        config.sim_rate = args.sim_rate;
        config.run_for_s = args.run_for_s;
        config.frame_publish_interval_s = scenario->config.target_publish_interval_s;

        wf::BridgeRuntime runtime(
            config,
            std::move(setup),
            [](const std::string& line) {
                std::cout << line << std::endl;
            });
        runtime.start();

        if (args.run_for_s > 0.0) {
            std::this_thread::sleep_for(std::chrono::duration<double>(args.run_for_s));
            runtime.stop();
            return 0;
        }

        while (true) {
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
    } catch (const std::exception& ex) {
        std::cerr << "Bridge failed: " << ex.what() << '\n';
        return 1;
    }
}
