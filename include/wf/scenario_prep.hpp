#pragma once

#include "wf/types.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

namespace wf {

struct VegetationFuelMappingEntry {
    std::uint32_t source_id = 0;
    std::uint16_t fuel_model_id = 0;
};

struct VegetationSourceManifest {
    std::filesystem::path manifest_path;
    std::filesystem::path vegetation_id_path;
    std::filesystem::path fuel_mapping_csv_path;
    std::filesystem::path elevation_m_path;
    std::filesystem::path canopy_cover_path;
    std::filesystem::path canopy_base_height_m_path;
    std::filesystem::path canopy_bulk_density_path;
    std::optional<std::filesystem::path> burnable_mask_path;
    std::optional<std::filesystem::path> slope_x_path;
    std::optional<std::filesystem::path> slope_y_path;
    std::optional<std::filesystem::path> slope_degrees_path;
    std::optional<std::filesystem::path> aspect_degrees_path;

    bool derive_slope_from_elevation = false;

    float canopy_cover_scale = 1.0f;
    float canopy_base_height_scale = 1.0f;
    float canopy_bulk_density_scale = 1.0f;
    float slope_component_scale = 1.0f;

    std::uint16_t fuel_model_id_nodata = 99;
};

struct PreparedLandscapePackage {
    std::filesystem::path output_dir;
    std::filesystem::path manifest_path;
    std::filesystem::path fuel_model_id_path;
    WorldGridSpec spec{};
    std::size_t mapped_cell_count = 0;
    std::size_t nodata_cell_count = 0;
};

[[nodiscard]] VegetationSourceManifest loadVegetationSourceManifest(const std::filesystem::path& manifest_path);
[[nodiscard]] std::vector<VegetationFuelMappingEntry> loadVegetationFuelMappingCsv(const std::filesystem::path& csv_path);
[[nodiscard]] PreparedLandscapePackage prepareLandscapePackage(
    const VegetationSourceManifest& manifest,
    const std::filesystem::path& output_dir);

} // namespace wf
