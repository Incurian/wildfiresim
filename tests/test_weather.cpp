#include "test_harness.hpp"

#include "wf/weather.hpp"

namespace {

wf::Grid2D<float> makeField(float value) {
    return wf::Grid2D<float>(2, 1, 30.0f, value);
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
