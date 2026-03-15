#include "test_harness.hpp"

#include "wf/geometry.hpp"

WF_TEST(bounds_of_tracks_extents) {
    const std::vector<wf::Vec2f> points{{2.0f, 4.0f}, {-1.0f, 3.0f}, {5.5f, -2.0f}};
    const wf::Bounds2f bounds = wf::boundsOf(points);
    WF_ASSERT(bounds.valid);
    WF_ASSERT_NEAR(-1.0f, bounds.min.x, 1.0e-5f);
    WF_ASSERT_NEAR(-2.0f, bounds.min.y, 1.0e-5f);
    WF_ASSERT_NEAR(5.5f, bounds.max.x, 1.0e-5f);
    WF_ASSERT_NEAR(4.0f, bounds.max.y, 1.0e-5f);
}

WF_TEST(distance_point_to_segment_clamps_to_endpoints) {
    const float distance = wf::distancePointToSegment({4.0f, 3.0f}, {0.0f, 0.0f}, {2.0f, 0.0f});
    WF_ASSERT_NEAR(std::sqrt(13.0), distance, 1.0e-5);
}

WF_TEST(point_in_polygon_handles_simple_square) {
    const std::vector<wf::Vec2f> square{{0.0f, 0.0f}, {4.0f, 0.0f}, {4.0f, 4.0f}, {0.0f, 4.0f}};
    WF_ASSERT(wf::pointInPolygon({2.0f, 2.0f}, square));
    WF_ASSERT(!wf::pointInPolygon({5.0f, 2.0f}, square));
}
