#pragma once

#include "wf/engine.hpp"
#include "wf/net.hpp"

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace wf {

struct BridgeSimulationSetup {
    EngineConfig engine_config{};
    FuelCatalog fuel_catalog{};
    LandscapeStatic landscape;
    WeatherTimeline weather;
    std::vector<Ignition> ignitions;
    std::vector<CommandPayload> scheduled_commands;
};

struct BridgeConfig {
    std::string bind_host = "127.0.0.1";
    std::uint16_t port = 0;
    double sim_rate = 20.0;
    double wall_tick_s = 0.05;
    // Bridge publishes latest-only frame snapshots at this cadence.
    double frame_publish_interval_s = 10.0;
    double run_for_s = 0.0;
    std::string server_name = "wildfire_bridge";
};

struct BridgeStats {
    std::uint64_t published_frame_revision = 0;
    std::size_t active_session_count = 0;
    std::size_t accepted_session_count = 0;
    std::size_t tracked_session_count = 0;
    double sim_time_s = 0.0;
};

class BridgeRuntime {
public:
    using Logger = std::function<void(const std::string&)>;

    BridgeRuntime(BridgeConfig config, BridgeSimulationSetup setup, Logger logger = {});
    ~BridgeRuntime();

    BridgeRuntime(const BridgeRuntime&) = delete;
    BridgeRuntime& operator=(const BridgeRuntime&) = delete;

    void start();
    void stop();

    [[nodiscard]] bool running() const { return running_.load(); }
    [[nodiscard]] std::uint16_t localPort() const { return local_port_; }
    [[nodiscard]] BridgeStats stats() const;

private:
    struct SessionState;

    void acceptLoop();
    void simulationLoop();
    void sessionLoop(const std::shared_ptr<SessionState>& session);
    void publishFrameLocked();
    void reapDisconnectedSessions();
    void log(const std::string& line) const;

    BridgeConfig config_{};
    BridgeSimulationSetup setup_{};
    Logger logger_{};

    std::atomic<bool> running_{false};
    std::atomic<bool> stop_requested_{false};
    std::uint16_t local_port_ = 0;

    mutable std::mutex engine_mutex_;
    WildfireEngine engine_;

    mutable std::mutex published_frame_mutex_;
    std::uint64_t published_frame_revision_ = 0;
    // Shared latest-only frame payload copied into attached sessions.
    std::string published_frame_json_;

    mutable std::mutex sessions_mutex_;
    std::vector<std::shared_ptr<SessionState>> sessions_{};
    std::atomic<std::uint64_t> next_session_id_{1};
    std::atomic<std::uint64_t> accepted_session_count_{0};
    std::atomic<std::uint64_t> next_server_message_id_{1};

    Socket listener_{};
    std::thread accept_thread_{};
    std::thread simulation_thread_{};
};

} // namespace wf
