#include "test_harness.hpp"

#include "wf/engine.hpp"

#include "wf_fixture_builders.hpp"

WF_TEST(engine_advances_fixture_and_applies_commands) {
    const auto landscape = wf::fixtures::makeSyntheticLandscape(96, 96, 20.0f);
    const auto spec = landscape.fuel_model_id.spec();

    auto config = wf::fixtures::makeBaseConfig(20.0f, 24);
    config.enable_spotting = false;

    wf::WildfireEngine engine(config);
    engine.loadLandscape(landscape);
    engine.loadFuelCatalog(wf::FuelCatalog::makeApproximateFBFM40Catalog());
    engine.setWeatherTimeline(wf::fixtures::makeSyntheticWeather(spec.width, spec.height, spec.cell_size_m));
    engine.initializeFromIgnitions(wf::fixtures::makeInitialIgnitions(spec));
    for (const auto& command : wf::fixtures::makeInterventionSchedule(spec)) {
        engine.submit(command);
    }

    engine.advanceTo(720.0);

    const auto summary = engine.summary();
    WF_ASSERT(summary.burned_area_acres > 0.0f);
    WF_ASSERT(summary.burned_cell_count > 0);
    WF_ASSERT_EQ(static_cast<std::size_t>(0), summary.queued_command_count);

    const auto frame = engine.buildFrameDelta(false);
    WF_ASSERT(!frame.front_samples.empty());
    WF_ASSERT(frame.applied_commands.size() >= 4);
}
