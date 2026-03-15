#include "test_harness.hpp"

#include "wf/weather.hpp"

#include <array>

namespace {

wf::Grid2D<float> makeField(float value) {
    return wf::Grid2D<float>(2, 1, 30.0f, value);
}

wf::Grid2D<float> makeField(std::size_t width, float value) {
    return wf::Grid2D<float>(width, 1, 30.0f, value);
}

} // namespace

WF_TEST(weather_timeline_interpolates_midpoint_values) {
    wf::WeatherKeyframe a;
    a.time_s = 0.0;
    a.wind_u_mps = makeField(2.0f);
    a.wind_v_mps = makeField(4.0f);
    a.temp_c = makeField(20.0f);
    a.rh_pct = makeField(30.0f);
    a.precip_mmph = makeField(0.0f);

    wf::WeatherKeyframe b;
    b.time_s = 10.0;
    b.wind_u_mps = makeField(6.0f);
    b.wind_v_mps = makeField(8.0f);
    b.temp_c = makeField(40.0f);
    b.rh_pct = makeField(50.0f);
    b.precip_mmph = makeField(2.0f);

    wf::WeatherTimeline timeline;
    timeline.setFrames({a, b});
    const wf::WeatherSample sample = timeline.sample(0, 5.0);

    WF_ASSERT_NEAR(4.0f, sample.wind_mps.x, 1.0e-5f);
    WF_ASSERT_NEAR(6.0f, sample.wind_mps.y, 1.0e-5f);
    WF_ASSERT_NEAR(30.0f, sample.temp_c, 1.0e-5f);
    WF_ASSERT_NEAR(40.0f, sample.rh_pct, 1.0e-5f);
    WF_ASSERT_NEAR(1.0f, sample.precip_mmph, 1.0e-5f);
}

WF_TEST(moisture_update_responds_to_rain) {
    const wf::WorldGridSpec spec{2, 1, 30.0f, {}};
    wf::FuelMoistureFields fields;
    wf::initializeMoistureFields(fields, spec);

    wf::WeatherKeyframe rain;
    rain.time_s = 0.0;
    rain.wind_u_mps = makeField(3.0f);
    rain.wind_v_mps = makeField(1.0f);
    rain.temp_c = makeField(24.0f);
    rain.rh_pct = makeField(70.0f);
    rain.precip_mmph = makeField(12.0f);

    wf::WeatherTimeline timeline;
    timeline.setFrames({rain});
    const float before = fields.dead_1h[0];
    wf::updateMoistureFields(fields, timeline, 0.0, 3600.0);
    WF_ASSERT(fields.dead_1h[0] > before);
}

WF_TEST(moisture_subset_catch_up_matches_repeated_full_grid_cadence) {
    const wf::WorldGridSpec spec{3, 1, 30.0f, {}};

    wf::FuelMoistureFields expected;
    wf::FuelMoistureFields subset;
    wf::initializeMoistureFields(expected, spec);
    wf::initializeMoistureFields(subset, spec);

    wf::Grid2D<double> last_update_time_s(spec.width, spec.height, spec.cell_size_m, 0.0, spec.origin_m);

    std::vector<wf::WeatherKeyframe> frames;

    wf::WeatherKeyframe a;
    a.time_s = 0.0;
    a.wind_u_mps = makeField(spec.width, 4.0f);
    a.wind_v_mps = makeField(spec.width, 1.0f);
    a.temp_c = makeField(spec.width, 29.0f);
    a.rh_pct = makeField(spec.width, 24.0f);
    a.precip_mmph = makeField(spec.width, 0.0f);
    frames.push_back(a);

    wf::WeatherKeyframe b;
    b.time_s = 300.0;
    b.wind_u_mps = makeField(spec.width, 6.0f);
    b.wind_v_mps = makeField(spec.width, 1.5f);
    b.temp_c = makeField(spec.width, 33.0f);
    b.rh_pct = makeField(spec.width, 18.0f);
    b.precip_mmph = makeField(spec.width, 0.0f);
    frames.push_back(b);

    wf::WeatherKeyframe c;
    c.time_s = 600.0;
    c.wind_u_mps = makeField(spec.width, 3.0f);
    c.wind_v_mps = makeField(spec.width, 2.0f);
    c.temp_c = makeField(spec.width, 24.0f);
    c.rh_pct = makeField(spec.width, 68.0f);
    c.precip_mmph = makeField(spec.width, 5.0f);
    frames.push_back(c);

    wf::WeatherTimeline timeline;
    timeline.setFrames(std::move(frames));

    wf::updateMoistureFields(expected, timeline, 0.0, 300.0);
    wf::updateMoistureFields(expected, timeline, 300.0, 300.0);
    wf::updateMoistureFields(expected, timeline, 600.0, 240.0);

    const std::array<std::size_t, 1> always_active{{0}};
    const std::array<std::size_t, 1> delayed{{1}};

    wf::catchUpMoistureFields(subset, last_update_time_s, timeline, 300.0, 300.0, always_active);
    wf::catchUpMoistureFields(subset, last_update_time_s, timeline, 600.0, 300.0, always_active);
    wf::catchUpMoistureFields(subset, last_update_time_s, timeline, 840.0, 300.0, always_active);
    wf::catchUpMoistureFields(subset, last_update_time_s, timeline, 840.0, 300.0, delayed);

    WF_ASSERT_NEAR(expected.dead_1h[0], subset.dead_1h[0], 1.0e-5f);
    WF_ASSERT_NEAR(expected.dead_10h[0], subset.dead_10h[0], 1.0e-5f);
    WF_ASSERT_NEAR(expected.live_herb[0], subset.live_herb[0], 1.0e-5f);
    WF_ASSERT_NEAR(expected.live_woody[0], subset.live_woody[0], 1.0e-5f);

    WF_ASSERT_NEAR(expected.dead_1h[1], subset.dead_1h[1], 1.0e-5f);
    WF_ASSERT_NEAR(expected.dead_10h[1], subset.dead_10h[1], 1.0e-5f);
    WF_ASSERT_NEAR(expected.live_herb[1], subset.live_herb[1], 1.0e-5f);
    WF_ASSERT_NEAR(expected.live_woody[1], subset.live_woody[1], 1.0e-5f);

    WF_ASSERT_NEAR(0.0, last_update_time_s[2], 1.0e-9);
    WF_ASSERT_NEAR(840.0, last_update_time_s[0], 1.0e-9);
    WF_ASSERT_NEAR(840.0, last_update_time_s[1], 1.0e-9);
}
