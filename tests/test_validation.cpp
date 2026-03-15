#include "test_harness.hpp"

#include "wf/validation.hpp"

#include "wf_fixture_builders.hpp"

namespace {

wf::WildfireEngine makeEngine(bool add_extra_ignition) {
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
    if (add_extra_ignition) {
        engine.submit(wf::IgnitePointCommand{
            .apply_time_s = 90.0,
            .center_m = {spec.origin_m.x + 0.68f * static_cast<float>(spec.width) * spec.cell_size_m,
                         spec.origin_m.y + 0.22f * static_cast<float>(spec.height) * spec.cell_size_m},
            .radius_m = 30.0f,
            .label = "extra-ignition"
        });
    }
    engine.advanceTo(360.0);
    return engine;
}

} // namespace

WF_TEST(state_digest_is_stable_for_identical_runs) {
    const auto digest_a = wf::computeStateDigest(makeEngine(false));
    const auto digest_b = wf::computeStateDigest(makeEngine(false));
    WF_ASSERT_EQ(digest_a.value, digest_b.value);
}

WF_TEST(state_digest_changes_when_inputs_change) {
    const auto digest_a = wf::computeStateDigest(makeEngine(false));
    const auto digest_b = wf::computeStateDigest(makeEngine(true));
    WF_ASSERT(digest_a.value != digest_b.value);
}

WF_TEST(benchmark_metrics_format_includes_scenario_and_digest) {
    const wf::BenchmarkMetrics metrics{
        .scenario_name = "small_smoke",
        .wall_time_ms = 12.5,
        .summary = wf::SnapshotSummary{.sim_time_s = 240.0, .active_tile_count = 3, .burning_cell_count = 8, .burned_cell_count = 12, .burned_area_acres = 1.5f, .active_fireline_length_m = 42.0f, .queued_command_count = 0},
        .front_sample_count = 16,
        .state_digest = wf::StateDigest{0x1234ABCDull}
    };
    const std::string line = wf::formatBenchmarkMetrics(metrics);
    WF_ASSERT(line.find("scenario=small_smoke") != std::string::npos);
    WF_ASSERT(line.find(wf::formatDigest(metrics.state_digest)) != std::string::npos);
}
