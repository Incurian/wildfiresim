#include "wf/engine.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>

namespace wf {

class ConsoleSink final : public IRealtimeSink {
public:
    void onFrame(const FrameDelta& frame) override {
        if (frame.front_samples.empty()) {
            return;
        }
        if (frame.sim_time_s - last_print_s_ < 60.0) {
            return;
        }
        last_print_s_ = frame.sim_time_s;

        float max_intensity = 0.0f;
        float max_ros = 0.0f;
        for (const auto& sample : frame.front_samples) {
            max_intensity = std::max(max_intensity, sample.intensity_kwpm);
            max_ros = std::max(max_ros, sample.ros_mps);
        }

        std::cout
            << "[frame] t=" << std::setw(6) << std::fixed << std::setprecision(1) << frame.sim_time_s
            << "s front_samples=" << frame.front_samples.size()
            << " tiles=" << frame.tiles.size()
            << " peak_intensity=" << std::setprecision(0) << max_intensity
            << " kW/m peak_ros=" << std::setprecision(2) << max_ros << " m/s\n";
    }

private:
    double last_print_s_ = -1.0e9;
};

LandscapeStatic makeLandscape(std::size_t width, std::size_t height, float cell_size_m) {
    LandscapeStatic landscape;
    landscape.fuel_model_id = Grid2D<std::uint16_t>(width, height, cell_size_m, 101);
    landscape.elevation_m = Grid2D<float>(width, height, cell_size_m, 1000.0f);
    landscape.slope_x = Grid2D<float>(width, height, cell_size_m, 0.0f);
    landscape.slope_y = Grid2D<float>(width, height, cell_size_m, 0.0f);
    landscape.canopy_cover = Grid2D<float>(width, height, cell_size_m, 0.1f);
    landscape.canopy_base_height_m = Grid2D<float>(width, height, cell_size_m, 2.0f);
    landscape.canopy_bulk_density = Grid2D<float>(width, height, cell_size_m, 0.04f);
    landscape.burnable_mask = Grid2D<std::uint8_t>(width, height, cell_size_m, 1);

    const float cx = 0.5f * static_cast<float>(width);
    const float cy = 0.5f * static_cast<float>(height);

    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            const auto idx = landscape.fuel_model_id.index(x, y);
            const float fx = static_cast<float>(x);
            const float fy = static_cast<float>(y);

            landscape.elevation_m[idx] = 900.0f + 0.8f * fx + 1.2f * fy
                + 35.0f * std::sin(0.03f * fx) * std::cos(0.02f * fy);

            const float ridge = std::sin(0.018f * fx) + 0.6f * std::cos(0.014f * fy);
            landscape.slope_x[idx] = 0.10f * std::cos(0.018f * fx) + 0.04f * ridge;
            landscape.slope_y[idx] = 0.08f * std::sin(0.014f * fy) + 0.02f * ridge;

            const float dx = (fx - cx) / static_cast<float>(width);
            const float dy = (fy - cy) / static_cast<float>(height);
            const float r2 = dx * dx + dy * dy;

            if (r2 < 0.030f) {
                landscape.fuel_model_id[idx] = 101; // grass
                landscape.canopy_cover[idx] = 0.06f;
                landscape.canopy_base_height_m[idx] = 0.5f;
                landscape.canopy_bulk_density[idx] = 0.01f;
            } else if (r2 < 0.070f) {
                landscape.fuel_model_id[idx] = 124; // grass-shrub
                landscape.canopy_cover[idx] = 0.15f;
                landscape.canopy_base_height_m[idx] = 1.0f;
                landscape.canopy_bulk_density[idx] = 0.03f;
            } else if (fx < 0.35f * static_cast<float>(width)) {
                landscape.fuel_model_id[idx] = 145; // shrub
                landscape.canopy_cover[idx] = 0.30f;
                landscape.canopy_base_height_m[idx] = 1.2f;
                landscape.canopy_bulk_density[idx] = 0.05f;
            } else if (fy > 0.62f * static_cast<float>(height)) {
                landscape.fuel_model_id[idx] = 188; // timber litter
                landscape.canopy_cover[idx] = 0.75f;
                landscape.canopy_base_height_m[idx] = 4.0f;
                landscape.canopy_bulk_density[idx] = 0.12f;
            } else if (fx > 0.70f * static_cast<float>(width)) {
                landscape.fuel_model_id[idx] = 203; // slash
                landscape.canopy_cover[idx] = 0.55f;
                landscape.canopy_base_height_m[idx] = 2.8f;
                landscape.canopy_bulk_density[idx] = 0.09f;
            } else {
                landscape.fuel_model_id[idx] = 163; // timber understory
                landscape.canopy_cover[idx] = 0.60f;
                landscape.canopy_base_height_m[idx] = 3.0f;
                landscape.canopy_bulk_density[idx] = 0.10f;
            }

            if ((x > width / 2 - 3 && x < width / 2 + 3) || (y > height / 3 - 2 && y < height / 3 + 2)) {
                landscape.burnable_mask[idx] = 0;
                landscape.fuel_model_id[idx] = 0;
                landscape.canopy_cover[idx] = 0.0f;
                landscape.canopy_base_height_m[idx] = 0.0f;
                landscape.canopy_bulk_density[idx] = 0.0f;
            }
        }
    }

    return landscape;
}

WeatherTimeline makeWeather(std::size_t width, std::size_t height, float cell_size_m) {
    auto makeField = [&](float value) {
        return Grid2D<float>(width, height, cell_size_m, value);
    };

    WeatherTimeline timeline;
    std::vector<WeatherKeyframe> frames;

    WeatherKeyframe a;
    a.time_s = 0.0;
    a.wind_u_mps = makeField(5.5f);
    a.wind_v_mps = makeField(1.5f);
    a.temp_c = makeField(31.0f);
    a.rh_pct = makeField(20.0f);
    a.precip_mmph = makeField(0.0f);
    frames.push_back(a);

    WeatherKeyframe b;
    b.time_s = 900.0;
    b.wind_u_mps = makeField(7.5f);
    b.wind_v_mps = makeField(2.5f);
    b.temp_c = makeField(33.0f);
    b.rh_pct = makeField(16.0f);
    b.precip_mmph = makeField(0.0f);
    frames.push_back(b);

    WeatherKeyframe c;
    c.time_s = 1800.0;
    c.wind_u_mps = makeField(4.0f);
    c.wind_v_mps = makeField(6.5f);
    c.temp_c = makeField(29.0f);
    c.rh_pct = makeField(24.0f);
    c.precip_mmph = makeField(0.0f);
    frames.push_back(c);

    timeline.setFrames(std::move(frames));
    return timeline;
}

} // namespace wf

int main() {
    using namespace wf;

    const std::size_t width = 240;
    const std::size_t height = 240;
    const float cell_size_m = 20.0f;

    EngineConfig config;
    config.cell_size_m = cell_size_m;
    config.tile_cells = 48;
    config.active_band_m = 120.0f;
    config.max_dt_s = 4.0;
    config.enable_crown_fire = true;
    config.enable_spotting = true;
    config.stream_tile_payloads = false;
    config.target_publish_interval_s = 10.0;
    config.spotting_interval_s = 8.0;
    config.spotting_max_events_per_step = 24;

    WildfireEngine engine(config);
    engine.loadLandscape(makeLandscape(width, height, cell_size_m));
    engine.loadFuelCatalog(FuelCatalog::makeApproximateFBFM40Catalog());
    engine.setWeatherTimeline(makeWeather(width, height, cell_size_m));
    engine.attachRealtimeSink(std::make_shared<ConsoleSink>());

    engine.initializeFromIgnitions({
        Ignition{{1500.0f, 1600.0f}, 60.0f, 0.0},
        Ignition{{1650.0f, 1660.0f}, 40.0f, 0.0}
    });

    engine.submit(DozerLineCommand{
        .apply_time_s = 240.0,
        .line = Polyline{{{2300.0f, 900.0f}, {2300.0f, 2700.0f}}, 40.0f},
        .barrier_strength = 0.92f,
        .effectiveness_decay_s = 6.0f * 3600.0f,
        .label = "dozer-east-line"
    });

    engine.submit(RetardantDropCommand{
        .apply_time_s = 420.0,
        .track = Polyline{{{900.0f, 1900.0f}, {2600.0f, 1900.0f}}, 80.0f},
        .coverage_level = 0.95f,
        .decay_half_life_s = 14.0f * 3600.0f,
        .label = "retardant-main-drop"
    });

    engine.submit(HoseLineCommand{
        .apply_time_s = 620.0,
        .line = Polyline{{{1200.0f, 1450.0f}, {1800.0f, 1750.0f}}, 45.0f},
        .water_load = 1.1f,
        .decay_half_life_s = 30.0f * 60.0f,
        .label = "hose-anchor"
    });

    engine.submit(IgniteLineCommand{
        .apply_time_s = 540.0,
        .line = Polyline{{{2450.0f, 1300.0f}, {2450.0f, 2100.0f}}, 25.0f},
        .label = "tactical-burnout"
    });

    engine.advanceTo(720.0);

    const auto s = engine.summary();
    std::cout
        << "\nSummary:\n"
        << "  sim time: " << s.sim_time_s << " s\n"
        << "  active tiles: " << s.active_tile_count << "\n"
        << "  burning cells: " << s.burning_cell_count << "\n"
        << "  burned cells: " << s.burned_cell_count << "\n"
        << "  burned area: " << s.burned_area_acres << " acres\n"
        << "  fireline length: " << s.active_fireline_length_m << " m\n"
        << "  queued commands: " << s.queued_command_count << "\n";

    return 0;
}
