#include "test_harness.hpp"

#include "wf/engine.hpp"

#include "wf_fixture_builders.hpp"

#include <limits>

namespace {

bool touchesPositivePhi(const wf::DynamicFields& dynamic, std::size_t x, std::size_t y) {
    return
        dynamic.phi[dynamic.phi.indexClamped(static_cast<int>(x) - 1, static_cast<int>(y))] > 0.0f ||
        dynamic.phi[dynamic.phi.indexClamped(static_cast<int>(x) + 1, static_cast<int>(y))] > 0.0f ||
        dynamic.phi[dynamic.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) - 1)] > 0.0f ||
        dynamic.phi[dynamic.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) + 1)] > 0.0f;
}

wf::WildfireEngine makeEngineForFrontWork() {
    const auto landscape = wf::fixtures::makeSyntheticLandscape(96, 96, 20.0f);
    const auto spec = landscape.fuel_model_id.spec();

    auto config = wf::fixtures::makeBaseConfig(spec.cell_size_m, 12);
    config.enable_spotting = false;
    config.enable_crown_fire = false;
    config.stream_tile_payloads = false;
    config.max_dt_s = 2.0;

    wf::WildfireEngine engine(config);
    engine.loadLandscape(landscape);
    engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
    engine.setWeatherTimeline(wf::fixtures::makeSyntheticWeather(spec.width, spec.height, spec.cell_size_m));
    engine.initializeFromIgnitions({
        wf::Ignition{
            .world_position_m = {
                spec.origin_m.x + 0.28f * static_cast<float>(spec.width) * spec.cell_size_m,
                spec.origin_m.y + 0.48f * static_cast<float>(spec.height) * spec.cell_size_m
            },
            .radius_m = 40.0f,
            .time_s = 0.0
        }
    });
    return engine;
}

} // namespace

WF_TEST(engine_interior_burning_cells_continue_to_decay) {
    auto engine = makeEngineForFrontWork();
    engine.advanceTo(180.0);

    const auto& early_dynamic = engine.dynamicFields();
    std::size_t tracked_idx = std::numeric_limits<std::size_t>::max();
    float early_burn_fraction = 0.0f;
    float early_intensity_kwpm = 0.0f;

    for (std::size_t idx = 0; idx < early_dynamic.phi.size(); ++idx) {
        if (early_dynamic.cell_state[idx] != static_cast<std::uint8_t>(wf::CellState::Burning)) {
            continue;
        }

        const std::size_t x = idx % early_dynamic.phi.width();
        const std::size_t y = idx / early_dynamic.phi.width();
        if (touchesPositivePhi(early_dynamic, x, y)) {
            continue;
        }

        tracked_idx = idx;
        early_burn_fraction = early_dynamic.burn_fraction[idx];
        early_intensity_kwpm = early_dynamic.fireline_intensity_kwpm[idx];
        break;
    }

    WF_ASSERT(tracked_idx != std::numeric_limits<std::size_t>::max());

    engine.advanceTo(260.0);

    const auto& late_dynamic = engine.dynamicFields();
    WF_ASSERT(late_dynamic.burn_fraction[tracked_idx] > early_burn_fraction);
    WF_ASSERT(late_dynamic.fireline_intensity_kwpm[tracked_idx] <= early_intensity_kwpm + 1.0e-4f);
    WF_ASSERT(late_dynamic.cell_state[tracked_idx] != static_cast<std::uint8_t>(wf::CellState::Unburned));
}
