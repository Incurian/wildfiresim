#include "wf/validation.hpp"

#include <bit>
#include <iomanip>
#include <sstream>
#include <string_view>
#include <type_traits>

namespace wf {

namespace {

constexpr std::uint64_t kFnvOffsetBasis = 14695981039346656037ull;
constexpr std::uint64_t kFnvPrime = 1099511628211ull;

class DigestBuilder {
public:
    void appendByte(std::uint8_t value) {
        value_ ^= value;
        value_ *= kFnvPrime;
    }

    void appendBool(bool value) {
        appendByte(value ? 1u : 0u);
    }

    void appendUInt32(std::uint32_t value) {
        for (int shift = 0; shift < 32; shift += 8) {
            appendByte(static_cast<std::uint8_t>((value >> shift) & 0xFFu));
        }
    }

    void appendUInt64(std::uint64_t value) {
        for (int shift = 0; shift < 64; shift += 8) {
            appendByte(static_cast<std::uint8_t>((value >> shift) & 0xFFu));
        }
    }

    void appendInt(int value) {
        appendUInt32(static_cast<std::uint32_t>(value));
    }

    void appendSize(std::size_t value) {
        appendUInt64(static_cast<std::uint64_t>(value));
    }

    void appendFloat(float value) {
        appendUInt32(std::bit_cast<std::uint32_t>(value));
    }

    void appendDouble(double value) {
        appendUInt64(std::bit_cast<std::uint64_t>(value));
    }

    void appendString(std::string_view value) {
        appendSize(value.size());
        for (unsigned char ch : value) {
            appendByte(ch);
        }
    }

    void appendVec2(Vec2f value) {
        appendFloat(value.x);
        appendFloat(value.y);
    }

    void appendBounds(const Bounds2f& bounds) {
        appendBool(bounds.valid);
        appendVec2(bounds.min);
        appendVec2(bounds.max);
    }

    template <typename T>
    void appendValue(const T& value) {
        if constexpr (std::is_same_v<T, float>) {
            appendFloat(value);
        } else if constexpr (std::is_same_v<T, double>) {
            appendDouble(value);
        } else if constexpr (std::is_same_v<T, std::uint8_t>) {
            appendByte(value);
        } else if constexpr (std::is_same_v<T, std::uint16_t>) {
            appendUInt32(value);
        } else if constexpr (std::is_same_v<T, int>) {
            appendInt(value);
        } else {
            static_assert(!sizeof(T), "Unsupported digest value type");
        }
    }

    template <typename T>
    void appendGrid(const Grid2D<T>& grid) {
        const auto spec = grid.spec();
        appendSize(spec.width);
        appendSize(spec.height);
        appendFloat(spec.cell_size_m);
        appendVec2(spec.origin_m);
        appendSize(grid.size());
        for (const auto& value : grid) {
            appendValue(value);
        }
    }

    [[nodiscard]] StateDigest finish() const {
        return StateDigest{value_};
    }

private:
    std::uint64_t value_ = kFnvOffsetBasis;
};

void appendSummary(DigestBuilder& digest, const SnapshotSummary& summary) {
    digest.appendDouble(summary.sim_time_s);
    digest.appendSize(summary.active_tile_count);
    digest.appendSize(summary.burning_cell_count);
    digest.appendSize(summary.burned_cell_count);
    digest.appendFloat(summary.burned_area_acres);
    digest.appendFloat(summary.active_fireline_length_m);
    digest.appendSize(summary.queued_command_count);
}

void appendFrontSamples(DigestBuilder& digest, const std::vector<FrontSample>& samples) {
    digest.appendSize(samples.size());
    for (const auto& sample : samples) {
        digest.appendVec2(sample.world_position_m);
        digest.appendFloat(sample.intensity_kwpm);
        digest.appendFloat(sample.ros_mps);
    }
}

} // namespace

StateDigest computeStateDigest(const WildfireEngine& engine) {
    DigestBuilder digest;
    digest.appendDouble(engine.simTimeS());
    appendSummary(digest, engine.summary());

    const auto& landscape = engine.landscape();
    digest.appendGrid(landscape.fuel_model_id);
    digest.appendGrid(landscape.elevation_m);
    digest.appendGrid(landscape.slope_x);
    digest.appendGrid(landscape.slope_y);
    digest.appendGrid(landscape.canopy_cover);
    digest.appendGrid(landscape.canopy_base_height_m);
    digest.appendGrid(landscape.canopy_bulk_density);
    digest.appendGrid(landscape.burnable_mask);

    const auto& dynamic = engine.dynamicFields();
    digest.appendGrid(dynamic.phi);
    digest.appendGrid(dynamic.arrival_time_s);
    digest.appendGrid(dynamic.burn_fraction);
    digest.appendGrid(dynamic.fireline_intensity_kwpm);
    digest.appendGrid(dynamic.retardant_load);
    digest.appendGrid(dynamic.water_load);
    digest.appendGrid(dynamic.barrier_strength);
    digest.appendGrid(dynamic.retardant_decay_lambda_ps);
    digest.appendGrid(dynamic.water_decay_lambda_ps);
    digest.appendGrid(dynamic.barrier_decay_lambda_ps);
    digest.appendGrid(dynamic.cell_state);

    const auto frame = engine.buildFrameDelta(false);
    digest.appendBounds(frame.active_bounds_m);
    appendFrontSamples(digest, frame.front_samples);
    digest.appendSize(frame.applied_commands.size());
    for (const auto& command : frame.applied_commands) {
        digest.appendDouble(command.time_s);
        digest.appendString(command.label);
    }

    return digest.finish();
}

StateDigest computeFrameDigest(const FrameDelta& frame) {
    DigestBuilder digest;
    digest.appendDouble(frame.sim_time_s);
    digest.appendBounds(frame.active_bounds_m);
    appendFrontSamples(digest, frame.front_samples);

    digest.appendSize(frame.tiles.size());
    for (const auto& tile : frame.tiles) {
        digest.appendInt(tile.tile.x);
        digest.appendInt(tile.tile.y);
        digest.appendSize(tile.width);
        digest.appendSize(tile.height);
        for (float value : tile.phi) {
            digest.appendFloat(value);
        }
        for (float value : tile.burn_fraction) {
            digest.appendFloat(value);
        }
        for (float value : tile.intensity_kwpm) {
            digest.appendFloat(value);
        }
        for (float value : tile.retardant_load) {
            digest.appendFloat(value);
        }
        for (float value : tile.water_load) {
            digest.appendFloat(value);
        }
        for (float value : tile.barrier_strength) {
            digest.appendFloat(value);
        }
    }

    digest.appendSize(frame.applied_commands.size());
    for (const auto& command : frame.applied_commands) {
        digest.appendDouble(command.time_s);
        digest.appendString(command.label);
    }

    return digest.finish();
}

std::string formatDigest(StateDigest digest) {
    std::ostringstream out;
    out << std::hex << std::setfill('0') << std::setw(16) << digest.value;
    return out.str();
}

std::string formatBenchmarkMetrics(const BenchmarkMetrics& metrics) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2)
        << "BENCHMARK"
        << " scenario=" << metrics.scenario_name
        << " wall_ms=" << metrics.wall_time_ms
        << " sim_time_s=" << metrics.summary.sim_time_s
        << " active_tiles=" << metrics.summary.active_tile_count
        << " burning_cells=" << metrics.summary.burning_cell_count
        << " burned_cells=" << metrics.summary.burned_cell_count
        << " burned_area_acres=" << metrics.summary.burned_area_acres
        << " fireline_m=" << metrics.summary.active_fireline_length_m
        << " queued_commands=" << metrics.summary.queued_command_count
        << " front_samples=" << metrics.front_sample_count
        << " digest=" << formatDigest(metrics.state_digest);
    return out.str();
}

} // namespace wf
