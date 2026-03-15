#pragma once

#include "wf/grid.hpp"

#include <cstddef>
#include <span>
#include <vector>

namespace wf {

struct WeatherSample {
    Vec2f wind_mps{};
    float temp_c = 25.0f;
    float rh_pct = 25.0f;
    float precip_mmph = 0.0f;
};

struct WeatherKeyframe {
    double time_s = 0.0;
    Grid2D<float> wind_u_mps;
    Grid2D<float> wind_v_mps;
    Grid2D<float> temp_c;
    Grid2D<float> rh_pct;
    Grid2D<float> precip_mmph;
};

class WeatherTimeline {
public:
    void setFrames(std::vector<WeatherKeyframe> frames);
    [[nodiscard]] WeatherSample sample(std::size_t idx, double time_s) const;
    [[nodiscard]] WeatherSample sample(std::size_t x, std::size_t y, double time_s) const;
    [[nodiscard]] bool empty() const { return frames_.empty(); }

private:
    std::vector<WeatherKeyframe> frames_{};
};

struct FuelMoistureFields {
    Grid2D<float> dead_1h;
    Grid2D<float> dead_10h;
    Grid2D<float> dead_100h;
    Grid2D<float> live_herb;
    Grid2D<float> live_woody;
};

void initializeMoistureFields(FuelMoistureFields& fields, const WorldGridSpec& spec);
void updateMoistureFields(FuelMoistureFields& fields, const WeatherTimeline& weather, double time_s, double dt_s);
void updateMoistureFieldsSubset(
    FuelMoistureFields& fields,
    const WeatherTimeline& weather,
    double time_s,
    double dt_s,
    std::span<const std::size_t> indices);
void catchUpMoistureFields(
    FuelMoistureFields& fields,
    Grid2D<double>& last_update_time_s,
    const WeatherTimeline& weather,
    double target_time_s,
    double max_step_s);
void catchUpMoistureFields(
    FuelMoistureFields& fields,
    Grid2D<double>& last_update_time_s,
    const WeatherTimeline& weather,
    double target_time_s,
    double max_step_s,
    std::span<const std::size_t> indices);

} // namespace wf
