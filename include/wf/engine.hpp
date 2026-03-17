#pragma once

#include "wf/commands.hpp"
#include "wf/fuel.hpp"
#include "wf/grid.hpp"
#include "wf/snapshot.hpp"
#include "wf/streaming.hpp"
#include "wf/weather.hpp"

#include <deque>
#include <memory>
#include <optional>
#include <vector>

namespace wf {

enum class CellState : std::uint8_t {
    Unburned = 0,
    Burning = 1,
    Burned = 2,
};

struct LandscapeStatic {
    Grid2D<std::uint16_t> fuel_model_id;
    Grid2D<float> elevation_m;
    Grid2D<float> slope_x;
    Grid2D<float> slope_y;
    Grid2D<float> canopy_cover;
    Grid2D<float> canopy_base_height_m;
    Grid2D<float> canopy_bulk_density;
    Grid2D<std::uint8_t> burnable_mask;
};

struct DynamicFields {
    Grid2D<float> phi;
    Grid2D<double> arrival_time_s;
    Grid2D<float> burn_fraction;
    Grid2D<float> fireline_intensity_kwpm;
    Grid2D<float> retardant_load;
    Grid2D<float> water_load;
    Grid2D<float> barrier_strength;
    Grid2D<float> retardant_decay_lambda_ps;
    Grid2D<float> water_decay_lambda_ps;
    Grid2D<float> barrier_decay_lambda_ps;
    Grid2D<std::uint8_t> cell_state;
};

struct EngineConfig {
    float cell_size_m = 20.0f;
    std::size_t tile_cells = 64;
    float active_band_m = 120.0f;
    double min_dt_s = 0.25;
    double max_dt_s = 4.0;
    double target_publish_interval_s = 2.0;
    double moisture_update_interval_s = 300.0;
    double phi_reinit_interval_s = 20.0;
    bool enable_crown_fire = true;
    bool enable_spotting = true;
    bool enable_terrain_wind_correction = true;
    bool stream_tile_payloads = true;
    float terrain_wind_effect_scale = 0.35f;

    // Spotting event-model controls.
    double spotting_interval_s = 10.0;
    float spotting_min_intensity_kwpm = 1800.0f;
    float spotting_max_distance_m = 1800.0f;
    std::size_t spotting_max_events_per_step = 64;
    float spotting_min_transport_wind_mps = 1.5f;
    float spotting_low_wind_crown_threshold = 0.2f;
    float spotting_intensity_factor_scale_kwpm = 6000.0f;
    float spotting_intensity_factor_max = 1.6f;
    float spotting_wind_factor_scale_mps = 10.0f;
    float spotting_wind_factor_max = 1.4f;
    float spotting_event_probability_base = 0.02f;
    float spotting_event_probability_scale = 0.08f;
    float spotting_event_probability_bias = 0.40f;
    float spotting_event_probability_wind_weight = 0.80f;
    float spotting_event_probability_crown_weight = 1.20f;
    float spotting_event_probability_max = 0.40f;
    float spotting_mean_distance_base_m = 25.0f;
    float spotting_mean_distance_intensity_coeff = 0.03f;
    float spotting_mean_distance_wind_coeff = 55.0f;
    float spotting_mean_distance_crown_coeff = 180.0f;
    float spotting_mean_distance_min_m = 20.0f;
    float spotting_mean_distance_fraction_of_limit = 0.75f;
    float spotting_distance_sigma_ln = 0.42f;
    float spotting_direction_sigma_coefficient = 0.50f;
    float spotting_direction_sigma_min_rad = 0.08f;
    float spotting_direction_sigma_max_rad = 0.45f;
    float spotting_ignition_probability_base = 0.15f;
    float spotting_ignition_probability_intensity_weight = 0.35f;
    float spotting_ignition_probability_crown_weight = 0.25f;
    float spotting_ignition_probability_wind_weight = 0.18f;
    float spotting_ignition_probability_moisture_weight = 0.55f;
    float spotting_ignition_probability_min = 0.02f;
    float spotting_ignition_probability_max = 0.92f;
    float spotting_min_travel_speed_mps = 5.0f;
    float spotting_travel_wind_multiplier = 2.0f;
    // Phase-timing counters are disabled by default because they add measurement overhead.
    bool enable_phase_timing = false;
};

struct EnginePhaseTimingStats {
    std::uint64_t step_count = 0;
    double apply_due_commands_ms = 0.0;
    double rebuild_active_tiles_ms = 0.0;
    double build_active_front_work_ms = 0.0;
    double compute_stable_dt_ms = 0.0;
    double decay_overlays_ms = 0.0;
    double update_moisture_ms = 0.0;
    double advance_front_ms = 0.0;
    double generate_spotting_ms = 0.0;
    double reinitialize_phi_ms = 0.0;
    double publish_frame_ms = 0.0;
};

[[nodiscard]] float computeTerrainWindFactor(const EngineConfig& config, Vec2f wind_mps, Vec2f topo_slope);
[[nodiscard]] float computeSpottingEventProbability(
    const EngineConfig& config,
    float fuel_spotting_potential,
    float intensity_kwpm,
    float wind_speed_mps,
    float crown_fraction_burned);
[[nodiscard]] float computeSpottingMeanDistanceM(
    const EngineConfig& config,
    float intensity_kwpm,
    float wind_speed_mps,
    float crown_fraction_burned);
[[nodiscard]] float computeSpottingIgnitionProbability(
    const EngineConfig& config,
    float intensity_kwpm,
    float wind_speed_mps,
    float crown_fraction_burned,
    float ignition_moisture,
    float wetness_penalty);
[[nodiscard]] float computeSpottingAngleSigmaRad(const EngineConfig& config, float wind_speed_mps);

class WildfireEngine {
public:
    explicit WildfireEngine(EngineConfig config = {});

    void loadLandscape(LandscapeStatic landscape);
    void loadFuelCatalog(FuelCatalog catalog);
    void setWeatherTimeline(WeatherTimeline timeline);
    void attachRealtimeSink(std::shared_ptr<IRealtimeSink> sink);

    void initializeEmpty();
    void initializeFromIgnitions(const std::vector<Ignition>& ignitions);
    void initializeFromPerimeter(const Perimeter& perimeter, double sim_time_s);

    void submit(CommandPayload command);
    void submit(Command command);

    void advanceTo(double target_time_s);

    [[nodiscard]] SnapshotSummary summary() const;
    // Consumes the buffered applied-command metadata after composing the frame.
    [[nodiscard]] FrameDelta buildFrameDelta(bool include_tile_payloads);
    // Mirrors buildFrameDelta() without consuming applied-command metadata.
    [[nodiscard]] FrameDelta peekFrameDelta(bool include_tile_payloads) const;

    [[nodiscard]] const DynamicFields& dynamicFields() const { return dynamic_; }
    [[nodiscard]] const LandscapeStatic& landscape() const { return landscape_; }
    [[nodiscard]] double simTimeS() const { return sim_time_s_; }
    [[nodiscard]] const EnginePhaseTimingStats& phaseTimingStats() const { return phase_timing_stats_; }

private:
    struct SpreadResult {
        float surface_ros_mps = 0.0f;
        float final_ros_mps = 0.0f;
        float surface_intensity_kwpm = 0.0f;
        float final_intensity_kwpm = 0.0f;
        float crown_fraction_burned = 0.0f;
        Vec2f heading{1.0f, 0.0f};
    };

    struct ActiveFrontWorkItem {
        std::size_t idx = 0;
        float phi0 = 0.0f;
        float grad_mag = 0.15f;
        Vec2f normal{1.0f, 0.0f};
        bool requires_spread = true;
    };

    [[nodiscard]] WorldGridSpec spec() const;
    void requireLandscapeLoaded() const;
    void ensureDynamicAllocated();

    void applyDueCommands(double up_to_time_s);
    void applyCommand(const CommandPayload& payload);

    void paintIgnitionCircle(Vec2f center_m, float radius_m, double arrival_time_s);
    void paintIgnitionLine(const Polyline& line, double arrival_time_s);
    void paintDozerLine(const DozerLineCommand& cmd);
    void paintRetardant(const RetardantDropCommand& cmd);
    void paintWater(const HoseLineCommand& cmd);

    void decayOverlays(double dt_s);
    void markOverlayDecayActive(std::size_t idx);
    [[nodiscard]] bool overlayCellNeedsDecay(std::size_t idx) const;
    void markActiveTilesDirtyForCellBounds(int min_x, int min_y, int max_x, int max_y);
    [[nodiscard]] int activeTileRebuildHalo() const;
    [[nodiscard]] bool tileShouldBeActive(const TileCoord& tile) const;
    [[nodiscard]] std::vector<TileCoord> buildActiveTileCandidates() const;
    void resetMoistureTracking(double time_s);
    [[nodiscard]] std::vector<std::size_t> buildMoistureUpdateIndices() const;
    void catchUpMoistureTo(double target_time_s, const std::vector<std::size_t>& indices);
    void updateMoistureIfDue(double dt_s);

    [[nodiscard]] std::vector<ActiveFrontWorkItem> buildActiveFrontWorkItems() const;
    [[nodiscard]] double computeStableDt(const std::vector<ActiveFrontWorkItem>& work_items) const;
    void rebuildActiveTiles();
    void advanceFront(double dt_s, const std::vector<ActiveFrontWorkItem>& work_items);
    void reinitializePhi();
    void generateSpottingEvents(double dt_s);

    [[nodiscard]] Vec2f phiGradient(std::size_t x, std::size_t y) const;
    [[nodiscard]] bool cellTouchesPositivePhi(std::size_t x, std::size_t y) const;
    [[nodiscard]] double localArrivalEstimate(std::size_t x, std::size_t y) const;
    [[nodiscard]] SpreadResult computeSpread(std::size_t x, std::size_t y, const Vec2f& normal) const;

    [[nodiscard]] std::vector<FrontSample> extractFrontSamples() const;
    [[nodiscard]] Bounds2f activeBounds() const;
    [[nodiscard]] FrameDelta composeFrameDelta(
        bool include_tile_payloads,
        const std::vector<AppliedCommandInfo>& applied_commands) const;

    EngineConfig config_{};
    FuelCatalog fuel_catalog_{};
    WeatherTimeline weather_timeline_{};
    LandscapeStatic landscape_{};
    DynamicFields dynamic_{};
    FuelMoistureFields moisture_{};
    Grid2D<double> moisture_last_update_time_s_{};

    std::vector<TileCoord> active_tiles_{};
    std::vector<std::size_t> overlay_decay_indices_{};
    std::vector<std::uint8_t> overlay_decay_mask_{};
    std::vector<TileCoord> pending_active_tile_hints_{};
    std::deque<Command> command_queue_{};
    std::vector<AppliedCommandInfo> recently_applied_commands_{};
    std::shared_ptr<IRealtimeSink> realtime_sink_{};
    EnginePhaseTimingStats phase_timing_stats_{};

    double sim_time_s_ = 0.0;
    double next_publish_time_s_ = 0.0;
    double next_moisture_update_time_s_ = 0.0;
    double next_phi_reinit_time_s_ = 0.0;
    double next_spotting_time_s_ = 0.0;
    std::uint64_t next_command_sequence_ = 1;
    bool force_full_active_tile_rebuild_ = true;
};

} // namespace wf
