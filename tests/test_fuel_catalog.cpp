#include "test_harness.hpp"

#include "wf/fuel.hpp"

#include <stdexcept>

WF_TEST(approximate_catalog_contains_expected_models) {
    const auto catalog = wf::FuelCatalog::makeApproximateFBFM40Catalog();
    WF_ASSERT(catalog.contains(0));
    WF_ASSERT(catalog.contains(101));
    WF_ASSERT(catalog.contains(124));
    WF_ASSERT(catalog.contains(163));
    WF_ASSERT(catalog.contains(188));
    WF_ASSERT(catalog.contains(203));

    const auto& grass = catalog.get(101);
    WF_ASSERT(grass.dynamic_herbaceous);
    WF_ASSERT(grass.totalDeadLoad() > 0.0f);
    WF_ASSERT(grass.spread_rate_adjustment > 0.0f);
}

WF_TEST(unknown_fuel_model_throws) {
    const auto catalog = wf::FuelCatalog::makeApproximateFBFM40Catalog();
    bool threw = false;
    try {
        static_cast<void>(catalog.get(999));
    } catch (const std::out_of_range&) {
        threw = true;
    }
    WF_ASSERT(threw);
}
