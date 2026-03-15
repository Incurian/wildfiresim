#include "test_harness.hpp"

#include "wf/engine.hpp"

namespace {

wf::LandscapeStatic makeTerrainWindLandscape(float slope_x_value) {
    constexpr std::size_t kWidth = 64;
    constexpr std::size_t kHeight = 64;
    constexpr float kCellSizeM = 20.0f;

    wf::LandscapeStatic landscape;
    landscape.fuel_model_id = wf::Grid2D<std::uint16_t>(kWidth, kHeight, kCellSizeM, 101);
    landscape.elevation_m = wf::Grid2D<float>(kWidth, kHeight, kCellSizeM, 1000.0f);
    landscape.slope_x = wf::Grid2D<float>(kWidth, kHeight, kCellSizeM, slope_x_value);
    landscape.slope_y = wf::Grid2D<float>(kWidth, kHeight, kCellSizeM, 0.0f);
    landscape.canopy_cover = wf::Grid2D<float>(kWidth, kHeight, kCellSizeM, 0.0f);
    landscape.canopy_base_height_m = wf::Grid2D<float>(kWidth, kHeight, kCellSizeM, 0.0f);
    landscape.canopy_bulk_density = wf::Grid2D<float>(kWidth, kHeight, kCellSizeM, 0.0f);
    landscape.burnable_mask = wf::Grid2D<std::uint8_t>(kWidth, kHeight, kCellSizeM, 1);
    return landscape;
}

wf::WeatherTimeline makeTerrainWindWeather(const wf::WorldGridSpec& spec) {
    auto makeField = [&](float value) {
        return wf::Grid2D<float>(spec.width, spec.height, spec.cell_size_m, value, spec.origin_m);
    };

    wf::WeatherKeyframe frame;
    frame.time_s = 0.0;
    frame.wind_u_mps = makeField(7.0f);
    frame.wind_v_mps = makeField(0.0f);
    frame.temp_c = makeField(32.0f);
    frame.rh_pct = makeField(18.0f);
    frame.precip_mmph = makeField(0.0f);

    wf::WeatherTimeline timeline;
    timeline.setFrames({frame});
    return timeline;
}

struct TerrainScenarioResult {
    wf::SnapshotSummary summary;
    wf::FrameDelta frame;
};

TerrainScenarioResult runTerrainScenario(float slope_x_value, bool enable_correction) {
    auto landscape = makeTerrainWindLandscape(slope_x_value);
    const auto spec = landscape.fuel_model_id.spec();

    wf::EngineConfig config;
    config.cell_size_m = spec.cell_size_m;
    config.tile_cells = 16;
    config.active_band_m = 5.0f * spec.cell_size_m;
    config.min_dt_s = 0.25;
    config.max_dt_s = 2.0;
    config.moisture_update_interval_s = 600.0;
    config.enable_crown_fire = false;
    config.enable_spotting = false;
    config.enable_terrain_wind_correction = enable_correction;
    config.terrain_wind_effect_scale = 0.35f;
    config.stream_tile_payloads = false;

    wf::WildfireEngine engine(config);
    engine.loadLandscape(std::move(landscape));
    engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
    engine.setWeatherTimeline(makeTerrainWindWeather(spec));
    engine.initializeFromIgnitions({
        wf::Ignition{
            .world_position_m = {
                spec.origin_m.x + 0.25f * static_cast<float>(spec.width) * spec.cell_size_m,
                spec.origin_m.y + 0.50f * static_cast<float>(spec.height) * spec.cell_size_m
            },
            .radius_m = 30.0f,
            .time_s = 0.0
        }
    });

    engine.advanceTo(240.0);
    return {engine.summary(), engine.buildFrameDelta(false)};
}

} // namespace

WF_TEST(engine_terrain_wind_correction_increases_exposed_spread) {
    const auto baseline = runTerrainScenario(0.55f, false);
    const auto corrected = runTerrainScenario(0.55f, true);

    WF_ASSERT(corrected.frame.active_bounds_m.valid);
    WF_ASSERT(baseline.frame.active_bounds_m.valid);
    WF_ASSERT(corrected.frame.active_bounds_m.max.x > baseline.frame.active_bounds_m.max.x);
    WF_ASSERT(corrected.summary.burned_area_acres > baseline.summary.burned_area_acres);
}

WF_TEST(engine_terrain_wind_correction_reduces_lee_spread) {
    const auto baseline = runTerrainScenario(-0.55f, false);
    const auto corrected = runTerrainScenario(-0.55f, true);

    WF_ASSERT(corrected.frame.active_bounds_m.valid);
    WF_ASSERT(baseline.frame.active_bounds_m.valid);
    WF_ASSERT(corrected.frame.active_bounds_m.max.x < baseline.frame.active_bounds_m.max.x);
    WF_ASSERT(corrected.summary.burned_area_acres < baseline.summary.burned_area_acres);
}
