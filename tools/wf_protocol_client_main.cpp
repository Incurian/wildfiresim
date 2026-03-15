#include "wf/net.hpp"
#include "wf/protocol.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

struct ParsedArgs {
    std::string host = "127.0.0.1";
    std::uint16_t port = 0;
    int timeout_ms = 4000;
    std::string client_name = "wildfire_reference_client";
    bool send_demo_command = true;
};

ParsedArgs parseArgs(int argc, char** argv) {
    ParsedArgs args;
    for (int i = 1; i < argc; ++i) {
        const std::string_view token = argv[i];
        if (token == "--host") {
            if (i + 1 >= argc) throw std::runtime_error("--host requires a value");
            args.host = argv[++i];
        } else if (token == "--port") {
            if (i + 1 >= argc) throw std::runtime_error("--port requires a value");
            args.port = static_cast<std::uint16_t>(std::atoi(argv[++i]));
        } else if (token == "--timeout-ms") {
            if (i + 1 >= argc) throw std::runtime_error("--timeout-ms requires a value");
            args.timeout_ms = std::atoi(argv[++i]);
        } else if (token == "--client-name") {
            if (i + 1 >= argc) throw std::runtime_error("--client-name requires a value");
            args.client_name = argv[++i];
        } else if (token == "--no-demo-command") {
            args.send_demo_command = false;
        } else {
            throw std::runtime_error("unknown protocol client argument: " + std::string(token));
        }
    }
    if (args.port == 0) {
        throw std::runtime_error("--port is required");
    }
    return args;
}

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
        if (now >= deadline) {
            throw std::runtime_error("timed out waiting for protocol message");
        }
        const int remaining_ms = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count());
        const auto wait = wf::waitSocket(socket, true, false, remaining_ms);
        if (!wait.readable) {
            continue;
        }
        char read_buffer[4096];
        const std::size_t received = wf::recvSome(socket, read_buffer, sizeof(read_buffer));
        if (received == 0U) {
            throw std::runtime_error("server closed the protocol socket");
        }
        buffer.append(read_buffer, received);
    }
}

} // namespace

int main(int argc, char** argv) {
    try {
        const ParsedArgs args = parseArgs(argc, argv);
        const wf::Socket socket = wf::connectTcp(args.host, args.port);
        std::cout << "PROTOCOL_CLIENT_CONNECTED host=" << args.host << " port=" << args.port << std::endl;

        std::string read_buffer;
        sendMessage(socket, wf::ProtocolMessage{wf::ProtocolMessageKind::Hello, "c1", std::nullopt, wf::HelloMessage{args.client_name}});

        bool welcome_received = false;
        bool attached_received = false;
        bool pong_received = false;
        bool ack_received = false;
        bool frame_received = false;
        bool demo_command_sent = false;

        while (!(welcome_received && attached_received && pong_received && (!args.send_demo_command || ack_received) && frame_received)) {
            const wf::ProtocolMessage message = readMessage(socket, read_buffer, args.timeout_ms);
            switch (message.kind) {
            case wf::ProtocolMessageKind::Welcome:
                welcome_received = true;
                std::cout << "PROTOCOL_CLIENT_WELCOME session_id=" << std::get<wf::WelcomeMessage>(message.payload).session_id << std::endl;
                sendMessage(socket, wf::ProtocolMessage{wf::ProtocolMessageKind::Attach, "c2", std::nullopt, wf::AttachMessage{false}});
                sendMessage(socket, wf::ProtocolMessage{wf::ProtocolMessageKind::Ping, "c3", std::nullopt, wf::PingMessage{123.0}});
                break;
            case wf::ProtocolMessageKind::Attached:
                attached_received = true;
                std::cout << "PROTOCOL_CLIENT_ATTACHED sim_time_s=" << std::get<wf::AttachedMessage>(message.payload).sim_time_s << std::endl;
                if (args.send_demo_command && !demo_command_sent) {
                    wf::ProtocolIgnitePointCommand command;
                    command.center_m = {960.0f, 960.0f};
                    command.radius_m = 30.0f;
                    command.label = "protocol-smoke-ignite";
                    sendMessage(socket, wf::ProtocolMessage{wf::ProtocolMessageKind::SubmitCommand, "c4", std::nullopt, wf::SubmitCommandMessage{command}});
                    demo_command_sent = true;
                }
                break;
            case wf::ProtocolMessageKind::Pong:
                pong_received = true;
                std::cout << "PROTOCOL_CLIENT_PONG server_time_s=" << std::get<wf::PongMessage>(message.payload).server_time_s << std::endl;
                break;
            case wf::ProtocolMessageKind::CommandAck: {
                const auto& ack = std::get<wf::CommandAckMessage>(message.payload);
                if (!ack.accepted) {
                    throw std::runtime_error("command rejected: " + ack.reason);
                }
                ack_received = true;
                std::cout << "PROTOCOL_CLIENT_ACK label=" << ack.label << " apply_time_s=" << ack.apply_time_s << std::endl;
                break;
            }
            case wf::ProtocolMessageKind::Frame: {
                const auto& frame = std::get<wf::FrameMessage>(message.payload);
                frame_received = true;
                std::cout << "PROTOCOL_CLIENT_FRAME revision=" << frame.revision << " sim_time_s=" << frame.summary.sim_time_s << " front_samples=" << frame.frame.front_samples.size() << std::endl;
                break;
            }
            case wf::ProtocolMessageKind::ProtocolError: {
                const auto& error = std::get<wf::ProtocolErrorMessage>(message.payload);
                throw std::runtime_error("protocol error: " + error.code + " - " + error.message);
            }
            default:
                break;
            }
        }

        std::cout << "PROTOCOL_CLIENT_SUCCESS" << std::endl;
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Protocol client failed: " << ex.what() << '\n';
        return 1;
    }
}
