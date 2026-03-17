#include "wf/ingest.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace wf {

namespace {

constexpr float kPi = 3.14159265359f;

struct ParsedArcAscii {
    WorldGridSpec spec{};
    std::optional<double> nodata_value;
    std::vector<double> values;
};

[[nodiscard]] std::string trim(std::string value) {
    const auto is_space = [](unsigned char ch) {
        return std::isspace(ch) != 0;
    };

    auto begin = std::find_if_not(value.begin(), value.end(), is_space);
    auto end = std::find_if_not(value.rbegin(), value.rend(), is_space).base();
    if (begin >= end) {
        return {};
    }
    return std::string(begin, end);
}

[[nodiscard]] std::string toLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

[[nodiscard]] bool parseBool(std::string value) {
    value = toLower(trim(std::move(value)));
    if (value == "true" || value == "1" || value == "yes") {
        return true;
    }
    if (value == "false" || value == "0" || value == "no") {
        return false;
    }
    throw std::runtime_error("invalid boolean value in ingest manifest");
}

[[nodiscard]] float parseFloat(const std::string& value, const char* context) {
    try {
        return std::stof(value);
    } catch (...) {
        throw std::runtime_error(std::string("invalid floating-point value for ") + context);
    }
}

[[nodiscard]] std::uint16_t parseUInt16(const std::string& value, const char* context) {
    try {
        return static_cast<std::uint16_t>(std::stoul(value));
    } catch (...) {
        throw std::runtime_error(std::string("invalid integer value for ") + context);
    }
}

[[nodiscard]] std::filesystem::path resolvePath(const std::filesystem::path& base_dir, const std::string& value) {
    const std::filesystem::path path_value(value);
    if (path_value.is_absolute()) {
        return path_value;
    }
    return base_dir / path_value;
}

[[nodiscard]] std::unordered_map<std::string, std::string> parseKeyValueFile(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("failed to open ingest manifest: " + path.string());
    }

    std::unordered_map<std::string, std::string> entries;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        const auto separator = line.find('=');
        if (separator == std::string::npos) {
            throw std::runtime_error("invalid manifest line " + std::to_string(line_number) + ": expected key=value");
        }

        std::string key = toLower(trim(line.substr(0, separator)));
        std::string value = trim(line.substr(separator + 1));
        if (key.empty() || value.empty()) {
            throw std::runtime_error("invalid manifest line " + std::to_string(line_number) + ": empty key or value");
        }
        entries[key] = value;
    }

    return entries;
}

[[nodiscard]] ParsedArcAscii parseArcAscii(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("failed to open Arc ASCII raster: " + path.string());
    }

    std::optional<std::size_t> width;
    std::optional<std::size_t> height;
    std::optional<double> xll;
    std::optional<double> yll;
    std::optional<double> cell_size;
    std::optional<bool> uses_center;
    std::optional<double> nodata_value;

    std::vector<std::string> data_lines;
    std::string line;
    bool data_started = false;
    while (std::getline(input, line)) {
        const std::string trimmed = trim(line);
        if (trimmed.empty()) {
            continue;
        }

        if (!data_started) {
            std::istringstream header_stream(trimmed);
            std::string key;
            header_stream >> key;
            const std::string lowered_key = toLower(key);

            if (lowered_key == "ncols") {
                std::size_t value = 0;
                header_stream >> value;
                width = value;
                continue;
            }
            if (lowered_key == "nrows") {
                std::size_t value = 0;
                header_stream >> value;
                height = value;
                continue;
            }
            if (lowered_key == "xllcorner" || lowered_key == "xllcenter") {
                double value = 0.0;
                header_stream >> value;
                xll = value;
                uses_center = lowered_key == "xllcenter";
                continue;
            }
            if (lowered_key == "yllcorner" || lowered_key == "yllcenter") {
                double value = 0.0;
                header_stream >> value;
                yll = value;
                const bool is_center = lowered_key == "yllcenter";
                if (uses_center.has_value() && uses_center.value() != is_center) {
                    throw std::runtime_error("mixed center/corner Arc ASCII origin declarations are not supported");
                }
                uses_center = is_center;
                continue;
            }
            if (lowered_key == "cellsize") {
                double value = 0.0;
                header_stream >> value;
                cell_size = value;
                continue;
            }
            if (lowered_key == "nodata_value") {
                double value = 0.0;
                header_stream >> value;
                nodata_value = value;
                continue;
            }
        }

        data_started = true;
        data_lines.push_back(trimmed);
    }

    if (!width.has_value() || !height.has_value() || !xll.has_value() || !yll.has_value() || !cell_size.has_value()) {
        throw std::runtime_error("Arc ASCII raster is missing one or more required header values: " + path.string());
    }
    if (width.value() == 0 || height.value() == 0 || cell_size.value() <= 0.0) {
        throw std::runtime_error("Arc ASCII raster has invalid geometry: " + path.string());
    }

    ParsedArcAscii parsed;
    parsed.spec.width = width.value();
    parsed.spec.height = height.value();
    parsed.spec.cell_size_m = static_cast<float>(cell_size.value());
    parsed.spec.origin_m.x = static_cast<float>(xll.value() - (uses_center.value_or(false) ? 0.5 * cell_size.value() : 0.0));
    parsed.spec.origin_m.y = static_cast<float>(yll.value() - (uses_center.value_or(false) ? 0.5 * cell_size.value() : 0.0));
    parsed.nodata_value = nodata_value;
    parsed.values.assign(parsed.spec.width * parsed.spec.height, 0.0);

    std::size_t row = 0;
    for (const auto& data_line : data_lines) {
        if (row >= parsed.spec.height) {
            throw std::runtime_error("Arc ASCII raster has more rows than declared: " + path.string());
        }

        std::istringstream row_stream(data_line);
        for (std::size_t col = 0; col < parsed.spec.width; ++col) {
            double value = 0.0;
            if (!(row_stream >> value)) {
                throw std::runtime_error("Arc ASCII raster row has fewer columns than declared: " + path.string());
            }
            // Arc ASCII rows are top-down; engine grids index y from the lower-left origin.
            const std::size_t target_y = parsed.spec.height - 1U - row;
            parsed.values[target_y * parsed.spec.width + col] = value;
        }

        double extra_value = 0.0;
        if (row_stream >> extra_value) {
            throw std::runtime_error("Arc ASCII raster row has more columns than declared: " + path.string());
        }
        ++row;
    }

    if (row != parsed.spec.height) {
        throw std::runtime_error("Arc ASCII raster has fewer rows than declared: " + path.string());
    }

    return parsed;
}

[[nodiscard]] bool isNoData(const ParsedArcAscii& raster, double value) {
    return raster.nodata_value.has_value() && std::fabs(value - raster.nodata_value.value()) <= 1.0e-9;
}

template <typename T>
[[nodiscard]] Grid2D<T> makeGrid(const ParsedArcAscii& raster, const T& fill_value = T{}) {
    return Grid2D<T>(raster.spec.width, raster.spec.height, raster.spec.cell_size_m, fill_value, raster.spec.origin_m);
}

[[nodiscard]] Grid2D<float> loadScaledFloatGrid(
    const std::filesystem::path& path,
    float scale,
    const char* layer_name,
    bool clamp_nonnegative,
    std::optional<float> clamp_max = std::nullopt) {
    const ParsedArcAscii raster = parseArcAscii(path);
    auto grid = makeGrid<float>(raster, 0.0f);
    for (std::size_t idx = 0; idx < raster.values.size(); ++idx) {
        if (isNoData(raster, raster.values[idx])) {
            throw std::runtime_error(std::string("nodata is not allowed in layer ") + layer_name + ": " + path.string());
        }
        float value = static_cast<float>(raster.values[idx]) * scale;
        if (clamp_nonnegative) {
            value = std::max(0.0f, value);
        }
        if (clamp_max.has_value()) {
            value = std::clamp(value, 0.0f, clamp_max.value());
        }
        grid[idx] = value;
    }
    return grid;
}

[[nodiscard]] Grid2D<std::uint16_t> loadFuelModelGrid(const std::filesystem::path& path, std::uint16_t nodata_fill) {
    const ParsedArcAscii raster = parseArcAscii(path);
    auto grid = makeGrid<std::uint16_t>(raster, nodata_fill);
    for (std::size_t idx = 0; idx < raster.values.size(); ++idx) {
        if (isNoData(raster, raster.values[idx])) {
            grid[idx] = nodata_fill;
            continue;
        }
        const double value = raster.values[idx];
        if (value < 0.0 || value > 65535.0 || std::fabs(value - std::round(value)) > 1.0e-6) {
            throw std::runtime_error("fuel model raster contains a non-integer or out-of-range value: " + path.string());
        }
        grid[idx] = static_cast<std::uint16_t>(std::llround(value));
    }
    return grid;
}

[[nodiscard]] Grid2D<std::uint8_t> loadBurnableMaskGrid(const std::filesystem::path& path) {
    const ParsedArcAscii raster = parseArcAscii(path);
    auto grid = makeGrid<std::uint8_t>(raster, 0U);
    for (std::size_t idx = 0; idx < raster.values.size(); ++idx) {
        if (isNoData(raster, raster.values[idx])) {
            grid[idx] = 0U;
            continue;
        }
        grid[idx] = raster.values[idx] > 0.0 ? 1U : 0U;
    }
    return grid;
}

[[nodiscard]] bool isKnownNonburnableFuel(std::uint16_t fuel_model_id) {
    switch (fuel_model_id) {
    case 0:
    case 91:
    case 92:
    case 93:
    case 98:
    case 99:
        return true;
    default:
        return false;
    }
}

[[nodiscard]] Grid2D<std::uint8_t> deriveBurnableMask(const Grid2D<std::uint16_t>& fuel_model_id) {
    auto mask = Grid2D<std::uint8_t>(
        fuel_model_id.width(),
        fuel_model_id.height(),
        fuel_model_id.cellSizeM(),
        1U,
        fuel_model_id.originM());
    for (std::size_t idx = 0; idx < fuel_model_id.size(); ++idx) {
        mask[idx] = isKnownNonburnableFuel(fuel_model_id[idx]) ? 0U : 1U;
    }
    return mask;
}

void requireMatchingSpec(const WorldGridSpec& expected, const WorldGridSpec& actual, const char* name) {
    if (expected.width != actual.width || expected.height != actual.height ||
        std::fabs(expected.cell_size_m - actual.cell_size_m) > 1.0e-6f ||
        std::fabs(expected.origin_m.x - actual.origin_m.x) > 1.0e-6f ||
        std::fabs(expected.origin_m.y - actual.origin_m.y) > 1.0e-6f) {
        throw std::runtime_error(std::string("ingest layer geometry mismatch for ") + name);
    }
}

[[nodiscard]] Grid2D<float> deriveSlopeXFromElevation(const Grid2D<float>& elevation_m) {
    auto slope_x = Grid2D<float>(
        elevation_m.width(),
        elevation_m.height(),
        elevation_m.cellSizeM(),
        0.0f,
        elevation_m.originM());

    const float cell_size = elevation_m.cellSizeM();
    for (std::size_t y = 0; y < elevation_m.height(); ++y) {
        for (std::size_t x = 0; x < elevation_m.width(); ++x) {
            const std::size_t left = elevation_m.indexClamped(static_cast<int>(x) - 1, static_cast<int>(y));
            const std::size_t right = elevation_m.indexClamped(static_cast<int>(x) + 1, static_cast<int>(y));
            const float span = (x == 0 || x + 1 == elevation_m.width()) ? cell_size : (2.0f * cell_size);
            slope_x[elevation_m.index(x, y)] = (elevation_m[right] - elevation_m[left]) / span;
        }
    }

    return slope_x;
}

[[nodiscard]] Grid2D<float> deriveSlopeYFromElevation(const Grid2D<float>& elevation_m) {
    auto slope_y = Grid2D<float>(
        elevation_m.width(),
        elevation_m.height(),
        elevation_m.cellSizeM(),
        0.0f,
        elevation_m.originM());

    const float cell_size = elevation_m.cellSizeM();
    for (std::size_t y = 0; y < elevation_m.height(); ++y) {
        for (std::size_t x = 0; x < elevation_m.width(); ++x) {
            const std::size_t down = elevation_m.indexClamped(static_cast<int>(x), static_cast<int>(y) - 1);
            const std::size_t up = elevation_m.indexClamped(static_cast<int>(x), static_cast<int>(y) + 1);
            const float span = (y == 0 || y + 1 == elevation_m.height()) ? cell_size : (2.0f * cell_size);
            slope_y[elevation_m.index(x, y)] = (elevation_m[up] - elevation_m[down]) / span;
        }
    }

    return slope_y;
}

[[nodiscard]] Grid2D<float> loadSlopeComponentGrid(const std::filesystem::path& path, float scale, const char* name) {
    return loadScaledFloatGrid(path, scale, name, false, std::nullopt);
}

[[nodiscard]] std::pair<Grid2D<float>, Grid2D<float>> loadSlopeFromAspectAndDegrees(
    const std::filesystem::path& slope_degrees_path,
    const std::filesystem::path& aspect_degrees_path) {
    const ParsedArcAscii slope_raster = parseArcAscii(slope_degrees_path);
    const ParsedArcAscii aspect_raster = parseArcAscii(aspect_degrees_path);
    requireMatchingSpec(slope_raster.spec, aspect_raster.spec, "aspect_degrees");

    auto slope_x = makeGrid<float>(slope_raster, 0.0f);
    auto slope_y = makeGrid<float>(slope_raster, 0.0f);

    for (std::size_t idx = 0; idx < slope_raster.values.size(); ++idx) {
        if (isNoData(slope_raster, slope_raster.values[idx]) || isNoData(aspect_raster, aspect_raster.values[idx])) {
            throw std::runtime_error("nodata is not allowed in slope/aspect rasters");
        }

        const float slope_degrees = std::max(0.0f, static_cast<float>(slope_raster.values[idx]));
        const float magnitude = std::tan(slope_degrees * (kPi / 180.0f));
        if (magnitude <= 1.0e-6f) {
            slope_x[idx] = 0.0f;
            slope_y[idx] = 0.0f;
            continue;
        }

        float aspect_degrees = static_cast<float>(aspect_raster.values[idx]);
        while (aspect_degrees < 0.0f) {
            aspect_degrees += 360.0f;
        }
        while (aspect_degrees >= 360.0f) {
            aspect_degrees -= 360.0f;
        }

        const float upslope_degrees = std::fmod(aspect_degrees + 180.0f, 360.0f);
        const float azimuth_radians = upslope_degrees * (kPi / 180.0f);
        slope_x[idx] = magnitude * std::sin(azimuth_radians);
        slope_y[idx] = magnitude * std::cos(azimuth_radians);
    }

    return {std::move(slope_x), std::move(slope_y)};
}

[[nodiscard]] std::vector<std::string> parseCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool in_quotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (ch == '"') {
            if (in_quotes && i + 1 < line.size() && line[i + 1] == '"') {
                current.push_back('"');
                ++i;
            } else {
                in_quotes = !in_quotes;
            }
        } else if (ch == ',' && !in_quotes) {
            fields.push_back(trim(current));
            current.clear();
        } else {
            current.push_back(ch);
        }
    }

    fields.push_back(trim(current));
    return fields;
}

[[nodiscard]] Grid2D<float> constantField(const WorldGridSpec& spec, float value) {
    return Grid2D<float>(spec.width, spec.height, spec.cell_size_m, value, spec.origin_m);
}

void ensureUniqueFrameTimes(const std::vector<WeatherKeyframe>& frames, const std::filesystem::path& path, const char* context) {
    if (frames.empty()) {
        throw std::runtime_error(std::string(context) + " contains no keyframes: " + path.string());
    }

    auto sorted = frames;
    std::sort(sorted.begin(), sorted.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.time_s < rhs.time_s;
    });
    for (std::size_t i = 1; i < sorted.size(); ++i) {
        if (std::fabs(sorted[i].time_s - sorted[i - 1].time_s) <= 1.0e-9) {
            throw std::runtime_error(std::string(context) + " contains duplicate keyframe times");
        }
    }
}

[[nodiscard]] Grid2D<float> loadValidatedWeatherGrid(
    const std::filesystem::path& path,
    const WorldGridSpec& expected_spec,
    float scale,
    const char* layer_name,
    std::optional<float> min_value = std::nullopt,
    std::optional<float> max_value = std::nullopt) {
    const ParsedArcAscii raster = parseArcAscii(path);
    requireMatchingSpec(expected_spec, raster.spec, layer_name);

    auto grid = makeGrid<float>(raster, 0.0f);
    for (std::size_t idx = 0; idx < raster.values.size(); ++idx) {
        if (isNoData(raster, raster.values[idx])) {
            throw std::runtime_error(std::string("nodata is not allowed in weather layer ") + layer_name + ": " + path.string());
        }

        const float value = static_cast<float>(raster.values[idx]) * scale;
        if (min_value.has_value() && value < min_value.value()) {
            throw std::runtime_error(std::string("weather layer value is below the supported range for ") + layer_name + ": " + path.string());
        }
        if (max_value.has_value() && value > max_value.value()) {
            throw std::runtime_error(std::string("weather layer value is above the supported range for ") + layer_name + ": " + path.string());
        }
        grid[idx] = value;
    }

    return grid;
}

} // namespace

LandscapeIngestManifest loadLandscapeManifest(const std::filesystem::path& manifest_path) {
    const auto entries = parseKeyValueFile(manifest_path);
    const auto base_dir = manifest_path.parent_path();

    const auto format_it = entries.find("format");
    if (format_it == entries.end() || toLower(format_it->second) != "wf_landscape_manifest_v1") {
        throw std::runtime_error("unsupported or missing landscape manifest format");
    }

    auto require_path = [&](const char* key) {
        const auto it = entries.find(key);
        if (it == entries.end()) {
            throw std::runtime_error(std::string("missing required manifest key: ") + key);
        }
        return resolvePath(base_dir, it->second);
    };

    auto optional_path = [&](const char* key) -> std::optional<std::filesystem::path> {
        const auto it = entries.find(key);
        if (it == entries.end()) {
            return std::nullopt;
        }
        return resolvePath(base_dir, it->second);
    };

    auto optional_float = [&](const char* key, float default_value) {
        const auto it = entries.find(key);
        return it == entries.end() ? default_value : parseFloat(it->second, key);
    };

    auto optional_bool = [&](const char* key, bool default_value) {
        const auto it = entries.find(key);
        return it == entries.end() ? default_value : parseBool(it->second);
    };

    LandscapeIngestManifest manifest;
    manifest.manifest_path = manifest_path;
    manifest.fuel_model_id_path = require_path("fuel_model_id");
    manifest.elevation_m_path = require_path("elevation_m");
    manifest.canopy_cover_path = require_path("canopy_cover");
    manifest.canopy_base_height_m_path = require_path("canopy_base_height_m");
    manifest.canopy_bulk_density_path = require_path("canopy_bulk_density");
    manifest.burnable_mask_path = optional_path("burnable_mask");
    manifest.slope_x_path = optional_path("slope_x");
    manifest.slope_y_path = optional_path("slope_y");
    manifest.slope_degrees_path = optional_path("slope_degrees");
    manifest.aspect_degrees_path = optional_path("aspect_degrees");
    manifest.derive_slope_from_elevation = optional_bool("derive_slope_from_elevation", false);
    manifest.elevation_scale = optional_float("elevation_scale", 1.0f);
    manifest.canopy_cover_scale = optional_float("canopy_cover_scale", 1.0f);
    manifest.canopy_base_height_scale = optional_float("canopy_base_height_scale", 1.0f);
    manifest.canopy_bulk_density_scale = optional_float("canopy_bulk_density_scale", 1.0f);
    manifest.slope_component_scale = optional_float("slope_component_scale", 1.0f);

    const auto nodata_it = entries.find("fuel_model_id_nodata");
    if (nodata_it != entries.end()) {
        manifest.fuel_model_id_nodata = parseUInt16(nodata_it->second, "fuel_model_id_nodata");
    }

    const bool has_direct_slope = manifest.slope_x_path.has_value() || manifest.slope_y_path.has_value();
    if (manifest.slope_x_path.has_value() != manifest.slope_y_path.has_value()) {
        throw std::runtime_error("manifest must provide both slope_x and slope_y or neither");
    }
    const bool has_slope_aspect = manifest.slope_degrees_path.has_value() || manifest.aspect_degrees_path.has_value();
    if (manifest.slope_degrees_path.has_value() != manifest.aspect_degrees_path.has_value()) {
        throw std::runtime_error("manifest must provide both slope_degrees and aspect_degrees or neither");
    }
    const int slope_mode_count = static_cast<int>(has_direct_slope) + static_cast<int>(has_slope_aspect) + static_cast<int>(manifest.derive_slope_from_elevation);
    if (slope_mode_count != 1) {
        throw std::runtime_error("manifest must choose exactly one slope input mode");
    }

    return manifest;
}

LandscapeStatic loadLandscapeFromManifest(const LandscapeIngestManifest& manifest) {
    LandscapeStatic landscape;
    landscape.fuel_model_id = loadFuelModelGrid(manifest.fuel_model_id_path, manifest.fuel_model_id_nodata);

    const WorldGridSpec spec = landscape.fuel_model_id.spec();

    landscape.elevation_m = loadScaledFloatGrid(manifest.elevation_m_path, manifest.elevation_scale, "elevation_m", false);
    requireMatchingSpec(spec, landscape.elevation_m.spec(), "elevation_m");

    landscape.canopy_cover = loadScaledFloatGrid(manifest.canopy_cover_path, manifest.canopy_cover_scale, "canopy_cover", true, 1.0f);
    requireMatchingSpec(spec, landscape.canopy_cover.spec(), "canopy_cover");

    landscape.canopy_base_height_m = loadScaledFloatGrid(manifest.canopy_base_height_m_path, manifest.canopy_base_height_scale, "canopy_base_height_m", true);
    requireMatchingSpec(spec, landscape.canopy_base_height_m.spec(), "canopy_base_height_m");

    landscape.canopy_bulk_density = loadScaledFloatGrid(manifest.canopy_bulk_density_path, manifest.canopy_bulk_density_scale, "canopy_bulk_density", true);
    requireMatchingSpec(spec, landscape.canopy_bulk_density.spec(), "canopy_bulk_density");

    if (manifest.burnable_mask_path.has_value()) {
        landscape.burnable_mask = loadBurnableMaskGrid(manifest.burnable_mask_path.value());
        requireMatchingSpec(spec, landscape.burnable_mask.spec(), "burnable_mask");
    } else {
        landscape.burnable_mask = deriveBurnableMask(landscape.fuel_model_id);
    }

    if (manifest.slope_x_path.has_value()) {
        landscape.slope_x = loadSlopeComponentGrid(manifest.slope_x_path.value(), manifest.slope_component_scale, "slope_x");
        landscape.slope_y = loadSlopeComponentGrid(manifest.slope_y_path.value(), manifest.slope_component_scale, "slope_y");
        requireMatchingSpec(spec, landscape.slope_x.spec(), "slope_x");
        requireMatchingSpec(spec, landscape.slope_y.spec(), "slope_y");
    } else if (manifest.slope_degrees_path.has_value()) {
        auto [slope_x, slope_y] = loadSlopeFromAspectAndDegrees(
            manifest.slope_degrees_path.value(),
            manifest.aspect_degrees_path.value());
        requireMatchingSpec(spec, slope_x.spec(), "slope_x");
        requireMatchingSpec(spec, slope_y.spec(), "slope_y");
        landscape.slope_x = std::move(slope_x);
        landscape.slope_y = std::move(slope_y);
    } else if (manifest.derive_slope_from_elevation) {
        landscape.slope_x = deriveSlopeXFromElevation(landscape.elevation_m);
        landscape.slope_y = deriveSlopeYFromElevation(landscape.elevation_m);
    } else {
        throw std::runtime_error("manifest did not resolve to a usable slope mode");
    }

    for (std::size_t idx = 0; idx < landscape.fuel_model_id.size(); ++idx) {
        if (isKnownNonburnableFuel(landscape.fuel_model_id[idx])) {
            landscape.burnable_mask[idx] = 0U;
        }
    }

    return landscape;
}

LandscapeStatic loadLandscapeFromManifestPath(const std::filesystem::path& manifest_path) {
    return loadLandscapeFromManifest(loadLandscapeManifest(manifest_path));
}

WeatherIngestManifest loadWeatherManifest(const std::filesystem::path& manifest_path) {
    const auto entries = parseKeyValueFile(manifest_path);
    const auto base_dir = manifest_path.parent_path();

    const auto format_it = entries.find("format");
    if (format_it == entries.end() || toLower(format_it->second) != "wf_weather_manifest_v1") {
        throw std::runtime_error("unsupported or missing weather manifest format");
    }

    const auto frames_it = entries.find("frames_csv");
    if (frames_it == entries.end()) {
        throw std::runtime_error("missing required weather manifest key: frames_csv");
    }

    auto optional_float = [&](const char* key, float default_value) {
        const auto it = entries.find(key);
        return it == entries.end() ? default_value : parseFloat(it->second, key);
    };

    WeatherIngestManifest manifest;
    manifest.manifest_path = manifest_path;
    manifest.frames_csv_path = resolvePath(base_dir, frames_it->second);
    manifest.wind_component_scale = optional_float("wind_component_scale", 1.0f);
    manifest.temp_c_scale = optional_float("temp_c_scale", 1.0f);
    manifest.rh_pct_scale = optional_float("rh_pct_scale", 1.0f);
    manifest.precip_mmph_scale = optional_float("precip_mmph_scale", 1.0f);
    return manifest;
}

WeatherTimeline loadWeatherTimelineFromCsv(const std::filesystem::path& csv_path, const WorldGridSpec& spec) {
    std::ifstream input(csv_path);
    if (!input) {
        throw std::runtime_error("failed to open weather csv: " + csv_path.string());
    }

    std::string header_line;
    if (!std::getline(input, header_line)) {
        throw std::runtime_error("weather csv is empty: " + csv_path.string());
    }
    const auto header = parseCsvLine(header_line);
    const std::array<std::string, 6> expected_header{{
        "time_s", "wind_u_mps", "wind_v_mps", "temp_c", "rh_pct", "precip_mmph"
    }};
    if (header.size() != expected_header.size() || !std::equal(header.begin(), header.end(), expected_header.begin())) {
        throw std::runtime_error("weather csv header must be: time_s,wind_u_mps,wind_v_mps,temp_c,rh_pct,precip_mmph");
    }

    std::vector<WeatherKeyframe> frames;
    std::string line;
    while (std::getline(input, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        const auto fields = parseCsvLine(line);
        if (fields.size() != expected_header.size()) {
            throw std::runtime_error("weather csv row has the wrong number of columns: " + csv_path.string());
        }

        WeatherKeyframe frame;
        frame.time_s = static_cast<double>(parseFloat(fields[0], "time_s"));
        const float wind_u = parseFloat(fields[1], "wind_u_mps");
        const float wind_v = parseFloat(fields[2], "wind_v_mps");
        const float temp_c = parseFloat(fields[3], "temp_c");
        const float rh_pct = parseFloat(fields[4], "rh_pct");
        const float precip_mmph = parseFloat(fields[5], "precip_mmph");

        if (rh_pct < 0.0f || rh_pct > 100.0f) {
            throw std::runtime_error("weather csv contains rh_pct outside [0, 100]");
        }
        if (precip_mmph < 0.0f) {
            throw std::runtime_error("weather csv contains negative precipitation");
        }

        frame.wind_u_mps = constantField(spec, wind_u);
        frame.wind_v_mps = constantField(spec, wind_v);
        frame.temp_c = constantField(spec, temp_c);
        frame.rh_pct = constantField(spec, rh_pct);
        frame.precip_mmph = constantField(spec, precip_mmph);
        frames.push_back(std::move(frame));
    }

    ensureUniqueFrameTimes(frames, csv_path, "weather csv");

    WeatherTimeline timeline;
    timeline.setFrames(std::move(frames));
    return timeline;
}

WeatherTimeline loadWeatherTimelineFromManifest(const WeatherIngestManifest& manifest, const WorldGridSpec& spec) {
    std::ifstream input(manifest.frames_csv_path);
    if (!input) {
        throw std::runtime_error("failed to open weather frames csv: " + manifest.frames_csv_path.string());
    }

    std::string header_line;
    if (!std::getline(input, header_line)) {
        throw std::runtime_error("weather frames csv is empty: " + manifest.frames_csv_path.string());
    }

    const auto header = parseCsvLine(header_line);
    const std::array<std::string, 6> expected_header{{
        "time_s", "wind_u_mps_path", "wind_v_mps_path", "temp_c_path", "rh_pct_path", "precip_mmph_path"
    }};
    if (header.size() != expected_header.size() || !std::equal(header.begin(), header.end(), expected_header.begin())) {
        throw std::runtime_error("weather frames csv header must be: time_s,wind_u_mps_path,wind_v_mps_path,temp_c_path,rh_pct_path,precip_mmph_path");
    }

    const auto base_dir = manifest.frames_csv_path.parent_path();
    std::vector<WeatherKeyframe> frames;
    std::string line;
    while (std::getline(input, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        const auto fields = parseCsvLine(line);
        if (fields.size() != expected_header.size()) {
            throw std::runtime_error("weather frames csv row has the wrong number of columns: " + manifest.frames_csv_path.string());
        }

        WeatherKeyframe frame;
        frame.time_s = static_cast<double>(parseFloat(fields[0], "time_s"));
        frame.wind_u_mps = loadValidatedWeatherGrid(
            resolvePath(base_dir, fields[1]),
            spec,
            manifest.wind_component_scale,
            "weather.wind_u_mps");
        frame.wind_v_mps = loadValidatedWeatherGrid(
            resolvePath(base_dir, fields[2]),
            spec,
            manifest.wind_component_scale,
            "weather.wind_v_mps");
        frame.temp_c = loadValidatedWeatherGrid(
            resolvePath(base_dir, fields[3]),
            spec,
            manifest.temp_c_scale,
            "weather.temp_c");
        frame.rh_pct = loadValidatedWeatherGrid(
            resolvePath(base_dir, fields[4]),
            spec,
            manifest.rh_pct_scale,
            "weather.rh_pct",
            0.0f,
            100.0f);
        frame.precip_mmph = loadValidatedWeatherGrid(
            resolvePath(base_dir, fields[5]),
            spec,
            manifest.precip_mmph_scale,
            "weather.precip_mmph",
            0.0f);
        frames.push_back(std::move(frame));
    }

    ensureUniqueFrameTimes(frames, manifest.frames_csv_path, "weather frames csv");

    WeatherTimeline timeline;
    timeline.setFrames(std::move(frames));
    return timeline;
}

WeatherTimeline loadWeatherTimelineFromManifestPath(const std::filesystem::path& manifest_path, const WorldGridSpec& spec) {
    return loadWeatherTimelineFromManifest(loadWeatherManifest(manifest_path), spec);
}

WeatherTimeline loadWeatherTimelineFromPath(const std::filesystem::path& path, const WorldGridSpec& spec) {
    const std::string extension = toLower(path.extension().string());
    if (extension == ".csv") {
        return loadWeatherTimelineFromCsv(path, spec);
    }
    return loadWeatherTimelineFromManifestPath(path, spec);
}

} // namespace wf
