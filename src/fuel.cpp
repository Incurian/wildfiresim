#include "wf/fuel.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace wf {

void FuelCatalog::add(FuelModel model) {
    by_id_[model.id] = ordered_.size();
    ordered_.push_back(std::move(model));
}

bool FuelCatalog::contains(std::uint16_t id) const {
    return by_id_.find(id) != by_id_.end();
}

const FuelModel& FuelCatalog::get(std::uint16_t id) const {
    const auto it = by_id_.find(id);
    if (it == by_id_.end()) {
        throw std::out_of_range("unknown fuel model id");
    }
    return ordered_[it->second];
}

FuelCatalog FuelCatalog::makeApproximateFBFM40Catalog() {
    FuelCatalog c;

    c.add(FuelModel{
        .id = 0,
        .code = "NB",
        .name = "Nonburnable",
        .dead_1h_load_kgpm2 = 0.0f,
        .dead_10h_load_kgpm2 = 0.0f,
        .dead_100h_load_kgpm2 = 0.0f,
        .live_herb_load_kgpm2 = 0.0f,
        .live_woody_load_kgpm2 = 0.0f,
        .fuel_bed_depth_m = 0.05f,
        .savr_inv_m = 1500.0f,
        .heat_content_dead_kjpkg = 0.0f,
        .heat_content_live_kjpkg = 0.0f,
        .dead_moisture_of_extinction = 1.5f,
        .live_moisture_of_extinction = 2.0f,
        .wind_adjustment_open = 1.0f,
        .wind_adjustment_sheltered = 1.0f,
        .flaming_consumption_fraction = 0.0f,
        .burn_duration_s = 1.0f,
        .foliar_moisture_pct = 100.0f,
        .crown_loading_depth_m = 0.0f,
        .canopy_heat_content_kjpkg = 18000.0f,
        .max_length_to_breadth = 8.0f,
        .line_breach_intensity_kwpm = 4000.0f,
        .line_breach_exponent = 1.4f,
        .acceleration_tau_s = 90.0f,
        .spotting_potential = 0.0f,
        .spread_rate_adjustment = 0.0f
    });

    auto add_grass = [&](int n, float dead1, float liveh, float depth, float savr, float mex, float adj, float tau, float spotting) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(100 + n),
            .code = "GR" + std::to_string(n),
            .name = "Approximate grass fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = 0.02f + 0.01f * n,
            .dead_100h_load_kgpm2 = 0.01f + 0.004f * n,
            .live_herb_load_kgpm2 = liveh,
            .live_woody_load_kgpm2 = 0.01f * static_cast<float>(n > 4),
            .fuel_bed_depth_m = depth,
            .savr_inv_m = savr,
            .dead_moisture_of_extinction = mex,
            .live_moisture_of_extinction = 1.40f,
            .wind_adjustment_open = 0.55f,
            .wind_adjustment_sheltered = 0.28f,
            .dynamic_herbaceous = true,
            .retardant_sensitivity = 0.75f,
            .water_sensitivity = 1.05f,
            .flaming_consumption_fraction = 0.85f,
            .burn_duration_s = 120.0f + 25.0f * n,
            .foliar_moisture_pct = 80.0f,
            .crown_loading_depth_m = 1.0f,
            .max_length_to_breadth = 9.0f,
            .line_breach_intensity_kwpm = 2600.0f + 150.0f * n,
            .acceleration_tau_s = tau,
            .spotting_potential = spotting,
            .spread_rate_adjustment = adj
        });
    };

    add_grass(1, 0.08f, 0.10f, 0.25f, 7200.0f, 0.15f, 1.02f, 35.0f, 0.15f);
    add_grass(2, 0.10f, 0.18f, 0.30f, 7000.0f, 0.15f, 1.02f, 35.0f, 0.18f);
    add_grass(3, 0.16f, 0.26f, 0.45f, 6900.0f, 0.20f, 1.00f, 45.0f, 0.20f);
    add_grass(4, 0.21f, 0.34f, 0.55f, 6800.0f, 0.15f, 1.04f, 45.0f, 0.22f);
    add_grass(5, 0.14f, 0.40f, 0.60f, 6000.0f, 0.40f, 0.92f, 55.0f, 0.18f);
    add_grass(6, 0.20f, 0.48f, 0.90f, 5600.0f, 0.40f, 0.94f, 60.0f, 0.22f);
    add_grass(7, 0.26f, 0.60f, 1.20f, 5200.0f, 0.15f, 0.98f, 60.0f, 0.28f);
    add_grass(8, 0.32f, 0.70f, 1.35f, 5000.0f, 0.15f, 0.99f, 65.0f, 0.30f);
    add_grass(9, 0.38f, 0.82f, 1.55f, 4800.0f, 0.15f, 1.00f, 70.0f, 0.34f);

    auto add_grass_shrub = [&](int n, float dead1, float liveh, float livew, float depth, float mex, float adj) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(120 + n),
            .code = "GS" + std::to_string(n),
            .name = "Approximate grass-shrub fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = 0.05f + 0.02f * n,
            .dead_100h_load_kgpm2 = 0.03f + 0.02f * n,
            .live_herb_load_kgpm2 = liveh,
            .live_woody_load_kgpm2 = livew,
            .fuel_bed_depth_m = depth,
            .savr_inv_m = 4300.0f - 150.0f * n,
            .dead_moisture_of_extinction = mex,
            .live_moisture_of_extinction = 1.60f,
            .wind_adjustment_open = 0.48f,
            .wind_adjustment_sheltered = 0.24f,
            .dynamic_herbaceous = true,
            .retardant_sensitivity = 0.78f,
            .water_sensitivity = 0.92f,
            .flaming_consumption_fraction = 0.80f,
            .burn_duration_s = 300.0f + 80.0f * n,
            .foliar_moisture_pct = 90.0f,
            .crown_loading_depth_m = 1.5f,
            .max_length_to_breadth = 8.5f,
            .line_breach_intensity_kwpm = 3600.0f + 300.0f * n,
            .acceleration_tau_s = 75.0f + 15.0f * n,
            .spotting_potential = 0.28f + 0.06f * n,
            .spread_rate_adjustment = adj
        });
    };

    add_grass_shrub(1, 0.12f, 0.12f, 0.18f, 0.30f, 0.15f, 1.00f);
    add_grass_shrub(2, 0.18f, 0.16f, 0.28f, 0.50f, 0.15f, 0.99f);
    add_grass_shrub(3, 0.25f, 0.22f, 0.40f, 0.80f, 0.40f, 0.94f);
    add_grass_shrub(4, 0.30f, 0.26f, 0.55f, 1.10f, 0.40f, 0.92f);

    auto add_shrub = [&](int n, float dead1, float livew, float depth, float mex, float adj, float spotting) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(140 + n),
            .code = "SH" + std::to_string(n),
            .name = "Approximate shrub fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = 0.08f + 0.03f * n,
            .dead_100h_load_kgpm2 = 0.04f + 0.03f * n,
            .live_herb_load_kgpm2 = 0.02f * static_cast<float>(n <= 3),
            .live_woody_load_kgpm2 = livew,
            .fuel_bed_depth_m = depth,
            .savr_inv_m = 3600.0f - 120.0f * n,
            .dead_moisture_of_extinction = mex,
            .live_moisture_of_extinction = 1.80f,
            .wind_adjustment_open = 0.42f,
            .wind_adjustment_sheltered = 0.22f,
            .dynamic_herbaceous = false,
            .retardant_sensitivity = 0.86f,
            .water_sensitivity = 0.80f,
            .flaming_consumption_fraction = 0.72f,
            .burn_duration_s = 700.0f + 130.0f * n,
            .foliar_moisture_pct = 85.0f + 2.0f * n,
            .crown_loading_depth_m = 2.0f + 0.15f * n,
            .max_length_to_breadth = 7.5f,
            .line_breach_intensity_kwpm = 4800.0f + 350.0f * n,
            .acceleration_tau_s = 120.0f + 12.0f * n,
            .spotting_potential = spotting,
            .spread_rate_adjustment = adj
        });
    };

    add_shrub(1, 0.18f, 0.30f, 0.30f, 0.15f, 1.00f, 0.25f);
    add_shrub(2, 0.22f, 0.50f, 0.50f, 0.15f, 1.00f, 0.30f);
    add_shrub(3, 0.28f, 0.70f, 0.90f, 0.40f, 0.94f, 0.34f);
    add_shrub(4, 0.34f, 0.92f, 1.20f, 0.30f, 0.95f, 0.38f);
    add_shrub(5, 0.42f, 1.05f, 1.50f, 0.15f, 0.98f, 0.42f);
    add_shrub(6, 0.48f, 1.20f, 1.80f, 0.30f, 0.95f, 0.48f);
    add_shrub(7, 0.54f, 1.35f, 2.00f, 0.15f, 0.99f, 0.50f);
    add_shrub(8, 0.60f, 1.48f, 2.30f, 0.40f, 0.94f, 0.54f);
    add_shrub(9, 0.68f, 1.65f, 2.50f, 0.15f, 1.00f, 0.58f);

    auto add_tu = [&](int n, float dead1, float liveh, float livew, float depth, float adj, float spotting) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(160 + n),
            .code = "TU" + std::to_string(n),
            .name = "Approximate timber-understory fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = 0.10f + 0.03f * n,
            .dead_100h_load_kgpm2 = 0.08f + 0.04f * n,
            .live_herb_load_kgpm2 = liveh,
            .live_woody_load_kgpm2 = livew,
            .fuel_bed_depth_m = depth,
            .savr_inv_m = 2900.0f - 80.0f * n,
            .dead_moisture_of_extinction = 0.25f + 0.03f * static_cast<float>(n >= 3),
            .live_moisture_of_extinction = 1.50f,
            .wind_adjustment_open = 0.32f,
            .wind_adjustment_sheltered = 0.18f,
            .dynamic_herbaceous = n <= 2,
            .retardant_sensitivity = 0.74f,
            .water_sensitivity = 0.92f,
            .flaming_consumption_fraction = 0.78f,
            .burn_duration_s = 900.0f + 150.0f * n,
            .foliar_moisture_pct = 95.0f,
            .crown_loading_depth_m = 4.2f,
            .max_length_to_breadth = 6.8f,
            .line_breach_intensity_kwpm = 4700.0f + 350.0f * n,
            .acceleration_tau_s = 115.0f + 15.0f * n,
            .spotting_potential = spotting,
            .spread_rate_adjustment = adj
        });
    };

    add_tu(1, 0.20f, 0.20f, 0.18f, 0.30f, 0.98f, 0.28f);
    add_tu(2, 0.26f, 0.24f, 0.28f, 0.45f, 0.98f, 0.30f);
    add_tu(3, 0.32f, 0.16f, 0.40f, 0.80f, 0.95f, 0.35f);
    add_tu(4, 0.40f, 0.10f, 0.55f, 1.10f, 0.94f, 0.40f);
    add_tu(5, 0.52f, 0.08f, 0.72f, 1.40f, 0.92f, 0.46f);

    auto add_tl = [&](int n, float dead1, float dead10, float dead100, float depth, float mex, float adj, float spotting) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(180 + n),
            .code = "TL" + std::to_string(n),
            .name = "Approximate timber-litter fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = dead10,
            .dead_100h_load_kgpm2 = dead100,
            .live_herb_load_kgpm2 = 0.0f,
            .live_woody_load_kgpm2 = 0.02f * static_cast<float>(n >= 5),
            .fuel_bed_depth_m = depth,
            .savr_inv_m = 2200.0f - 60.0f * n,
            .dead_moisture_of_extinction = mex,
            .live_moisture_of_extinction = 1.40f,
            .wind_adjustment_open = 0.26f,
            .wind_adjustment_sheltered = 0.14f,
            .dynamic_herbaceous = false,
            .retardant_sensitivity = 0.66f,
            .water_sensitivity = 1.02f,
            .flaming_consumption_fraction = 0.86f,
            .burn_duration_s = 1200.0f + 170.0f * n,
            .foliar_moisture_pct = 100.0f,
            .crown_loading_depth_m = 4.5f,
            .max_length_to_breadth = 5.8f,
            .line_breach_intensity_kwpm = 3800.0f + 240.0f * n,
            .acceleration_tau_s = 150.0f + 15.0f * n,
            .spotting_potential = spotting,
            .spread_rate_adjustment = adj
        });
    };

    add_tl(1, 0.10f, 0.04f, 0.02f, 0.05f, 0.25f, 0.88f, 0.10f);
    add_tl(2, 0.14f, 0.05f, 0.03f, 0.06f, 0.25f, 0.90f, 0.11f);
    add_tl(3, 0.18f, 0.07f, 0.04f, 0.08f, 0.20f, 0.93f, 0.12f);
    add_tl(4, 0.24f, 0.08f, 0.05f, 0.10f, 0.25f, 0.92f, 0.14f);
    add_tl(5, 0.34f, 0.12f, 0.08f, 0.12f, 0.25f, 0.95f, 0.18f);
    add_tl(6, 0.44f, 0.15f, 0.10f, 0.16f, 0.25f, 0.95f, 0.22f);
    add_tl(7, 0.56f, 0.20f, 0.12f, 0.20f, 0.25f, 0.96f, 0.24f);
    add_tl(8, 0.68f, 0.26f, 0.15f, 0.24f, 0.35f, 0.93f, 0.28f);
    add_tl(9, 0.80f, 0.32f, 0.18f, 0.28f, 0.35f, 0.93f, 0.30f);

    auto add_sb = [&](int n, float dead1, float dead10, float dead100, float depth, float adj, float spotting) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(200 + n),
            .code = "SB" + std::to_string(n),
            .name = "Approximate slash-blowdown fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = dead10,
            .dead_100h_load_kgpm2 = dead100,
            .live_herb_load_kgpm2 = 0.02f * static_cast<float>(n <= 2),
            .live_woody_load_kgpm2 = 0.06f * static_cast<float>(n <= 2),
            .fuel_bed_depth_m = depth,
            .savr_inv_m = 2600.0f - 120.0f * n,
            .dead_moisture_of_extinction = 0.25f + 0.05f * static_cast<float>(n >= 3),
            .live_moisture_of_extinction = 1.30f,
            .wind_adjustment_open = 0.34f,
            .wind_adjustment_sheltered = 0.18f,
            .dynamic_herbaceous = false,
            .retardant_sensitivity = 0.62f,
            .water_sensitivity = 0.90f,
            .flaming_consumption_fraction = 0.70f,
            .burn_duration_s = 1800.0f + 320.0f * n,
            .foliar_moisture_pct = 100.0f,
            .crown_loading_depth_m = 5.0f,
            .max_length_to_breadth = 6.4f,
            .line_breach_intensity_kwpm = 6200.0f + 800.0f * n,
            .acceleration_tau_s = 180.0f + 20.0f * n,
            .spotting_potential = spotting,
            .spread_rate_adjustment = adj
        });
    };

    add_sb(1, 0.48f, 0.26f, 0.16f, 0.40f, 0.92f, 0.32f);
    add_sb(2, 0.62f, 0.36f, 0.22f, 0.55f, 0.90f, 0.36f);
    add_sb(3, 0.82f, 0.50f, 0.32f, 0.80f, 0.88f, 0.44f);
    add_sb(4, 1.05f, 0.65f, 0.42f, 1.10f, 0.86f, 0.52f);

    return c;
}

} // namespace wf
