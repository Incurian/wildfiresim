#pragma once

#include "wf/types.hpp"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace wf {

template <typename T>
class Grid2D {
public:
    Grid2D() = default;

    Grid2D(std::size_t width, std::size_t height, float cell_size_m, const T& value = T{}, Vec2f origin_m = {})
        : spec_{width, height, cell_size_m, origin_m}, data_(width * height, value) {}

    [[nodiscard]] bool empty() const { return data_.empty(); }
    [[nodiscard]] std::size_t width() const { return spec_.width; }
    [[nodiscard]] std::size_t height() const { return spec_.height; }
    [[nodiscard]] float cellSizeM() const { return spec_.cell_size_m; }
    [[nodiscard]] Vec2f originM() const { return spec_.origin_m; }
    [[nodiscard]] WorldGridSpec spec() const { return spec_; }
    [[nodiscard]] std::size_t size() const { return data_.size(); }

    [[nodiscard]] bool inBounds(int x, int y) const {
        return x >= 0 && y >= 0 &&
            static_cast<std::size_t>(x) < spec_.width &&
            static_cast<std::size_t>(y) < spec_.height;
    }

    [[nodiscard]] std::size_t index(std::size_t x, std::size_t y) const {
        return y * spec_.width + x;
    }

    [[nodiscard]] std::size_t indexClamped(int x, int y) const {
        const int cx = std::clamp(x, 0, static_cast<int>(spec_.width) - 1);
        const int cy = std::clamp(y, 0, static_cast<int>(spec_.height) - 1);
        return index(static_cast<std::size_t>(cx), static_cast<std::size_t>(cy));
    }

    [[nodiscard]] std::optional<Vec2i> worldToCell(Vec2f p) const {
        const int x = static_cast<int>(std::floor((p.x - spec_.origin_m.x) / spec_.cell_size_m));
        const int y = static_cast<int>(std::floor((p.y - spec_.origin_m.y) / spec_.cell_size_m));
        if (!inBounds(x, y)) {
            return std::nullopt;
        }
        return Vec2i{x, y};
    }

    [[nodiscard]] Vec2f cellCenter(std::size_t x, std::size_t y) const {
        return {
            spec_.origin_m.x + (static_cast<float>(x) + 0.5f) * spec_.cell_size_m,
            spec_.origin_m.y + (static_cast<float>(y) + 0.5f) * spec_.cell_size_m
        };
    }

    T& operator[](std::size_t idx) { return data_[idx]; }
    const T& operator[](std::size_t idx) const { return data_[idx]; }

    T& at(std::size_t x, std::size_t y) { return data_[index(x, y)]; }
    const T& at(std::size_t x, std::size_t y) const { return data_[index(x, y)]; }

    void fill(const T& value) {
        std::fill(data_.begin(), data_.end(), value);
    }

    auto begin() { return data_.begin(); }
    auto end() { return data_.end(); }
    auto begin() const { return data_.begin(); }
    auto end() const { return data_.end(); }

private:
    WorldGridSpec spec_{};
    std::vector<T> data_{};
};

template <typename T>
inline void requireSameGeometry(const Grid2D<T>& grid, const WorldGridSpec& spec, const std::string& name) {
    const auto gs = grid.spec();
    if (gs.width != spec.width || gs.height != spec.height ||
        std::abs(gs.cell_size_m - spec.cell_size_m) > 1.0e-6f ||
        std::abs(gs.origin_m.x - spec.origin_m.x) > 1.0e-6f ||
        std::abs(gs.origin_m.y - spec.origin_m.y) > 1.0e-6f) {
        throw std::runtime_error(name + " grid geometry does not match");
    }
}

} // namespace wf
