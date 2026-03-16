#include "test_harness.hpp"

#include "wf/engine.hpp"

#include "wf_fixture_builders.hpp"

#include <stdexcept>

namespace {

wf::Vec2f findFirstBurnableCellCenter(const wf::LandscapeStatic& landscape) {
    for (std::size_t y = 0; y < landscape.burnable_mask.height(); ++y) {
        for (std::size_t x = 0; x < landscape.burnable_mask.width(); ++x) {
            if (landscape.burnable_mask.at(x, y) != 0U) {
                return landscape.burnable_mask.cellCenter(x, y);
            }
        }
    }

    throw std::runtime_error("expected at least one burnable cell in synthetic landscape");
}

} // namespace

WF_TEST(engine_advances_fixture_and_applies_commands) {
    const auto landscape = wf::fixtures::makeSyntheticLandscape(96, 96, 20.0f);
    const auto spec = landscape.fuel_model_id.spec();

    auto config = wf::fixtures::makeBaseConfig(20.0f, 24);
    config.enable_spotting = false;

    wf::WildfireEngine engine(config);
    engine.loadLandscape(landscape);
    engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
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

    const auto replay_frame = engine.buildFrameDelta(false);
    WF_ASSERT(replay_frame.applied_commands.empty());
}

WF_TEST(engine_initialize_empty_clears_pending_commands) {
    const auto landscape = wf::fixtures::makeSyntheticLandscape(96, 96, 20.0f);
    const auto spec = landscape.fuel_model_id.spec();

    auto config = wf::fixtures::makeBaseConfig(20.0f, 24);
    config.enable_spotting = false;

    wf::WildfireEngine engine(config);
    engine.loadLandscape(landscape);
    engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
    engine.setWeatherTimeline(wf::fixtures::makeSyntheticWeather(spec.width, spec.height, spec.cell_size_m));
    engine.initializeFromIgnitions(wf::fixtures::makeInitialIgnitions(spec));
    engine.submit(wf::IgnitePointCommand{
        .apply_time_s = 180.0,
        .center_m = {
            spec.origin_m.x + 0.75f * static_cast<float>(spec.width) * spec.cell_size_m,
            spec.origin_m.y + 0.25f * static_cast<float>(spec.height) * spec.cell_size_m
        },
        .radius_m = 30.0f,
        .label = "stale-command"
    });

    WF_ASSERT_EQ(static_cast<std::size_t>(1), engine.summary().queued_command_count);

    engine.initializeEmpty();

    WF_ASSERT_EQ(static_cast<std::size_t>(0), engine.summary().queued_command_count);
    engine.advanceTo(240.0);

    const auto frame = engine.buildFrameDelta(false);
    WF_ASSERT(frame.applied_commands.empty());
    WF_ASSERT_EQ(static_cast<std::size_t>(0), engine.summary().queued_command_count);
}

WF_TEST(engine_fast_forwards_idle_time_to_future_command) {
    const auto landscape = wf::fixtures::makeSyntheticLandscape(96, 96, 20.0f);
    const auto spec = landscape.fuel_model_id.spec();

    auto config = wf::fixtures::makeBaseConfig(20.0f, 24);
    config.enable_spotting = false;
    config.enable_phase_timing = true;
    const auto future_ignition = findFirstBurnableCellCenter(landscape);

    wf::WildfireEngine engine(config);
    engine.loadLandscape(landscape);
    engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
    engine.setWeatherTimeline(wf::fixtures::makeSyntheticWeather(spec.width, spec.height, spec.cell_size_m));
    engine.initializeEmpty();
    engine.submit(wf::IgnitePointCommand{
        .apply_time_s = 120.0,
        .center_m = future_ignition,
        .radius_m = 30.0f,
        .label = "future-ignite"
    });

    engine.advanceTo(120.0);

    const auto summary = engine.summary();
    WF_ASSERT_EQ(static_cast<std::size_t>(0), summary.queued_command_count);
    WF_ASSERT(summary.burning_cell_count > 0);
    WF_ASSERT_EQ(static_cast<std::uint64_t>(0), engine.phaseTimingStats().step_count);

    const auto frame = engine.buildFrameDelta(false);
    WF_ASSERT_EQ(static_cast<std::size_t>(1), frame.applied_commands.size());
    WF_ASSERT_EQ(std::string("future-ignite"), frame.applied_commands.front().label);
}
