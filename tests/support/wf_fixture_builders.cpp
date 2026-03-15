#include "wf_fixture_builders.hpp"

#include <algorithm>
#include <cmath>

namespace wf::fixtures {

namespace {

float xAt(const WorldGridSpec& spec, float normalized) {
    return spec.origin_m.x + normalized * static_cast<float>(spec.width) * spec.cell_size_m;
}

float yAt(const WorldGridSpec& spec, float normalized) {
    return spec.origin_m.y + normalized * static_cast<float>(spec.height) * spec.cell_size_m;
}

} // namespace

EngineConfig makeBaseConfig(float cell_size_m, std::size_t tile_cells) {
    EngineConfig config;
    config.cell_size_m = cell_size_m;
    config.tile_cells = tile_cells;
    config.active_band_m = 120.0f;
    config.min_dt_s = 0.25;
    config.max_dt_s = 4.0;
    config.enable_crown_fire = true;
    config.enable_spotting = true;
    config.stream_tile_payloads = false;
    config.target_publish_interval_s = 10.0;
    config.spotting_interval_s = 8.0;
    config.spotting_max_events_per_step = 24;
    return config;
}

LandscapeStatic makeSyntheticLandscape(std::size_t width, std::size_t height, float cell_size_m) {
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
                landscape.fuel_model_id[idx] = 101;
                landscape.canopy_cover[idx] = 0.06f;
                landscape.canopy_base_height_m[idx] = 0.5f;
                landscape.canopy_bulk_density[idx] = 0.01f;
            } else if (r2 < 0.070f) {
                landscape.fuel_model_id[idx] = 124;
                landscape.canopy_cover[idx] = 0.15f;
                landscape.canopy_base_height_m[idx] = 1.0f;
                landscape.canopy_bulk_density[idx] = 0.03f;
            } else if (fx < 0.35f * static_cast<float>(width)) {
                landscape.fuel_model_id[idx] = 145;
                landscape.canopy_cover[idx] = 0.30f;
                landscape.canopy_base_height_m[idx] = 1.2f;
                landscape.canopy_bulk_density[idx] = 0.05f;
            } else if (fy > 0.62f * static_cast<float>(height)) {
                landscape.fuel_model_id[idx] = 188;
                landscape.canopy_cover[idx] = 0.75f;
                landscape.canopy_base_height_m[idx] = 4.0f;
                landscape.canopy_bulk_density[idx] = 0.12f;
            } else if (fx > 0.70f * static_cast<float>(width)) {
                landscape.fuel_model_id[idx] = 203;
                landscape.canopy_cover[idx] = 0.55f;
                landscape.canopy_base_height_m[idx] = 2.8f;
                landscape.canopy_bulk_density[idx] = 0.09f;
            } else {
                landscape.fuel_model_id[idx] = 163;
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

WeatherTimeline makeSyntheticWeather(
    std::size_t width,
    std::size_t height,
    float cell_size_m,
    float wind_scale,
    float humidity_bias_pct) {
    auto makeField = [&](float value) {
        return Grid2D<float>(width, height, cell_size_m, value);
    };

    auto clampRh = [&](float value) {
        return std::clamp(value + humidity_bias_pct, 5.0f, 95.0f);
    };

    WeatherTimeline timeline;
    std::vector<WeatherKeyframe> frames;

    WeatherKeyframe a;
    a.time_s = 0.0;
    a.wind_u_mps = makeField(5.5f * wind_scale);
    a.wind_v_mps = makeField(1.5f * wind_scale);
    a.temp_c = makeField(31.0f);
    a.rh_pct = makeField(clampRh(20.0f));
    a.precip_mmph = makeField(0.0f);
    frames.push_back(a);

    WeatherKeyframe b;
    b.time_s = 900.0;
    b.wind_u_mps = makeField(7.5f * wind_scale);
    b.wind_v_mps = makeField(2.5f * wind_scale);
    b.temp_c = makeField(33.0f);
    b.rh_pct = makeField(clampRh(16.0f));
    b.precip_mmph = makeField(0.0f);
    frames.push_back(b);

    WeatherKeyframe c;
    c.time_s = 1800.0;
    c.wind_u_mps = makeField(4.0f * wind_scale);
    c.wind_v_mps = makeField(6.5f * wind_scale);
    c.temp_c = makeField(29.0f);
    c.rh_pct = makeField(clampRh(24.0f));
    c.precip_mmph = makeField(0.0f);
    frames.push_back(c);

    timeline.setFrames(std::move(frames));
    return timeline;
}

std::vector<Ignition> makeInitialIgnitions(const WorldGridSpec& spec) {
    return {
        Ignition{{xAt(spec, 0.31f), yAt(spec, 0.34f)}, 60.0f, 0.0},
        Ignition{{xAt(spec, 0.34f), yAt(spec, 0.35f)}, 40.0f, 0.0}
    };
}

std::vector<CommandPayload> makeInterventionSchedule(const WorldGridSpec& spec) {
    return {
        DozerLineCommand{
            .apply_time_s = 240.0,
            .line = Polyline{{{xAt(spec, 0.48f), yAt(spec, 0.18f)}, {xAt(spec, 0.48f), yAt(spec, 0.82f)}}, 40.0f},
            .barrier_strength = 0.92f,
            .effectiveness_decay_s = 6.0f * 3600.0f,
            .label = "dozer-line"
        },
        RetardantDropCommand{
            .apply_time_s = 420.0,
            .track = Polyline{{{xAt(spec, 0.19f), yAt(spec, 0.57f)}, {xAt(spec, 0.72f), yAt(spec, 0.57f)}}, 80.0f},
            .coverage_level = 0.95f,
            .decay_half_life_s = 14.0f * 3600.0f,
            .label = "retardant-drop"
        },
        HoseLineCommand{
            .apply_time_s = 620.0,
            .line = Polyline{{{xAt(spec, 0.25f), yAt(spec, 0.44f)}, {xAt(spec, 0.42f), yAt(spec, 0.53f)}}, 45.0f},
            .water_load = 1.1f,
            .decay_half_life_s = 30.0f * 60.0f,
            .label = "hose-anchor"
        },
        IgniteLineCommand{
            .apply_time_s = 540.0,
            .line = Polyline{{{xAt(spec, 0.74f), yAt(spec, 0.40f)}, {xAt(spec, 0.74f), yAt(spec, 0.66f)}}, 25.0f},
            .label = "tactical-burnout"
        }
    };
}

} // namespace wf::fixtures
