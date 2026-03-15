#pragma once

#include "wf/engine.hpp"
#include "wf/weather.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace wf {

struct LandscapeIngestManifest {
    std::filesystem::path manifest_path;
    std::filesystem::path fuel_model_id_path;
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

    float elevation_scale = 1.0f;
    float canopy_cover_scale = 1.0f;
    float canopy_base_height_scale = 1.0f;
    float canopy_bulk_density_scale = 1.0f;
    float slope_component_scale = 1.0f;

    std::uint16_t fuel_model_id_nodata = 99;
};

struct WeatherIngestManifest {
    std::filesystem::path manifest_path;
    std::filesystem::path frames_csv_path;

    float wind_component_scale = 1.0f;
    float temp_c_scale = 1.0f;
    float rh_pct_scale = 1.0f;
    float precip_mmph_scale = 1.0f;
};

[[nodiscard]] LandscapeIngestManifest loadLandscapeManifest(const std::filesystem::path& manifest_path);
[[nodiscard]] LandscapeStatic loadLandscapeFromManifest(const LandscapeIngestManifest& manifest);
[[nodiscard]] LandscapeStatic loadLandscapeFromManifestPath(const std::filesystem::path& manifest_path);
[[nodiscard]] WeatherIngestManifest loadWeatherManifest(const std::filesystem::path& manifest_path);
[[nodiscard]] WeatherTimeline loadWeatherTimelineFromCsv(const std::filesystem::path& csv_path, const WorldGridSpec& spec);
[[nodiscard]] WeatherTimeline loadWeatherTimelineFromManifest(const WeatherIngestManifest& manifest, const WorldGridSpec& spec);
[[nodiscard]] WeatherTimeline loadWeatherTimelineFromManifestPath(const std::filesystem::path& manifest_path, const WorldGridSpec& spec);
[[nodiscard]] WeatherTimeline loadWeatherTimelineFromPath(const std::filesystem::path& path, const WorldGridSpec& spec);

} // namespace wf
