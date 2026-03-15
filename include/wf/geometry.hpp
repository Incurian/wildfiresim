#pragma once

#include "wf/types.hpp"

#include <vector>

namespace wf {

struct Polygon {
    std::vector<Vec2f> vertices;
};

struct Polyline {
    std::vector<Vec2f> points;
    float width_m = 0.0f;
};

[[nodiscard]] float distancePointToSegment(Vec2f p, Vec2f a, Vec2f b);
[[nodiscard]] bool pointInPolygon(Vec2f p, const std::vector<Vec2f>& polygon);
[[nodiscard]] Bounds2f boundsOf(const std::vector<Vec2f>& points);

} // namespace wf
