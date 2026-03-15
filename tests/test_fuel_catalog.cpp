#include "test_harness.hpp"

#include "wf/fuel.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr float kTonAcToKgM2 = 0.224170231f;
constexpr float kFtToM = 0.3048f;
constexpr float kFtInvToMInv = 3.2808399f;
constexpr float kBtuLbToKJKg = 2.3260002f;

struct CatalogCsvRow {
    std::uint16_t id = 0;
    std::string code;
    std::string name;
    bool is_dynamic = false;
    float dead_1h_ton_ac = 0.0f;
    float dead_10h_ton_ac = 0.0f;
    float dead_100h_ton_ac = 0.0f;
    float live_herb_ton_ac = 0.0f;
    float live_woody_ton_ac = 0.0f;
    float characteristic_savr_ft_inv = 0.0f;
    float fuel_bed_depth_ft = 0.0f;
    float heat_content_btu_lb = 0.0f;
    float dead_moisture_of_extinction_pct = 0.0f;
};

std::vector<std::string> parseCsvLine(const std::string& line) {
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
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }

    fields.push_back(current);
    return fields;
}

bool parseBool(std::string_view value) {
    if (value == "true") {
        return true;
    }
    if (value == "false") {
        return false;
    }
    throw std::runtime_error("invalid boolean value in catalog csv");
}

float parseFloat(std::string_view value) {
    return std::stof(std::string(value));
}

std::vector<CatalogCsvRow> loadCatalogCsv() {
    const auto csv_path = std::filesystem::path(WF_SOURCE_DIR) / "data" / "fuel" / "scott_burgan_40_verified.csv";
    std::ifstream input(csv_path);
    if (!input) {
        throw std::runtime_error("failed to open checked-in fuel catalog csv");
    }

    std::string line;
    std::getline(input, line); // header

    std::vector<CatalogCsvRow> rows;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        const auto fields = parseCsvLine(line);
        if (fields.size() != 17U) {
            throw std::runtime_error("unexpected fuel catalog csv column count");
        }

        CatalogCsvRow row;
        row.id = static_cast<std::uint16_t>(std::stoul(fields[0]));
        row.code = fields[1];
        row.name = fields[2];
        row.is_dynamic = parseBool(fields[4]);
        row.dead_1h_ton_ac = parseFloat(fields[5]);
        row.dead_10h_ton_ac = parseFloat(fields[6]);
        row.dead_100h_ton_ac = parseFloat(fields[7]);
        row.live_herb_ton_ac = parseFloat(fields[8]);
        row.live_woody_ton_ac = parseFloat(fields[9]);
        row.characteristic_savr_ft_inv = parseFloat(fields[13]);
        row.fuel_bed_depth_ft = parseFloat(fields[14]);
        row.heat_content_btu_lb = parseFloat(fields[15]);
        row.dead_moisture_of_extinction_pct = parseFloat(fields[16]);
        rows.push_back(std::move(row));
    }

    return rows;
}

} // namespace

WF_TEST(scott_burgan_catalog_contains_standard_models_and_legacy_alias) {
    const auto catalog = wf::FuelCatalog::makeScottBurgan40Catalog();
    WF_ASSERT_EQ(46U, catalog.size());
    WF_ASSERT(catalog.contains(0));
    WF_ASSERT(catalog.contains(91));
    WF_ASSERT(catalog.contains(92));
    WF_ASSERT(catalog.contains(93));
    WF_ASSERT(catalog.contains(98));
    WF_ASSERT(catalog.contains(99));
    WF_ASSERT(catalog.contains(101));
    WF_ASSERT(catalog.contains(124));
    WF_ASSERT(catalog.contains(163));
    WF_ASSERT(catalog.contains(188));
    WF_ASSERT(catalog.contains(203));
    WF_ASSERT(catalog.contains(204));

    const auto& grass = catalog.get(101);
    WF_ASSERT(grass.dynamic_herbaceous);
    WF_ASSERT(grass.totalDeadLoad() > 0.0f);
    WF_ASSERT(grass.spread_rate_adjustment > 0.0f);
}

WF_TEST(scott_burgan_catalog_source_backed_fields_match_checked_in_csv) {
    const auto rows = loadCatalogCsv();
    WF_ASSERT_EQ(45U, rows.size());

    const auto catalog = wf::FuelCatalog::makeScottBurgan40Catalog();
    for (const auto& row : rows) {
        WF_ASSERT_MSG(catalog.contains(row.id), row.code + " missing from runtime fuel catalog");
        const auto& model = catalog.get(row.id);
        WF_ASSERT_EQ(row.code, model.code);
        WF_ASSERT_EQ(row.name, model.name);
        WF_ASSERT_EQ(row.is_dynamic, model.dynamic_herbaceous);
        WF_ASSERT_NEAR(row.dead_1h_ton_ac * kTonAcToKgM2, model.dead_1h_load_kgpm2, 1.0e-5f);
        WF_ASSERT_NEAR(row.dead_10h_ton_ac * kTonAcToKgM2, model.dead_10h_load_kgpm2, 1.0e-5f);
        WF_ASSERT_NEAR(row.dead_100h_ton_ac * kTonAcToKgM2, model.dead_100h_load_kgpm2, 1.0e-5f);
        WF_ASSERT_NEAR(row.live_herb_ton_ac * kTonAcToKgM2, model.live_herb_load_kgpm2, 1.0e-5f);
        WF_ASSERT_NEAR(row.live_woody_ton_ac * kTonAcToKgM2, model.live_woody_load_kgpm2, 1.0e-5f);
        WF_ASSERT_NEAR(row.characteristic_savr_ft_inv * kFtInvToMInv, model.savr_inv_m, 1.0e-3f);
        WF_ASSERT_NEAR(row.fuel_bed_depth_ft * kFtToM, model.fuel_bed_depth_m, 1.0e-6f);
        WF_ASSERT_NEAR(row.heat_content_btu_lb * kBtuLbToKJKg, model.heat_content_dead_kjpkg, 1.0e-3f);
        WF_ASSERT_NEAR(row.heat_content_btu_lb * kBtuLbToKJKg, model.heat_content_live_kjpkg, 1.0e-3f);
        WF_ASSERT_NEAR(row.dead_moisture_of_extinction_pct * 0.01f, model.dead_moisture_of_extinction, 1.0e-6f);
    }
}

WF_TEST(legacy_nonburnable_alias_maps_to_nb9_behavior) {
    const auto catalog = wf::FuelCatalog::makeScottBurgan40Catalog();
    const auto& alias = catalog.get(0);
    const auto& bare_ground = catalog.get(99);

    WF_ASSERT_EQ(std::string("NB0"), alias.code);
    WF_ASSERT_NEAR(bare_ground.totalLoad(), alias.totalLoad(), 1.0e-6f);
    WF_ASSERT_NEAR(bare_ground.fuel_bed_depth_m, alias.fuel_bed_depth_m, 1.0e-6f);
    WF_ASSERT_NEAR(bare_ground.dead_moisture_of_extinction, alias.dead_moisture_of_extinction, 1.0e-6f);
    WF_ASSERT_NEAR(0.0f, alias.spread_rate_adjustment, 1.0e-6f);
    WF_ASSERT_NEAR(0.0f, alias.spotting_potential, 1.0e-6f);
}

WF_TEST(unknown_fuel_model_throws) {
    const auto catalog = wf::FuelCatalog::makeScottBurgan40Catalog();
    bool threw = false;
    try {
        static_cast<void>(catalog.get(999));
    } catch (const std::out_of_range&) {
        threw = true;
    }
    WF_ASSERT(threw);
}
