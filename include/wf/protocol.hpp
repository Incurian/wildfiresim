#pragma once

#include "wf/commands.hpp"
#include "wf/snapshot.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace wf {

inline constexpr const char* kBridgeProtocolVersion = "wf_bridge_v1";

enum class ProtocolMessageKind {
    Hello,
    Welcome,
    Attach,
    Attached,
    Ping,
    Pong,
    SubmitCommand,
    CommandAck,
    ProtocolError,
    Frame,
};

struct HelloMessage {
    std::string client_name;
};

struct WelcomeMessage {
    std::string session_id;
    std::string server_name;
    std::string frame_delivery = "latest_only";
};

struct AttachMessage {
    bool include_tile_payloads = false;
};

struct AttachedMessage {
    double sim_time_s = 0.0;
    std::string frame_delivery = "latest_only";
};

struct PingMessage {
    std::optional<double> client_time_s;
};

struct PongMessage {
    std::optional<double> client_time_s;
    double server_time_s = 0.0;
};

struct ProtocolIgnitePointCommand {
    std::optional<double> apply_time_s;
    Vec2f center_m{};
    float radius_m = 20.0f;
    std::string label;
};

struct ProtocolIgniteLineCommand {
    std::optional<double> apply_time_s;
    Polyline line;
    std::string label;
};

struct ProtocolDozerLineCommand {
    std::optional<double> apply_time_s;
    Polyline line;
    float barrier_strength = 0.95f;
    float effectiveness_decay_s = 8.0f * 3600.0f;
    std::string label;
};

struct ProtocolRetardantDropCommand {
    std::optional<double> apply_time_s;
    Polyline track;
    float coverage_level = 0.8f;
    float decay_half_life_s = 12.0f * 3600.0f;
    std::string label;
};

struct ProtocolHoseLineCommand {
    std::optional<double> apply_time_s;
    Polyline line;
    float water_load = 1.0f;
    float decay_half_life_s = 20.0f * 60.0f;
    std::string label;
};

using ProtocolCommandPayload = std::variant<
    ProtocolIgnitePointCommand,
    ProtocolIgniteLineCommand,
    ProtocolDozerLineCommand,
    ProtocolRetardantDropCommand,
    ProtocolHoseLineCommand>;

struct SubmitCommandMessage {
    ProtocolCommandPayload command;
};

struct CommandAckMessage {
    bool accepted = false;
    std::string reason;
    std::string label;
    double apply_time_s = 0.0;
};

struct ProtocolErrorMessage {
    std::string code;
    std::string message;
};

struct FrameMessage {
    std::uint64_t revision = 0;
    SnapshotSummary summary{};
    FrameDelta frame;
};

using ProtocolMessagePayload = std::variant<
    HelloMessage,
    WelcomeMessage,
    AttachMessage,
    AttachedMessage,
    PingMessage,
    PongMessage,
    SubmitCommandMessage,
    CommandAckMessage,
    ProtocolErrorMessage,
    FrameMessage>;

struct ProtocolMessage {
    ProtocolMessageKind kind = ProtocolMessageKind::ProtocolError;
    std::string id;
    std::optional<std::string> correlation_id;
    ProtocolMessagePayload payload;
};

[[nodiscard]] std::string toString(ProtocolMessageKind kind);
// Protocol messages are newline-delimited on the wire, so this expects one complete JSON line.
[[nodiscard]] ProtocolMessage parseProtocolMessage(std::string_view json_line);
// Serialized messages must stay single-line so bridge framing remains unambiguous.
[[nodiscard]] std::string serializeProtocolMessage(const ProtocolMessage& message);
// Missing apply_time_s values are materialized at the caller-provided default time.
[[nodiscard]] CommandPayload materializeCommand(const ProtocolCommandPayload& payload, double default_apply_time_s);

} // namespace wf
