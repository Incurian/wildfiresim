#include "test_harness.hpp"

#include "wf/engine.hpp"

#include "wf_fixture_builders.hpp"

#include <cmath>

WF_TEST(engine_sparse_overlay_decay_preserves_decay_and_persistence_semantics) {
    auto landscape = wf::fixtures::makeSyntheticLandscape(64, 64, 20.0f);
    const auto spec = landscape.fuel_model_id.spec();

    auto config = wf::fixtures::makeBaseConfig(spec.cell_size_m, 8);
    config.enable_spotting = false;
    config.enable_crown_fire = false;
    config.stream_tile_payloads = false;
    config.max_dt_s = 4.0;

    wf::WildfireEngine engine(config);
    engine.loadLandscape(std::move(landscape));
    engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
    engine.initializeEmpty();

    const std::size_t x = 20;
    const std::size_t y = 24;
    const auto center = engine.dynamicFields().phi.cellCenter(x, y);
    const float span = 3.0f * spec.cell_size_m;
    const wf::Polyline line{{{center.x - span, center.y}, {center.x + span, center.y}}, 2.0f * spec.cell_size_m};

    engine.submit(wf::RetardantDropCommand{
        .apply_time_s = 0.0,
        .track = line,
        .coverage_level = 0.8f,
        .decay_half_life_s = 20.0f,
        .label = "test-retardant"
    });
    engine.submit(wf::HoseLineCommand{
        .apply_time_s = 0.0,
        .line = line,
        .water_load = 1.0f,
        .decay_half_life_s = 10.0f,
        .label = "test-water"
    });
    engine.submit(wf::DozerLineCommand{
        .apply_time_s = 0.0,
        .line = line,
        .barrier_strength = 0.9f,
        .effectiveness_decay_s = 0.0f,
        .label = "test-barrier"
    });

    engine.advanceTo(10.0);

    const auto& dynamic = engine.dynamicFields();
    const auto idx = dynamic.phi.index(x, y);
    const auto untouched_idx = dynamic.phi.index(x, y + 6);
    const float ln2 = std::log(2.0f);
    const float expected_retardant = 0.8f * std::exp(-ln2 * 10.0f / 20.0f);
    const float expected_water = 1.0f * std::exp(-ln2 * 10.0f / 10.0f);

    WF_ASSERT_NEAR(expected_retardant, dynamic.retardant_load[idx], 1.0e-3f);
    WF_ASSERT_NEAR(expected_water, dynamic.water_load[idx], 1.0e-3f);
    WF_ASSERT_NEAR(0.9f, dynamic.barrier_strength[idx], 1.0e-5f);
    WF_ASSERT_NEAR(0.0f, dynamic.retardant_load[untouched_idx], 1.0e-6f);
    WF_ASSERT_NEAR(0.0f, dynamic.water_load[untouched_idx], 1.0e-6f);
    WF_ASSERT_NEAR(0.0f, dynamic.barrier_strength[untouched_idx], 1.0e-6f);

    engine.advanceTo(260.0);

    const auto& late_dynamic = engine.dynamicFields();
    WF_ASSERT_NEAR(0.0f, late_dynamic.retardant_load[idx], 1.0e-6f);
    WF_ASSERT_NEAR(0.0f, late_dynamic.water_load[idx], 1.0e-6f);
    WF_ASSERT_NEAR(0.9f, late_dynamic.barrier_strength[idx], 1.0e-5f);
}
