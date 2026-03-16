#include "test_harness.hpp"

#include "wf/engine.hpp"
#include "wf/fuel.hpp"
#include "wf/ingest.hpp"
#include "wf/scenario_prep.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace {

std::filesystem::path fixturePath(const char* leaf_name) {
    return std::filesystem::path(WF_SOURCE_DIR) / "data" / "fixtures" / "ingest_sample" / leaf_name;
}

struct ScopedTempDir {
    std::filesystem::path path;

    explicit ScopedTempDir(std::string_view leaf_name)
        : path(std::filesystem::path(WF_SOURCE_DIR) / "out" / "test_temp" / leaf_name) {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
        std::filesystem::create_directories(path);
    }

    ~ScopedTempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

wf::Vec2f findFirstBurnableCellCenter(const wf::LandscapeStatic& landscape) {
    for (std::size_t y = 0; y < landscape.burnable_mask.height(); ++y) {
        for (std::size_t x = 0; x < landscape.burnable_mask.width(); ++x) {
            if (landscape.burnable_mask.at(x, y) != 0U) {
                return landscape.burnable_mask.cellCenter(x, y);
            }
        }
    }

    throw std::runtime_error("expected at least one burnable cell in scenario-prep fixture");
}

template <typename T>
void assertGridEq(const wf::Grid2D<T>& expected, const wf::Grid2D<T>& actual) {
    const auto expected_spec = expected.spec();
    const auto actual_spec = actual.spec();
    WF_ASSERT_EQ(expected_spec.width, actual_spec.width);
    WF_ASSERT_EQ(expected_spec.height, actual_spec.height);
    WF_ASSERT_NEAR(expected_spec.cell_size_m, actual_spec.cell_size_m, 1.0e-6f);
    WF_ASSERT_NEAR(expected_spec.origin_m.x, actual_spec.origin_m.x, 1.0e-6f);
    WF_ASSERT_NEAR(expected_spec.origin_m.y, actual_spec.origin_m.y, 1.0e-6f);
    for (std::size_t idx = 0; idx < expected.size(); ++idx) {
        WF_ASSERT_EQ(expected[idx], actual[idx]);
    }
}

void assertGridNear(const wf::Grid2D<float>& expected, const wf::Grid2D<float>& actual, float epsilon) {
    const auto expected_spec = expected.spec();
    const auto actual_spec = actual.spec();
    WF_ASSERT_EQ(expected_spec.width, actual_spec.width);
    WF_ASSERT_EQ(expected_spec.height, actual_spec.height);
    WF_ASSERT_NEAR(expected_spec.cell_size_m, actual_spec.cell_size_m, 1.0e-6f);
    WF_ASSERT_NEAR(expected_spec.origin_m.x, actual_spec.origin_m.x, 1.0e-6f);
    WF_ASSERT_NEAR(expected_spec.origin_m.y, actual_spec.origin_m.y, 1.0e-6f);
    for (std::size_t idx = 0; idx < expected.size(); ++idx) {
        WF_ASSERT_NEAR(expected[idx], actual[idx], epsilon);
    }
}

} // namespace

WF_TEST(scenario_prep_emits_package_matching_existing_ingest_fixture) {
    ScopedTempDir output_dir("scenario_prep_fixture");

    const wf::VegetationSourceManifest source = wf::loadVegetationSourceManifest(fixturePath("vegetation_source.manifest"));
    const wf::PreparedLandscapePackage prepared = wf::prepareLandscapePackage(source, output_dir.path);

    WF_ASSERT_EQ(static_cast<std::size_t>(11), prepared.mapped_cell_count);
    WF_ASSERT_EQ(static_cast<std::size_t>(1), prepared.nodata_cell_count);
    WF_ASSERT(std::filesystem::exists(prepared.manifest_path));
    WF_ASSERT(std::filesystem::exists(prepared.fuel_model_id_path));

    const wf::LandscapeStatic prepared_landscape = wf::loadLandscapeFromManifestPath(prepared.manifest_path);
    const wf::LandscapeStatic reference_landscape = wf::loadLandscapeFromManifestPath(fixturePath("landscape_direct.manifest"));

    assertGridEq(reference_landscape.fuel_model_id, prepared_landscape.fuel_model_id);
    assertGridNear(reference_landscape.elevation_m, prepared_landscape.elevation_m, 1.0e-6f);
    assertGridNear(reference_landscape.slope_x, prepared_landscape.slope_x, 1.0e-6f);
    assertGridNear(reference_landscape.slope_y, prepared_landscape.slope_y, 1.0e-6f);
    assertGridNear(reference_landscape.canopy_cover, prepared_landscape.canopy_cover, 1.0e-6f);
    assertGridNear(reference_landscape.canopy_base_height_m, prepared_landscape.canopy_base_height_m, 1.0e-6f);
    assertGridNear(reference_landscape.canopy_bulk_density, prepared_landscape.canopy_bulk_density, 1.0e-6f);
    assertGridEq(reference_landscape.burnable_mask, prepared_landscape.burnable_mask);

    wf::EngineConfig config;
    config.cell_size_m = prepared.spec.cell_size_m;
    config.tile_cells = 4;
    config.active_band_m = 3.0f * prepared.spec.cell_size_m;
    config.max_dt_s = 2.0;
    config.enable_spotting = false;
    config.stream_tile_payloads = false;

    wf::WildfireEngine engine(config);
    engine.loadLandscape(prepared_landscape);
    engine.loadFuelCatalog(wf::FuelCatalog::makeScottBurgan40Catalog());
    engine.setWeatherTimeline(wf::loadWeatherTimelineFromCsv(fixturePath("weather.csv"), prepared.spec));
    engine.initializeFromIgnitions({
        wf::Ignition{findFirstBurnableCellCenter(prepared_landscape), 0.45f * prepared.spec.cell_size_m, 0.0}
    });

    engine.advanceTo(120.0);

    const auto summary = engine.summary();
    WF_ASSERT(summary.burning_cell_count > 0 || summary.burned_cell_count > 0);
    WF_ASSERT(summary.burned_area_acres > 0.0f);
}

WF_TEST(scenario_prep_rejects_unmapped_vegetation_id) {
    ScopedTempDir temp_dir("scenario_prep_unmapped");

    const std::filesystem::path mapping_path = temp_dir.path / "bad_mapping.csv";
    {
        std::ofstream mapping_output(mapping_path);
        mapping_output
            << "source_id,fuel_model_id\n"
            << "11,101\n"
            << "12,124\n"
            << "13,145\n";
    }

    const std::filesystem::path manifest_path = temp_dir.path / "source.manifest";
    {
        std::ofstream manifest_output(manifest_path);
        manifest_output
            << "format=wf_vegetation_source_manifest_v1\n"
            << "vegetation_id=" << fixturePath("vegetation_id.asc").string() << "\n"
            << "fuel_mapping_csv=" << mapping_path.string() << "\n"
            << "elevation_m=" << fixturePath("elevation_m.asc").string() << "\n"
            << "canopy_cover=" << fixturePath("canopy_cover_pct.asc").string() << "\n"
            << "canopy_cover_scale=0.01\n"
            << "canopy_base_height_m=" << fixturePath("canopy_base_height_dm.asc").string() << "\n"
            << "canopy_base_height_scale=0.1\n"
            << "canopy_bulk_density=" << fixturePath("canopy_bulk_density_gpm3.asc").string() << "\n"
            << "canopy_bulk_density_scale=0.001\n"
            << "slope_x=" << fixturePath("slope_x_permille.asc").string() << "\n"
            << "slope_y=" << fixturePath("slope_y_permille.asc").string() << "\n"
            << "slope_component_scale=0.001\n"
            << "fuel_model_id_nodata=99\n";
    }

    bool threw = false;
    try {
        const wf::VegetationSourceManifest source = wf::loadVegetationSourceManifest(manifest_path);
        static_cast<void>(wf::prepareLandscapePackage(source, temp_dir.path / "output"));
    } catch (const std::runtime_error&) {
        threw = true;
    }

    WF_ASSERT(threw);
}
