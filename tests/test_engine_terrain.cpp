#include "test_harness.hpp"

#include "wf/engine.hpp"

WF_TEST(terrain_wind_factor_boosts_windward_and_reduces_lee_exposure) {
    wf::EngineConfig config;
    config.enable_terrain_wind_correction = true;
    config.terrain_wind_effect_scale = 0.35f;

    const float windward = wf::computeTerrainWindFactor(config, {7.0f, 0.0f}, {0.55f, 0.0f});
    const float lee = wf::computeTerrainWindFactor(config, {7.0f, 0.0f}, {-0.55f, 0.0f});

    WF_ASSERT(windward > 1.0f);
    WF_ASSERT(lee < 1.0f);
    WF_ASSERT(windward > lee);
}

WF_TEST(terrain_wind_factor_respects_disable_and_bounds) {
    wf::EngineConfig config;
    config.enable_terrain_wind_correction = false;
    config.terrain_wind_effect_scale = 0.35f;

    WF_ASSERT_NEAR(1.0f, wf::computeTerrainWindFactor(config, {8.0f, 0.0f}, {0.60f, 0.0f}), 1.0e-6f);

    config.enable_terrain_wind_correction = true;
    config.terrain_wind_effect_scale = 0.0f;
    WF_ASSERT_NEAR(1.0f, wf::computeTerrainWindFactor(config, {8.0f, 0.0f}, {0.60f, 0.0f}), 1.0e-6f);

    config.terrain_wind_effect_scale = 0.80f;
    WF_ASSERT_NEAR(1.35f, wf::computeTerrainWindFactor(config, {12.0f, 0.0f}, {2.00f, 0.0f}), 1.0e-6f);
    WF_ASSERT_NEAR(0.70f, wf::computeTerrainWindFactor(config, {12.0f, 0.0f}, {-2.00f, 0.0f}), 1.0e-6f);
    WF_ASSERT_NEAR(1.0f, wf::computeTerrainWindFactor(config, {0.0f, 0.0f}, {0.60f, 0.0f}), 1.0e-6f);
    WF_ASSERT_NEAR(1.0f, wf::computeTerrainWindFactor(config, {8.0f, 0.0f}, {0.01f, 0.0f}), 1.0e-6f);
}
