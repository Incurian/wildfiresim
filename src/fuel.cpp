#include "wf/fuel.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace wf {

namespace {

constexpr float kTonAcToKgM2 = 0.224170231f;
constexpr float kFtToM = 0.3048f;
constexpr float kFtInvToMInv = 3.2808399f;
constexpr float kBtuLbToKJKg = 2.3260002f;

constexpr std::uint16_t kLegacyNonburnableAliasId = 0;
constexpr std::uint16_t kLegacyNonburnableAliasTargetId = 99;

enum class FuelFamily {
    Nonburnable,
    Grass,
    GrassShrub,
    Shrub,
    TimberUnderstory,
    TimberLitter,
    SlashBlowdown,
};

struct SourceFuelModel {
    std::uint16_t id = 0;
    std::string_view code;
    std::string_view name;
    FuelFamily family = FuelFamily::Nonburnable;
    bool dynamic_herbaceous = false;
    float dead_1h_ton_ac = 0.0f;
    float dead_10h_ton_ac = 0.0f;
    float dead_100h_ton_ac = 0.0f;
    float live_herb_ton_ac = 0.0f;
    float live_woody_ton_ac = 0.0f;
    float dead_1h_savr_ft_inv = 9999.0f;
    float live_herb_savr_ft_inv = 9999.0f;
    float live_woody_savr_ft_inv = 9999.0f;
    float characteristic_savr_ft_inv = 0.0f;
    float fuel_bed_depth_ft = 0.0f;
    float heat_content_btu_lb = 0.0f;
    float dead_moisture_of_extinction_pct = 0.0f;
};

struct FamilyProfile {
    float live_moisture_of_extinction = 1.2f;
    float wind_adjustment_open = 0.5f;
    float wind_adjustment_sheltered = 0.2f;
    float retardant_sensitivity = 0.7f;
    float water_sensitivity = 1.0f;
    float flaming_consumption_fraction = 0.75f;
    float foliar_moisture_pct = 100.0f;
    float crown_loading_depth_m = 4.0f;
    float canopy_heat_content_kjpkg = 18000.0f;
    float max_length_to_breadth = 8.0f;
    float line_breach_base_kwpm = 4000.0f;
    float line_breach_scale_kwpm_per_ton_ac = 100.0f;
    float line_breach_exponent = 1.4f;
    float acceleration_base_s = 90.0f;
    float acceleration_depth_scale_s_per_ft = 10.0f;
    float spotting_base = 0.2f;
    float spotting_depth_scale = 0.02f;
    float spotting_dead100_scale = 0.0f;
    float spotting_live_woody_scale = 0.0f;
    float burn_duration_base_s = 600.0f;
    float burn_duration_depth_scale_s_per_ft = 40.0f;
    float burn_duration_coarse_scale_s_per_ton_ac = 20.0f;
    float burn_duration_live_woody_scale_s_per_ton_ac = 0.0f;
    float burn_duration_min_s = 60.0f;
    float burn_duration_max_s = 3600.0f;
};

constexpr auto kStandardFuelModels = std::to_array<SourceFuelModel>({
    SourceFuelModel{91, "NB1", "Urban/developed", FuelFamily::Nonburnable, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 9999.0f, 9999.0f, 9999.0f, 0.0f, 0.0f, 0.0f, 100.0f},
    SourceFuelModel{92, "NB2", "Snow/ice", FuelFamily::Nonburnable, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 9999.0f, 9999.0f, 9999.0f, 0.0f, 0.0f, 0.0f, 100.0f},
    SourceFuelModel{93, "NB3", "Agricultural", FuelFamily::Nonburnable, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 9999.0f, 9999.0f, 9999.0f, 0.0f, 0.0f, 0.0f, 100.0f},
    SourceFuelModel{98, "NB8", "Open water", FuelFamily::Nonburnable, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 9999.0f, 9999.0f, 9999.0f, 0.0f, 0.0f, 0.0f, 100.0f},
    SourceFuelModel{99, "NB9", "Bare ground", FuelFamily::Nonburnable, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 9999.0f, 9999.0f, 9999.0f, 0.0f, 0.0f, 0.0f, 100.0f},

    SourceFuelModel{101, "GR1", "Short, sparse, dry climate grass", FuelFamily::Grass, true, 0.1f, 0.0f, 0.0f, 0.3f, 0.0f, 2200.0f, 2000.0f, 9999.0f, 2054.0f, 0.4f, 8000.0f, 15.0f},
    SourceFuelModel{102, "GR2", "Low load, dry climate grass", FuelFamily::Grass, true, 0.1f, 0.0f, 0.0f, 1.0f, 0.0f, 2000.0f, 1800.0f, 9999.0f, 1820.0f, 1.0f, 8000.0f, 15.0f},
    SourceFuelModel{103, "GR3", "Low load, very coarse, humid climate grass", FuelFamily::Grass, true, 0.1f, 0.4f, 0.0f, 1.5f, 0.0f, 1500.0f, 1300.0f, 9999.0f, 1611.0f, 2.0f, 8000.0f, 30.0f},
    SourceFuelModel{104, "GR4", "Moderate load, dry climate grass", FuelFamily::Grass, true, 0.25f, 0.0f, 0.0f, 1.9f, 0.0f, 2000.0f, 1800.0f, 9999.0f, 1674.0f, 2.0f, 8000.0f, 15.0f},
    SourceFuelModel{105, "GR5", "Low load, humid climate grass", FuelFamily::Grass, true, 0.4f, 0.0f, 0.0f, 2.5f, 0.0f, 1800.0f, 1600.0f, 9999.0f, 1424.0f, 1.5f, 8000.0f, 40.0f},
    SourceFuelModel{106, "GR6", "Moderate load, humid climate grass", FuelFamily::Grass, true, 0.1f, 0.0f, 0.0f, 3.4f, 0.0f, 2200.0f, 2000.0f, 9999.0f, 1271.0f, 1.5f, 9000.0f, 40.0f},
    SourceFuelModel{107, "GR7", "High load, dry climate grass", FuelFamily::Grass, false, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2000.0f, 9999.0f, 9999.0f, 1416.0f, 3.0f, 8000.0f, 15.0f},
    SourceFuelModel{108, "GR8", "High load, very coarse, humid climate grass", FuelFamily::Grass, false, 0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1500.0f, 9999.0f, 9999.0f, 1252.0f, 4.0f, 8000.0f, 30.0f},
    SourceFuelModel{109, "GR9", "Very high load, humid climate grass", FuelFamily::Grass, false, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1800.0f, 9999.0f, 9999.0f, 1124.0f, 5.0f, 8000.0f, 40.0f},

    SourceFuelModel{121, "GS1", "Low load, dry climate grass-shrub", FuelFamily::GrassShrub, true, 0.2f, 0.0f, 0.0f, 0.5f, 0.65f, 2000.0f, 1800.0f, 1800.0f, 1853.0f, 0.9f, 8000.0f, 15.0f},
    SourceFuelModel{122, "GS2", "Moderate load, dry climate grass-shrub", FuelFamily::GrassShrub, true, 0.5f, 0.5f, 0.0f, 0.6f, 1.0f, 2000.0f, 1800.0f, 1800.0f, 1827.0f, 1.5f, 8000.0f, 15.0f},
    SourceFuelModel{123, "GS3", "Moderate load, humid climate grass-shrub", FuelFamily::GrassShrub, true, 0.3f, 0.25f, 0.0f, 1.45f, 1.25f, 1800.0f, 1600.0f, 1600.0f, 1831.0f, 1.8f, 8000.0f, 40.0f},
    SourceFuelModel{124, "GS4", "High load, humid climate grass-shrub", FuelFamily::GrassShrub, true, 1.9f, 0.3f, 0.1f, 3.4f, 7.1f, 1800.0f, 1600.0f, 1600.0f, 1674.0f, 2.1f, 8000.0f, 15.0f},

    SourceFuelModel{141, "SH1", "Low load, dry climate shrub", FuelFamily::Shrub, false, 0.25f, 0.25f, 0.0f, 0.0f, 1.3f, 2000.0f, 9999.0f, 1600.0f, 1674.0f, 1.0f, 8000.0f, 15.0f},
    SourceFuelModel{142, "SH2", "Moderate load, dry climate shrub", FuelFamily::Shrub, false, 1.35f, 2.4f, 0.75f, 0.0f, 3.85f, 2000.0f, 9999.0f, 1800.0f, 1672.0f, 1.0f, 8000.0f, 15.0f},
    SourceFuelModel{143, "SH3", "Moderate load, humid climate shrub", FuelFamily::Shrub, false, 0.45f, 3.0f, 0.0f, 0.0f, 6.2f, 1600.0f, 9999.0f, 1600.0f, 1612.0f, 2.4f, 8000.0f, 40.0f},
    SourceFuelModel{144, "SH4", "Low load, humid climate timber-shrub", FuelFamily::Shrub, false, 0.85f, 1.15f, 0.2f, 0.0f, 2.55f, 2000.0f, 9999.0f, 1800.0f, 1682.0f, 3.0f, 8000.0f, 30.0f},
    SourceFuelModel{145, "SH5", "High load, dry climate shrub", FuelFamily::Shrub, false, 3.6f, 2.1f, 0.0f, 0.0f, 2.9f, 750.0f, 9999.0f, 1600.0f, 1637.0f, 6.0f, 8000.0f, 15.0f},
    SourceFuelModel{146, "SH6", "Low load, humid climate shrub", FuelFamily::Shrub, false, 2.9f, 1.45f, 0.0f, 0.0f, 1.4f, 750.0f, 9999.0f, 1600.0f, 1671.0f, 2.0f, 8000.0f, 30.0f},
    SourceFuelModel{147, "SH7", "Very high load, dry climate shrub", FuelFamily::Shrub, false, 3.5f, 5.3f, 2.2f, 0.0f, 3.4f, 750.0f, 9999.0f, 1600.0f, 1568.0f, 6.0f, 8000.0f, 15.0f},
    SourceFuelModel{148, "SH8", "High load, humid climate shrub", FuelFamily::Shrub, false, 5.25f, 2.25f, 0.0f, 0.0f, 1.55f, 750.0f, 9999.0f, 1600.0f, 1383.0f, 3.0f, 8000.0f, 40.0f},
    SourceFuelModel{149, "SH9", "Very high load, humid climate shrub", FuelFamily::Shrub, false, 3.05f, 2.0f, 0.0f, 0.0f, 7.92f, 750.0f, 9999.0f, 1500.0f, 1377.0f, 4.4f, 8000.0f, 15.0f},

    SourceFuelModel{161, "TU1", "Light load, dry climate timber-grass-shrub", FuelFamily::TimberUnderstory, false, 0.2f, 0.9f, 1.5f, 0.2f, 0.9f, 2000.0f, 1800.0f, 1600.0f, 1906.0f, 0.6f, 8000.0f, 20.0f},
    SourceFuelModel{162, "TU2", "Moderate load, humid climate timber-shrub", FuelFamily::TimberUnderstory, false, 0.95f, 1.8f, 1.25f, 0.0f, 0.2f, 2000.0f, 9999.0f, 1600.0f, 1806.0f, 1.0f, 8000.0f, 30.0f},
    SourceFuelModel{163, "TU3", "Moderate load, humid climate timber-grass-shrub", FuelFamily::TimberUnderstory, false, 1.1f, 0.15f, 0.25f, 0.65f, 1.1f, 1800.0f, 1300.0f, 1600.0f, 1611.0f, 1.3f, 8000.0f, 30.0f},
    SourceFuelModel{164, "TU4", "Dwarf conifer with understory", FuelFamily::TimberUnderstory, false, 4.5f, 2.45f, 0.0f, 0.0f, 0.0f, 2300.0f, 9999.0f, 9999.0f, 1930.0f, 0.5f, 8000.0f, 12.0f},
    SourceFuelModel{165, "TU5", "Very high load, dry climate timber-shrub", FuelFamily::TimberUnderstory, false, 4.0f, 4.0f, 3.0f, 0.0f, 3.0f, 1500.0f, 9999.0f, 750.0f, 1633.0f, 1.0f, 8000.0f, 25.0f},

    SourceFuelModel{181, "TL1", "Low load, compact conifer litter", FuelFamily::TimberLitter, false, 1.0f, 2.2f, 3.6f, 0.0f, 0.0f, 2000.0f, 9999.0f, 9999.0f, 1716.0f, 0.2f, 8000.0f, 30.0f},
    SourceFuelModel{182, "TL2", "Low load broadleaf litter", FuelFamily::TimberLitter, false, 1.4f, 2.3f, 2.2f, 0.0f, 0.0f, 2000.0f, 9999.0f, 9999.0f, 1806.0f, 0.2f, 8000.0f, 25.0f},
    SourceFuelModel{183, "TL3", "Moderate load conifer litter", FuelFamily::TimberLitter, false, 0.5f, 2.2f, 2.8f, 0.0f, 0.0f, 1800.0f, 9999.0f, 9999.0f, 1532.0f, 0.3f, 8000.0f, 20.0f},
    SourceFuelModel{184, "TL4", "Small downed logs", FuelFamily::TimberLitter, false, 0.5f, 1.5f, 4.2f, 0.0f, 0.0f, 1800.0f, 9999.0f, 9999.0f, 1582.0f, 0.4f, 8000.0f, 25.0f},
    SourceFuelModel{185, "TL5", "High load conifer litter", FuelFamily::TimberLitter, false, 1.15f, 2.5f, 4.4f, 0.0f, 0.0f, 2000.0f, 9999.0f, 9999.0f, 1548.0f, 0.6f, 8000.0f, 25.0f},
    SourceFuelModel{186, "TL6", "Moderate load broadleaf litter", FuelFamily::TimberLitter, false, 2.4f, 1.2f, 1.2f, 0.0f, 0.0f, 2000.0f, 9999.0f, 9999.0f, 1774.0f, 0.3f, 8000.0f, 25.0f},
    SourceFuelModel{187, "TL7", "Large downed logs", FuelFamily::TimberLitter, false, 0.3f, 1.4f, 8.1f, 0.0f, 0.0f, 2000.0f, 9999.0f, 9999.0f, 1233.0f, 0.4f, 8000.0f, 25.0f},
    SourceFuelModel{188, "TL8", "Long-needle litter", FuelFamily::TimberLitter, false, 5.8f, 1.4f, 1.1f, 0.0f, 0.0f, 1800.0f, 9999.0f, 9999.0f, 1776.0f, 0.3f, 8000.0f, 35.0f},
    SourceFuelModel{189, "TL9", "Very high load broadleaf litter", FuelFamily::TimberLitter, false, 6.65f, 3.3f, 4.15f, 0.0f, 0.0f, 1800.0f, 9999.0f, 9999.0f, 1733.0f, 0.6f, 8000.0f, 35.0f},

    SourceFuelModel{201, "SB1", "Low load activity fuel", FuelFamily::SlashBlowdown, false, 1.5f, 3.0f, 11.0f, 0.0f, 0.0f, 2000.0f, 9999.0f, 9999.0f, 1884.0f, 1.0f, 8000.0f, 25.0f},
    SourceFuelModel{202, "SB2", "Moderate load activity fuel", FuelFamily::SlashBlowdown, false, 4.5f, 4.25f, 4.0f, 0.0f, 0.0f, 2000.0f, 9999.0f, 9999.0f, 1640.0f, 1.0f, 8000.0f, 25.0f},
    SourceFuelModel{203, "SB3", "High load activity fuel", FuelFamily::SlashBlowdown, false, 5.5f, 2.75f, 3.0f, 0.0f, 0.0f, 1500.0f, 9999.0f, 9999.0f, 1375.0f, 1.2f, 8000.0f, 25.0f},
    SourceFuelModel{204, "SB4", "High load blowdown", FuelFamily::SlashBlowdown, false, 5.25f, 3.5f, 5.25f, 0.0f, 0.0f, 1500.0f, 9999.0f, 9999.0f, 1353.0f, 2.7f, 8000.0f, 25.0f},
});

static_assert(kStandardFuelModels.size() == 45, "Scott/Burgan catalog row count changed unexpectedly");

FamilyProfile profileFor(FuelFamily family) {
    switch (family) {
    case FuelFamily::Nonburnable:
        return FamilyProfile{
            .live_moisture_of_extinction = 2.0f,
            .wind_adjustment_open = 1.0f,
            .wind_adjustment_sheltered = 1.0f,
            .retardant_sensitivity = 0.0f,
            .water_sensitivity = 0.0f,
            .flaming_consumption_fraction = 0.0f,
            .foliar_moisture_pct = 100.0f,
            .crown_loading_depth_m = 0.0f,
            .canopy_heat_content_kjpkg = 18000.0f,
            .max_length_to_breadth = 8.0f,
            .line_breach_base_kwpm = 4000.0f,
            .line_breach_scale_kwpm_per_ton_ac = 0.0f,
            .line_breach_exponent = 1.4f,
            .acceleration_base_s = 90.0f,
            .acceleration_depth_scale_s_per_ft = 0.0f,
            .spotting_base = 0.0f,
            .spotting_depth_scale = 0.0f,
            .spotting_dead100_scale = 0.0f,
            .spotting_live_woody_scale = 0.0f,
            .burn_duration_base_s = 1.0f,
            .burn_duration_depth_scale_s_per_ft = 0.0f,
            .burn_duration_coarse_scale_s_per_ton_ac = 0.0f,
            .burn_duration_live_woody_scale_s_per_ton_ac = 0.0f,
            .burn_duration_min_s = 1.0f,
            .burn_duration_max_s = 1.0f,
        };
    case FuelFamily::Grass:
        return FamilyProfile{
            .live_moisture_of_extinction = 1.4f,
            .wind_adjustment_open = 0.55f,
            .wind_adjustment_sheltered = 0.28f,
            .retardant_sensitivity = 0.75f,
            .water_sensitivity = 1.05f,
            .flaming_consumption_fraction = 0.85f,
            .foliar_moisture_pct = 80.0f,
            .crown_loading_depth_m = 1.0f,
            .canopy_heat_content_kjpkg = 18000.0f,
            .max_length_to_breadth = 9.0f,
            .line_breach_base_kwpm = 2600.0f,
            .line_breach_scale_kwpm_per_ton_ac = 120.0f,
            .line_breach_exponent = 1.4f,
            .acceleration_base_s = 30.0f,
            .acceleration_depth_scale_s_per_ft = 8.0f,
            .spotting_base = 0.14f,
            .spotting_depth_scale = 0.020f,
            .spotting_dead100_scale = 0.010f,
            .spotting_live_woody_scale = 0.0f,
            .burn_duration_base_s = 90.0f,
            .burn_duration_depth_scale_s_per_ft = 18.0f,
            .burn_duration_coarse_scale_s_per_ton_ac = 8.0f,
            .burn_duration_live_woody_scale_s_per_ton_ac = 0.0f,
            .burn_duration_min_s = 100.0f,
            .burn_duration_max_s = 360.0f,
        };
    case FuelFamily::GrassShrub:
        return FamilyProfile{
            .live_moisture_of_extinction = 1.6f,
            .wind_adjustment_open = 0.48f,
            .wind_adjustment_sheltered = 0.24f,
            .retardant_sensitivity = 0.78f,
            .water_sensitivity = 0.92f,
            .flaming_consumption_fraction = 0.80f,
            .foliar_moisture_pct = 90.0f,
            .crown_loading_depth_m = 1.5f,
            .canopy_heat_content_kjpkg = 18000.0f,
            .max_length_to_breadth = 8.5f,
            .line_breach_base_kwpm = 3600.0f,
            .line_breach_scale_kwpm_per_ton_ac = 110.0f,
            .line_breach_exponent = 1.4f,
            .acceleration_base_s = 60.0f,
            .acceleration_depth_scale_s_per_ft = 15.0f,
            .spotting_base = 0.24f,
            .spotting_depth_scale = 0.030f,
            .spotting_dead100_scale = 0.010f,
            .spotting_live_woody_scale = 0.015f,
            .burn_duration_base_s = 180.0f,
            .burn_duration_depth_scale_s_per_ft = 30.0f,
            .burn_duration_coarse_scale_s_per_ton_ac = 15.0f,
            .burn_duration_live_woody_scale_s_per_ton_ac = 10.0f,
            .burn_duration_min_s = 220.0f,
            .burn_duration_max_s = 720.0f,
        };
    case FuelFamily::Shrub:
        return FamilyProfile{
            .live_moisture_of_extinction = 1.8f,
            .wind_adjustment_open = 0.42f,
            .wind_adjustment_sheltered = 0.22f,
            .retardant_sensitivity = 0.86f,
            .water_sensitivity = 0.80f,
            .flaming_consumption_fraction = 0.72f,
            .foliar_moisture_pct = 90.0f,
            .crown_loading_depth_m = 2.2f,
            .canopy_heat_content_kjpkg = 18000.0f,
            .max_length_to_breadth = 7.5f,
            .line_breach_base_kwpm = 4800.0f,
            .line_breach_scale_kwpm_per_ton_ac = 90.0f,
            .line_breach_exponent = 1.4f,
            .acceleration_base_s = 100.0f,
            .acceleration_depth_scale_s_per_ft = 12.0f,
            .spotting_base = 0.24f,
            .spotting_depth_scale = 0.030f,
            .spotting_dead100_scale = 0.012f,
            .spotting_live_woody_scale = 0.010f,
            .burn_duration_base_s = 420.0f,
            .burn_duration_depth_scale_s_per_ft = 35.0f,
            .burn_duration_coarse_scale_s_per_ton_ac = 12.0f,
            .burn_duration_live_woody_scale_s_per_ton_ac = 10.0f,
            .burn_duration_min_s = 480.0f,
            .burn_duration_max_s = 1800.0f,
        };
    case FuelFamily::TimberUnderstory:
        return FamilyProfile{
            .live_moisture_of_extinction = 1.5f,
            .wind_adjustment_open = 0.32f,
            .wind_adjustment_sheltered = 0.18f,
            .retardant_sensitivity = 0.74f,
            .water_sensitivity = 0.92f,
            .flaming_consumption_fraction = 0.78f,
            .foliar_moisture_pct = 95.0f,
            .crown_loading_depth_m = 4.2f,
            .canopy_heat_content_kjpkg = 18000.0f,
            .max_length_to_breadth = 6.8f,
            .line_breach_base_kwpm = 4700.0f,
            .line_breach_scale_kwpm_per_ton_ac = 90.0f,
            .line_breach_exponent = 1.4f,
            .acceleration_base_s = 100.0f,
            .acceleration_depth_scale_s_per_ft = 15.0f,
            .spotting_base = 0.26f,
            .spotting_depth_scale = 0.025f,
            .spotting_dead100_scale = 0.010f,
            .spotting_live_woody_scale = 0.010f,
            .burn_duration_base_s = 480.0f,
            .burn_duration_depth_scale_s_per_ft = 32.0f,
            .burn_duration_coarse_scale_s_per_ton_ac = 10.0f,
            .burn_duration_live_woody_scale_s_per_ton_ac = 8.0f,
            .burn_duration_min_s = 520.0f,
            .burn_duration_max_s = 1800.0f,
        };
    case FuelFamily::TimberLitter:
        return FamilyProfile{
            .live_moisture_of_extinction = 1.4f,
            .wind_adjustment_open = 0.26f,
            .wind_adjustment_sheltered = 0.14f,
            .retardant_sensitivity = 0.66f,
            .water_sensitivity = 1.02f,
            .flaming_consumption_fraction = 0.86f,
            .foliar_moisture_pct = 100.0f,
            .crown_loading_depth_m = 4.5f,
            .canopy_heat_content_kjpkg = 18000.0f,
            .max_length_to_breadth = 5.8f,
            .line_breach_base_kwpm = 3800.0f,
            .line_breach_scale_kwpm_per_ton_ac = 70.0f,
            .line_breach_exponent = 1.4f,
            .acceleration_base_s = 140.0f,
            .acceleration_depth_scale_s_per_ft = 18.0f,
            .spotting_base = 0.10f,
            .spotting_depth_scale = 0.020f,
            .spotting_dead100_scale = 0.012f,
            .spotting_live_woody_scale = 0.0f,
            .burn_duration_base_s = 520.0f,
            .burn_duration_depth_scale_s_per_ft = 28.0f,
            .burn_duration_coarse_scale_s_per_ton_ac = 10.0f,
            .burn_duration_live_woody_scale_s_per_ton_ac = 0.0f,
            .burn_duration_min_s = 540.0f,
            .burn_duration_max_s = 2200.0f,
        };
    case FuelFamily::SlashBlowdown:
        return FamilyProfile{
            .live_moisture_of_extinction = 1.3f,
            .wind_adjustment_open = 0.34f,
            .wind_adjustment_sheltered = 0.18f,
            .retardant_sensitivity = 0.62f,
            .water_sensitivity = 0.90f,
            .flaming_consumption_fraction = 0.70f,
            .foliar_moisture_pct = 100.0f,
            .crown_loading_depth_m = 5.0f,
            .canopy_heat_content_kjpkg = 18000.0f,
            .max_length_to_breadth = 6.4f,
            .line_breach_base_kwpm = 6200.0f,
            .line_breach_scale_kwpm_per_ton_ac = 80.0f,
            .line_breach_exponent = 1.4f,
            .acceleration_base_s = 170.0f,
            .acceleration_depth_scale_s_per_ft = 16.0f,
            .spotting_base = 0.28f,
            .spotting_depth_scale = 0.030f,
            .spotting_dead100_scale = 0.012f,
            .spotting_live_woody_scale = 0.0f,
            .burn_duration_base_s = 780.0f,
            .burn_duration_depth_scale_s_per_ft = 48.0f,
            .burn_duration_coarse_scale_s_per_ton_ac = 16.0f,
            .burn_duration_live_woody_scale_s_per_ton_ac = 0.0f,
            .burn_duration_min_s = 900.0f,
            .burn_duration_max_s = 3200.0f,
        };
    }

    throw std::logic_error("unreachable fuel family");
}

float totalLoadTonAc(const SourceFuelModel& record) {
    return record.dead_1h_ton_ac + record.dead_10h_ton_ac + record.dead_100h_ton_ac
        + record.live_herb_ton_ac + record.live_woody_ton_ac;
}

float coarseLoadTonAc(const SourceFuelModel& record) {
    return record.dead_10h_ton_ac + record.dead_100h_ton_ac;
}

float clampf(float value, float min_value, float max_value) {
    return std::clamp(value, min_value, max_value);
}

float spreadRateAdjustmentFor(FuelFamily family) {
    switch (family) {
    case FuelFamily::Nonburnable:
        return 0.0f;
    case FuelFamily::Grass:
        return 0.88f;
    case FuelFamily::GrassShrub:
        return 0.88f;
    case FuelFamily::Shrub:
        return 0.90f;
    case FuelFamily::TimberUnderstory:
        return 0.90f;
    case FuelFamily::TimberLitter:
        return 0.84f;
    case FuelFamily::SlashBlowdown:
        return 0.74f;
    }

    throw std::logic_error("unreachable fuel family");
}

FuelModel makeRuntimeModel(const SourceFuelModel& record) {
    const FamilyProfile profile = profileFor(record.family);

    FuelModel model;
    model.id = record.id;
    model.code = std::string(record.code);
    model.name = std::string(record.name);
    model.dead_1h_load_kgpm2 = record.dead_1h_ton_ac * kTonAcToKgM2;
    model.dead_10h_load_kgpm2 = record.dead_10h_ton_ac * kTonAcToKgM2;
    model.dead_100h_load_kgpm2 = record.dead_100h_ton_ac * kTonAcToKgM2;
    model.live_herb_load_kgpm2 = record.live_herb_ton_ac * kTonAcToKgM2;
    model.live_woody_load_kgpm2 = record.live_woody_ton_ac * kTonAcToKgM2;
    model.fuel_bed_depth_m = record.fuel_bed_depth_ft * kFtToM;
    model.savr_inv_m = record.characteristic_savr_ft_inv * kFtInvToMInv;
    model.particle_density_kgpm3 = 512.7f;
    model.heat_content_dead_kjpkg = record.heat_content_btu_lb * kBtuLbToKJKg;
    model.heat_content_live_kjpkg = record.heat_content_btu_lb * kBtuLbToKJKg;
    model.total_mineral_content = 0.0555f;
    model.effective_mineral_content = 0.0100f;
    model.dead_moisture_of_extinction = record.dead_moisture_of_extinction_pct * 0.01f;
    model.live_moisture_of_extinction = profile.live_moisture_of_extinction;
    model.wind_adjustment_open = profile.wind_adjustment_open;
    model.wind_adjustment_sheltered = profile.wind_adjustment_sheltered;
    model.dynamic_herbaceous = record.dynamic_herbaceous;
    model.retardant_sensitivity = profile.retardant_sensitivity;
    model.water_sensitivity = profile.water_sensitivity;
    model.flaming_consumption_fraction = profile.flaming_consumption_fraction;
    model.foliar_moisture_pct = profile.foliar_moisture_pct;
    model.crown_loading_depth_m = profile.crown_loading_depth_m;
    model.canopy_heat_content_kjpkg = profile.canopy_heat_content_kjpkg;
    model.max_length_to_breadth = profile.max_length_to_breadth;
    model.line_breach_exponent = profile.line_breach_exponent;
    model.acceleration_tau_s = profile.acceleration_base_s + profile.acceleration_depth_scale_s_per_ft * record.fuel_bed_depth_ft;
    model.spotting_potential = clampf(
        profile.spotting_base
            + profile.spotting_depth_scale * record.fuel_bed_depth_ft
            + profile.spotting_dead100_scale * record.dead_100h_ton_ac
            + profile.spotting_live_woody_scale * record.live_woody_ton_ac,
        0.0f, 0.65f);
    model.line_breach_intensity_kwpm = profile.line_breach_base_kwpm
        + profile.line_breach_scale_kwpm_per_ton_ac * totalLoadTonAc(record);
    model.burn_duration_s = clampf(
        profile.burn_duration_base_s
            + profile.burn_duration_depth_scale_s_per_ft * record.fuel_bed_depth_ft
            + profile.burn_duration_coarse_scale_s_per_ton_ac * coarseLoadTonAc(record)
            + profile.burn_duration_live_woody_scale_s_per_ton_ac * record.live_woody_ton_ac,
        profile.burn_duration_min_s,
        profile.burn_duration_max_s);
    model.spread_rate_adjustment = spreadRateAdjustmentFor(record.family);

    if (record.family == FuelFamily::Nonburnable) {
        model.wind_adjustment_open = 1.0f;
        model.wind_adjustment_sheltered = 1.0f;
        model.line_breach_intensity_kwpm = 4000.0f;
        model.acceleration_tau_s = 90.0f;
        model.spotting_potential = 0.0f;
        model.burn_duration_s = 1.0f;
        model.spread_rate_adjustment = 0.0f;
    }

    return model;
}

} // namespace

void FuelCatalog::add(FuelModel model) {
    if (model.id >= by_id_.size()) {
        by_id_.resize(static_cast<std::size_t>(model.id) + 1U, kMissingIndex);
    }
    by_id_[model.id] = ordered_.size();
    ordered_.push_back(std::move(model));
}

bool FuelCatalog::contains(std::uint16_t id) const {
    return id < by_id_.size() && by_id_[id] != kMissingIndex;
}

const FuelModel& FuelCatalog::get(std::uint16_t id) const {
    if (!contains(id)) {
        throw std::out_of_range("unknown fuel model id");
    }
    return ordered_[by_id_[id]];
}

FuelCatalog FuelCatalog::makeScottBurgan40Catalog() {
    FuelCatalog catalog;
    for (const auto& record : kStandardFuelModels) {
        catalog.add(makeRuntimeModel(record));
    }

    FuelModel legacy_alias = catalog.get(kLegacyNonburnableAliasTargetId);
    legacy_alias.id = kLegacyNonburnableAliasId;
    legacy_alias.code = "NB0";
    legacy_alias.name = "Legacy nonburnable alias (maps to NB9 bare ground)";
    catalog.add(std::move(legacy_alias));

    return catalog;
}

FuelCatalog FuelCatalog::makeApproximateFBFM40Catalog() {
    return makeScottBurgan40Catalog();
}

} // namespace wf











