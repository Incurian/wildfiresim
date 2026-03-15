#include "wf/engine.hpp"
#include "wf/ingest.hpp"
#include "wf/validation.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct ParsedArgs {
    std::filesystem::path manifest_path;
    std::filesystem::path weather_path;
    double advance_to_s = 120.0;
};

std::filesystem::path defaultFixturePath(const char* leaf_name) {
#ifdef WF_SOURCE_DIR
    return std::filesystem::path(WF_SOURCE_DIR) / "data" / "fixtures" / "ingest_sample" / leaf_name;
#else
    return std::filesystem::path(leaf_name);
#endif
}

ParsedArgs parseArgs(int argc, char** argv) {
    ParsedArgs args;
    args.manifest_path = defaultFixturePath("landscape_direct.manifest");
    args.weather_path = defaultFixturePath("weather.csv");

    for (int i = 1; i < argc; ++i) {
        const std::string_view token = argv[i];
        if (token == "--manifest") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--manifest requires a path");
            }
            args.manifest_path = argv[++i];
        } else if (token == "--weather") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--weather requires a path");
            }
            args.weather_path = argv[++i];
        } else if (token == "--advance-to") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--advance-to requires a value");
            }
            args.advance_to_s = std::stod(argv[++i]);
        } else {
            throw std::runtime_error("unknown ingest smoke argument: " + std::string(token));
        }
    }

    return args;
}

wf::Vec2f findFirstBurnableCellCenter(const wf::LandscapeStatic& landscape) {
    for (std::size_t y = 0; y < landscape.burnable_mask.height(); ++y) {
        for (std::size_t x = 0; x < landscape.burnable_mask.width(); ++x) {
            if (landscape.burnable_mask.at(x, y) != 0U) {
                return landscape.burnable_mask.cellCenter(x, y);
            }
        }
    }

    throw std::runtime_error("ingest smoke fixture does not contain any burnable cells");
}

} // namespace

int main(int argc, char** argv) {
    try {
        const ParsedArgs args = parseArgs(argc, argv);

        const wf::LandscapeStatic landscape = wf::loadLandscapeFromManifestPath(args.manifest_path);
        const auto spec = landscape.fuel_model_id.spec();
        const wf::WeatherTimeline weather = wf::loadWeatherTimelineFromPath(args.weather_path, spec);

        wf::EngineConfig config;
        config.cell_size_m = spec.cell_size_m;
        config.tile_cells = std::max<std::size_t>(4, spec.width);
        config.active_band_m = 3.0f * spec.cell_size_m;
        config.max_dt_s = 2.0;
        config.target_publish_interval_s = 30.0;
        config.enable_spotting = false;
        config.stream_tile_payloads = false;

        wf::WildfireEngine engine(config);
        engine.loadLandscape(landscape);
        engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
        engine.setWeatherTimeline(weather);
        engine.initializeFromIgnitions({
            wf::Ignition{findFirstBurnableCellCenter(landscape), 0.45f * spec.cell_size_m, 0.0}
        });

        engine.advanceTo(args.advance_to_s);

        const auto summary = engine.summary();
        if (summary.burned_cell_count == 0 && summary.burning_cell_count == 0) {
            throw std::runtime_error("ingest smoke run completed without any burning or burned cells");
        }

        std::cout
            << "INGEST_SMOKE"
            << " manifest=" << args.manifest_path.string()
            << " weather=" << args.weather_path.string()
            << " sim_time_s=" << summary.sim_time_s
            << " burning_cells=" << summary.burning_cell_count
            << " burned_cells=" << summary.burned_cell_count
            << " burned_area_acres=" << summary.burned_area_acres
            << " digest=" << wf::formatDigest(wf::computeStateDigest(engine))
            << '\n';
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Ingest smoke failed: " << ex.what() << '\n';
        return 1;
    }
}
