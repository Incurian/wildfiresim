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

    // Event-model controls.
    double spotting_interval_s = 10.0;
    float spotting_min_intensity_kwpm = 1800.0f;
    float spotting_max_distance_m = 1800.0f;
    std::size_t spotting_max_events_per_step = 64;
};

[[nodiscard]] float computeTerrainWindFactor(const EngineConfig& config, Vec2f wind_mps, Vec2f topo_slope);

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
    [[nodiscard]] FrameDelta buildFrameDelta(bool include_tile_payloads) const;

    [[nodiscard]] const DynamicFields& dynamicFields() const { return dynamic_; }
    [[nodiscard]] const LandscapeStatic& landscape() const { return landscape_; }
    [[nodiscard]] double simTimeS() const { return sim_time_s_; }

private:
    struct SpreadResult {
        float surface_ros_mps = 0.0f;
        float final_ros_mps = 0.0f;
        float surface_intensity_kwpm = 0.0f;
        float final_intensity_kwpm = 0.0f;
        float crown_fraction_burned = 0.0f;
        Vec2f heading{1.0f, 0.0f};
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
    void resetMoistureTracking(double time_s);
    [[nodiscard]] std::vector<std::size_t> buildMoistureUpdateIndices() const;
    void catchUpMoistureTo(double target_time_s, const std::vector<std::size_t>& indices);
    void updateMoistureIfDue(double dt_s);

    [[nodiscard]] double computeStableDt() const;
    void rebuildActiveTiles();
    void advanceFront(double dt_s);
    void reinitializePhi();
    void generateSpottingEvents(double dt_s);

    [[nodiscard]] Vec2f phiGradient(std::size_t x, std::size_t y) const;
    [[nodiscard]] double localArrivalEstimate(std::size_t x, std::size_t y) const;
    [[nodiscard]] SpreadResult computeSpread(std::size_t x, std::size_t y, const Vec2f& normal) const;

    [[nodiscard]] std::vector<FrontSample> extractFrontSamples() const;
    [[nodiscard]] Bounds2f activeBounds() const;

    EngineConfig config_{};
    FuelCatalog fuel_catalog_{};
    WeatherTimeline weather_timeline_{};
    LandscapeStatic landscape_{};
    DynamicFields dynamic_{};
    FuelMoistureFields moisture_{};
    Grid2D<double> moisture_last_update_time_s_{};

    std::vector<TileCoord> active_tiles_{};
    std::deque<Command> command_queue_{};
    std::vector<AppliedCommandInfo> recently_applied_commands_{};
    std::shared_ptr<IRealtimeSink> realtime_sink_{};

    double sim_time_s_ = 0.0;
    double next_publish_time_s_ = 0.0;
    double next_moisture_update_time_s_ = 0.0;
    double next_phi_reinit_time_s_ = 0.0;
    double next_spotting_time_s_ = 0.0;
    std::uint64_t next_command_sequence_ = 1;
};

} // namespace wf
