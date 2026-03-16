#include "wf/scenario_prep.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

struct ParsedArgs {
    std::filesystem::path source_manifest_path;
    std::filesystem::path output_dir;
};

ParsedArgs parseArgs(int argc, char** argv) {
    ParsedArgs args;

    for (int i = 1; i < argc; ++i) {
        const std::string_view token = argv[i];
        if (token == "--source-manifest") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--source-manifest requires a path");
            }
            args.source_manifest_path = argv[++i];
        } else if (token == "--output-dir") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--output-dir requires a path");
            }
            args.output_dir = argv[++i];
        } else {
            throw std::runtime_error("unknown landscape-prep argument: " + std::string(token));
        }
    }

    if (args.source_manifest_path.empty()) {
        throw std::runtime_error("--source-manifest is required");
    }
    if (args.output_dir.empty()) {
        throw std::runtime_error("--output-dir is required");
    }

    return args;
}

} // namespace

int main(int argc, char** argv) {
    try {
        const ParsedArgs args = parseArgs(argc, argv);
        const wf::VegetationSourceManifest manifest = wf::loadVegetationSourceManifest(args.source_manifest_path);
        const wf::PreparedLandscapePackage prepared = wf::prepareLandscapePackage(manifest, args.output_dir);

        std::cout
            << "LANDSCAPE_PACKAGE_READY"
            << " source_manifest=" << args.source_manifest_path.string()
            << " output_dir=" << prepared.output_dir.string()
            << " manifest=" << prepared.manifest_path.string()
            << " width=" << prepared.spec.width
            << " height=" << prepared.spec.height
            << " cell_size_m=" << prepared.spec.cell_size_m
            << " mapped_cells=" << prepared.mapped_cell_count
            << " nodata_cells=" << prepared.nodata_cell_count
            << '\n';
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Landscape package preparation failed: " << ex.what() << '\n';
        return 1;
    }
}
