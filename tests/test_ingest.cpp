#include "test_harness.hpp"

#include "wf/engine.hpp"
#include "wf/fuel.hpp"
#include "wf/ingest.hpp"

#include <cmath>
#include <filesystem>
#include <stdexcept>

namespace {

std::filesystem::path fixturePath(const char* leaf_name) {
    return std::filesystem::path(WF_SOURCE_DIR) / "data" / "fixtures" / "ingest_sample" / leaf_name;
}

wf::Vec2f findFirstBurnableCellCenter(const wf::LandscapeStatic& landscape) {
    for (std::size_t y = 0; y < landscape.burnable_mask.height(); ++y) {
        for (std::size_t x = 0; x < landscape.burnable_mask.width(); ++x) {
            if (landscape.burnable_mask.at(x, y) != 0U) {
                return landscape.burnable_mask.cellCenter(x, y);
            }
        }
    }

    throw std::runtime_error("expected at least one burnable cell in ingest fixture");
}

} // namespace

WF_TEST(ingest_loads_direct_manifest_and_scales_layers) {
    const wf::LandscapeStatic landscape = wf::loadLandscapeFromManifestPath(fixturePath("landscape_direct.manifest"));

    const auto spec = landscape.fuel_model_id.spec();
    WF_ASSERT_EQ(static_cast<std::size_t>(4), spec.width);
    WF_ASSERT_EQ(static_cast<std::size_t>(3), spec.height);
    WF_ASSERT_NEAR(30.0f, spec.cell_size_m, 1.0e-5f);
    WF_ASSERT_NEAR(100.0f, spec.origin_m.x, 1.0e-5f);
    WF_ASSERT_NEAR(200.0f, spec.origin_m.y, 1.0e-5f);

    WF_ASSERT_EQ(101, landscape.fuel_model_id.at(0, 0));
    WF_ASSERT_EQ(99, landscape.fuel_model_id.at(1, 0));
    WF_ASSERT_EQ(99, landscape.fuel_model_id.at(2, 1));
    WF_ASSERT_EQ(0, landscape.fuel_model_id.at(3, 0));

    WF_ASSERT_NEAR(1000.0f, landscape.elevation_m.at(0, 0), 1.0e-5f);
    WF_ASSERT_NEAR(3.5f, landscape.canopy_base_height_m.at(1, 1), 1.0e-5f);
    WF_ASSERT_NEAR(0.015f, landscape.canopy_bulk_density.at(2, 0), 1.0e-5f);
    WF_ASSERT_NEAR(1.0f, landscape.canopy_cover.at(3, 1), 1.0e-5f);

    WF_ASSERT_NEAR(0.1f, landscape.slope_x.at(0, 0), 1.0e-5f);
    WF_ASSERT_NEAR(0.05f, landscape.slope_y.at(0, 0), 1.0e-5f);
    WF_ASSERT_NEAR(0.3f, landscape.slope_x.at(0, 2), 1.0e-5f);
    WF_ASSERT_NEAR(-0.05f, landscape.slope_y.at(0, 2), 1.0e-5f);

    WF_ASSERT_EQ(1, static_cast<int>(landscape.burnable_mask.at(0, 0)));
    WF_ASSERT_EQ(0, static_cast<int>(landscape.burnable_mask.at(1, 0)));
    WF_ASSERT_EQ(0, static_cast<int>(landscape.burnable_mask.at(2, 1)));
    WF_ASSERT_EQ(0, static_cast<int>(landscape.burnable_mask.at(3, 0)));
}

WF_TEST(ingest_loads_slope_aspect_manifest_and_applies_explicit_mask) {
    const wf::LandscapeStatic landscape = wf::loadLandscapeFromManifestPath(fixturePath("landscape_slope_aspect.manifest"));

    const float tan10 = std::tan(10.0f * 3.14159265359f / 180.0f);
    WF_ASSERT_NEAR(-tan10, landscape.slope_x.at(0, 0), 1.0e-5f);
    WF_ASSERT_NEAR(0.0f, landscape.slope_y.at(0, 0), 1.0e-5f);

    WF_ASSERT_EQ(0, static_cast<int>(landscape.burnable_mask.at(1, 2)));
    WF_ASSERT_EQ(0, static_cast<int>(landscape.burnable_mask.at(2, 1)));
    WF_ASSERT_EQ(0, static_cast<int>(landscape.burnable_mask.at(3, 0)));
    WF_ASSERT_EQ(1, static_cast<int>(landscape.burnable_mask.at(0, 0)));
}

WF_TEST(ingest_derives_slope_from_elevation_plane) {
    const wf::LandscapeStatic landscape = wf::loadLandscapeFromManifestPath(fixturePath("landscape_derive_slope.manifest"));

    WF_ASSERT_NEAR(1.0f, landscape.slope_x.at(0, 0), 1.0e-5f);
    WF_ASSERT_NEAR(1.0f, landscape.slope_x.at(1, 1), 1.0e-5f);
    WF_ASSERT_NEAR(2.0f, landscape.slope_y.at(0, 0), 1.0e-5f);
    WF_ASSERT_NEAR(2.0f, landscape.slope_y.at(1, 1), 1.0e-5f);
}

WF_TEST(weather_csv_ingest_interpolates_scalar_timeline) {
    const wf::LandscapeStatic landscape = wf::loadLandscapeFromManifestPath(fixturePath("landscape_direct.manifest"));
    const wf::WeatherTimeline timeline = wf::loadWeatherTimelineFromCsv(
        fixturePath("weather.csv"),
        landscape.fuel_model_id.spec());

    const wf::WeatherSample midpoint = timeline.sample(0, 300.0);
    WF_ASSERT_NEAR(4.0f, midpoint.wind_mps.x, 1.0e-5f);
    WF_ASSERT_NEAR(2.0f, midpoint.wind_mps.y, 1.0e-5f);
    WF_ASSERT_NEAR(25.0f, midpoint.temp_c, 1.0e-5f);
    WF_ASSERT_NEAR(40.0f, midpoint.rh_pct, 1.0e-5f);
    WF_ASSERT_NEAR(0.25f, midpoint.precip_mmph, 1.0e-5f);

    const wf::WeatherSample final = timeline.sample(3, 2, 1500.0);
    WF_ASSERT_NEAR(4.0f, final.wind_mps.x, 1.0e-5f);
    WF_ASSERT_NEAR(0.0f, final.wind_mps.y, 1.0e-5f);
    WF_ASSERT_NEAR(25.0f, final.temp_c, 1.0e-5f);
    WF_ASSERT_NEAR(40.0f, final.rh_pct, 1.0e-5f);
    WF_ASSERT_NEAR(0.0f, final.precip_mmph, 1.0e-5f);
}

WF_TEST(weather_manifest_ingest_interpolates_gridded_timeline) {
    const wf::LandscapeStatic landscape = wf::loadLandscapeFromManifestPath(fixturePath("landscape_direct.manifest"));
    const wf::WeatherTimeline timeline = wf::loadWeatherTimelineFromManifestPath(
        fixturePath("weather_gridded.manifest"),
        landscape.fuel_model_id.spec());

    const wf::WeatherSample midpoint = timeline.sample(2, 1, 300.0);
    WF_ASSERT_NEAR(6.0f, midpoint.wind_mps.x, 1.0e-5f);
    WF_ASSERT_NEAR(1.0f, midpoint.wind_mps.y, 1.0e-5f);
    WF_ASSERT_NEAR(24.0f, midpoint.temp_c, 1.0e-5f);
    WF_ASSERT_NEAR(40.0f, midpoint.rh_pct, 1.0e-5f);
    WF_ASSERT_NEAR(0.2f, midpoint.precip_mmph, 1.0e-5f);

    const wf::WeatherSample final = timeline.sample(0, 0, 900.0);
    WF_ASSERT_NEAR(5.0f, final.wind_mps.x, 1.0e-5f);
    WF_ASSERT_NEAR(0.5f, final.wind_mps.y, 1.0e-5f);
    WF_ASSERT_NEAR(23.0f, final.temp_c, 1.0e-5f);
    WF_ASSERT_NEAR(45.0f, final.rh_pct, 1.0e-5f);
    WF_ASSERT_NEAR(0.1f, final.precip_mmph, 1.0e-5f);
}

WF_TEST(weather_manifest_ingest_rejects_geometry_mismatch) {
    bool threw = false;
    try {
        const wf::WorldGridSpec wrong_spec{5, 3, 30.0f, {100.0f, 200.0f}};
        static_cast<void>(wf::loadWeatherTimelineFromManifestPath(fixturePath("weather_gridded.manifest"), wrong_spec));
    } catch (const std::runtime_error&) {
        threw = true;
    }

    WF_ASSERT(threw);
}

WF_TEST(ingested_landscape_runs_engine_smoke) {
    const wf::LandscapeStatic landscape = wf::loadLandscapeFromManifestPath(fixturePath("landscape_direct.manifest"));
    const auto spec = landscape.fuel_model_id.spec();

    wf::EngineConfig config;
    config.cell_size_m = spec.cell_size_m;
    config.tile_cells = 4;
    config.active_band_m = 3.0f * spec.cell_size_m;
    config.max_dt_s = 2.0;
    config.enable_spotting = false;
    config.stream_tile_payloads = false;

    wf::WildfireEngine engine(config);
    engine.loadLandscape(landscape);
    engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
    engine.setWeatherTimeline(wf::loadWeatherTimelineFromCsv(fixturePath("weather.csv"), spec));
    engine.initializeFromIgnitions({
        wf::Ignition{findFirstBurnableCellCenter(landscape), 0.45f * spec.cell_size_m, 0.0}
    });

    engine.advanceTo(120.0);

    const auto summary = engine.summary();
    WF_ASSERT(summary.burning_cell_count > 0 || summary.burned_cell_count > 0);
    WF_ASSERT(summary.burned_area_acres > 0.0f);
}

WF_TEST(ingested_gridded_weather_runs_engine_smoke) {
    const wf::LandscapeStatic landscape = wf::loadLandscapeFromManifestPath(fixturePath("landscape_direct.manifest"));
    const auto spec = landscape.fuel_model_id.spec();

    wf::EngineConfig config;
    config.cell_size_m = spec.cell_size_m;
    config.tile_cells = 4;
    config.active_band_m = 3.0f * spec.cell_size_m;
    config.max_dt_s = 2.0;
    config.enable_spotting = false;
    config.stream_tile_payloads = false;

    wf::WildfireEngine engine(config);
    engine.loadLandscape(landscape);
    engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
    engine.setWeatherTimeline(wf::loadWeatherTimelineFromPath(fixturePath("weather_gridded.manifest"), spec));
    engine.initializeFromIgnitions({
        wf::Ignition{findFirstBurnableCellCenter(landscape), 0.45f * spec.cell_size_m, 0.0}
    });

    engine.advanceTo(120.0);

    const auto summary = engine.summary();
    WF_ASSERT(summary.burning_cell_count > 0 || summary.burned_cell_count > 0);
    WF_ASSERT(summary.burned_area_acres > 0.0f);
}
