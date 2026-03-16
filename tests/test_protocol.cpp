#include "test_harness.hpp"

#include "wf/bridge.hpp"
#include "wf/net.hpp"
#include "wf/protocol.hpp"

#include "wf_fixture_builders.hpp"

#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

void sendMessage(const wf::Socket& socket, const wf::ProtocolMessage& message) {
    const std::string wire = wf::serializeProtocolMessage(message) + "\n";
    std::size_t sent = 0;
    while (sent < wire.size()) {
        sent += wf::sendSome(socket, wire.data() + sent, wire.size() - sent);
    }
}

wf::ProtocolMessage readMessage(const wf::Socket& socket, std::string& buffer, int timeout_ms) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    while (true) {
        const std::size_t newline = buffer.find('\n');
        if (newline != std::string::npos) {
            std::string line = buffer.substr(0, newline);
            buffer.erase(0, newline + 1);
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (!line.empty()) {
                return wf::parseProtocolMessage(line);
            }
        }

        const auto now = std::chrono::steady_clock::now();
        WF_ASSERT(now < deadline);
        const int remaining_ms = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count());
        const auto wait = wf::waitSocket(socket, true, false, remaining_ms);
        if (!wait.readable) {
            continue;
        }
        char read_buffer[4096];
        const std::size_t received = wf::recvSome(socket, read_buffer, sizeof(read_buffer));
        if (received == 0U) {
            throw std::runtime_error("bridge closed the test socket");
        }
        buffer.append(read_buffer, received);
    }
}

wf::BridgeSimulationSetup makeBridgeSetup() {
    wf::BridgeSimulationSetup setup;
    setup.engine_config = wf::fixtures::makeBaseConfig(20.0f, 24);
    setup.engine_config.enable_spotting = false;
    setup.fuel_catalog = wf::FuelCatalog::makeScottBurgan40Catalog();
    setup.landscape = wf::fixtures::makeSyntheticLandscape(96, 96, 20.0f);
    setup.weather = wf::fixtures::makeSyntheticWeather(96, 96, 20.0f);
    setup.ignitions = wf::fixtures::makeInitialIgnitions(setup.landscape.fuel_model_id.spec());
    return setup;
}

} // namespace

WF_TEST(protocol_round_trips_submit_command_message) {
    wf::ProtocolIgnitePointCommand command;
    command.center_m = {12.0f, 18.0f};
    command.radius_m = 25.0f;
    command.label = "roundtrip";

    wf::ProtocolMessage original;
    original.kind = wf::ProtocolMessageKind::SubmitCommand;
    original.id = "c1";
    original.payload = wf::SubmitCommandMessage{command};

    const std::string wire = wf::serializeProtocolMessage(original);
    const wf::ProtocolMessage parsed = wf::parseProtocolMessage(wire);

    WF_ASSERT(parsed.kind == wf::ProtocolMessageKind::SubmitCommand);
    const auto& parsed_submit = std::get<wf::SubmitCommandMessage>(parsed.payload);
    const auto& parsed_command = std::get<wf::ProtocolIgnitePointCommand>(parsed_submit.command);
    WF_ASSERT_NEAR(12.0f, parsed_command.center_m.x, 1.0e-5f);
    WF_ASSERT_NEAR(18.0f, parsed_command.center_m.y, 1.0e-5f);
    WF_ASSERT_NEAR(25.0f, parsed_command.radius_m, 1.0e-5f);
    WF_ASSERT_EQ(std::string("roundtrip"), parsed_command.label);
}

WF_TEST(protocol_round_trips_frame_message) {
    wf::FrameDelta frame;
    frame.sim_time_s = 42.0;
    frame.active_bounds_m.valid = true;
    frame.active_bounds_m.min = {1.0f, 2.0f};
    frame.active_bounds_m.max = {3.0f, 4.0f};
    frame.front_samples.push_back({{5.0f, 6.0f}, 700.0f, 1.2f});
    frame.applied_commands.push_back({12.0, "test-command"});

    wf::SnapshotSummary summary;
    summary.sim_time_s = 42.0;
    summary.active_tile_count = 3;
    summary.burning_cell_count = 7;
    summary.burned_cell_count = 2;
    summary.burned_area_acres = 10.5f;
    summary.active_fireline_length_m = 90.0f;
    summary.queued_command_count = 1;

    wf::ProtocolMessage original;
    original.kind = wf::ProtocolMessageKind::Frame;
    original.id = "s1";
    original.payload = wf::FrameMessage{8, summary, frame};

    const std::string wire = wf::serializeProtocolMessage(original);
    const wf::ProtocolMessage parsed = wf::parseProtocolMessage(wire);
    const auto& parsed_frame = std::get<wf::FrameMessage>(parsed.payload);

    WF_ASSERT_EQ(static_cast<std::uint64_t>(8), parsed_frame.revision);
    WF_ASSERT_NEAR(42.0, parsed_frame.summary.sim_time_s, 1.0e-9);
    WF_ASSERT_EQ(static_cast<std::size_t>(1), parsed_frame.frame.front_samples.size());
    WF_ASSERT_NEAR(700.0f, parsed_frame.frame.front_samples.front().intensity_kwpm, 1.0e-5f);
    WF_ASSERT_EQ(std::string("test-command"), parsed_frame.frame.applied_commands.front().label);
}

WF_TEST(bridge_runtime_accepts_client_and_roundtrips_protocol_flow) {
    wf::BridgeConfig config;
    config.port = 0;
    config.sim_rate = 40.0;
    config.frame_publish_interval_s = 5.0;

    wf::BridgeRuntime runtime(config, makeBridgeSetup());
    runtime.start();

    const wf::Socket socket = wf::connectTcp("127.0.0.1", runtime.localPort());
    std::string read_buffer;

    sendMessage(socket, wf::ProtocolMessage{wf::ProtocolMessageKind::Hello, "c1", std::nullopt, wf::HelloMessage{"test-client"}});

    bool welcome_received = false;
    bool attached_received = false;
    bool pong_received = false;
    bool ack_received = false;
    bool frame_received = false;
    bool attach_sent = false;
    bool ping_sent = false;
    bool command_sent = false;

    while (!(welcome_received && attached_received && pong_received && ack_received && frame_received)) {
        const wf::ProtocolMessage message = readMessage(socket, read_buffer, 4000);
        switch (message.kind) {
        case wf::ProtocolMessageKind::Welcome:
            welcome_received = true;
            if (!attach_sent) {
                sendMessage(socket, wf::ProtocolMessage{wf::ProtocolMessageKind::Attach, "c2", std::nullopt, wf::AttachMessage{false}});
                attach_sent = true;
            }
            if (!ping_sent) {
                sendMessage(socket, wf::ProtocolMessage{wf::ProtocolMessageKind::Ping, "c3", std::nullopt, wf::PingMessage{1.25}});
                ping_sent = true;
            }
            break;
        case wf::ProtocolMessageKind::Attached:
            attached_received = true;
            if (!command_sent) {
                wf::ProtocolIgnitePointCommand command;
                command.center_m = {960.0f, 960.0f};
                command.radius_m = 25.0f;
                command.label = "bridge-test-ignite";
                sendMessage(socket, wf::ProtocolMessage{wf::ProtocolMessageKind::SubmitCommand, "c4", std::nullopt, wf::SubmitCommandMessage{command}});
                command_sent = true;
            }
            break;
        case wf::ProtocolMessageKind::Pong:
            pong_received = true;
            WF_ASSERT_NEAR(1.25, std::get<wf::PongMessage>(message.payload).client_time_s.value_or(0.0), 1.0e-9);
            break;
        case wf::ProtocolMessageKind::CommandAck:
            ack_received = true;
            WF_ASSERT(std::get<wf::CommandAckMessage>(message.payload).accepted);
            break;
        case wf::ProtocolMessageKind::Frame:
            frame_received = true;
            WF_ASSERT(std::get<wf::FrameMessage>(message.payload).revision > 0);
            break;
        case wf::ProtocolMessageKind::ProtocolError:
            throw std::runtime_error(std::get<wf::ProtocolErrorMessage>(message.payload).message);
        default:
            break;
        }
    }

    runtime.stop();
}

WF_TEST(bridge_runtime_reclaims_disconnected_sessions) {
    wf::BridgeConfig config;
    config.port = 0;
    config.sim_rate = 20.0;

    wf::BridgeRuntime runtime(config, makeBridgeSetup());
    runtime.start();

    {
        wf::Socket socket = wf::connectTcp("127.0.0.1", runtime.localPort());
        std::string read_buffer;
        sendMessage(socket, wf::ProtocolMessage{wf::ProtocolMessageKind::Hello, "c1", std::nullopt, wf::HelloMessage{"disconnect-client"}});
        const wf::ProtocolMessage welcome = readMessage(socket, read_buffer, 4000);
        WF_ASSERT(welcome.kind == wf::ProtocolMessageKind::Welcome);
        socket.close();
    }

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(4);
    while (true) {
        const auto stats = runtime.stats();
        if (stats.accepted_session_count == 1 &&
            stats.active_session_count == 0 &&
            stats.tracked_session_count == 0) {
            break;
        }

        WF_ASSERT(std::chrono::steady_clock::now() < deadline);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }

    runtime.stop();
}
