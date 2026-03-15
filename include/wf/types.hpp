#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace wf {

constexpr float kEpsilon = 1.0e-6f;
constexpr double kInfinityTime = 1.0e30;

inline float clamp01(float v) {
    return std::clamp(v, 0.0f, 1.0f);
}

struct Vec2f {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2f() = default;
    constexpr Vec2f(float x_, float y_) : x(x_), y(y_) {}

    constexpr Vec2f operator+(const Vec2f& rhs) const { return {x + rhs.x, y + rhs.y}; }
    constexpr Vec2f operator-(const Vec2f& rhs) const { return {x - rhs.x, y - rhs.y}; }
    constexpr Vec2f operator*(float s) const { return {x * s, y * s}; }
    constexpr Vec2f operator/(float s) const { return {x / s, y / s}; }

    Vec2f& operator+=(const Vec2f& rhs) { x += rhs.x; y += rhs.y; return *this; }
    Vec2f& operator-=(const Vec2f& rhs) { x -= rhs.x; y -= rhs.y; return *this; }
    Vec2f& operator*=(float s) { x *= s; y *= s; return *this; }

    [[nodiscard]] float dot(const Vec2f& rhs) const { return x * rhs.x + y * rhs.y; }
    [[nodiscard]] float lengthSquared() const { return x * x + y * y; }
    [[nodiscard]] float length() const { return std::sqrt(lengthSquared()); }
};

inline constexpr Vec2f operator*(float s, const Vec2f& v) { return {v.x * s, v.y * s}; }

struct Vec2i {
    int x = 0;
    int y = 0;
};

struct Bounds2f {
    Vec2f min{};
    Vec2f max{};
    bool valid = false;

    void reset() {
        min = {};
        max = {};
        valid = false;
    }

    void expand(Vec2f p) {
        if (!valid) {
            min = p;
            max = p;
            valid = true;
            return;
        }
        min.x = std::min(min.x, p.x);
        min.y = std::min(min.y, p.y);
        max.x = std::max(max.x, p.x);
        max.y = std::max(max.y, p.y);
    }

    [[nodiscard]] float width() const { return valid ? (max.x - min.x) : 0.0f; }
    [[nodiscard]] float height() const { return valid ? (max.y - min.y) : 0.0f; }
};

struct TileCoord {
    int x = 0;
    int y = 0;

    auto operator<=>(const TileCoord&) const = default;
};

inline float dot(const Vec2f& a, const Vec2f& b) { return a.dot(b); }

inline float cross(const Vec2f& a, const Vec2f& b) {
    return a.x * b.y - a.y * b.x;
}

inline float length(const Vec2f& v) {
    return v.length();
}

inline Vec2f normalize(const Vec2f& v, Vec2f fallback = {1.0f, 0.0f}) {
    const float len = v.length();
    if (len <= kEpsilon) {
        return fallback;
    }
    return v / len;
}

inline float distance(Vec2f a, Vec2f b) {
    return (a - b).length();
}

struct WorldGridSpec {
    std::size_t width = 0;
    std::size_t height = 0;
    float cell_size_m = 1.0f;
    Vec2f origin_m{};
};

} // namespace wf
