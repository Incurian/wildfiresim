#include "test_harness.hpp"

#include "wf/engine.hpp"

WF_TEST(spotting_event_probability_is_bounded_and_monotonic) {
    wf::EngineConfig config;

    const float baseline = wf::computeSpottingEventProbability(config, 0.4f, 2200.0f, 3.0f, 0.0f);
    const float hotter = wf::computeSpottingEventProbability(config, 0.4f, 5200.0f, 3.0f, 0.0f);
    const float windier = wf::computeSpottingEventProbability(config, 0.4f, 2200.0f, 10.0f, 0.0f);
    const float crown = wf::computeSpottingEventProbability(config, 0.4f, 2200.0f, 3.0f, 0.8f);
    const float capped = wf::computeSpottingEventProbability(config, 1.5f, 20000.0f, 30.0f, 1.0f);

    WF_ASSERT(hotter > baseline);
    WF_ASSERT(windier > baseline);
    WF_ASSERT(crown > baseline);
    WF_ASSERT(capped <= config.spotting_event_probability_max);
}

WF_TEST(spotting_distance_and_angle_sigma_follow_expected_bounds) {
    wf::EngineConfig config;

    const float baseline_distance = wf::computeSpottingMeanDistanceM(config, 2200.0f, 3.0f, 0.0f);
    const float longer_distance = wf::computeSpottingMeanDistanceM(config, 6200.0f, 8.0f, 0.7f);
    const float capped_distance = wf::computeSpottingMeanDistanceM(config, 20000.0f, 30.0f, 1.0f);

    const float slow_sigma = wf::computeSpottingAngleSigmaRad(config, 1.0f);
    const float fast_sigma = wf::computeSpottingAngleSigmaRad(config, 12.0f);

    WF_ASSERT(longer_distance > baseline_distance);
    WF_ASSERT_NEAR(config.spotting_max_distance_m * config.spotting_mean_distance_fraction_of_limit, capped_distance, 1.0e-5f);
    WF_ASSERT(slow_sigma >= fast_sigma);
    WF_ASSERT(slow_sigma <= config.spotting_direction_sigma_max_rad);
    WF_ASSERT(fast_sigma >= config.spotting_direction_sigma_min_rad);
}

WF_TEST(spotting_ignition_probability_penalizes_wetness_and_moisture) {
    wf::EngineConfig config;

    const float dry = wf::computeSpottingIgnitionProbability(config, 4200.0f, 8.0f, 0.6f, 0.05f, 0.0f);
    const float wet_fuels = wf::computeSpottingIgnitionProbability(config, 4200.0f, 8.0f, 0.6f, 0.30f, 0.0f);
    const float suppressed = wf::computeSpottingIgnitionProbability(config, 4200.0f, 8.0f, 0.6f, 0.05f, 0.8f);

    WF_ASSERT(dry > wet_fuels);
    WF_ASSERT(dry > suppressed);
    WF_ASSERT(wet_fuels >= config.spotting_ignition_probability_min);
    WF_ASSERT(dry <= config.spotting_ignition_probability_max);
}
