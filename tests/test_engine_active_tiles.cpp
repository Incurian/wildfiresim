#include "test_harness.hpp"

#include "wf/engine.hpp"

#include "wf_fixture_builders.hpp"

WF_TEST(engine_incremental_active_tile_rebuild_discovers_remote_delayed_ignition) {
    auto landscape = wf::fixtures::makeSyntheticLandscape(160, 96, 20.0f);
    const auto spec = landscape.fuel_model_id.spec();

    auto config = wf::fixtures::makeBaseConfig(spec.cell_size_m, 8);
    config.enable_spotting = false;
    config.enable_crown_fire = false;
    config.stream_tile_payloads = false;
    config.max_dt_s = 2.0;

    wf::WildfireEngine engine(config);
    engine.loadLandscape(std::move(landscape));
    engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
    engine.setWeatherTimeline(wf::fixtures::makeSyntheticWeather(spec.width, spec.height, spec.cell_size_m));
    engine.initializeFromIgnitions({
        wf::Ignition{
            .world_position_m = {
                spec.origin_m.x + 0.18f * static_cast<float>(spec.width) * spec.cell_size_m,
                spec.origin_m.y + 0.45f * static_cast<float>(spec.height) * spec.cell_size_m
            },
            .radius_m = 40.0f,
            .time_s = 0.0
        }
    });

    const wf::Vec2f remote_ignition{
        spec.origin_m.x + 0.82f * static_cast<float>(spec.width) * spec.cell_size_m,
        spec.origin_m.y + 0.58f * static_cast<float>(spec.height) * spec.cell_size_m
    };
    engine.submit(wf::IgnitePointCommand{
        .apply_time_s = 60.0,
        .center_m = remote_ignition,
        .radius_m = 40.0f,
        .label = "remote-delayed-ignite"
    });

    engine.advanceTo(85.0);

    const auto frame = engine.buildFrameDelta(false);
    bool saw_remote_front = false;
    for (const auto& sample : frame.front_samples) {
        if (sample.world_position_m.x > remote_ignition.x - 2.0f * spec.cell_size_m) {
            saw_remote_front = true;
            break;
        }
    }

    WF_ASSERT(frame.active_bounds_m.valid);
    WF_ASSERT(saw_remote_front);
}
