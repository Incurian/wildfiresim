#include "wf/engine.hpp"

#include "wf/geometry.hpp"

#include <chrono>
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <random>
#include <stdexcept>
#include <utility>

namespace wf {

namespace {

constexpr float kHugePhi = 1.0e6f;
constexpr float kSqrt2 = 1.41421356237f;
constexpr float kLn2 = 0.69314718056f;
constexpr float kKgM2ToLbFt2 = 0.204816144f;
constexpr float kKgM3ToLbFt3 = 0.062428f;
constexpr float kMToFt = 3.2808399f;
constexpr float kFtMinToMps = 0.00508f;
constexpr float kMpsToFtMin = 196.85039f;
constexpr float kKJKgToBtuLb = 0.42992261f;
constexpr float kMpsToKmH = 3.6f;
constexpr float kPi = 3.14159265359f;
constexpr float kMaxPossibleRosMps = 24.0f;
constexpr int kMoistureHaloTiles = 1;
constexpr float kOverlayZeroThreshold = 1.0e-4f;
constexpr std::size_t kCflSamplingMinSpreadItems = 256;
constexpr std::size_t kCflSamplingStride = 2;
constexpr float kCflSamplingRosInflation = 1.10f;

struct Node {
    float dist = 0.0f;
    std::size_t idx = 0;

    bool operator>(const Node& other) const {
        return dist > other.dist;
    }
};

void validateLandscape(const LandscapeStatic& landscape) {
    const auto spec = landscape.fuel_model_id.spec();
    requireSameGeometry(landscape.elevation_m, spec, "elevation");
    requireSameGeometry(landscape.slope_x, spec, "slope_x");
    requireSameGeometry(landscape.slope_y, spec, "slope_y");
    requireSameGeometry(landscape.canopy_cover, spec, "canopy_cover");
    requireSameGeometry(landscape.canopy_base_height_m, spec, "canopy_base_height_m");
    requireSameGeometry(landscape.canopy_bulk_density, spec, "canopy_bulk_density");
    requireSameGeometry(landscape.burnable_mask, spec, "burnable_mask");
}

std::size_t tileIndex(std::size_t tx, std::size_t ty, std::size_t tiles_x) {
    return ty * tiles_x + tx;
}

float moistureDamping(float moisture_ratio) {
    const float r = std::clamp(moisture_ratio, 0.0f, 1.0f);
    const float eta = 1.0f - 2.59f * r + 5.11f * r * r - 3.52f * r * r * r;
    return std::clamp(eta, 0.0f, 1.0f);
}

float mineralDamping(float effective_mineral_content) {
    return std::clamp(0.174f * std::pow(std::max(effective_mineral_content, 1.0e-4f), -0.19f), 0.0f, 1.0f);
}

float ellipseLengthToBreadth(float effective_midflame_mph, float max_lw) {
    const float lw = 0.936f * std::exp(0.2566f * effective_midflame_mph)
        + 0.461f * std::exp(-0.1548f * effective_midflame_mph) - 0.397f;
    return std::clamp(lw, 1.0f, std::max(1.0f, max_lw));
}

float crownInitiationIntensityKwM(float canopy_base_height_m, float foliar_moisture_pct) {
    const float cbh = std::max(0.1f, canopy_base_height_m);
    const float foliar = std::max(0.0f, foliar_moisture_pct);
    return std::pow(0.01f * cbh * (460.0f + 26.0f * foliar), 1.5f);
}

float canopyAvailableLoadKgM2(const FuelModel& fuel, float canopy_cover, float canopy_bulk_density) {
    return std::max(0.0f, canopy_cover) * std::max(0.0f, canopy_bulk_density) * std::max(0.0f, fuel.crown_loading_depth_m);
}

float interpolateWindAdjustment(const FuelModel& fuel, float canopy_cover) {
    const float shelter = std::clamp(canopy_cover, 0.0f, 1.0f);
    return fuel.wind_adjustment_open * (1.0f - shelter) + fuel.wind_adjustment_sheltered * shelter;
}

} // namespace

float computeTerrainWindFactor(const EngineConfig& config, Vec2f wind_mps, Vec2f topo_slope) {
    if (!config.enable_terrain_wind_correction || config.terrain_wind_effect_scale <= 0.0f) {
        return 1.0f;
    }

    const float wind_speed_mps = wind_mps.length();
    const float tan_slope = topo_slope.length();
    if (wind_speed_mps <= kEpsilon || tan_slope <= 0.02f) {
        return 1.0f;
    }

    const Vec2f wind_dir = wind_mps / wind_speed_mps;
    const Vec2f upslope_dir = topo_slope / tan_slope;
    const float alignment = std::clamp(dot(wind_dir, upslope_dir), -1.0f, 1.0f);
    const float relief = std::clamp(tan_slope / 0.75f, 0.0f, 1.0f);
    const float factor = 1.0f + relief * alignment * config.terrain_wind_effect_scale;
    return std::clamp(factor, 0.70f, 1.35f);
}

namespace {

float spottingIntensityFactor(const EngineConfig& config, float intensity_kwpm) {
    return std::clamp(
        (intensity_kwpm - config.spotting_min_intensity_kwpm) / std::max(1.0f, config.spotting_intensity_factor_scale_kwpm),
        0.0f,
        config.spotting_intensity_factor_max);
}

float spottingWindFactor(const EngineConfig& config, float wind_speed_mps) {
    return std::clamp(
        wind_speed_mps / std::max(1.0f, config.spotting_wind_factor_scale_mps),
        0.0f,
        config.spotting_wind_factor_max);
}

} // namespace

float computeSpottingEventProbability(
    const EngineConfig& config,
    float fuel_spotting_potential,
    float intensity_kwpm,
    float wind_speed_mps,
    float crown_fraction_burned) {
    const float intensity_factor = spottingIntensityFactor(config, intensity_kwpm);
    const float wind_factor = spottingWindFactor(config, wind_speed_mps);
    return std::clamp(
        config.spotting_event_probability_base
            + config.spotting_event_probability_scale * std::max(0.0f, fuel_spotting_potential)
                * (config.spotting_event_probability_bias
                    + intensity_factor
                    + config.spotting_event_probability_wind_weight * wind_factor
                    + config.spotting_event_probability_crown_weight * std::max(0.0f, crown_fraction_burned)),
        0.0f,
        config.spotting_event_probability_max);
}

float computeSpottingMeanDistanceM(
    const EngineConfig& config,
    float intensity_kwpm,
    float wind_speed_mps,
    float crown_fraction_burned) {
    return std::clamp(
        config.spotting_mean_distance_base_m
            + config.spotting_mean_distance_intensity_coeff * std::max(0.0f, intensity_kwpm)
            + config.spotting_mean_distance_wind_coeff * std::max(0.0f, wind_speed_mps)
            + config.spotting_mean_distance_crown_coeff * std::max(0.0f, crown_fraction_burned),
        config.spotting_mean_distance_min_m,
        config.spotting_max_distance_m * config.spotting_mean_distance_fraction_of_limit);
}

float computeSpottingIgnitionProbability(
    const EngineConfig& config,
    float intensity_kwpm,
    float wind_speed_mps,
    float crown_fraction_burned,
    float ignition_moisture,
    float wetness_penalty) {
    const float intensity_factor = spottingIntensityFactor(config, intensity_kwpm);
    const float wind_factor = spottingWindFactor(config, wind_speed_mps);
    return std::clamp(
        config.spotting_ignition_probability_base
            + config.spotting_ignition_probability_intensity_weight * intensity_factor
            + config.spotting_ignition_probability_crown_weight * std::max(0.0f, crown_fraction_burned)
            + config.spotting_ignition_probability_wind_weight * wind_factor
            - config.spotting_ignition_probability_moisture_weight * std::max(0.0f, ignition_moisture)
            - std::max(0.0f, wetness_penalty),
        config.spotting_ignition_probability_min,
        config.spotting_ignition_probability_max);
}

float computeSpottingAngleSigmaRad(const EngineConfig& config, float wind_speed_mps) {
    return std::clamp(
        config.spotting_direction_sigma_coefficient / std::max(1.0f, wind_speed_mps),
        config.spotting_direction_sigma_min_rad,
        config.spotting_direction_sigma_max_rad);
}

namespace {

float estimateCuringFraction(bool dynamic_herbaceous, float live_herb_moisture) {
    if (!dynamic_herbaceous) {
        return 0.0f;
    }
    return std::clamp((1.20f - live_herb_moisture) / 0.90f, 0.0f, 0.95f);
}

Vec2f rotateVec(Vec2f v, float radians) {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

float hashUnit(std::uint64_t x) {
    const std::uint64_t h = splitmix64(x);
    return static_cast<float>((h >> 40) & 0xFFFFFFull) / static_cast<float>(0x1000000ull);
}

float approxNormal(std::uint64_t a, std::uint64_t b) {
    const float u1 = std::clamp(hashUnit(a), 1.0e-5f, 1.0f - 1.0e-5f);
    const float u2 = hashUnit(b);
    return std::sqrt(-2.0f * std::log(u1)) * std::cos(2.0f * kPi * u2);
}

bool isFiniteArrival(double t) {
    return t < kInfinityTime * 0.5;
}

template <typename Fn>
auto measurePhase(double* accum_ms, Fn&& fn) -> decltype(fn()) {
    if (accum_ms == nullptr) {
        if constexpr (std::is_void_v<decltype(fn())>) {
            fn();
            return;
        } else {
            return fn();
        }
    }

    const auto start = std::chrono::steady_clock::now();
    if constexpr (std::is_void_v<decltype(fn())>) {
        fn();
        const auto end = std::chrono::steady_clock::now();
        *accum_ms += std::chrono::duration<double, std::milli>(end - start).count();
        return;
    } else {
        auto result = fn();
        const auto end = std::chrono::steady_clock::now();
        *accum_ms += std::chrono::duration<double, std::milli>(end - start).count();
        return result;
    }
}

} // namespace

WildfireEngine::WildfireEngine(EngineConfig config)
    : config_(config),
      fuel_catalog_(FuelCatalog::makeScottBurgan40Catalog()) {}

void WildfireEngine::loadLandscape(LandscapeStatic landscape) {
    validateLandscape(landscape);
    landscape_ = std::move(landscape);
    ensureDynamicAllocated();
}

void WildfireEngine::loadFuelCatalog(FuelCatalog catalog) {
    fuel_catalog_ = std::move(catalog);
}

void WildfireEngine::setWeatherTimeline(WeatherTimeline timeline) {
    weather_timeline_ = std::move(timeline);
}

void WildfireEngine::attachRealtimeSink(std::shared_ptr<IRealtimeSink> sink) {
    realtime_sink_ = std::move(sink);
}

WorldGridSpec WildfireEngine::spec() const {
    return landscape_.fuel_model_id.spec();
}

void WildfireEngine::requireLandscapeLoaded() const {
    if (landscape_.fuel_model_id.empty()) {
        throw std::runtime_error("landscape must be loaded before simulation starts");
    }
}

void WildfireEngine::ensureDynamicAllocated() {
    requireLandscapeLoaded();
    const auto s = spec();
    dynamic_.phi = Grid2D<float>(s.width, s.height, s.cell_size_m, kHugePhi, s.origin_m);
    dynamic_.arrival_time_s = Grid2D<double>(s.width, s.height, s.cell_size_m, kInfinityTime, s.origin_m);
    dynamic_.burn_fraction = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.fireline_intensity_kwpm = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.retardant_load = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.water_load = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.barrier_strength = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.retardant_decay_lambda_ps = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.water_decay_lambda_ps = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.barrier_decay_lambda_ps = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.cell_state = Grid2D<std::uint8_t>(s.width, s.height, s.cell_size_m, static_cast<std::uint8_t>(CellState::Unburned), s.origin_m);
    initializeMoistureFields(moisture_, s);
    moisture_last_update_time_s_ = Grid2D<double>(s.width, s.height, s.cell_size_m, sim_time_s_, s.origin_m);
    active_tiles_.clear();
    overlay_decay_indices_.clear();
    overlay_decay_mask_.assign(dynamic_.phi.size(), 0U);
    pending_active_tile_hints_.clear();
    force_full_active_tile_rebuild_ = true;
}

void WildfireEngine::initializeEmpty() {
    ensureDynamicAllocated();
    sim_time_s_ = 0.0;
    dynamic_.phi.fill(kHugePhi);
    dynamic_.arrival_time_s.fill(kInfinityTime);
    dynamic_.burn_fraction.fill(0.0f);
    dynamic_.fireline_intensity_kwpm.fill(0.0f);
    dynamic_.retardant_load.fill(0.0f);
    dynamic_.water_load.fill(0.0f);
    dynamic_.barrier_strength.fill(0.0f);
    dynamic_.retardant_decay_lambda_ps.fill(0.0f);
    dynamic_.water_decay_lambda_ps.fill(0.0f);
    dynamic_.barrier_decay_lambda_ps.fill(0.0f);
    dynamic_.cell_state.fill(static_cast<std::uint8_t>(CellState::Unburned));
    initializeMoistureFields(moisture_, spec());
    resetMoistureTracking(0.0);
    active_tiles_.clear();
    overlay_decay_indices_.clear();
    std::fill(overlay_decay_mask_.begin(), overlay_decay_mask_.end(), static_cast<std::uint8_t>(0));
    pending_active_tile_hints_.clear();
    command_queue_.clear();
    next_command_sequence_ = 1;
    force_full_active_tile_rebuild_ = true;
    next_publish_time_s_ = 0.0;
    next_phi_reinit_time_s_ = 0.0;
    next_spotting_time_s_ = 0.0;
    phase_timing_stats_ = {};
    recently_applied_commands_.clear();
}

void WildfireEngine::initializeFromIgnitions(const std::vector<Ignition>& ignitions) {
    initializeEmpty();
    for (const auto& ignition : ignitions) {
        paintIgnitionCircle(ignition.world_position_m, ignition.radius_m, ignition.time_s);
    }
    reinitializePhi();
    rebuildActiveTiles();
}

void WildfireEngine::initializeFromPerimeter(const Perimeter& perimeter, double sim_time_s) {
    initializeEmpty();
    if (perimeter.polygon.vertices.size() < 3) {
        return;
    }

    sim_time_s_ = sim_time_s;
    resetMoistureTracking(sim_time_s_);
    const auto s = spec();
    for (std::size_t y = 0; y < s.height; ++y) {
        for (std::size_t x = 0; x < s.width; ++x) {
            const auto idx = dynamic_.phi.index(x, y);
            if (landscape_.burnable_mask[idx] == 0U) {
                dynamic_.phi[idx] = kHugePhi;
                continue;
            }
            const auto p = dynamic_.phi.cellCenter(x, y);
            if (pointInPolygon(p, perimeter.polygon.vertices)) {
                dynamic_.phi[idx] = -1.0f;
                dynamic_.arrival_time_s[idx] = sim_time_s;
                dynamic_.cell_state[idx] = static_cast<std::uint8_t>(CellState::Burning);
                dynamic_.burn_fraction[idx] = 0.15f;
            } else {
                dynamic_.phi[idx] = 1.0f;
            }
        }
    }
    force_full_active_tile_rebuild_ = true;
    reinitializePhi();
    rebuildActiveTiles();
}

void WildfireEngine::submit(CommandPayload command) {
    submit(Command{next_command_sequence_++, std::move(command)});
}

void WildfireEngine::submit(Command command) {
    const auto key = commandTime(command.payload);
    auto it = std::upper_bound(command_queue_.begin(), command_queue_.end(), std::pair<double, std::uint64_t>{key, command.sequence},
        [](const auto& lhs, const auto& rhs) {
            const auto rhs_key = commandTime(rhs.payload);
            if (lhs.first == rhs_key) {
                return lhs.second < rhs.sequence;
            }
            return lhs.first < rhs_key;
        });
    command_queue_.insert(it, std::move(command));
}

void WildfireEngine::advanceTo(double target_time_s) {
    requireLandscapeLoaded();
    if (target_time_s < sim_time_s_) {
        throw std::runtime_error("advanceTo target time must be >= current simulation time");
    }

    auto maybeCounter = [&](double& value) -> double* {
        return config_.enable_phase_timing ? &value : nullptr;
    };

    while (sim_time_s_ + 1.0e-9 < target_time_s) {
        measurePhase(maybeCounter(phase_timing_stats_.apply_due_commands_ms), [&] {
            applyDueCommands(sim_time_s_);
        });
        measurePhase(maybeCounter(phase_timing_stats_.rebuild_active_tiles_ms), [&] {
            rebuildActiveTiles();
        });

        if (active_tiles_.empty() && overlay_decay_indices_.empty()) {
            if (command_queue_.empty()) {
                sim_time_s_ = target_time_s;
                break;
            }

            // When nothing is actively burning or decaying, jump directly to the next command time.
            const double next_command_time_s = commandTime(command_queue_.front().payload);
            if (next_command_time_s > sim_time_s_ + 1.0e-9) {
                sim_time_s_ = std::min(target_time_s, next_command_time_s);
                if (sim_time_s_ + 1.0e-9 >= target_time_s) {
                    measurePhase(maybeCounter(phase_timing_stats_.apply_due_commands_ms), [&] {
                        applyDueCommands(sim_time_s_);
                    });
                    measurePhase(maybeCounter(phase_timing_stats_.rebuild_active_tiles_ms), [&] {
                        rebuildActiveTiles();
                    });
                    break;
                }
                continue;
            }
        }

        const auto active_front_work = measurePhase(maybeCounter(phase_timing_stats_.build_active_front_work_ms), [&] {
            return buildActiveFrontWorkItems();
        });
        const double stable_dt = measurePhase(maybeCounter(phase_timing_stats_.compute_stable_dt_ms), [&] {
            return computeStableDt(active_front_work);
        });
        const double dt = std::min({stable_dt, config_.max_dt_s, target_time_s - sim_time_s_});
        measurePhase(maybeCounter(phase_timing_stats_.decay_overlays_ms), [&] {
            decayOverlays(dt);
        });
        measurePhase(maybeCounter(phase_timing_stats_.update_moisture_ms), [&] {
            updateMoistureIfDue(dt);
        });
        measurePhase(maybeCounter(phase_timing_stats_.advance_front_ms), [&] {
            advanceFront(dt, active_front_work);
        });
        sim_time_s_ += dt;
        measurePhase(maybeCounter(phase_timing_stats_.generate_spotting_ms), [&] {
            generateSpottingEvents(dt);
        });
        measurePhase(maybeCounter(phase_timing_stats_.apply_due_commands_ms), [&] {
            applyDueCommands(sim_time_s_);
        });

        if (sim_time_s_ >= next_phi_reinit_time_s_) {
            measurePhase(maybeCounter(phase_timing_stats_.reinitialize_phi_ms), [&] {
                reinitializePhi();
            });
            next_phi_reinit_time_s_ = sim_time_s_ + config_.phi_reinit_interval_s;
        }

        measurePhase(maybeCounter(phase_timing_stats_.rebuild_active_tiles_ms), [&] {
            rebuildActiveTiles();
        });
        ++phase_timing_stats_.step_count;

        if (realtime_sink_ && sim_time_s_ >= next_publish_time_s_) {
            measurePhase(maybeCounter(phase_timing_stats_.publish_frame_ms), [&] {
                realtime_sink_->onFrame(buildFrameDelta(config_.stream_tile_payloads));
            });
            next_publish_time_s_ = sim_time_s_ + config_.target_publish_interval_s;
        }
    }
}

void WildfireEngine::applyDueCommands(double up_to_time_s) {
    while (!command_queue_.empty() && commandTime(command_queue_.front().payload) <= up_to_time_s + 1.0e-9) {
        recently_applied_commands_.push_back({commandTime(command_queue_.front().payload), commandLabel(command_queue_.front().payload)});
        applyCommand(command_queue_.front().payload);
        command_queue_.pop_front();
    }
}

void WildfireEngine::applyCommand(const CommandPayload& payload) {
    std::visit([this](const auto& cmd) {
        using T = std::decay_t<decltype(cmd)>;
        if constexpr (std::is_same_v<T, IgnitePointCommand>) {
            paintIgnitionCircle(cmd.center_m, cmd.radius_m, cmd.apply_time_s);
        } else if constexpr (std::is_same_v<T, IgniteLineCommand>) {
            paintIgnitionLine(cmd.line, cmd.apply_time_s);
        } else if constexpr (std::is_same_v<T, DozerLineCommand>) {
            paintDozerLine(cmd);
        } else if constexpr (std::is_same_v<T, RetardantDropCommand>) {
            paintRetardant(cmd);
        } else if constexpr (std::is_same_v<T, HoseLineCommand>) {
            paintWater(cmd);
        }
    }, payload);
}

void WildfireEngine::paintIgnitionCircle(Vec2f center_m, float radius_m, double arrival_time_s) {
    if (radius_m <= 0.0f) {
        return;
    }
    const auto maybe_center = dynamic_.phi.worldToCell(center_m);
    if (!maybe_center) {
        return;
    }
    const int radius_cells = static_cast<int>(std::ceil(radius_m / spec().cell_size_m));
    const int cx = maybe_center->x;
    const int cy = maybe_center->y;
    markActiveTilesDirtyForCellBounds(cx - radius_cells, cy - radius_cells, cx + radius_cells, cy + radius_cells);
    for (int y = cy - radius_cells; y <= cy + radius_cells; ++y) {
        for (int x = cx - radius_cells; x <= cx + radius_cells; ++x) {
            if (!dynamic_.phi.inBounds(x, y)) {
                continue;
            }
            const auto ux = static_cast<std::size_t>(x);
            const auto uy = static_cast<std::size_t>(y);
            const auto idx = dynamic_.phi.index(ux, uy);
            if (landscape_.burnable_mask[idx] == 0U) {
                continue;
            }
            const auto p = dynamic_.phi.cellCenter(ux, uy);
            const float d = distance(p, center_m);
            if (d <= radius_m) {
                dynamic_.phi[idx] = std::min(dynamic_.phi[idx], -(radius_m - d));
                dynamic_.arrival_time_s[idx] = std::min(dynamic_.arrival_time_s[idx], arrival_time_s);
                dynamic_.cell_state[idx] = static_cast<std::uint8_t>(CellState::Burning);
            }
        }
    }
}

void WildfireEngine::paintIgnitionLine(const Polyline& line, double arrival_time_s) {
    if (line.points.size() < 2 || line.width_m <= 0.0f) {
        return;
    }
    const Bounds2f b = boundsOf(line.points);
    const float half_w = std::max(0.5f * line.width_m, spec().cell_size_m * 0.35f);
    const int min_x = std::max(0, static_cast<int>(std::floor((b.min.x - half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int min_y = std::max(0, static_cast<int>(std::floor((b.min.y - half_w - spec().origin_m.y) / spec().cell_size_m)));
    const int max_x = std::min(static_cast<int>(spec().width) - 1, static_cast<int>(std::ceil((b.max.x + half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int max_y = std::min(static_cast<int>(spec().height) - 1, static_cast<int>(std::ceil((b.max.y + half_w - spec().origin_m.y) / spec().cell_size_m)));
    markActiveTilesDirtyForCellBounds(min_x, min_y, max_x, max_y);

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const auto ux = static_cast<std::size_t>(x);
            const auto uy = static_cast<std::size_t>(y);
            const auto idx = dynamic_.phi.index(ux, uy);
            if (landscape_.burnable_mask[idx] == 0U) {
                continue;
            }
            const auto p = dynamic_.phi.cellCenter(ux, uy);
            float best = std::numeric_limits<float>::max();
            for (std::size_t i = 1; i < line.points.size(); ++i) {
                best = std::min(best, distancePointToSegment(p, line.points[i - 1], line.points[i]));
            }
            if (best <= half_w) {
                dynamic_.phi[idx] = std::min(dynamic_.phi[idx], -(half_w - best));
                dynamic_.arrival_time_s[idx] = std::min(dynamic_.arrival_time_s[idx], arrival_time_s);
                dynamic_.cell_state[idx] = static_cast<std::uint8_t>(CellState::Burning);
            }
        }
    }
}

void WildfireEngine::paintDozerLine(const DozerLineCommand& cmd) {
    if (cmd.line.points.size() < 2 || cmd.line.width_m <= 0.0f) {
        return;
    }
    const Bounds2f b = boundsOf(cmd.line.points);
    const float half_w = 0.5f * cmd.line.width_m;
    const float lambda = cmd.effectiveness_decay_s > 0.0f ? kLn2 / cmd.effectiveness_decay_s : 0.0f;
    const int min_x = std::max(0, static_cast<int>(std::floor((b.min.x - half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int min_y = std::max(0, static_cast<int>(std::floor((b.min.y - half_w - spec().origin_m.y) / spec().cell_size_m)));
    const int max_x = std::min(static_cast<int>(spec().width) - 1, static_cast<int>(std::ceil((b.max.x + half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int max_y = std::min(static_cast<int>(spec().height) - 1, static_cast<int>(std::ceil((b.max.y + half_w - spec().origin_m.y) / spec().cell_size_m)));

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const auto ux = static_cast<std::size_t>(x);
            const auto uy = static_cast<std::size_t>(y);
            const auto idx = dynamic_.phi.index(ux, uy);
            const auto p = dynamic_.phi.cellCenter(ux, uy);
            float best = std::numeric_limits<float>::max();
            for (std::size_t i = 1; i < cmd.line.points.size(); ++i) {
                best = std::min(best, distancePointToSegment(p, cmd.line.points[i - 1], cmd.line.points[i]));
            }
            if (best <= half_w) {
                const float proximity = 1.0f - std::clamp(best / std::max(half_w, 0.1f), 0.0f, 1.0f);
                dynamic_.barrier_strength[idx] = std::max(dynamic_.barrier_strength[idx], cmd.barrier_strength * proximity);
                dynamic_.barrier_decay_lambda_ps[idx] = std::max(dynamic_.barrier_decay_lambda_ps[idx], lambda);
                if (dynamic_.barrier_strength[idx] > 0.0f && dynamic_.barrier_decay_lambda_ps[idx] > 0.0f) {
                    markOverlayDecayActive(idx);
                }
            }
        }
    }
}

void WildfireEngine::paintRetardant(const RetardantDropCommand& cmd) {
    if (cmd.track.points.size() < 2 || cmd.track.width_m <= 0.0f) {
        return;
    }
    const Bounds2f b = boundsOf(cmd.track.points);
    const float half_w = 0.5f * cmd.track.width_m;
    const float lambda = cmd.decay_half_life_s > 0.0f ? kLn2 / cmd.decay_half_life_s : 0.0f;
    const int min_x = std::max(0, static_cast<int>(std::floor((b.min.x - half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int min_y = std::max(0, static_cast<int>(std::floor((b.min.y - half_w - spec().origin_m.y) / spec().cell_size_m)));
    const int max_x = std::min(static_cast<int>(spec().width) - 1, static_cast<int>(std::ceil((b.max.x + half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int max_y = std::min(static_cast<int>(spec().height) - 1, static_cast<int>(std::ceil((b.max.y + half_w - spec().origin_m.y) / spec().cell_size_m)));

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const auto ux = static_cast<std::size_t>(x);
            const auto uy = static_cast<std::size_t>(y);
            const auto idx = dynamic_.phi.index(ux, uy);
            const auto p = dynamic_.phi.cellCenter(ux, uy);
            float best = std::numeric_limits<float>::max();
            for (std::size_t i = 1; i < cmd.track.points.size(); ++i) {
                best = std::min(best, distancePointToSegment(p, cmd.track.points[i - 1], cmd.track.points[i]));
            }
            if (best <= half_w) {
                const float proximity = 1.0f - std::clamp(best / std::max(half_w, 0.1f), 0.0f, 1.0f);
                dynamic_.retardant_load[idx] = std::max(dynamic_.retardant_load[idx], cmd.coverage_level * proximity);
                dynamic_.retardant_decay_lambda_ps[idx] = std::max(dynamic_.retardant_decay_lambda_ps[idx], lambda);
                if (dynamic_.retardant_load[idx] > 0.0f && dynamic_.retardant_decay_lambda_ps[idx] > 0.0f) {
                    markOverlayDecayActive(idx);
                }
            }
        }
    }
}

void WildfireEngine::paintWater(const HoseLineCommand& cmd) {
    if (cmd.line.points.size() < 2 || cmd.line.width_m <= 0.0f) {
        return;
    }
    const Bounds2f b = boundsOf(cmd.line.points);
    const float half_w = 0.5f * cmd.line.width_m;
    const float lambda = cmd.decay_half_life_s > 0.0f ? kLn2 / cmd.decay_half_life_s : 0.0f;
    const int min_x = std::max(0, static_cast<int>(std::floor((b.min.x - half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int min_y = std::max(0, static_cast<int>(std::floor((b.min.y - half_w - spec().origin_m.y) / spec().cell_size_m)));
    const int max_x = std::min(static_cast<int>(spec().width) - 1, static_cast<int>(std::ceil((b.max.x + half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int max_y = std::min(static_cast<int>(spec().height) - 1, static_cast<int>(std::ceil((b.max.y + half_w - spec().origin_m.y) / spec().cell_size_m)));

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const auto ux = static_cast<std::size_t>(x);
            const auto uy = static_cast<std::size_t>(y);
            const auto idx = dynamic_.phi.index(ux, uy);
            const auto p = dynamic_.phi.cellCenter(ux, uy);
            float best = std::numeric_limits<float>::max();
            for (std::size_t i = 1; i < cmd.line.points.size(); ++i) {
                best = std::min(best, distancePointToSegment(p, cmd.line.points[i - 1], cmd.line.points[i]));
            }
            if (best <= half_w) {
                const float proximity = 1.0f - std::clamp(best / std::max(half_w, 0.1f), 0.0f, 1.0f);
                dynamic_.water_load[idx] = std::max(dynamic_.water_load[idx], cmd.water_load * proximity);
                dynamic_.water_decay_lambda_ps[idx] = std::max(dynamic_.water_decay_lambda_ps[idx], lambda);
                if (dynamic_.water_load[idx] > 0.0f && dynamic_.water_decay_lambda_ps[idx] > 0.0f) {
                    markOverlayDecayActive(idx);
                }
            }
        }
    }
}

void WildfireEngine::decayOverlays(double dt_s) {
    if (overlay_decay_indices_.empty()) {
        return;
    }

    const float dt = static_cast<float>(dt_s);
    std::vector<std::size_t> next_decay_indices;
    next_decay_indices.reserve(overlay_decay_indices_.size());

    auto decay_one = [dt](float& value, float& lambda) {
        // Remove cells from the sparse decay list once every decaying overlay is effectively zero.
        if (value <= 0.0f) {
            value = 0.0f;
            lambda = 0.0f;
            return;
        }
        if (lambda > 0.0f) {
            value *= std::exp(-lambda * dt);
        }
        if (value <= kOverlayZeroThreshold) {
            value = 0.0f;
            lambda = 0.0f;
        }
    };

    for (const auto idx : overlay_decay_indices_) {
        decay_one(dynamic_.retardant_load[idx], dynamic_.retardant_decay_lambda_ps[idx]);
        decay_one(dynamic_.water_load[idx], dynamic_.water_decay_lambda_ps[idx]);
        decay_one(dynamic_.barrier_strength[idx], dynamic_.barrier_decay_lambda_ps[idx]);

        if (overlayCellNeedsDecay(idx)) {
            next_decay_indices.push_back(idx);
        } else {
            overlay_decay_mask_[idx] = 0U;
        }
    }

    overlay_decay_indices_ = std::move(next_decay_indices);
}

void WildfireEngine::markOverlayDecayActive(std::size_t idx) {
    if (idx >= overlay_decay_mask_.size() || overlay_decay_mask_[idx] != 0U) {
        return;
    }
    overlay_decay_mask_[idx] = 1U;
    overlay_decay_indices_.push_back(idx);
}

bool WildfireEngine::overlayCellNeedsDecay(std::size_t idx) const {
    return
        (dynamic_.retardant_load[idx] > 0.0f && dynamic_.retardant_decay_lambda_ps[idx] > 0.0f) ||
        (dynamic_.water_load[idx] > 0.0f && dynamic_.water_decay_lambda_ps[idx] > 0.0f) ||
        (dynamic_.barrier_strength[idx] > 0.0f && dynamic_.barrier_decay_lambda_ps[idx] > 0.0f);
}

void WildfireEngine::markActiveTilesDirtyForCellBounds(int min_x, int min_y, int max_x, int max_y) {
    if (landscape_.fuel_model_id.empty()) {
        return;
    }

    const auto s = spec();
    min_x = std::clamp(min_x, 0, static_cast<int>(s.width) - 1);
    min_y = std::clamp(min_y, 0, static_cast<int>(s.height) - 1);
    max_x = std::clamp(max_x, 0, static_cast<int>(s.width) - 1);
    max_y = std::clamp(max_y, 0, static_cast<int>(s.height) - 1);
    if (min_x > max_x || min_y > max_y) {
        return;
    }

    const int min_tx = min_x / static_cast<int>(config_.tile_cells);
    const int min_ty = min_y / static_cast<int>(config_.tile_cells);
    const int max_tx = max_x / static_cast<int>(config_.tile_cells);
    const int max_ty = max_y / static_cast<int>(config_.tile_cells);
    for (int ty = min_ty; ty <= max_ty; ++ty) {
        for (int tx = min_tx; tx <= max_tx; ++tx) {
            pending_active_tile_hints_.push_back(TileCoord{tx, ty});
        }
    }
}

int WildfireEngine::activeTileRebuildHalo() const {
    const auto tile_span_m = std::max(spec().cell_size_m * static_cast<float>(config_.tile_cells), 1.0f);
    const auto reach_m = config_.active_band_m + static_cast<float>(config_.max_dt_s) * kMaxPossibleRosMps;
    return std::max(1, static_cast<int>(std::ceil(reach_m / tile_span_m)));
}

bool WildfireEngine::tileShouldBeActive(const TileCoord& tile) const {
    const auto s = spec();
    const std::size_t x0 = static_cast<std::size_t>(tile.x) * config_.tile_cells;
    const std::size_t y0 = static_cast<std::size_t>(tile.y) * config_.tile_cells;
    const std::size_t x1 = std::min(s.width, x0 + config_.tile_cells);
    const std::size_t y1 = std::min(s.height, y0 + config_.tile_cells);

    for (std::size_t y = y0; y < y1; ++y) {
        for (std::size_t x = x0; x < x1; ++x) {
            const auto idx = dynamic_.phi.index(x, y);
            const bool near_front = std::abs(dynamic_.phi[idx]) <= config_.active_band_m;
            const bool burning = dynamic_.cell_state[idx] == static_cast<std::uint8_t>(CellState::Burning);
            if (near_front || burning) {
                return true;
            }
        }
    }

    return false;
}

std::vector<TileCoord> WildfireEngine::buildActiveTileCandidates() const {
    const auto s = spec();
    const int tiles_x = static_cast<int>((s.width + config_.tile_cells - 1) / config_.tile_cells);
    const int tiles_y = static_cast<int>((s.height + config_.tile_cells - 1) / config_.tile_cells);
    const auto halo_tiles = activeTileRebuildHalo();
    std::vector<std::uint8_t> seen(static_cast<std::size_t>(tiles_x * tiles_y), 0U);
    std::vector<TileCoord> candidates;

    auto add_with_halo = [&](const TileCoord& tile) {
        // Include a halo so the front can grow across tile boundaries before the next rebuild.
        const int min_tx = std::max(0, tile.x - halo_tiles);
        const int min_ty = std::max(0, tile.y - halo_tiles);
        const int max_tx = std::min(tiles_x - 1, tile.x + halo_tiles);
        const int max_ty = std::min(tiles_y - 1, tile.y + halo_tiles);
        for (int ty = min_ty; ty <= max_ty; ++ty) {
            for (int tx = min_tx; tx <= max_tx; ++tx) {
                const auto flat = tileIndex(static_cast<std::size_t>(tx), static_cast<std::size_t>(ty), static_cast<std::size_t>(tiles_x));
                if (seen[flat] == 0U) {
                    seen[flat] = 1U;
                    candidates.push_back(TileCoord{tx, ty});
                }
            }
        }
    };

    for (const auto& tile : active_tiles_) {
        add_with_halo(tile);
    }
    for (const auto& tile : pending_active_tile_hints_) {
        add_with_halo(tile);
    }
    return candidates;
}

void WildfireEngine::resetMoistureTracking(double time_s) {
    const auto s = spec();
    if (moisture_last_update_time_s_.empty()) {
        moisture_last_update_time_s_ = Grid2D<double>(s.width, s.height, s.cell_size_m, time_s, s.origin_m);
    } else {
        requireSameGeometry(moisture_last_update_time_s_, s, "engine.moisture_last_update_time_s");
        moisture_last_update_time_s_.fill(time_s);
    }
    next_moisture_update_time_s_ = time_s;
}

std::vector<std::size_t> WildfireEngine::buildMoistureUpdateIndices() const {
    if (active_tiles_.empty()) {
        return {};
    }

    const auto s = spec();
    const int tiles_x = static_cast<int>((s.width + config_.tile_cells - 1) / config_.tile_cells);
    const int tiles_y = static_cast<int>((s.height + config_.tile_cells - 1) / config_.tile_cells);
    std::vector<std::uint8_t> selected_tiles(static_cast<std::size_t>(tiles_x * tiles_y), 0U);

    for (const auto& tile : active_tiles_) {
        const int min_ty = std::max(0, tile.y - kMoistureHaloTiles);
        const int max_ty = std::min(tiles_y - 1, tile.y + kMoistureHaloTiles);
        const int min_tx = std::max(0, tile.x - kMoistureHaloTiles);
        const int max_tx = std::min(tiles_x - 1, tile.x + kMoistureHaloTiles);

        for (int ty = min_ty; ty <= max_ty; ++ty) {
            for (int tx = min_tx; tx <= max_tx; ++tx) {
                selected_tiles[tileIndex(static_cast<std::size_t>(tx), static_cast<std::size_t>(ty), static_cast<std::size_t>(tiles_x))] = 1U;
            }
        }
    }

    std::size_t selected_tile_count = 0;
    for (const auto flag : selected_tiles) {
        selected_tile_count += static_cast<std::size_t>(flag != 0U);
    }

    std::vector<std::size_t> indices;
    indices.reserve(selected_tile_count * config_.tile_cells * config_.tile_cells);

    for (int ty = 0; ty < tiles_y; ++ty) {
        for (int tx = 0; tx < tiles_x; ++tx) {
            if (selected_tiles[tileIndex(static_cast<std::size_t>(tx), static_cast<std::size_t>(ty), static_cast<std::size_t>(tiles_x))] == 0U) {
                continue;
            }

            const std::size_t x0 = static_cast<std::size_t>(tx) * config_.tile_cells;
            const std::size_t y0 = static_cast<std::size_t>(ty) * config_.tile_cells;
            const std::size_t x1 = std::min(s.width, x0 + config_.tile_cells);
            const std::size_t y1 = std::min(s.height, y0 + config_.tile_cells);

            for (std::size_t y = y0; y < y1; ++y) {
                for (std::size_t x = x0; x < x1; ++x) {
                    const auto idx = dynamic_.phi.index(x, y);
                    if (landscape_.burnable_mask[idx] != 0U) {
                        indices.push_back(idx);
                    }
                }
            }
        }
    }

    return indices;
}

void WildfireEngine::catchUpMoistureTo(double target_time_s, const std::vector<std::size_t>& indices) {
    if (indices.empty()) {
        catchUpMoistureFields(
            moisture_,
            moisture_last_update_time_s_,
            weather_timeline_,
            target_time_s,
            config_.moisture_update_interval_s);
        return;
    }

    catchUpMoistureFields(
        moisture_,
        moisture_last_update_time_s_,
        weather_timeline_,
        target_time_s,
        config_.moisture_update_interval_s,
        indices);
}

void WildfireEngine::updateMoistureIfDue(double dt_s) {
    if (moisture_.dead_1h.empty()) {
        return;
    }

    const double interval_s = std::max(config_.moisture_update_interval_s, 1.0e-6);
    const double step_end_time_s = sim_time_s_ + dt_s;

    if (next_moisture_update_time_s_ <= sim_time_s_ + 1.0e-9) {
        // The first call after reset catches moisture through the whole current step window.
        const auto indices = buildMoistureUpdateIndices();
        catchUpMoistureTo(step_end_time_s, indices);
        next_moisture_update_time_s_ = sim_time_s_ + interval_s;
        while (next_moisture_update_time_s_ <= step_end_time_s + 1.0e-9) {
            catchUpMoistureTo(next_moisture_update_time_s_, indices);
            next_moisture_update_time_s_ += interval_s;
        }
        return;
    }

    if (step_end_time_s + 1.0e-9 < next_moisture_update_time_s_) {
        return;
    }

    const auto indices = buildMoistureUpdateIndices();
    while (next_moisture_update_time_s_ <= step_end_time_s + 1.0e-9) {
        catchUpMoistureTo(next_moisture_update_time_s_, indices);
        next_moisture_update_time_s_ += interval_s;
    }
}

std::vector<WildfireEngine::ActiveFrontWorkItem> WildfireEngine::buildActiveFrontWorkItems() const {
    const auto s = spec();
    std::vector<ActiveFrontWorkItem> work_items;
    const std::size_t cells_per_tile = config_.tile_cells * config_.tile_cells;
    work_items.reserve(active_tiles_.size() * std::max<std::size_t>(1U, cells_per_tile / 6U));

    for (const auto& tile : active_tiles_) {
        const std::size_t x0 = static_cast<std::size_t>(tile.x) * config_.tile_cells;
        const std::size_t y0 = static_cast<std::size_t>(tile.y) * config_.tile_cells;
        const std::size_t x1 = std::min(s.width, x0 + config_.tile_cells);
        const std::size_t y1 = std::min(s.height, y0 + config_.tile_cells);
        for (std::size_t y = y0; y < y1; ++y) {
            for (std::size_t x = x0; x < x1; ++x) {
                const auto idx = dynamic_.phi.index(x, y);
                const bool burning = dynamic_.cell_state[idx] == static_cast<std::uint8_t>(CellState::Burning);
                const float phi0 = dynamic_.phi[idx];
                const bool near_front = std::abs(phi0) <= config_.active_band_m;
                if (!near_front && !burning) {
                    continue;
                }

                const bool requires_spread = near_front || cellTouchesPositivePhi(x, y);
                Vec2f normal{1.0f, 0.0f};
                float grad_mag = 0.15f;
                if (requires_spread) {
                    const auto grad = phiGradient(x, y);
                    grad_mag = std::max(grad.length(), 0.15f);
                    normal = normalize(grad);
                }
                work_items.push_back(ActiveFrontWorkItem{
                    .idx = idx,
                    .phi0 = phi0,
                    .grad_mag = grad_mag,
                    .normal = normal,
                    .requires_spread = requires_spread
                });
            }
        }
    }

    return work_items;
}

double WildfireEngine::computeStableDt(const std::vector<ActiveFrontWorkItem>& work_items) const {
    const auto s = spec();
    float max_ros = 0.05f;
    std::size_t spread_item_count = 0;
    for (const auto& item : work_items) {
        spread_item_count += static_cast<std::size_t>(item.requires_spread);
    }

    // Sample large front-work sets and inflate the observed max ROS to stay conservatively stable.
    const bool use_sampling = spread_item_count >= kCflSamplingMinSpreadItems;
    std::size_t spread_item_index = 0;
    for (const auto& item : work_items) {
        if (!item.requires_spread) {
            continue;
        }

        const bool take_sample = !use_sampling
            || (spread_item_index % kCflSamplingStride == 0)
            || (spread_item_index + 1 == spread_item_count);
        ++spread_item_index;
        if (!take_sample) {
            continue;
        }

        const std::size_t x = item.idx % s.width;
        const std::size_t y = item.idx / s.width;
        max_ros = std::max(max_ros, computeSpread(x, y, item.normal).final_ros_mps);
    }
    if (use_sampling) {
        max_ros *= kCflSamplingRosInflation;
    }
    const double cfl = 0.35 * static_cast<double>(s.cell_size_m) / static_cast<double>(max_ros);
    return std::clamp(cfl, config_.min_dt_s, config_.max_dt_s);
}

void WildfireEngine::rebuildActiveTiles() {
    const auto s = spec();
    const std::size_t tiles_x = (s.width + config_.tile_cells - 1) / config_.tile_cells;
    const std::size_t tiles_y = (s.height + config_.tile_cells - 1) / config_.tile_cells;
    std::vector<TileCoord> next_active_tiles;

    if (!force_full_active_tile_rebuild_ && active_tiles_.empty() && pending_active_tile_hints_.empty()) {
        active_tiles_.clear();
        return;
    }

    if (force_full_active_tile_rebuild_) {
        next_active_tiles.reserve(tiles_x * tiles_y / 4U);
        for (std::size_t ty = 0; ty < tiles_y; ++ty) {
            for (std::size_t tx = 0; tx < tiles_x; ++tx) {
                const TileCoord tile{static_cast<int>(tx), static_cast<int>(ty)};
                if (tileShouldBeActive(tile)) {
                    next_active_tiles.push_back(tile);
                }
            }
        }
    } else {
        const auto candidates = buildActiveTileCandidates();
        next_active_tiles.reserve(candidates.size());
        for (const auto& tile : candidates) {
            if (tileShouldBeActive(tile)) {
                next_active_tiles.push_back(tile);
            }
        }
    }

    active_tiles_ = std::move(next_active_tiles);
    pending_active_tile_hints_.clear();
    force_full_active_tile_rebuild_ = false;
}

Vec2f WildfireEngine::phiGradient(std::size_t x, std::size_t y) const {
    const auto xm = dynamic_.phi.indexClamped(static_cast<int>(x) - 1, static_cast<int>(y));
    const auto xp = dynamic_.phi.indexClamped(static_cast<int>(x) + 1, static_cast<int>(y));
    const auto ym = dynamic_.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) - 1);
    const auto yp = dynamic_.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) + 1);
    const float inv_2h = 0.5f / dynamic_.phi.cellSizeM();
    return {
        (dynamic_.phi[xp] - dynamic_.phi[xm]) * inv_2h,
        (dynamic_.phi[yp] - dynamic_.phi[ym]) * inv_2h
    };
}

bool WildfireEngine::cellTouchesPositivePhi(std::size_t x, std::size_t y) const {
    return
        dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x) - 1, static_cast<int>(y))] > 0.0f ||
        dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x) + 1, static_cast<int>(y))] > 0.0f ||
        dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) - 1)] > 0.0f ||
        dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) + 1)] > 0.0f;
}

double WildfireEngine::localArrivalEstimate(std::size_t x, std::size_t y) const {
    // Fold in orthogonal neighbors so the acceleration heuristic is less sensitive to one-cell lag.
    const std::array<Vec2i, 5> offsets{{{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
    double best = kInfinityTime;
    for (const auto& o : offsets) {
        const auto idx = dynamic_.arrival_time_s.indexClamped(static_cast<int>(x) + o.x, static_cast<int>(y) + o.y);
        best = std::min(best, dynamic_.arrival_time_s[idx]);
    }
    return best;
}

WildfireEngine::SpreadResult WildfireEngine::computeSpread(std::size_t x, std::size_t y, const Vec2f& normal) const {
    SpreadResult result{};
    const auto idx = dynamic_.phi.index(x, y);
    if (landscape_.burnable_mask[idx] == 0U) {
        return result;
    }

    const auto fuel_id = landscape_.fuel_model_id[idx];
    if (!fuel_catalog_.contains(fuel_id)) {
        return result;
    }
    const auto& fuel = fuel_catalog_.get(fuel_id);
    if (fuel.spread_rate_adjustment <= 0.0f || fuel.totalLoad() <= 0.0f) {
        return result;
    }

    const auto weather = weather_timeline_.empty() ? WeatherSample{} : weather_timeline_.sample(x, y, sim_time_s_);
    const Vec2f topo_slope{landscape_.slope_x[idx], landscape_.slope_y[idx]};
    const float canopy_cover = std::clamp(landscape_.canopy_cover[idx], 0.0f, 1.0f);
    const float wind_adj = std::clamp(interpolateWindAdjustment(fuel, canopy_cover), 0.05f, 1.0f);
    const float terrain_wind_factor = computeTerrainWindFactor(config_, weather.wind_mps, topo_slope);
    const Vec2f midflame_wind = weather.wind_mps * (wind_adj * terrain_wind_factor);
    const float wind_speed_mps = midflame_wind.length();
    const Vec2f wind_dir = normalize(midflame_wind, normal);

    const float tan_slope = topo_slope.length();
    const Vec2f slope_dir = normalize(topo_slope, wind_dir);

    const float live_herb_m = moisture_.live_herb[idx];
    const float live_woody_m = moisture_.live_woody[idx];
    const float curing = estimateCuringFraction(fuel.dynamic_herbaceous, live_herb_m);

    const float cured_herb = fuel.live_herb_load_kgpm2 * curing;
    const float live_herb_load = fuel.live_herb_load_kgpm2 - cured_herb;

    const float dead_load = fuel.dead_1h_load_kgpm2 + fuel.dead_10h_load_kgpm2 + fuel.dead_100h_load_kgpm2 + cured_herb;
    const float live_load = live_herb_load + fuel.live_woody_load_kgpm2;
    const float total_load = dead_load + live_load;
    if (total_load <= 1.0e-6f) {
        return result;
    }

    const float dead_m = (
        moisture_.dead_1h[idx] * (fuel.dead_1h_load_kgpm2 + cured_herb) +
        moisture_.dead_10h[idx] * fuel.dead_10h_load_kgpm2 +
        moisture_.dead_100h[idx] * fuel.dead_100h_load_kgpm2
    ) / std::max(dead_load, 1.0e-5f);

    const float live_m = (
        live_herb_m * live_herb_load +
        live_woody_m * fuel.live_woody_load_kgpm2
    ) / std::max(live_load, 1.0e-5f);

    const float water_load = dynamic_.water_load[idx];
    const float retardant_load = dynamic_.retardant_load[idx];
    const float precip = std::max(0.0f, weather.precip_mmph);

    const float effective_dead_m = dead_m + 0.14f * fuel.water_sensitivity * water_load
        + 0.10f * fuel.retardant_sensitivity * retardant_load + 0.008f * precip;
    const float effective_live_m = live_m + 0.08f * fuel.water_sensitivity * water_load
        + 0.05f * fuel.retardant_sensitivity * retardant_load + 0.003f * precip;

    const float dead_eta = moistureDamping(effective_dead_m / std::max(0.01f, fuel.dead_moisture_of_extinction));
    const float live_eta = moistureDamping(effective_live_m / std::max(0.20f, fuel.live_moisture_of_extinction));
    const float eta_s = mineralDamping(fuel.effective_mineral_content);

    const float sigma_ft = std::max(1.0f, fuel.savr_inv_m * 0.3048f);
    const float w0_lb_ft2 = total_load * kKgM2ToLbFt2;
    const float delta_ft = std::max(0.05f, fuel.fuel_bed_depth_m * kMToFt);
    const float rho_p_lb_ft3 = std::max(16.0f, fuel.particle_density_kgpm3 * kKgM3ToLbFt3);

    const float rho_b = w0_lb_ft2 / delta_ft;
    const float beta = std::max(1.0e-4f, rho_b / rho_p_lb_ft3);
    const float beta_op = std::max(1.0e-4f, 3.348f * std::pow(sigma_ft, -0.8189f));
    const float beta_ratio = std::clamp(beta / beta_op, 0.01f, 4.0f);
    const float a = 133.0f * std::pow(sigma_ft, -0.7913f);
    const float sigma15 = std::pow(sigma_ft, 1.5f);
    const float gamma_max = sigma15 / (495.0f + 0.0594f * sigma15);
    const float gamma = gamma_max * std::pow(beta_ratio, a) * std::exp(a * (1.0f - beta_ratio));

    const float w_n_dead = dead_load * kKgM2ToLbFt2 * (1.0f - fuel.total_mineral_content);
    const float w_n_live = live_load * kKgM2ToLbFt2 * (1.0f - fuel.total_mineral_content);
    const float heat_dead_btu_lb = fuel.heat_content_dead_kjpkg * kKJKgToBtuLb;
    const float heat_live_btu_lb = fuel.heat_content_live_kjpkg * kKJKgToBtuLb;

    const float ir_btu_ft2_min = gamma * eta_s *
        (w_n_dead * heat_dead_btu_lb * dead_eta + w_n_live * heat_live_btu_lb * live_eta);

    const float xi = std::exp((0.792f + 0.681f * std::sqrt(sigma_ft)) * (beta + 0.1f))
        / (192.0f + 0.2595f * sigma_ft);
    const float epsilon = std::exp(-138.0f / sigma_ft);
    const float q_ig = 250.0f + 1116.0f * std::clamp(effective_dead_m, 0.0f, 2.0f);

    float r0_ft_min = 0.0f;
    const float denom = rho_b * epsilon * q_ig;
    if (denom > 1.0e-6f) {
        r0_ft_min = (ir_btu_ft2_min * xi) / denom;
    }
    float r0_mps = std::max(0.0f, r0_ft_min * kFtMinToMps * fuel.spread_rate_adjustment);
    if (!std::isfinite(r0_mps) || r0_mps <= 0.0f) {
        return result;
    }

    const float c = 7.47f * std::exp(-0.133f * std::pow(sigma_ft, 0.55f));
    const float b = 0.02526f * std::pow(sigma_ft, 0.54f);
    const float e = 0.715f * std::exp(-3.59e-4f * sigma_ft);

    float wind_ft_min = wind_speed_mps * kMpsToFtMin;
    const float wind_cap_ft_min = 96.3f * std::cbrt(std::max(ir_btu_ft2_min, 0.0f)) * 1.75f;
    if (wind_cap_ft_min > 0.0f) {
        wind_ft_min = std::min(wind_ft_min, wind_cap_ft_min);
    }

    const float phi_w = wind_ft_min > 0.0f ? c * std::pow(wind_ft_min, b) * std::pow(beta_ratio, -e) : 0.0f;
    const float phi_s = 5.275f * std::pow(beta, -0.3f) * tan_slope * tan_slope;
    const Vec2f phi_vec = wind_dir * phi_w + slope_dir * phi_s;
    const float phi_mag = phi_vec.length();
    const Vec2f heading = phi_mag > kEpsilon ? normalize(phi_vec, normal)
        : (wind_speed_mps > kEpsilon ? wind_dir : (tan_slope > kEpsilon ? slope_dir : normal));
    result.heading = heading;

    const float head_ros_mps = r0_mps * (1.0f + phi_mag);
    float u_eff_ft_min = 0.0f;
    if (phi_mag > 1.0e-6f && c > 1.0e-6f && b > 1.0e-6f) {
        const float scale = c * std::pow(beta_ratio, -e);
        if (scale > 1.0e-6f) {
            u_eff_ft_min = std::pow(phi_mag / scale, 1.0f / b);
        }
    }
    const float u_eff_mph = u_eff_ft_min / 88.0f;
    const float lw = ellipseLengthToBreadth(u_eff_mph, fuel.max_length_to_breadth);
    const float semi_major = 0.5f * (head_ros_mps + r0_mps);
    const float focus_offset = 0.5f * (head_ros_mps - r0_mps);
    const float semi_minor = std::max(1.0e-4f, semi_major / lw);
    const float cos_theta = std::clamp(dot(normal, heading), -1.0f, 1.0f);
    float surface_ros = (semi_minor * semi_minor) / std::max(1.0e-4f, semi_major - focus_offset * cos_theta);

    // Use the earliest nearby arrival as a cheap ignition-age proxy for acceleration.
    const double arrival_estimate = localArrivalEstimate(x, y);
    const double age_s = isFiniteArrival(arrival_estimate) ? std::max(0.0, sim_time_s_ - arrival_estimate) : 0.0;
    const float accel_tau = std::max(8.0f, fuel.acceleration_tau_s * std::exp(-0.18f * std::min(wind_speed_mps, 12.0f)));
    const float accel = std::clamp(1.0f - std::exp(-static_cast<float>(age_s) / accel_tau), 0.20f, 1.0f);
    surface_ros *= accel;

    const float chem_multiplier = std::exp(-0.42f * fuel.retardant_sensitivity * retardant_load);
    const float water_multiplier = 1.0f / (1.0f + 0.40f * fuel.water_sensitivity * water_load);
    surface_ros *= chem_multiplier * water_multiplier;

    float surface_intensity = (dead_load * fuel.heat_content_dead_kjpkg + live_load * fuel.heat_content_live_kjpkg)
        * fuel.flaming_consumption_fraction * surface_ros;

    const float barrier = std::clamp(dynamic_.barrier_strength[idx], 0.0f, 1.0f);
    const float breach_ratio = std::pow(
        std::clamp(surface_intensity / std::max(1.0f, fuel.line_breach_intensity_kwpm), 0.0f, 1.4f),
        std::max(1.0f, fuel.line_breach_exponent));
    const float effective_barrier = barrier * (1.0f - 0.55f * std::clamp(breach_ratio, 0.0f, 1.0f));
    const float barrier_multiplier = std::clamp(1.0f - effective_barrier, 0.0f, 1.0f);
    surface_ros *= barrier_multiplier;
    surface_intensity *= barrier_multiplier;

    result.surface_ros_mps = std::clamp(surface_ros, 0.0f, 18.0f);
    result.surface_intensity_kwpm = std::max(0.0f, surface_intensity);
    result.final_ros_mps = result.surface_ros_mps;
    result.final_intensity_kwpm = result.surface_intensity_kwpm;

    if (!config_.enable_crown_fire) {
        return result;
    }

    const float cbh = landscape_.canopy_base_height_m[idx];
    const float cbd = landscape_.canopy_bulk_density[idx];
    if (canopy_cover <= 0.08f || cbd <= 0.01f) {
        return result;
    }

    const float q_crit = crownInitiationIntensityKwM(cbh, fuel.foliar_moisture_pct);
    if (result.surface_intensity_kwpm < q_crit) {
        return result;
    }

    const float u10_kmh = std::max(0.0f, weather.wind_mps.length() / std::max(0.05f, wind_adj) * kMpsToKmH);
    const float m1_pct = 100.0f * std::clamp(effective_dead_m, 0.0f, 1.5f);
    const float crosa_m_min = 11.02f * std::pow(std::max(0.1f, u10_kmh), 0.90f)
        * std::pow(std::max(0.01f, cbd), 0.19f) * std::exp(-0.17f * m1_pct);
    const float r_active_threshold_m_min = 3.0f / std::max(0.01f, cbd);
    const float active_ratio = crosa_m_min / std::max(0.01f, r_active_threshold_m_min);
    const float crown_ros_mps = (active_ratio >= 1.0f ? crosa_m_min : crosa_m_min * std::exp(-active_ratio)) / 60.0f;
    const float cfb = std::clamp(active_ratio, 0.0f, 1.0f);

    result.crown_fraction_burned = cfb;
    result.final_ros_mps = std::clamp(std::max(result.surface_ros_mps,
        result.surface_ros_mps + (crown_ros_mps - result.surface_ros_mps) * cfb), 0.0f, 24.0f);

    const float canopy_load_kgpm2 = canopyAvailableLoadKgM2(fuel, canopy_cover, cbd);
    const float crown_intensity = cfb * canopy_load_kgpm2 * fuel.canopy_heat_content_kjpkg * result.final_ros_mps;
    result.final_intensity_kwpm = std::max(result.surface_intensity_kwpm, result.surface_intensity_kwpm + crown_intensity);

    return result;
}

void WildfireEngine::advanceFront(double dt_s, const std::vector<ActiveFrontWorkItem>& work_items) {
    Grid2D<float> next_phi = dynamic_.phi;
    Grid2D<double> next_arrival = dynamic_.arrival_time_s;
    Grid2D<float> next_burn_fraction = dynamic_.burn_fraction;
    Grid2D<float> next_intensity = dynamic_.fireline_intensity_kwpm;
    Grid2D<std::uint8_t> next_state = dynamic_.cell_state;

    const float dt = static_cast<float>(dt_s);
    const auto s = spec();

#ifdef WF_HAS_OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (long long work_i = 0; work_i < static_cast<long long>(work_items.size()); ++work_i) {
        const auto& item = work_items[static_cast<std::size_t>(work_i)];
        const auto idx = item.idx;
        if (landscape_.burnable_mask[idx] == 0U) {
            next_intensity[idx] = 0.0f;
            continue;
        }

        const std::size_t x = idx % s.width;
        const std::size_t y = idx / s.width;
        const bool burning = dynamic_.cell_state[idx] == static_cast<std::uint8_t>(CellState::Burning);
        SpreadResult spread{};
        float phi1 = item.phi0;
        if (item.requires_spread) {
            spread = computeSpread(x, y, item.normal);
            const float ros = spread.final_ros_mps;
            phi1 = item.phi0 - dt * ros * item.grad_mag;
        }
        next_phi[idx] = phi1;

        if (item.requires_spread && item.phi0 > 0.0f && phi1 <= 0.0f) {
            const float frac = item.phi0 / std::max(item.phi0 - phi1, 1.0e-5f);
            next_arrival[idx] = std::min(next_arrival[idx], sim_time_s_ + std::clamp(frac, 0.0f, 1.0f) * dt_s);
            next_state[idx] = static_cast<std::uint8_t>(CellState::Burning);
            next_burn_fraction[idx] = std::max(next_burn_fraction[idx], 0.03f);
        }

        const bool burning_or_inside = (item.phi0 <= 0.0f) || (phi1 <= 0.0f) || burning;
        if (!burning_or_inside) {
            continue;
        }

        const auto& fuel = fuel_catalog_.get(landscape_.fuel_model_id[idx]);
        const float burn_duration_s = std::max(1.0f, fuel.burn_duration_s);
        const float new_burn_fraction = std::clamp(dynamic_.burn_fraction[idx] + dt / burn_duration_s, 0.0f, 1.0f);
        next_burn_fraction[idx] = new_burn_fraction;

        const float residual = 1.0f - new_burn_fraction;
        if (item.requires_spread) {
            next_intensity[idx] = spread.final_intensity_kwpm * residual;
        } else {
            const float prior_residual = std::max(1.0f - dynamic_.burn_fraction[idx], 1.0e-4f);
            next_intensity[idx] = dynamic_.fireline_intensity_kwpm[idx] * (residual / prior_residual);
        }
        next_state[idx] = residual > 0.0f ? static_cast<std::uint8_t>(CellState::Burning)
                                          : static_cast<std::uint8_t>(CellState::Burned);
    }

    dynamic_.phi = std::move(next_phi);
    dynamic_.arrival_time_s = std::move(next_arrival);
    dynamic_.burn_fraction = std::move(next_burn_fraction);
    dynamic_.fireline_intensity_kwpm = std::move(next_intensity);
    dynamic_.cell_state = std::move(next_state);
}

void WildfireEngine::generateSpottingEvents(double) {
    if (!config_.enable_spotting || sim_time_s_ + 1.0e-9 < next_spotting_time_s_) {
        return;
    }

    const auto s = spec();
    std::size_t emitted = 0;
    const std::uint64_t time_bucket = static_cast<std::uint64_t>(std::floor(sim_time_s_ / std::max(1.0, config_.spotting_interval_s)));

    for (const auto& tile : active_tiles_) {
        if (emitted >= config_.spotting_max_events_per_step) {
            break;
        }
        const std::size_t x0 = static_cast<std::size_t>(tile.x) * config_.tile_cells;
        const std::size_t y0 = static_cast<std::size_t>(tile.y) * config_.tile_cells;
        const std::size_t x1 = std::min(s.width, x0 + config_.tile_cells);
        const std::size_t y1 = std::min(s.height, y0 + config_.tile_cells);

        for (std::size_t y = y0; y < y1 && emitted < config_.spotting_max_events_per_step; ++y) {
            for (std::size_t x = x0; x < x1 && emitted < config_.spotting_max_events_per_step; ++x) {
                const auto idx = dynamic_.phi.index(x, y);
                if (dynamic_.cell_state[idx] != static_cast<std::uint8_t>(CellState::Burning)) {
                    continue;
                }
                if (!cellTouchesPositivePhi(x, y)) {
                    continue;
                }

                const auto fuel_id = landscape_.fuel_model_id[idx];
                if (!fuel_catalog_.contains(fuel_id)) {
                    continue;
                }
                const auto& fuel = fuel_catalog_.get(fuel_id);
                const auto grad = phiGradient(x, y);
                const auto spread = computeSpread(x, y, normalize(grad));
                const float intensity = spread.final_intensity_kwpm;
                if (intensity < config_.spotting_min_intensity_kwpm || fuel.spotting_potential <= 0.0f) {
                    continue;
                }

                const auto weather = weather_timeline_.empty() ? WeatherSample{} : weather_timeline_.sample(x, y, sim_time_s_);
                const float wind_speed = weather.wind_mps.length();
                if (wind_speed < config_.spotting_min_transport_wind_mps &&
                    spread.crown_fraction_burned < config_.spotting_low_wind_crown_threshold) {
                    continue;
                }

                const float event_prob = computeSpottingEventProbability(
                    config_,
                    fuel.spotting_potential,
                    intensity,
                    wind_speed,
                    spread.crown_fraction_burned);

                // Hash the cell index and spotting interval bucket so spotting stays deterministic.
                const std::uint64_t key = (static_cast<std::uint64_t>(idx) << 21) ^ (time_bucket * 0x9E3779B9ull);
                if (hashUnit(key) > event_prob) {
                    continue;
                }

                const float mean_distance = computeSpottingMeanDistanceM(
                    config_,
                    intensity,
                    wind_speed,
                    spread.crown_fraction_burned);
                const float sigma_ln = config_.spotting_distance_sigma_ln;
                const float z = approxNormal(key + 11ull, key + 31ull);
                const float distance_m = std::clamp(
                    std::exp(std::log(std::max(1.0f, mean_distance)) - 0.5f * sigma_ln * sigma_ln + sigma_ln * z),
                    spec().cell_size_m, config_.spotting_max_distance_m);

                Vec2f dir = normalize(weather.wind_mps, spread.heading);
                const float angle_sigma = computeSpottingAngleSigmaRad(config_, wind_speed);
                dir = normalize(rotateVec(dir, angle_sigma * approxNormal(key + 51ull, key + 71ull)), spread.heading);

                const Vec2f source = dynamic_.phi.cellCenter(x, y);
                const Vec2f landing = source + dir * distance_m;
                const auto landing_cell = dynamic_.phi.worldToCell(landing);
                if (!landing_cell) {
                    continue;
                }

                const auto lidx = dynamic_.phi.index(static_cast<std::size_t>(landing_cell->x), static_cast<std::size_t>(landing_cell->y));
                if (landscape_.burnable_mask[lidx] == 0U || dynamic_.cell_state[lidx] != static_cast<std::uint8_t>(CellState::Unburned)) {
                    continue;
                }

                const float ignition_moisture = moisture_.dead_1h[lidx];
                const float wetness_penalty = 0.45f * dynamic_.water_load[lidx] + 0.30f * dynamic_.retardant_load[lidx] + 0.50f * dynamic_.barrier_strength[lidx];
                const float ignition_prob = computeSpottingIgnitionProbability(
                    config_,
                    intensity,
                    wind_speed,
                    spread.crown_fraction_burned,
                    ignition_moisture,
                    wetness_penalty);

                if (hashUnit(key + 101ull) > ignition_prob) {
                    continue;
                }

                const float travel_s = distance_m / std::max(config_.spotting_min_travel_speed_mps, wind_speed * config_.spotting_travel_wind_multiplier);
                submit(Command{
                    next_command_sequence_++,
                    IgnitePointCommand{
                        .apply_time_s = sim_time_s_ + travel_s,
                        .center_m = landing,
                        .radius_m = 0.55f * spec().cell_size_m,
                        .label = "spot-ignition"
                    }
                });
                ++emitted;
            }
        }
    }

    next_spotting_time_s_ = sim_time_s_ + config_.spotting_interval_s;
}

void WildfireEngine::reinitializePhi() {
    const auto s = spec();
    // Rebuild a signed-distance-like phi field from the current interface using a Dijkstra sweep.
    std::vector<float> dist(dynamic_.phi.size(), std::numeric_limits<float>::max());
    std::vector<std::uint8_t> inside(dynamic_.phi.size(), 0U);
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;

    auto sign_at = [&](int x, int y) {
        const auto idx = dynamic_.phi.indexClamped(x, y);
        return dynamic_.phi[idx] <= 0.0f;
    };

    for (std::size_t y = 0; y < s.height; ++y) {
        for (std::size_t x = 0; x < s.width; ++x) {
            const auto idx = dynamic_.phi.index(x, y);
            if (landscape_.burnable_mask[idx] == 0U) {
                inside[idx] = 0U;
                continue;
            }
            inside[idx] = dynamic_.phi[idx] <= 0.0f ? 1U : 0U;
            bool interface_cell = false;
            interface_cell = interface_cell || (sign_at(static_cast<int>(x), static_cast<int>(y)) != sign_at(static_cast<int>(x) - 1, static_cast<int>(y)));
            interface_cell = interface_cell || (sign_at(static_cast<int>(x), static_cast<int>(y)) != sign_at(static_cast<int>(x) + 1, static_cast<int>(y)));
            interface_cell = interface_cell || (sign_at(static_cast<int>(x), static_cast<int>(y)) != sign_at(static_cast<int>(x), static_cast<int>(y) - 1));
            interface_cell = interface_cell || (sign_at(static_cast<int>(x), static_cast<int>(y)) != sign_at(static_cast<int>(x), static_cast<int>(y) + 1));
            if (interface_cell) {
                dist[idx] = 0.0f;
                pq.push(Node{0.0f, idx});
            }
        }
    }

    const std::array<int, 8> dx{{-1, 1, 0, 0, -1, -1, 1, 1}};
    const std::array<int, 8> dy{{0, 0, -1, 1, -1, 1, -1, 1}};
    const std::array<float, 8> dd{{1.0f, 1.0f, 1.0f, 1.0f, kSqrt2, kSqrt2, kSqrt2, kSqrt2}};

    while (!pq.empty()) {
        const auto node = pq.top();
        pq.pop();
        if (node.dist > dist[node.idx]) {
            continue;
        }

        const std::size_t x = node.idx % s.width;
        const std::size_t y = node.idx / s.width;
        for (std::size_t k = 0; k < dx.size(); ++k) {
            const int nx = static_cast<int>(x) + dx[k];
            const int ny = static_cast<int>(y) + dy[k];
            if (!dynamic_.phi.inBounds(nx, ny)) {
                continue;
            }
            const auto nidx = dynamic_.phi.index(static_cast<std::size_t>(nx), static_cast<std::size_t>(ny));
            if (landscape_.burnable_mask[nidx] == 0U) {
                continue;
            }
            const float candidate = node.dist + dd[k] * s.cell_size_m;
            if (candidate < dist[nidx]) {
                dist[nidx] = candidate;
                pq.push(Node{candidate, nidx});
            }
        }
    }

    for (std::size_t idx = 0; idx < dynamic_.phi.size(); ++idx) {
        if (landscape_.burnable_mask[idx] == 0U) {
            dynamic_.phi[idx] = kHugePhi;
            continue;
        }
        float d = std::isfinite(dist[idx]) ? dist[idx] : kHugePhi;
        if (std::isfinite(d)) {
            d = std::max(d, 0.05f * s.cell_size_m);
        }
        dynamic_.phi[idx] = inside[idx] != 0U ? -d : d;
    }
}

std::vector<FrontSample> WildfireEngine::extractFrontSamples() const {
    std::vector<FrontSample> out;
    const auto s = spec();
    out.reserve(active_tiles_.size() * 24U);

    for (const auto& tile : active_tiles_) {
        const std::size_t x0 = static_cast<std::size_t>(tile.x) * config_.tile_cells;
        const std::size_t y0 = static_cast<std::size_t>(tile.y) * config_.tile_cells;
        const std::size_t x1 = std::min(s.width, x0 + config_.tile_cells);
        const std::size_t y1 = std::min(s.height, y0 + config_.tile_cells);

        for (std::size_t y = y0; y < y1; ++y) {
            for (std::size_t x = x0; x < x1; ++x) {
                const auto idx = dynamic_.phi.index(x, y);
                if (dynamic_.cell_state[idx] != static_cast<std::uint8_t>(CellState::Burning) || dynamic_.phi[idx] > 0.0f) {
                    continue;
                }
                if (cellTouchesPositivePhi(x, y)) {
                    const auto spread = computeSpread(x, y, normalize(phiGradient(x, y)));
                    out.push_back({dynamic_.phi.cellCenter(x, y), dynamic_.fireline_intensity_kwpm[idx], spread.final_ros_mps});
                }
            }
        }
    }
    return out;
}

Bounds2f WildfireEngine::activeBounds() const {
    Bounds2f b;
    if (active_tiles_.empty()) {
        return b;
    }
    for (const auto& tile : active_tiles_) {
        const float x0 = spec().origin_m.x + static_cast<float>(tile.x) * static_cast<float>(config_.tile_cells) * spec().cell_size_m;
        const float y0 = spec().origin_m.y + static_cast<float>(tile.y) * static_cast<float>(config_.tile_cells) * spec().cell_size_m;
        const float x1 = x0 + static_cast<float>(config_.tile_cells) * spec().cell_size_m;
        const float y1 = y0 + static_cast<float>(config_.tile_cells) * spec().cell_size_m;
        b.expand({x0, y0});
        b.expand({x1, y1});
    }
    return b;
}

FrameDelta WildfireEngine::buildFrameDelta(bool include_tile_payloads) {
    auto applied_commands = std::move(recently_applied_commands_);
    recently_applied_commands_.clear();
    return composeFrameDelta(include_tile_payloads, applied_commands);
}

FrameDelta WildfireEngine::peekFrameDelta(bool include_tile_payloads) const {
    return composeFrameDelta(include_tile_payloads, recently_applied_commands_);
}

FrameDelta WildfireEngine::composeFrameDelta(
    bool include_tile_payloads,
    const std::vector<AppliedCommandInfo>& applied_commands) const {
    FrameDelta frame;
    frame.sim_time_s = sim_time_s_;
    frame.active_bounds_m = activeBounds();
    frame.front_samples = extractFrontSamples();
    frame.applied_commands = applied_commands;

    if (!include_tile_payloads) {
        return frame;
    }

    const auto s = spec();
    for (const auto& tile : active_tiles_) {
        const std::size_t x0 = static_cast<std::size_t>(tile.x) * config_.tile_cells;
        const std::size_t y0 = static_cast<std::size_t>(tile.y) * config_.tile_cells;
        const std::size_t width = std::min(config_.tile_cells, s.width - x0);
        const std::size_t height = std::min(config_.tile_cells, s.height - y0);

        TilePayload payload;
        payload.tile = tile;
        payload.width = width;
        payload.height = height;
        payload.phi.reserve(width * height);
        payload.burn_fraction.reserve(width * height);
        payload.intensity_kwpm.reserve(width * height);
        payload.retardant_load.reserve(width * height);
        payload.water_load.reserve(width * height);
        payload.barrier_strength.reserve(width * height);

        for (std::size_t y = y0; y < y0 + height; ++y) {
            for (std::size_t x = x0; x < x0 + width; ++x) {
                const auto idx = dynamic_.phi.index(x, y);
                payload.phi.push_back(dynamic_.phi[idx]);
                payload.burn_fraction.push_back(dynamic_.burn_fraction[idx]);
                payload.intensity_kwpm.push_back(dynamic_.fireline_intensity_kwpm[idx]);
                payload.retardant_load.push_back(dynamic_.retardant_load[idx]);
                payload.water_load.push_back(dynamic_.water_load[idx]);
                payload.barrier_strength.push_back(dynamic_.barrier_strength[idx]);
            }
        }

        frame.tiles.push_back(std::move(payload));
    }

    return frame;
}

SnapshotSummary WildfireEngine::summary() const {
    SnapshotSummary out;
    out.sim_time_s = sim_time_s_;
    out.active_tile_count = active_tiles_.size();
    out.active_fireline_length_m = static_cast<float>(extractFrontSamples().size()) * dynamic_.phi.cellSizeM();
    out.queued_command_count = command_queue_.size();

    const float cell_area_m2 = dynamic_.phi.cellSizeM() * dynamic_.phi.cellSizeM();
    std::size_t burning = 0;
    std::size_t burned = 0;
    std::size_t footprint = 0;
    for (std::size_t idx = 0; idx < dynamic_.cell_state.size(); ++idx) {
        if (dynamic_.cell_state[idx] == static_cast<std::uint8_t>(CellState::Burning)) {
            ++burning;
        } else if (dynamic_.cell_state[idx] == static_cast<std::uint8_t>(CellState::Burned)) {
            ++burned;
        }
        if (isFiniteArrival(dynamic_.arrival_time_s[idx])) {
            ++footprint;
        }
    }

    out.burning_cell_count = burning;
    out.burned_cell_count = burned;
    out.burned_area_acres = static_cast<float>(footprint) * cell_area_m2 / 4046.8564224f;
    return out;
}

} // namespace wf
