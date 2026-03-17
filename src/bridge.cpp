#include "wf/bridge.hpp"

#include "wf/protocol.hpp"

#include <chrono>
#include <deque>
#include <optional>
#include <stdexcept>

namespace wf {

namespace {

struct PendingWrite {
    std::string data;
    std::size_t offset = 0;
};

} // namespace

struct BridgeRuntime::SessionState {
    std::uint64_t session_id = 0;
    Socket socket;
    SocketAddress peer{};
    std::string client_name;
    bool hello_received = false;
    bool attached = false;
    bool include_tile_payloads = false;
    std::string read_buffer;
    std::deque<PendingWrite> control_messages;
    std::optional<PendingWrite> latest_frame;
    std::uint64_t known_frame_revision = 0;
    std::atomic<bool> stop_requested{false};
    std::thread thread;
};

BridgeRuntime::BridgeRuntime(BridgeConfig config, BridgeSimulationSetup setup, Logger logger)
    : config_(std::move(config))
    , setup_(std::move(setup))
    , logger_(std::move(logger))
    , engine_(setup_.engine_config) {
    if (!setup_.fuel_catalog.contains(99) && !setup_.fuel_catalog.contains(101)) {
        setup_.fuel_catalog = FuelCatalog::makeScottBurgan40Catalog();
    }
}

BridgeRuntime::~BridgeRuntime() {
    stop();
}

void BridgeRuntime::start() {
    if (running_.exchange(true)) {
        throw std::runtime_error("bridge runtime is already running");
    }

    stop_requested_.store(false);
    {
        std::lock_guard<std::mutex> lock(engine_mutex_);
        engine_.loadLandscape(setup_.landscape);
        engine_.loadFuelCatalog(setup_.fuel_catalog);
        engine_.setWeatherTimeline(setup_.weather);
        if (setup_.ignitions.empty()) {
            engine_.initializeEmpty();
        } else {
            engine_.initializeFromIgnitions(setup_.ignitions);
        }
        for (const auto& command : setup_.scheduled_commands) {
            engine_.submit(command);
        }
        publishFrameLocked();
    }

    listener_ = listenTcp(config_.bind_host, config_.port, 8);
    local_port_ = wf::localPort(listener_);
    log("BRIDGE_READY port=" + std::to_string(local_port_) + " sim_rate=" + std::to_string(config_.sim_rate));

    accept_thread_ = std::thread([this] { acceptLoop(); });
    simulation_thread_ = std::thread([this] { simulationLoop(); });
}

void BridgeRuntime::stop() {
    if (!running_.exchange(false)) {
        return;
    }

    stop_requested_.store(true);
    listener_.close();

    if (accept_thread_.joinable()) {
        accept_thread_.join();
    }
    if (simulation_thread_.joinable()) {
        simulation_thread_.join();
    }

    std::vector<std::shared_ptr<SessionState>> sessions;
    {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        sessions = sessions_;
    }
    for (const auto& session : sessions) {
        session->stop_requested.store(true);
        session->socket.close();
    }
    for (const auto& session : sessions) {
        if (session->thread.joinable()) {
            session->thread.join();
        }
    }
    {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        sessions_.clear();
    }

    log("BRIDGE_STOPPED port=" + std::to_string(local_port_));
}

BridgeStats BridgeRuntime::stats() const {
    BridgeStats out;
    {
        std::lock_guard<std::mutex> lock(published_frame_mutex_);
        out.published_frame_revision = published_frame_revision_;
    }
    {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        for (const auto& session : sessions_) {
            if (session->hello_received && !session->stop_requested.load()) {
                ++out.active_session_count;
            }
        }
        out.tracked_session_count = sessions_.size();
    }
    out.accepted_session_count = static_cast<std::size_t>(accepted_session_count_.load());
    {
        std::lock_guard<std::mutex> lock(engine_mutex_);
        out.sim_time_s = engine_.simTimeS();
    }
    return out;
}

void BridgeRuntime::acceptLoop() {
    while (!stop_requested_.load()) {
        reapDisconnectedSessions();
        try {
            SocketAddress peer;
            Socket client = acceptTcp(listener_, 100, &peer);
            if (!client.valid()) {
                continue;
            }

            auto session = std::make_shared<SessionState>();
            session->session_id = next_session_id_.fetch_add(1);
            session->socket = std::move(client);
            session->peer = std::move(peer);
            session->thread = std::thread([this, session] { sessionLoop(session); });

            {
                std::lock_guard<std::mutex> lock(sessions_mutex_);
                sessions_.push_back(session);
            }
            log("BRIDGE_SESSION_CONNECTED session_id=" + std::to_string(session->session_id) + " peer=" + session->peer.host + ':' + std::to_string(session->peer.port));
        } catch (const std::exception& ex) {
            if (!stop_requested_.load()) {
                log(std::string("BRIDGE_ACCEPT_ERROR message=") + ex.what());
            }
        }
    }
}

void BridgeRuntime::simulationLoop() {
    const double frame_publish_interval_s = std::max(0.1, config_.frame_publish_interval_s);
    const auto wall_start = std::chrono::steady_clock::now();
    double next_publish_time_s = frame_publish_interval_s;

    while (!stop_requested_.load()) {
        reapDisconnectedSessions();
        const auto now = std::chrono::steady_clock::now();
        const double wall_elapsed_s = std::chrono::duration<double>(now - wall_start).count();
        if (config_.run_for_s > 0.0 && wall_elapsed_s >= config_.run_for_s) {
            stop_requested_.store(true);
            break;
        }

        const double target_sim_time_s = wall_elapsed_s * std::max(0.1, config_.sim_rate);
        {
            std::lock_guard<std::mutex> lock(engine_mutex_);
            if (target_sim_time_s > engine_.simTimeS() + 1.0e-9) {
                engine_.advanceTo(target_sim_time_s);
            }
            while (engine_.simTimeS() + 1.0e-9 >= next_publish_time_s) {
                publishFrameLocked();
                next_publish_time_s += frame_publish_interval_s;
            }
        }

        std::this_thread::sleep_for(std::chrono::duration<double>(std::max(0.005, config_.wall_tick_s)));
    }

    log("BRIDGE_SIMULATION_COMPLETE sim_time_s=" + std::to_string(stats().sim_time_s));
}

void BridgeRuntime::publishFrameLocked() {
    FrameMessage payload;
    payload.summary = engine_.summary();
    // Bridge v1 always republishes the latest frame summary without tile payloads.
    payload.frame = engine_.buildFrameDelta(false);

    ProtocolMessage message;
    message.kind = ProtocolMessageKind::Frame;
    message.id = std::to_string(next_server_message_id_.fetch_add(1));

    std::lock_guard<std::mutex> frame_lock(published_frame_mutex_);
    const std::uint64_t revision = published_frame_revision_ + 1;
    published_frame_revision_ = revision;
    payload.revision = revision;
    message.payload = payload;
    published_frame_json_ = serializeProtocolMessage(message) + "\n";
}

void BridgeRuntime::reapDisconnectedSessions() {
    std::vector<std::shared_ptr<SessionState>> finished_sessions;
    {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        auto write_it = sessions_.begin();
        for (auto it = sessions_.begin(); it != sessions_.end(); ++it) {
            if ((*it)->stop_requested.load()) {
                finished_sessions.push_back(*it);
            } else {
                *write_it++ = *it;
            }
        }
        sessions_.erase(write_it, sessions_.end());
    }

    for (const auto& session : finished_sessions) {
        if (session->thread.joinable()) {
            session->thread.join();
        }
    }
}

void BridgeRuntime::sessionLoop(const std::shared_ptr<SessionState>& session) {
    auto nextMessageId = [&]() {
        return std::to_string(next_server_message_id_.fetch_add(1));
    };

    auto enqueueMessage = [&](ProtocolMessage message) {
        session->control_messages.push_back(PendingWrite{serializeProtocolMessage(message) + "\n", 0U});
    };

    auto enqueueProtocolError = [&](std::optional<std::string> correlation_id, std::string code, std::string text) {
        ProtocolMessage error;
        error.kind = ProtocolMessageKind::ProtocolError;
        error.id = nextMessageId();
        error.correlation_id = std::move(correlation_id);
        error.payload = ProtocolErrorMessage{std::move(code), std::move(text)};
        enqueueMessage(std::move(error));
    };

    auto flushPending = [&](PendingWrite& pending) {
        const std::size_t remaining = pending.data.size() - pending.offset;
        const std::size_t sent = sendSome(session->socket, pending.data.data() + pending.offset, remaining);
        if (sent == 0U) {
            throw std::runtime_error("peer closed during send");
        }
        pending.offset += sent;
        return pending.offset >= pending.data.size();
    };

    auto handleClientMessage = [&](const std::string& line) {
        ProtocolMessage message;
        try {
            message = parseProtocolMessage(line);
        } catch (const std::exception& ex) {
            enqueueProtocolError(std::nullopt, "parse_error", ex.what());
            return;
        }

        try {
            switch (message.kind) {
            case ProtocolMessageKind::Hello: {
                if (session->hello_received) {
                    enqueueProtocolError(message.id, "unexpected_message", "hello was already received for this session");
                    return;
                }
                const auto& payload = std::get<HelloMessage>(message.payload);
                session->hello_received = true;
                session->client_name = payload.client_name;
                accepted_session_count_.fetch_add(1);

                ProtocolMessage welcome;
                welcome.kind = ProtocolMessageKind::Welcome;
                welcome.id = nextMessageId();
                welcome.correlation_id = message.id;
                welcome.payload = WelcomeMessage{std::to_string(session->session_id), config_.server_name, "latest_only"};
                enqueueMessage(std::move(welcome));
                log("BRIDGE_SESSION_ACCEPTED session_id=" + std::to_string(session->session_id) + " client_name=" + session->client_name);
                return;
            }
            case ProtocolMessageKind::Attach: {
                if (!session->hello_received) {
                    enqueueProtocolError(message.id, "handshake_required", "hello must be sent before attach");
                    return;
                }
                const auto& payload = std::get<AttachMessage>(message.payload);
                if (payload.include_tile_payloads) {
                    enqueueProtocolError(message.id, "unsupported_option", "tile payload streaming is not enabled in protocol v1");
                    return;
                }
                double sim_time_s = 0.0;
                {
                    std::lock_guard<std::mutex> lock(engine_mutex_);
                    sim_time_s = engine_.simTimeS();
                }
                session->attached = true;
                session->known_frame_revision = 0;
                session->latest_frame.reset();

                ProtocolMessage attached;
                attached.kind = ProtocolMessageKind::Attached;
                attached.id = nextMessageId();
                attached.correlation_id = message.id;
                attached.payload = AttachedMessage{sim_time_s, "latest_only"};
                enqueueMessage(std::move(attached));
                return;
            }
            case ProtocolMessageKind::Ping: {
                if (!session->hello_received) {
                    enqueueProtocolError(message.id, "handshake_required", "hello must be sent before ping");
                    return;
                }
                double sim_time_s = 0.0;
                {
                    std::lock_guard<std::mutex> lock(engine_mutex_);
                    sim_time_s = engine_.simTimeS();
                }
                const auto& payload = std::get<PingMessage>(message.payload);
                ProtocolMessage pong;
                pong.kind = ProtocolMessageKind::Pong;
                pong.id = nextMessageId();
                pong.correlation_id = message.id;
                pong.payload = PongMessage{payload.client_time_s, sim_time_s};
                enqueueMessage(std::move(pong));
                return;
            }
            case ProtocolMessageKind::SubmitCommand: {
                if (!session->hello_received) {
                    enqueueProtocolError(message.id, "handshake_required", "hello must be sent before submit_command");
                    return;
                }
                const auto& payload = std::get<SubmitCommandMessage>(message.payload);
                CommandAckMessage ack_payload;
                try {
                    std::lock_guard<std::mutex> lock(engine_mutex_);
                    const CommandPayload engine_command = materializeCommand(payload.command, engine_.simTimeS());
                    ack_payload.label = commandLabel(engine_command);
                    ack_payload.apply_time_s = commandTime(engine_command);
                    engine_.submit(engine_command);
                    ack_payload.accepted = true;
                    log("BRIDGE_COMMAND_ACCEPTED session_id=" + std::to_string(session->session_id) + " label=" + ack_payload.label + " apply_time_s=" + std::to_string(ack_payload.apply_time_s));
                } catch (const std::exception& ex) {
                    ack_payload.accepted = false;
                    ack_payload.reason = ex.what();
                    log("BRIDGE_COMMAND_REJECTED session_id=" + std::to_string(session->session_id) + " reason=" + ack_payload.reason);
                }

                ProtocolMessage ack;
                ack.kind = ProtocolMessageKind::CommandAck;
                ack.id = nextMessageId();
                ack.correlation_id = message.id;
                ack.payload = ack_payload;
                enqueueMessage(std::move(ack));
                return;
            }
            default:
                enqueueProtocolError(message.id, "invalid_direction", "this message type is not valid from client to server");
                return;
            }
        } catch (const std::exception& ex) {
            enqueueProtocolError(message.id, "handler_error", ex.what());
        }
    };

    try {
        while (!stop_requested_.load() && !session->stop_requested.load()) {
            if (session->attached) {
                std::lock_guard<std::mutex> frame_lock(published_frame_mutex_);
                if (published_frame_revision_ > session->known_frame_revision && !published_frame_json_.empty()) {
                    // Slow clients only keep the newest frame; older unsent frames are intentionally dropped.
                    session->latest_frame = PendingWrite{published_frame_json_, 0U};
                    session->known_frame_revision = published_frame_revision_;
                }
            }

            const bool want_write = !session->control_messages.empty() || session->latest_frame.has_value();
            const auto wait = waitSocket(session->socket, true, want_write, 25);

            if (wait.readable) {
                char buffer[4096];
                const std::size_t received = recvSome(session->socket, buffer, sizeof(buffer));
                if (received == 0U) {
                    break;
                }
                session->read_buffer.append(buffer, received);
                while (true) {
                    const std::size_t newline = session->read_buffer.find('\n');
                    if (newline == std::string::npos) {
                        break;
                    }
                    std::string line = session->read_buffer.substr(0, newline);
                    session->read_buffer.erase(0, newline + 1);
                    if (!line.empty() && line.back() == '\r') {
                        line.pop_back();
                    }
                    if (!line.empty()) {
                        handleClientMessage(line);
                    }
                }
            }

            if (wait.writable) {
                // Drain control traffic first so handshakes and command acks are not starved by frame churn.
                while (!session->control_messages.empty()) {
                    if (!flushPending(session->control_messages.front())) {
                        break;
                    }
                    session->control_messages.pop_front();
                }
                if (session->control_messages.empty() && session->latest_frame.has_value()) {
                    if (flushPending(*session->latest_frame)) {
                        session->latest_frame.reset();
                    }
                }
            }
        }
    } catch (const std::exception& ex) {
        log("BRIDGE_SESSION_ERROR session_id=" + std::to_string(session->session_id) + " message=" + ex.what());
    }

    session->stop_requested.store(true);
    session->socket.close();
    log("BRIDGE_SESSION_DISCONNECTED session_id=" + std::to_string(session->session_id));
}

void BridgeRuntime::log(const std::string& line) const {
    if (logger_) {
        logger_(line);
    }
}

} // namespace wf
