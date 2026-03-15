#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace wf {

struct FuelModel {
    std::uint16_t id = 0;
    std::string code;
    std::string name;

    float dead_1h_load_kgpm2 = 0.10f;
    float dead_10h_load_kgpm2 = 0.05f;
    float dead_100h_load_kgpm2 = 0.02f;
    float live_herb_load_kgpm2 = 0.0f;
    float live_woody_load_kgpm2 = 0.0f;

    float fuel_bed_depth_m = 0.20f;
    float savr_inv_m = 3500.0f;
    float particle_density_kgpm3 = 512.7f;

    float heat_content_dead_kjpkg = 18600.0f;
    float heat_content_live_kjpkg = 18600.0f;
    float total_mineral_content = 0.0555f;
    float effective_mineral_content = 0.0100f;
    float dead_moisture_of_extinction = 0.30f;
    float live_moisture_of_extinction = 1.20f;

    float wind_adjustment_open = 0.50f;
    float wind_adjustment_sheltered = 0.20f;

    bool dynamic_herbaceous = false;

    float retardant_sensitivity = 0.70f;
    float water_sensitivity = 1.00f;

    float flaming_consumption_fraction = 0.75f;
    float burn_duration_s = 600.0f;
    float foliar_moisture_pct = 100.0f;
    float crown_loading_depth_m = 4.0f;
    float canopy_heat_content_kjpkg = 18000.0f;

    float max_length_to_breadth = 8.0f;
    float line_breach_intensity_kwpm = 4000.0f;
    float line_breach_exponent = 1.4f;

    float acceleration_tau_s = 90.0f;
    float spotting_potential = 0.3f;

    float spread_rate_adjustment = 1.0f;

    [[nodiscard]] float totalDeadLoad() const {
        return dead_1h_load_kgpm2 + dead_10h_load_kgpm2 + dead_100h_load_kgpm2;
    }

    [[nodiscard]] float totalLiveLoad() const {
        return live_herb_load_kgpm2 + live_woody_load_kgpm2;
    }

    [[nodiscard]] float totalLoad() const {
        return totalDeadLoad() + totalLiveLoad();
    }
};

class FuelCatalog {
public:
    void add(FuelModel model);
    [[nodiscard]] bool contains(std::uint16_t id) const;
    [[nodiscard]] const FuelModel& get(std::uint16_t id) const;

    static FuelCatalog makeApproximateFBFM40Catalog();

private:
    std::vector<FuelModel> ordered_{};
    std::unordered_map<std::uint16_t, std::size_t> by_id_{};
};

} // namespace wf
