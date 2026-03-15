#pragma once

#include "wf/engine.hpp"
#include "wf/snapshot.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace wf {

struct StateDigest {
    std::uint64_t value = 0;
};

struct BenchmarkMetrics {
    std::string scenario_name;
    double wall_time_ms = 0.0;
    SnapshotSummary summary{};
    std::size_t front_sample_count = 0;
    StateDigest state_digest{};
};

[[nodiscard]] StateDigest computeStateDigest(const WildfireEngine& engine);
[[nodiscard]] StateDigest computeFrameDigest(const FrameDelta& frame);
[[nodiscard]] std::string formatDigest(StateDigest digest);
[[nodiscard]] std::string formatBenchmarkMetrics(const BenchmarkMetrics& metrics);

} // namespace wf
