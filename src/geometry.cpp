#include "wf/geometry.hpp"

#include <algorithm>
#include <cmath>

namespace wf {

float distancePointToSegment(Vec2f p, Vec2f a, Vec2f b) {
    const Vec2f ab = b - a;
    const float denom = std::max(kEpsilon, ab.lengthSquared());
    const float t = std::clamp(dot(p - a, ab) / denom, 0.0f, 1.0f);
    const Vec2f q = a + ab * t;
    return distance(p, q);
}

bool pointInPolygon(Vec2f p, const std::vector<Vec2f>& polygon) {
    if (polygon.size() < 3) {
        return false;
    }
    bool inside = false;
    for (std::size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        const Vec2f a = polygon[i];
        const Vec2f b = polygon[j];
        const bool intersects = ((a.y > p.y) != (b.y > p.y)) &&
            (p.x < (b.x - a.x) * (p.y - a.y) / std::max(kEpsilon, b.y - a.y) + a.x);
        if (intersects) {
            inside = !inside;
        }
    }
    return inside;
}

Bounds2f boundsOf(const std::vector<Vec2f>& points) {
    Bounds2f b;
    for (const auto& p : points) {
        b.expand(p);
    }
    return b;
}

} // namespace wf
