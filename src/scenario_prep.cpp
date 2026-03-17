#include "wf/scenario_prep.hpp"

#include <algorithm>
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

[[nodiscard]] std::uint32_t parseUInt32(const std::string& value, const char* context) {
    try {
        return static_cast<std::uint32_t>(std::stoul(value));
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
        throw std::runtime_error("failed to open scenario-prep manifest: " + path.string());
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

[[nodiscard]] bool sameGeometry(const WorldGridSpec& lhs, const WorldGridSpec& rhs) {
    return lhs.width == rhs.width &&
        lhs.height == rhs.height &&
        std::fabs(lhs.cell_size_m - rhs.cell_size_m) <= 1.0e-6f &&
        std::fabs(lhs.origin_m.x - rhs.origin_m.x) <= 1.0e-6f &&
        std::fabs(lhs.origin_m.y - rhs.origin_m.y) <= 1.0e-6f;
}

void requireSameGeometry(const std::filesystem::path& path, const ParsedArcAscii& raster, const WorldGridSpec& spec) {
    if (!sameGeometry(raster.spec, spec)) {
        throw std::runtime_error("source raster geometry does not match vegetation grid: " + path.string());
    }
}

void validateOptionalRaster(
    const std::optional<std::filesystem::path>& path,
    const WorldGridSpec& spec) {
    if (!path.has_value()) {
        return;
    }
    const ParsedArcAscii raster = parseArcAscii(path.value());
    requireSameGeometry(path.value(), raster, spec);
}

[[nodiscard]] std::string filenameString(const std::filesystem::path& path) {
    return path.filename().string();
}

void ensureOutputDirectoryReady(const std::filesystem::path& output_dir) {
    if (std::filesystem::exists(output_dir)) {
        if (!std::filesystem::is_directory(output_dir)) {
            throw std::runtime_error("output path is not a directory: " + output_dir.string());
        }
        if (std::filesystem::directory_iterator(output_dir) != std::filesystem::directory_iterator{}) {
            throw std::runtime_error("output directory must be empty: " + output_dir.string());
        }
        return;
    }

    std::filesystem::create_directories(output_dir);
}

void copyIntoPackage(const std::filesystem::path& source, const std::filesystem::path& output_dir) {
    std::filesystem::copy_file(source, output_dir / source.filename());
}

void writeMappedFuelRaster(
    const ParsedArcAscii& vegetation,
    const std::unordered_map<std::uint32_t, std::uint16_t>& mapping,
    std::uint16_t fuel_model_id_nodata,
    const std::filesystem::path& output_path,
    std::size_t& mapped_cell_count,
    std::size_t& nodata_cell_count) {
    std::ofstream output(output_path);
    if (!output) {
        throw std::runtime_error("failed to create mapped fuel raster: " + output_path.string());
    }

    output << "ncols " << vegetation.spec.width << '\n';
    output << "nrows " << vegetation.spec.height << '\n';
    output << "xllcorner " << vegetation.spec.origin_m.x << '\n';
    output << "yllcorner " << vegetation.spec.origin_m.y << '\n';
    output << "cellsize " << vegetation.spec.cell_size_m << '\n';

    mapped_cell_count = 0;
    nodata_cell_count = 0;
    for (std::size_t row = 0; row < vegetation.spec.height; ++row) {
        const std::size_t source_y = vegetation.spec.height - 1U - row;
        for (std::size_t col = 0; col < vegetation.spec.width; ++col) {
            const std::size_t idx = source_y * vegetation.spec.width + col;
            std::uint16_t fuel_model_id = fuel_model_id_nodata;
            const double value = vegetation.values[idx];
            bool used_nodata = false;
            if (vegetation.nodata_value.has_value() && std::fabs(value - vegetation.nodata_value.value()) <= 1.0e-9) {
                ++nodata_cell_count;
                used_nodata = true;
            } else {
                const double rounded = std::round(value);
                if (std::fabs(value - rounded) > 1.0e-6) {
                    throw std::runtime_error("vegetation raster contains a non-integer class value");
                }
                const auto mapping_it = mapping.find(static_cast<std::uint32_t>(rounded));
                if (mapping_it == mapping.end()) {
                    throw std::runtime_error("vegetation class is missing from the mapping table");
                }
                fuel_model_id = mapping_it->second;
                ++mapped_cell_count;
            }

            output << fuel_model_id;
            if (col + 1U < vegetation.spec.width) {
                output << ' ';
            }
            if (used_nodata) {
                continue;
            }
        }
        output << '\n';
    }
}

void writeLandscapeManifest(const VegetationSourceManifest& manifest, const std::filesystem::path& output_dir) {
    const std::filesystem::path output_path = output_dir / "landscape.manifest";
    std::ofstream output(output_path);
    if (!output) {
        throw std::runtime_error("failed to create landscape manifest: " + output_path.string());
    }

    output << "format=wf_landscape_manifest_v1\n";
    output << "fuel_model_id=fuel_model_id.asc\n";
    output << "fuel_model_id_nodata=" << manifest.fuel_model_id_nodata << "\n";
    output << "elevation_m=" << filenameString(manifest.elevation_m_path) << "\n";
    output << "canopy_cover=" << filenameString(manifest.canopy_cover_path) << "\n";
    if (std::fabs(manifest.canopy_cover_scale - 1.0f) > 1.0e-6f) {
        output << "canopy_cover_scale=" << manifest.canopy_cover_scale << "\n";
    }
    output << "canopy_base_height_m=" << filenameString(manifest.canopy_base_height_m_path) << "\n";
    if (std::fabs(manifest.canopy_base_height_scale - 1.0f) > 1.0e-6f) {
        output << "canopy_base_height_scale=" << manifest.canopy_base_height_scale << "\n";
    }
    output << "canopy_bulk_density=" << filenameString(manifest.canopy_bulk_density_path) << "\n";
    if (std::fabs(manifest.canopy_bulk_density_scale - 1.0f) > 1.0e-6f) {
        output << "canopy_bulk_density_scale=" << manifest.canopy_bulk_density_scale << "\n";
    }

    if (manifest.burnable_mask_path.has_value()) {
        output << "burnable_mask=" << filenameString(manifest.burnable_mask_path.value()) << "\n";
    }

    if (manifest.slope_x_path.has_value() && manifest.slope_y_path.has_value()) {
        output << "slope_x=" << filenameString(manifest.slope_x_path.value()) << "\n";
        output << "slope_y=" << filenameString(manifest.slope_y_path.value()) << "\n";
        if (std::fabs(manifest.slope_component_scale - 1.0f) > 1.0e-6f) {
            output << "slope_component_scale=" << manifest.slope_component_scale << "\n";
        }
    } else if (manifest.slope_degrees_path.has_value() && manifest.aspect_degrees_path.has_value()) {
        output << "slope_degrees=" << filenameString(manifest.slope_degrees_path.value()) << "\n";
        output << "aspect_degrees=" << filenameString(manifest.aspect_degrees_path.value()) << "\n";
    } else {
        output << "derive_slope_from_elevation=true\n";
    }
}

void copyReferencedInputs(const VegetationSourceManifest& manifest, const std::filesystem::path& output_dir) {
    copyIntoPackage(manifest.elevation_m_path, output_dir);
    copyIntoPackage(manifest.canopy_cover_path, output_dir);
    copyIntoPackage(manifest.canopy_base_height_m_path, output_dir);
    copyIntoPackage(manifest.canopy_bulk_density_path, output_dir);
    if (manifest.burnable_mask_path.has_value()) {
        copyIntoPackage(manifest.burnable_mask_path.value(), output_dir);
    }
    if (manifest.slope_x_path.has_value()) {
        copyIntoPackage(manifest.slope_x_path.value(), output_dir);
    }
    if (manifest.slope_y_path.has_value()) {
        copyIntoPackage(manifest.slope_y_path.value(), output_dir);
    }
    if (manifest.slope_degrees_path.has_value()) {
        copyIntoPackage(manifest.slope_degrees_path.value(), output_dir);
    }
    if (manifest.aspect_degrees_path.has_value()) {
        copyIntoPackage(manifest.aspect_degrees_path.value(), output_dir);
    }
}

} // namespace

VegetationSourceManifest loadVegetationSourceManifest(const std::filesystem::path& manifest_path) {
    const auto entries = parseKeyValueFile(manifest_path);
    const auto format_it = entries.find("format");
    if (format_it == entries.end() || toLower(format_it->second) != "wf_vegetation_source_manifest_v1") {
        throw std::runtime_error("scenario-prep manifest format must be wf_vegetation_source_manifest_v1");
    }

    const std::filesystem::path base_dir = manifest_path.parent_path();
    const auto require_path = [&](const char* key) {
        const auto it = entries.find(key);
        if (it == entries.end()) {
            throw std::runtime_error(std::string("missing required scenario-prep manifest key: ") + key);
        }
        return resolvePath(base_dir, it->second);
    };

    VegetationSourceManifest manifest;
    manifest.manifest_path = manifest_path;
    manifest.vegetation_id_path = require_path("vegetation_id");
    manifest.fuel_mapping_csv_path = require_path("fuel_mapping_csv");
    manifest.elevation_m_path = require_path("elevation_m");
    manifest.canopy_cover_path = require_path("canopy_cover");
    manifest.canopy_base_height_m_path = require_path("canopy_base_height_m");
    manifest.canopy_bulk_density_path = require_path("canopy_bulk_density");

    if (const auto it = entries.find("burnable_mask"); it != entries.end()) {
        manifest.burnable_mask_path = resolvePath(base_dir, it->second);
    }
    if (const auto it = entries.find("slope_x"); it != entries.end()) {
        manifest.slope_x_path = resolvePath(base_dir, it->second);
    }
    if (const auto it = entries.find("slope_y"); it != entries.end()) {
        manifest.slope_y_path = resolvePath(base_dir, it->second);
    }
    if (const auto it = entries.find("slope_degrees"); it != entries.end()) {
        manifest.slope_degrees_path = resolvePath(base_dir, it->second);
    }
    if (const auto it = entries.find("aspect_degrees"); it != entries.end()) {
        manifest.aspect_degrees_path = resolvePath(base_dir, it->second);
    }
    if (const auto it = entries.find("derive_slope_from_elevation"); it != entries.end()) {
        manifest.derive_slope_from_elevation = toLower(trim(it->second)) == "true" || trim(it->second) == "1";
    }
    if (const auto it = entries.find("canopy_cover_scale"); it != entries.end()) {
        manifest.canopy_cover_scale = parseFloat(it->second, "canopy_cover_scale");
    }
    if (const auto it = entries.find("canopy_base_height_scale"); it != entries.end()) {
        manifest.canopy_base_height_scale = parseFloat(it->second, "canopy_base_height_scale");
    }
    if (const auto it = entries.find("canopy_bulk_density_scale"); it != entries.end()) {
        manifest.canopy_bulk_density_scale = parseFloat(it->second, "canopy_bulk_density_scale");
    }
    if (const auto it = entries.find("slope_component_scale"); it != entries.end()) {
        manifest.slope_component_scale = parseFloat(it->second, "slope_component_scale");
    }
    if (const auto it = entries.find("fuel_model_id_nodata"); it != entries.end()) {
        manifest.fuel_model_id_nodata = parseUInt16(it->second, "fuel_model_id_nodata");
    }

    const bool has_direct_slope = manifest.slope_x_path.has_value() || manifest.slope_y_path.has_value();
    const bool has_slope_aspect = manifest.slope_degrees_path.has_value() || manifest.aspect_degrees_path.has_value();
    const int slope_mode_count = (has_direct_slope ? 1 : 0) + (has_slope_aspect ? 1 : 0) + (manifest.derive_slope_from_elevation ? 1 : 0);
    if (slope_mode_count != 1) {
        throw std::runtime_error("scenario-prep manifest must specify exactly one slope mode");
    }
    if (has_direct_slope && (!manifest.slope_x_path.has_value() || !manifest.slope_y_path.has_value())) {
        throw std::runtime_error("scenario-prep manifest direct-slope mode requires both slope_x and slope_y");
    }
    if (has_slope_aspect && (!manifest.slope_degrees_path.has_value() || !manifest.aspect_degrees_path.has_value())) {
        throw std::runtime_error("scenario-prep manifest slope/aspect mode requires both slope_degrees and aspect_degrees");
    }

    return manifest;
}

std::vector<VegetationFuelMappingEntry> loadVegetationFuelMappingCsv(const std::filesystem::path& csv_path) {
    std::ifstream input(csv_path);
    if (!input) {
        throw std::runtime_error("failed to open vegetation mapping csv: " + csv_path.string());
    }

    std::string header;
    if (!std::getline(input, header)) {
        throw std::runtime_error("vegetation mapping csv is empty: " + csv_path.string());
    }
    if (toLower(trim(header)) != "source_id,fuel_model_id") {
        throw std::runtime_error("vegetation mapping csv must use header source_id,fuel_model_id");
    }

    std::vector<VegetationFuelMappingEntry> entries;
    std::unordered_map<std::uint32_t, std::uint16_t> seen;
    std::string line;
    std::size_t line_number = 1;
    while (std::getline(input, line)) {
        ++line_number;
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        const auto comma = line.find(',');
        if (comma == std::string::npos || line.find(',', comma + 1) != std::string::npos) {
            throw std::runtime_error("invalid vegetation mapping csv line " + std::to_string(line_number));
        }

        VegetationFuelMappingEntry entry;
        entry.source_id = parseUInt32(trim(line.substr(0, comma)), "source_id");
        entry.fuel_model_id = parseUInt16(trim(line.substr(comma + 1)), "fuel_model_id");

        const auto [it, inserted] = seen.emplace(entry.source_id, entry.fuel_model_id);
        if (!inserted) {
            throw std::runtime_error("duplicate vegetation source_id in mapping csv: " + std::to_string(entry.source_id));
        }
        entries.push_back(entry);
    }

    if (entries.empty()) {
        throw std::runtime_error("vegetation mapping csv does not contain any mappings: " + csv_path.string());
    }

    return entries;
}

PreparedLandscapePackage prepareLandscapePackage(
    const VegetationSourceManifest& manifest,
    const std::filesystem::path& output_dir) {
    ensureOutputDirectoryReady(output_dir);

    const ParsedArcAscii vegetation = parseArcAscii(manifest.vegetation_id_path);
    const ParsedArcAscii elevation = parseArcAscii(manifest.elevation_m_path);
    requireSameGeometry(manifest.elevation_m_path, elevation, vegetation.spec);
    requireSameGeometry(manifest.canopy_cover_path, parseArcAscii(manifest.canopy_cover_path), vegetation.spec);
    requireSameGeometry(manifest.canopy_base_height_m_path, parseArcAscii(manifest.canopy_base_height_m_path), vegetation.spec);
    requireSameGeometry(manifest.canopy_bulk_density_path, parseArcAscii(manifest.canopy_bulk_density_path), vegetation.spec);
    validateOptionalRaster(manifest.burnable_mask_path, vegetation.spec);
    validateOptionalRaster(manifest.slope_x_path, vegetation.spec);
    validateOptionalRaster(manifest.slope_y_path, vegetation.spec);
    validateOptionalRaster(manifest.slope_degrees_path, vegetation.spec);
    validateOptionalRaster(manifest.aspect_degrees_path, vegetation.spec);

    std::unordered_map<std::uint32_t, std::uint16_t> mapping;
    for (const auto& entry : loadVegetationFuelMappingCsv(manifest.fuel_mapping_csv_path)) {
        mapping.emplace(entry.source_id, entry.fuel_model_id);
    }

    copyReferencedInputs(manifest, output_dir);

    PreparedLandscapePackage prepared;
    prepared.output_dir = output_dir;
    prepared.manifest_path = output_dir / "landscape.manifest";
    prepared.fuel_model_id_path = output_dir / "fuel_model_id.asc";
    prepared.spec = vegetation.spec;

    writeMappedFuelRaster(
        vegetation,
        mapping,
        manifest.fuel_model_id_nodata,
        prepared.fuel_model_id_path,
        prepared.mapped_cell_count,
        prepared.nodata_cell_count);
    writeLandscapeManifest(manifest, output_dir);

    return prepared;
}

} // namespace wf
