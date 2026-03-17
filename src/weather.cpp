#include "wf/weather.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace wf {

namespace {

float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

WeatherSample interpolateSample(
    const WeatherKeyframe& a,
    const WeatherKeyframe& b,
    std::size_t idx,
    float t) {
    WeatherSample s;
    s.wind_mps.x = lerp(a.wind_u_mps[idx], b.wind_u_mps[idx], t);
    s.wind_mps.y = lerp(a.wind_v_mps[idx], b.wind_v_mps[idx], t);
    s.temp_c = lerp(a.temp_c[idx], b.temp_c[idx], t);
    s.rh_pct = lerp(a.rh_pct[idx], b.rh_pct[idx], t);
    s.precip_mmph = lerp(a.precip_mmph[idx], b.precip_mmph[idx], t);
    return s;
}

float equilibriumMoisturePercentWetting(float temp_c, float rh_pct) {
    const float rh = std::clamp(rh_pct, 0.0f, 100.0f);
        return 0.618f * std::pow(std::max(1.0f, rh), 0.753f)
        + 10.0f * std::exp((rh - 100.0f) / 10.0f)
        + 0.18f * (21.1f - temp_c) * (1.0f - std::exp(-0.115f * rh));
}

float equilibriumMoisturePercentDrying(float temp_c, float rh_pct) {
    const float rh = std::clamp(rh_pct, 0.0f, 100.0f);
        return 0.942f * std::pow(std::max(1.0f, rh), 0.679f)
        + 11.0f * std::exp((rh - 100.0f) / 10.0f)
        + 0.18f * (21.1f - temp_c) * (1.0f - std::exp(-0.115f * rh));
}

float relaxTimeLag(float current, float equilibrium, float tau_h, float dt_h) {
    const float k = 1.0f - std::exp(-dt_h / std::max(0.01f, tau_h));
    return current + (equilibrium - current) * k;
}

float applyRainWettings(float current, float rain_mm, float strength, float saturation) {
    if (rain_mm <= 0.0f) {
        return current;
    }
    const float headroom = std::max(0.0f, saturation - current);
    const float gain = headroom * (1.0f - std::exp(-rain_mm * strength));
    return current + gain;
}

void updateMoistureCell(
    FuelMoistureFields& fields,
    const WeatherTimeline& weather,
    std::size_t idx,
    double time_s,
    double dt_s) {
    const float dt_h = static_cast<float>(dt_s / 3600.0);
    const auto sample = weather.sample(idx, time_s);
    const float wet_emc = 0.01f * std::clamp(equilibriumMoisturePercentWetting(sample.temp_c, sample.rh_pct), 1.0f, 60.0f);
    const float dry_emc = 0.01f * std::clamp(equilibriumMoisturePercentDrying(sample.temp_c, sample.rh_pct), 1.0f, 60.0f);
    const float rain_mm = std::max(0.0f, sample.precip_mmph) * dt_h;

    auto relax_component = [&](float current, float tau_h, float rain_strength, float saturation) {
        const float target = current < wet_emc ? wet_emc : dry_emc;
        float next = relaxTimeLag(current, target, tau_h, dt_h);
        next = applyRainWettings(next, rain_mm, rain_strength, saturation);
        return next;
    };

    fields.dead_1h[idx] = std::clamp(relax_component(fields.dead_1h[idx], 1.0f, 1.15f, 2.50f), 0.01f, 2.50f);
    fields.dead_10h[idx] = std::clamp(relax_component(fields.dead_10h[idx], 10.0f, 0.40f, 2.00f), 0.02f, 2.00f);
    fields.dead_100h[idx] = std::clamp(relax_component(fields.dead_100h[idx], 100.0f, 0.12f, 1.60f), 0.03f, 1.60f);

    const float drought = std::clamp((0.12f - fields.dead_10h[idx]) / 0.10f, 0.0f, 1.0f);
    const float live_herb_target = std::clamp(1.20f - 0.85f * drought + 0.10f * (sample.rh_pct / 100.0f), 0.30f, 1.40f);
    const float live_woody_target = std::clamp(1.30f - 0.45f * drought + 0.08f * (sample.rh_pct / 100.0f), 0.55f, 1.60f);

    // Live fuels get the same rain/timelag pulse first, then drift toward a slower drought equilibrium.
    fields.live_herb[idx] = std::clamp(relax_component(fields.live_herb[idx], 96.0f, 0.08f, 2.50f), 0.25f, 2.50f);
    fields.live_woody[idx] = std::clamp(relax_component(fields.live_woody[idx], 240.0f, 0.04f, 2.80f), 0.45f, 2.80f);

    fields.live_herb[idx] = relaxTimeLag(fields.live_herb[idx], live_herb_target, 96.0f, dt_h);
    fields.live_woody[idx] = relaxTimeLag(fields.live_woody[idx], live_woody_target, 240.0f, dt_h);
}

template <typename IndexRange>
void updateMoistureRange(
    FuelMoistureFields& fields,
    const WeatherTimeline& weather,
    double time_s,
    double dt_s,
    const IndexRange& indices) {
    for (const auto idx : indices) {
        updateMoistureCell(fields, weather, static_cast<std::size_t>(idx), time_s, dt_s);
    }
}

void catchUpMoistureCell(
    FuelMoistureFields& fields,
    Grid2D<double>& last_update_time_s,
    const WeatherTimeline& weather,
    std::size_t idx,
    double target_time_s,
    double max_step_s) {
    double t = last_update_time_s[idx];
    if (target_time_s <= t + 1.0e-9) {
        return;
    }

    const double step_limit_s = std::max(max_step_s, 1.0e-6);
    while (t + 1.0e-9 < target_time_s) {
        const double step_s = std::min(step_limit_s, target_time_s - t);
        updateMoistureCell(fields, weather, idx, t, step_s);
        t += step_s;
    }
    last_update_time_s[idx] = target_time_s;
}

} // namespace

void WeatherTimeline::setFrames(std::vector<WeatherKeyframe> frames) {
    if (frames.empty()) {
        frames_.clear();
        return;
    }

    const auto spec = frames.front().wind_u_mps.spec();
    for (const auto& frame : frames) {
        requireSameGeometry(frame.wind_u_mps, spec, "weather.wind_u");
        requireSameGeometry(frame.wind_v_mps, spec, "weather.wind_v");
        requireSameGeometry(frame.temp_c, spec, "weather.temp");
        requireSameGeometry(frame.rh_pct, spec, "weather.rh");
        requireSameGeometry(frame.precip_mmph, spec, "weather.precip");
    }

    std::sort(frames.begin(), frames.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.time_s < rhs.time_s;
    });
    frames_ = std::move(frames);
}

WeatherSample WeatherTimeline::sample(std::size_t idx, double time_s) const {
    if (frames_.empty()) {
        return {};
    }
    if (frames_.size() == 1 || time_s <= frames_.front().time_s) {
        return WeatherSample{
            Vec2f{frames_.front().wind_u_mps[idx], frames_.front().wind_v_mps[idx]},
            frames_.front().temp_c[idx],
            frames_.front().rh_pct[idx],
            frames_.front().precip_mmph[idx]
        };
    }
    if (time_s >= frames_.back().time_s) {
        return WeatherSample{
            Vec2f{frames_.back().wind_u_mps[idx], frames_.back().wind_v_mps[idx]},
            frames_.back().temp_c[idx],
            frames_.back().rh_pct[idx],
            frames_.back().precip_mmph[idx]
        };
    }

    auto upper = std::lower_bound(frames_.begin(), frames_.end(), time_s, [](const auto& frame, double t) {
        return frame.time_s < t;
    });
    const auto lower = upper - 1;
    const double span = upper->time_s - lower->time_s;
    const float t = static_cast<float>((time_s - lower->time_s) / std::max(1.0e-6, span));
    return interpolateSample(*lower, *upper, idx, t);
}

WeatherSample WeatherTimeline::sample(std::size_t x, std::size_t y, double time_s) const {
    if (frames_.empty()) {
        return {};
    }
    return sample(frames_.front().wind_u_mps.index(x, y), time_s);
}

void initializeMoistureFields(FuelMoistureFields& fields, const WorldGridSpec& spec) {
    fields.dead_1h = Grid2D<float>(spec.width, spec.height, spec.cell_size_m, 0.05f, spec.origin_m);
    fields.dead_10h = Grid2D<float>(spec.width, spec.height, spec.cell_size_m, 0.07f, spec.origin_m);
    fields.dead_100h = Grid2D<float>(spec.width, spec.height, spec.cell_size_m, 0.09f, spec.origin_m);
    fields.live_herb = Grid2D<float>(spec.width, spec.height, spec.cell_size_m, 0.60f, spec.origin_m);
    fields.live_woody = Grid2D<float>(spec.width, spec.height, spec.cell_size_m, 0.90f, spec.origin_m);
}

void updateMoistureFields(
    FuelMoistureFields& fields,
    const WeatherTimeline& weather,
    double time_s,
    double dt_s) {
    if (fields.dead_1h.empty()) {
        return;
    }

#ifdef WF_HAS_OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (long long idx = 0; idx < static_cast<long long>(fields.dead_1h.size()); ++idx) {
        updateMoistureCell(fields, weather, static_cast<std::size_t>(idx), time_s, dt_s);
    }
}

void updateMoistureFieldsSubset(
    FuelMoistureFields& fields,
    const WeatherTimeline& weather,
    double time_s,
    double dt_s,
    std::span<const std::size_t> indices) {
    if (fields.dead_1h.empty() || indices.empty()) {
        return;
    }
    updateMoistureRange(fields, weather, time_s, dt_s, indices);
}

void catchUpMoistureFields(
    FuelMoistureFields& fields,
    Grid2D<double>& last_update_time_s,
    const WeatherTimeline& weather,
    double target_time_s,
    double max_step_s) {
    if (fields.dead_1h.empty()) {
        return;
    }
    requireSameGeometry(last_update_time_s, fields.dead_1h.spec(), "moisture.last_update_time_s");
    for (std::size_t idx = 0; idx < fields.dead_1h.size(); ++idx) {
        catchUpMoistureCell(fields, last_update_time_s, weather, idx, target_time_s, max_step_s);
    }
}

void catchUpMoistureFields(
    FuelMoistureFields& fields,
    Grid2D<double>& last_update_time_s,
    const WeatherTimeline& weather,
    double target_time_s,
    double max_step_s,
    std::span<const std::size_t> indices) {
    if (fields.dead_1h.empty() || indices.empty()) {
        return;
    }
    requireSameGeometry(last_update_time_s, fields.dead_1h.spec(), "moisture.last_update_time_s");
    for (const auto idx : indices) {
        catchUpMoistureCell(fields, last_update_time_s, weather, idx, target_time_s, max_step_s);
    }
}

} // namespace wf
