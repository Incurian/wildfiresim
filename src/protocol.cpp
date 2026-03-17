#include "wf/protocol.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace wf {

namespace {

// Tiny JSON helpers for the repo-owned wire schema; this stays intentionally dependency-light.
class JsonValue;
using JsonArray = std::vector<JsonValue>;
using JsonObject = std::vector<std::pair<std::string, JsonValue>>;

class JsonValue {
public:
    using Storage = std::variant<
        std::nullptr_t,
        bool,
        double,
        std::string,
        std::shared_ptr<JsonArray>,
        std::shared_ptr<JsonObject>>;

    JsonValue() : storage_(nullptr) {}
    JsonValue(std::nullptr_t) : storage_(nullptr) {}
    JsonValue(bool value) : storage_(value) {}
    JsonValue(double value) : storage_(value) {}
    JsonValue(int value) : storage_(static_cast<double>(value)) {}
    JsonValue(std::string value) : storage_(std::move(value)) {}
    JsonValue(const char* value) : storage_(std::string(value)) {}
    JsonValue(JsonArray value) : storage_(std::make_shared<JsonArray>(std::move(value))) {}
    JsonValue(JsonObject value) : storage_(std::make_shared<JsonObject>(std::move(value))) {}

    [[nodiscard]] bool isNull() const { return std::holds_alternative<std::nullptr_t>(storage_); }
    [[nodiscard]] bool isBool() const { return std::holds_alternative<bool>(storage_); }
    [[nodiscard]] bool isNumber() const { return std::holds_alternative<double>(storage_); }
    [[nodiscard]] bool isString() const { return std::holds_alternative<std::string>(storage_); }
    [[nodiscard]] bool isArray() const { return std::holds_alternative<std::shared_ptr<JsonArray>>(storage_); }
    [[nodiscard]] bool isObject() const { return std::holds_alternative<std::shared_ptr<JsonObject>>(storage_); }

    [[nodiscard]] bool asBool() const {
        if (!isBool()) {
            throw std::runtime_error("expected JSON boolean");
        }
        return std::get<bool>(storage_);
    }

    [[nodiscard]] double asNumber() const {
        if (!isNumber()) {
            throw std::runtime_error("expected JSON number");
        }
        return std::get<double>(storage_);
    }

    [[nodiscard]] const std::string& asString() const {
        if (!isString()) {
            throw std::runtime_error("expected JSON string");
        }
        return std::get<std::string>(storage_);
    }

    [[nodiscard]] const JsonArray& asArray() const {
        if (!isArray()) {
            throw std::runtime_error("expected JSON array");
        }
        return *std::get<std::shared_ptr<JsonArray>>(storage_);
    }

    [[nodiscard]] const JsonObject& asObject() const {
        if (!isObject()) {
            throw std::runtime_error("expected JSON object");
        }
        return *std::get<std::shared_ptr<JsonObject>>(storage_);
    }

private:
    Storage storage_{};
};

const JsonValue* findObjectMember(const JsonObject& object, std::string_view key) {
    const auto it = std::find_if(object.begin(), object.end(), [&](const auto& entry) {
        return entry.first == key;
    });
    return it == object.end() ? nullptr : &it->second;
}

const JsonValue& requireObjectMember(const JsonObject& object, std::string_view key) {
    const JsonValue* value = findObjectMember(object, key);
    if (value == nullptr) {
        throw std::runtime_error("missing JSON object field: " + std::string(key));
    }
    return *value;
}

class JsonParser {
public:
    explicit JsonParser(std::string_view text) : text_(text) {}

    [[nodiscard]] JsonValue parse() {
        skipWhitespace();
        JsonValue value = parseValue();
        skipWhitespace();
        if (pos_ != text_.size()) {
            throw std::runtime_error("unexpected trailing JSON content");
        }
        return value;
    }

private:
    JsonValue parseValue() {
        if (pos_ >= text_.size()) {
            throw std::runtime_error("unexpected end of JSON input");
        }

        switch (text_[pos_]) {
        case '{': return JsonValue(parseObject());
        case '[': return JsonValue(parseArray());
        case '"': return JsonValue(parseString());
        case 't': expectLiteral("true"); return JsonValue(true);
        case 'f': expectLiteral("false"); return JsonValue(false);
        case 'n': expectLiteral("null"); return JsonValue(nullptr);
        default:
            if (text_[pos_] == '-' || std::isdigit(static_cast<unsigned char>(text_[pos_])) != 0) {
                return JsonValue(parseNumber());
            }
            throw std::runtime_error("invalid JSON token");
        }
    }

    JsonObject parseObject() {
        consume('{');
        skipWhitespace();
        JsonObject object;
        if (tryConsume('}')) {
            return object;
        }
        while (true) {
            skipWhitespace();
            const std::string key = parseString();
            skipWhitespace();
            consume(':');
            skipWhitespace();
            object.emplace_back(key, parseValue());
            skipWhitespace();
            if (tryConsume('}')) {
                break;
            }
            consume(',');
        }
        return object;
    }

    JsonArray parseArray() {
        consume('[');
        skipWhitespace();
        JsonArray array;
        if (tryConsume(']')) {
            return array;
        }
        while (true) {
            skipWhitespace();
            array.push_back(parseValue());
            skipWhitespace();
            if (tryConsume(']')) {
                break;
            }
            consume(',');
        }
        return array;
    }

    std::string parseString() {
        consume('"');
        std::string out;
        while (pos_ < text_.size()) {
            const char ch = text_[pos_++];
            if (ch == '"') {
                return out;
            }
            if (ch != '\\') {
                out.push_back(ch);
                continue;
            }
            if (pos_ >= text_.size()) {
                throw std::runtime_error("unterminated JSON escape");
            }
            const char escaped = text_[pos_++];
            switch (escaped) {
            case '"': out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            default: throw std::runtime_error("unsupported JSON escape sequence");
            }
        }
        throw std::runtime_error("unterminated JSON string");
    }

    double parseNumber() {
        const std::size_t begin = pos_;
        if (text_[pos_] == '-') {
            ++pos_;
        }
        while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_])) != 0) {
            ++pos_;
        }
        if (pos_ < text_.size() && text_[pos_] == '.') {
            ++pos_;
            while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_])) != 0) {
                ++pos_;
            }
        }
        if (pos_ < text_.size() && (text_[pos_] == 'e' || text_[pos_] == 'E')) {
            ++pos_;
            if (pos_ < text_.size() && (text_[pos_] == '+' || text_[pos_] == '-')) {
                ++pos_;
            }
            while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_])) != 0) {
                ++pos_;
            }
        }

        double value = 0.0;
        const std::string token(text_.substr(begin, pos_ - begin));
        const auto [ptr, ec] = std::from_chars(token.data(), token.data() + token.size(), value);
        if (ec != std::errc() || ptr != token.data() + token.size()) {
            std::istringstream fallback(token);
            fallback >> value;
            if (!fallback || !fallback.eof()) {
                throw std::runtime_error("invalid JSON number");
            }
        }
        return value;
    }

    void expectLiteral(std::string_view literal) {
        if (text_.substr(pos_, literal.size()) != literal) {
            throw std::runtime_error("invalid JSON literal");
        }
        pos_ += literal.size();
    }

    void consume(char expected) {
        if (pos_ >= text_.size() || text_[pos_] != expected) {
            throw std::runtime_error(std::string("expected JSON character: ") + expected);
        }
        ++pos_;
    }

    bool tryConsume(char expected) {
        if (pos_ < text_.size() && text_[pos_] == expected) {
            ++pos_;
            return true;
        }
        return false;
    }

    void skipWhitespace() {
        while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_])) != 0) {
            ++pos_;
        }
    }

    std::string_view text_;
    std::size_t pos_ = 0;
};

void appendEscapedString(std::string& out, const std::string& value) {
    out.push_back('"');
    for (unsigned char ch : value) {
        switch (ch) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (ch < 0x20u) {
                throw std::runtime_error("control characters are not supported in protocol JSON strings");
            }
            out.push_back(static_cast<char>(ch));
            break;
        }
    }
    out.push_back('"');
}

void appendJson(std::string& out, const JsonValue& value) {
    if (value.isNull()) {
        out += "null";
    } else if (value.isBool()) {
        out += value.asBool() ? "true" : "false";
    } else if (value.isNumber()) {
        std::ostringstream number_out;
        number_out.precision(15);
        number_out << value.asNumber();
        out += number_out.str();
    } else if (value.isString()) {
        appendEscapedString(out, value.asString());
    } else if (value.isArray()) {
        out.push_back('[');
        bool first = true;
        for (const auto& item : value.asArray()) {
            if (!first) {
                out.push_back(',');
            }
            first = false;
            appendJson(out, item);
        }
        out.push_back(']');
    } else if (value.isObject()) {
        out.push_back('{');
        bool first = true;
        for (const auto& [key, item] : value.asObject()) {
            if (!first) {
                out.push_back(',');
            }
            first = false;
            appendEscapedString(out, key);
            out.push_back(':');
            appendJson(out, item);
        }
        out.push_back('}');
    }
}

JsonObject makeVec2Object(Vec2f value) {
    return {{"x", value.x}, {"y", value.y}};
}

JsonObject makeBoundsObject(const Bounds2f& bounds) {
    return {{"valid", bounds.valid}, {"min", JsonValue(makeVec2Object(bounds.min))}, {"max", JsonValue(makeVec2Object(bounds.max))}};
}

Vec2f parseVec2(const JsonValue& value) {
    const auto& object = value.asObject();
    return {static_cast<float>(requireObjectMember(object, "x").asNumber()), static_cast<float>(requireObjectMember(object, "y").asNumber())};
}

Bounds2f parseBounds(const JsonValue& value) {
    const auto& object = value.asObject();
    Bounds2f bounds;
    bounds.valid = requireObjectMember(object, "valid").asBool();
    bounds.min = parseVec2(requireObjectMember(object, "min"));
    bounds.max = parseVec2(requireObjectMember(object, "max"));
    return bounds;
}

JsonArray makePolylinePoints(const Polyline& line) {
    JsonArray points;
    for (const auto& point : line.points) {
        points.emplace_back(makeVec2Object(point));
    }
    return points;
}

JsonObject makePolylineObject(const Polyline& line) {
    return {{"points", JsonValue(makePolylinePoints(line))}, {"width_m", line.width_m}};
}

Polyline parsePolyline(const JsonValue& value) {
    const auto& object = value.asObject();
    const auto& points = requireObjectMember(object, "points").asArray();
    Polyline line;
    line.width_m = static_cast<float>(requireObjectMember(object, "width_m").asNumber());
    for (const auto& point : points) {
        line.points.push_back(parseVec2(point));
    }
    return line;
}

std::optional<double> parseOptionalNumber(const JsonObject& object, std::string_view key) {
    const JsonValue* value = findObjectMember(object, key);
    if (value == nullptr || value->isNull()) {
        return std::nullopt;
    }
    return value->asNumber();
}

std::string parseOptionalString(const JsonObject& object, std::string_view key, const std::string& default_value = {}) {
    const JsonValue* value = findObjectMember(object, key);
    if (value == nullptr || value->isNull()) {
        return default_value;
    }
    return value->asString();
}

std::string defaultLabel(std::string label, std::string_view fallback) {
    return label.empty() ? std::string(fallback) : label;
}

ProtocolMessageKind parseKind(std::string_view value) {
    if (value == "hello") return ProtocolMessageKind::Hello;
    if (value == "welcome") return ProtocolMessageKind::Welcome;
    if (value == "attach") return ProtocolMessageKind::Attach;
    if (value == "attached") return ProtocolMessageKind::Attached;
    if (value == "ping") return ProtocolMessageKind::Ping;
    if (value == "pong") return ProtocolMessageKind::Pong;
    if (value == "submit_command") return ProtocolMessageKind::SubmitCommand;
    if (value == "command_ack") return ProtocolMessageKind::CommandAck;
    if (value == "protocol_error") return ProtocolMessageKind::ProtocolError;
    if (value == "frame") return ProtocolMessageKind::Frame;
    throw std::runtime_error("unknown protocol message kind");
}
JsonValue buildPayload(const ProtocolMessage& message) {
    switch (message.kind) {
    case ProtocolMessageKind::Hello: {
        const auto& payload = std::get<HelloMessage>(message.payload);
        return JsonObject{{"client_name", payload.client_name}};
    }
    case ProtocolMessageKind::Welcome: {
        const auto& payload = std::get<WelcomeMessage>(message.payload);
        return JsonObject{{"session_id", payload.session_id}, {"server_name", payload.server_name}, {"frame_delivery", payload.frame_delivery}};
    }
    case ProtocolMessageKind::Attach: {
        const auto& payload = std::get<AttachMessage>(message.payload);
        return JsonObject{{"include_tile_payloads", payload.include_tile_payloads}};
    }
    case ProtocolMessageKind::Attached: {
        const auto& payload = std::get<AttachedMessage>(message.payload);
        return JsonObject{{"sim_time_s", payload.sim_time_s}, {"frame_delivery", payload.frame_delivery}};
    }
    case ProtocolMessageKind::Ping: {
        const auto& payload = std::get<PingMessage>(message.payload);
        JsonObject object;
        if (payload.client_time_s.has_value()) object.emplace_back("client_time_s", payload.client_time_s.value());
        return object;
    }
    case ProtocolMessageKind::Pong: {
        const auto& payload = std::get<PongMessage>(message.payload);
        JsonObject object{{"server_time_s", payload.server_time_s}};
        if (payload.client_time_s.has_value()) object.emplace_back("client_time_s", payload.client_time_s.value());
        return object;
    }
    case ProtocolMessageKind::SubmitCommand: {
        const auto& payload = std::get<SubmitCommandMessage>(message.payload);
        JsonObject object;
        std::visit([&](const auto& cmd) {
            using T = std::decay_t<decltype(cmd)>;
            if constexpr (std::is_same_v<T, ProtocolIgnitePointCommand>) {
                object.emplace_back("command_type", "ignite_point");
                if (cmd.apply_time_s.has_value()) object.emplace_back("apply_time_s", cmd.apply_time_s.value());
                object.emplace_back("center_m", JsonValue(makeVec2Object(cmd.center_m)));
                object.emplace_back("radius_m", cmd.radius_m);
                if (!cmd.label.empty()) object.emplace_back("label", cmd.label);
            } else if constexpr (std::is_same_v<T, ProtocolIgniteLineCommand>) {
                object.emplace_back("command_type", "ignite_line");
                if (cmd.apply_time_s.has_value()) object.emplace_back("apply_time_s", cmd.apply_time_s.value());
                object.emplace_back("line", JsonValue(makePolylineObject(cmd.line)));
                if (!cmd.label.empty()) object.emplace_back("label", cmd.label);
            } else if constexpr (std::is_same_v<T, ProtocolDozerLineCommand>) {
                object.emplace_back("command_type", "dozer_line");
                if (cmd.apply_time_s.has_value()) object.emplace_back("apply_time_s", cmd.apply_time_s.value());
                object.emplace_back("line", JsonValue(makePolylineObject(cmd.line)));
                object.emplace_back("barrier_strength", cmd.barrier_strength);
                object.emplace_back("effectiveness_decay_s", cmd.effectiveness_decay_s);
                if (!cmd.label.empty()) object.emplace_back("label", cmd.label);
            } else if constexpr (std::is_same_v<T, ProtocolRetardantDropCommand>) {
                object.emplace_back("command_type", "retardant_drop");
                if (cmd.apply_time_s.has_value()) object.emplace_back("apply_time_s", cmd.apply_time_s.value());
                object.emplace_back("track", JsonValue(makePolylineObject(cmd.track)));
                object.emplace_back("coverage_level", cmd.coverage_level);
                object.emplace_back("decay_half_life_s", cmd.decay_half_life_s);
                if (!cmd.label.empty()) object.emplace_back("label", cmd.label);
            } else if constexpr (std::is_same_v<T, ProtocolHoseLineCommand>) {
                object.emplace_back("command_type", "hose_line");
                if (cmd.apply_time_s.has_value()) object.emplace_back("apply_time_s", cmd.apply_time_s.value());
                object.emplace_back("line", JsonValue(makePolylineObject(cmd.line)));
                object.emplace_back("water_load", cmd.water_load);
                object.emplace_back("decay_half_life_s", cmd.decay_half_life_s);
                if (!cmd.label.empty()) object.emplace_back("label", cmd.label);
            }
        }, payload.command);
        return object;
    }
    case ProtocolMessageKind::CommandAck: {
        const auto& payload = std::get<CommandAckMessage>(message.payload);
        return JsonObject{{"accepted", payload.accepted}, {"reason", payload.reason}, {"label", payload.label}, {"apply_time_s", payload.apply_time_s}};
    }
    case ProtocolMessageKind::ProtocolError: {
        const auto& payload = std::get<ProtocolErrorMessage>(message.payload);
        return JsonObject{{"code", payload.code}, {"message", payload.message}};
    }
    case ProtocolMessageKind::Frame: {
        const auto& payload = std::get<FrameMessage>(message.payload);
        JsonArray front_samples;
        for (const auto& sample : payload.frame.front_samples) {
            front_samples.emplace_back(JsonObject{{"world_position_m", JsonValue(makeVec2Object(sample.world_position_m))}, {"intensity_kwpm", sample.intensity_kwpm}, {"ros_mps", sample.ros_mps}});
        }
        JsonArray applied_commands;
        for (const auto& command : payload.frame.applied_commands) {
            applied_commands.emplace_back(JsonObject{{"time_s", command.time_s}, {"label", command.label}});
        }
        JsonArray tiles;
        for (const auto& tile : payload.frame.tiles) {
            JsonArray phi; for (float value : tile.phi) phi.emplace_back(value);
            JsonArray burn_fraction; for (float value : tile.burn_fraction) burn_fraction.emplace_back(value);
            JsonArray intensity_kwpm; for (float value : tile.intensity_kwpm) intensity_kwpm.emplace_back(value);
            JsonArray retardant_load; for (float value : tile.retardant_load) retardant_load.emplace_back(value);
            JsonArray water_load; for (float value : tile.water_load) water_load.emplace_back(value);
            JsonArray barrier_strength; for (float value : tile.barrier_strength) barrier_strength.emplace_back(value);
            tiles.emplace_back(JsonObject{
                {"tile", JsonValue(JsonObject{{"x", tile.tile.x}, {"y", tile.tile.y}})},
                {"width", static_cast<double>(tile.width)},
                {"height", static_cast<double>(tile.height)},
                {"phi", JsonValue(std::move(phi))},
                {"burn_fraction", JsonValue(std::move(burn_fraction))},
                {"intensity_kwpm", JsonValue(std::move(intensity_kwpm))},
                {"retardant_load", JsonValue(std::move(retardant_load))},
                {"water_load", JsonValue(std::move(water_load))},
                {"barrier_strength", JsonValue(std::move(barrier_strength))}
            });
        }
        return JsonObject{
            {"revision", static_cast<double>(payload.revision)},
            {"summary", JsonValue(JsonObject{{"sim_time_s", payload.summary.sim_time_s}, {"active_tile_count", static_cast<double>(payload.summary.active_tile_count)}, {"burning_cell_count", static_cast<double>(payload.summary.burning_cell_count)}, {"burned_cell_count", static_cast<double>(payload.summary.burned_cell_count)}, {"burned_area_acres", payload.summary.burned_area_acres}, {"active_fireline_length_m", payload.summary.active_fireline_length_m}, {"queued_command_count", static_cast<double>(payload.summary.queued_command_count)}})},
            {"frame", JsonValue(JsonObject{{"sim_time_s", payload.frame.sim_time_s}, {"active_bounds_m", JsonValue(makeBoundsObject(payload.frame.active_bounds_m))}, {"front_samples", JsonValue(std::move(front_samples))}, {"applied_commands", JsonValue(std::move(applied_commands))}, {"tiles", JsonValue(std::move(tiles))}})}
        };
    }
    }
    throw std::logic_error("unreachable protocol payload builder");
}

ProtocolMessagePayload parsePayload(ProtocolMessageKind kind, const JsonValue& payload_value) {
    const auto& object = payload_value.asObject();
    switch (kind) {
    case ProtocolMessageKind::Hello:
        return HelloMessage{requireObjectMember(object, "client_name").asString()};
    case ProtocolMessageKind::Welcome:
        return WelcomeMessage{requireObjectMember(object, "session_id").asString(), requireObjectMember(object, "server_name").asString(), parseOptionalString(object, "frame_delivery", "latest_only")};
    case ProtocolMessageKind::Attach:
        return AttachMessage{findObjectMember(object, "include_tile_payloads") != nullptr && requireObjectMember(object, "include_tile_payloads").asBool()};
    case ProtocolMessageKind::Attached:
        return AttachedMessage{requireObjectMember(object, "sim_time_s").asNumber(), parseOptionalString(object, "frame_delivery", "latest_only")};
    case ProtocolMessageKind::Ping:
        return PingMessage{parseOptionalNumber(object, "client_time_s")};
    case ProtocolMessageKind::Pong:
        return PongMessage{parseOptionalNumber(object, "client_time_s"), requireObjectMember(object, "server_time_s").asNumber()};
    case ProtocolMessageKind::SubmitCommand: {
        const std::string command_type = requireObjectMember(object, "command_type").asString();
        if (command_type == "ignite_point") {
            return SubmitCommandMessage{ProtocolIgnitePointCommand{parseOptionalNumber(object, "apply_time_s"), parseVec2(requireObjectMember(object, "center_m")), static_cast<float>(requireObjectMember(object, "radius_m").asNumber()), parseOptionalString(object, "label")}};
        }
        if (command_type == "ignite_line") {
            return SubmitCommandMessage{ProtocolIgniteLineCommand{parseOptionalNumber(object, "apply_time_s"), parsePolyline(requireObjectMember(object, "line")), parseOptionalString(object, "label")}};
        }
        if (command_type == "dozer_line") {
            return SubmitCommandMessage{ProtocolDozerLineCommand{parseOptionalNumber(object, "apply_time_s"), parsePolyline(requireObjectMember(object, "line")), static_cast<float>(requireObjectMember(object, "barrier_strength").asNumber()), static_cast<float>(requireObjectMember(object, "effectiveness_decay_s").asNumber()), parseOptionalString(object, "label")}};
        }
        if (command_type == "retardant_drop") {
            return SubmitCommandMessage{ProtocolRetardantDropCommand{parseOptionalNumber(object, "apply_time_s"), parsePolyline(requireObjectMember(object, "track")), static_cast<float>(requireObjectMember(object, "coverage_level").asNumber()), static_cast<float>(requireObjectMember(object, "decay_half_life_s").asNumber()), parseOptionalString(object, "label")}};
        }
        if (command_type == "hose_line") {
            return SubmitCommandMessage{ProtocolHoseLineCommand{parseOptionalNumber(object, "apply_time_s"), parsePolyline(requireObjectMember(object, "line")), static_cast<float>(requireObjectMember(object, "water_load").asNumber()), static_cast<float>(requireObjectMember(object, "decay_half_life_s").asNumber()), parseOptionalString(object, "label")}};
        }
        throw std::runtime_error("unknown protocol command type");
    }
    case ProtocolMessageKind::CommandAck:
        return CommandAckMessage{requireObjectMember(object, "accepted").asBool(), parseOptionalString(object, "reason"), parseOptionalString(object, "label"), requireObjectMember(object, "apply_time_s").asNumber()};
    case ProtocolMessageKind::ProtocolError:
        return ProtocolErrorMessage{requireObjectMember(object, "code").asString(), requireObjectMember(object, "message").asString()};
    case ProtocolMessageKind::Frame: {
        const auto& summary_object = requireObjectMember(object, "summary").asObject();
        const auto& frame_object = requireObjectMember(object, "frame").asObject();
        SnapshotSummary summary;
        summary.sim_time_s = requireObjectMember(summary_object, "sim_time_s").asNumber();
        summary.active_tile_count = static_cast<std::size_t>(requireObjectMember(summary_object, "active_tile_count").asNumber());
        summary.burning_cell_count = static_cast<std::size_t>(requireObjectMember(summary_object, "burning_cell_count").asNumber());
        summary.burned_cell_count = static_cast<std::size_t>(requireObjectMember(summary_object, "burned_cell_count").asNumber());
        summary.burned_area_acres = static_cast<float>(requireObjectMember(summary_object, "burned_area_acres").asNumber());
        summary.active_fireline_length_m = static_cast<float>(requireObjectMember(summary_object, "active_fireline_length_m").asNumber());
        summary.queued_command_count = static_cast<std::size_t>(requireObjectMember(summary_object, "queued_command_count").asNumber());

        FrameDelta frame;
        frame.sim_time_s = requireObjectMember(frame_object, "sim_time_s").asNumber();
        frame.active_bounds_m = parseBounds(requireObjectMember(frame_object, "active_bounds_m"));
        for (const auto& sample_value : requireObjectMember(frame_object, "front_samples").asArray()) {
            const auto& sample_object = sample_value.asObject();
            frame.front_samples.push_back(FrontSample{parseVec2(requireObjectMember(sample_object, "world_position_m")), static_cast<float>(requireObjectMember(sample_object, "intensity_kwpm").asNumber()), static_cast<float>(requireObjectMember(sample_object, "ros_mps").asNumber())});
        }
        for (const auto& command_value : requireObjectMember(frame_object, "applied_commands").asArray()) {
            const auto& command_object = command_value.asObject();
            frame.applied_commands.push_back(AppliedCommandInfo{requireObjectMember(command_object, "time_s").asNumber(), requireObjectMember(command_object, "label").asString()});
        }
        auto parseFloatArray = [](const JsonValue& value) {
            std::vector<float> result;
            for (const auto& item : value.asArray()) {
                result.push_back(static_cast<float>(item.asNumber()));
            }
            return result;
        };
        for (const auto& tile_value : requireObjectMember(frame_object, "tiles").asArray()) {
            const auto& tile_object = tile_value.asObject();
            const auto& tile_coord = requireObjectMember(tile_object, "tile").asObject();
            TilePayload tile;
            tile.tile = TileCoord{static_cast<int>(requireObjectMember(tile_coord, "x").asNumber()), static_cast<int>(requireObjectMember(tile_coord, "y").asNumber())};
            tile.width = static_cast<std::size_t>(requireObjectMember(tile_object, "width").asNumber());
            tile.height = static_cast<std::size_t>(requireObjectMember(tile_object, "height").asNumber());
            tile.phi = parseFloatArray(requireObjectMember(tile_object, "phi"));
            tile.burn_fraction = parseFloatArray(requireObjectMember(tile_object, "burn_fraction"));
            tile.intensity_kwpm = parseFloatArray(requireObjectMember(tile_object, "intensity_kwpm"));
            tile.retardant_load = parseFloatArray(requireObjectMember(tile_object, "retardant_load"));
            tile.water_load = parseFloatArray(requireObjectMember(tile_object, "water_load"));
            tile.barrier_strength = parseFloatArray(requireObjectMember(tile_object, "barrier_strength"));
            frame.tiles.push_back(std::move(tile));
        }
        return FrameMessage{static_cast<std::uint64_t>(requireObjectMember(object, "revision").asNumber()), summary, frame};
    }
    }
    throw std::logic_error("unreachable protocol payload parser");
}

} // namespace

std::string toString(ProtocolMessageKind kind) {
    switch (kind) {
    case ProtocolMessageKind::Hello: return "hello";
    case ProtocolMessageKind::Welcome: return "welcome";
    case ProtocolMessageKind::Attach: return "attach";
    case ProtocolMessageKind::Attached: return "attached";
    case ProtocolMessageKind::Ping: return "ping";
    case ProtocolMessageKind::Pong: return "pong";
    case ProtocolMessageKind::SubmitCommand: return "submit_command";
    case ProtocolMessageKind::CommandAck: return "command_ack";
    case ProtocolMessageKind::ProtocolError: return "protocol_error";
    case ProtocolMessageKind::Frame: return "frame";
    }
    throw std::logic_error("unknown protocol message kind");
}

ProtocolMessage parseProtocolMessage(std::string_view json_line) {
    const JsonValue root = JsonParser(json_line).parse();
    const auto& object = root.asObject();
    const std::string protocol = requireObjectMember(object, "protocol").asString();
    if (protocol != kBridgeProtocolVersion) {
        throw std::runtime_error("unsupported protocol version");
    }

    ProtocolMessage message;
    message.kind = parseKind(requireObjectMember(object, "type").asString());
    message.id = requireObjectMember(object, "id").asString();
    if (const JsonValue* correlation = findObjectMember(object, "correlation_id"); correlation != nullptr && !correlation->isNull()) {
        message.correlation_id = correlation->asString();
    }
    message.payload = parsePayload(message.kind, requireObjectMember(object, "payload"));
    return message;
}

std::string serializeProtocolMessage(const ProtocolMessage& message) {
    JsonObject root{{"protocol", kBridgeProtocolVersion}, {"type", toString(message.kind)}, {"id", message.id}, {"payload", buildPayload(message)}};
    if (message.correlation_id.has_value()) {
        root.emplace_back("correlation_id", message.correlation_id.value());
    }
    std::string out;
    appendJson(out, JsonValue(std::move(root)));
    return out;
}

CommandPayload materializeCommand(const ProtocolCommandPayload& payload, double default_apply_time_s) {
    return std::visit([&](const auto& command) -> CommandPayload {
        using T = std::decay_t<decltype(command)>;
        if constexpr (std::is_same_v<T, ProtocolIgnitePointCommand>) {
            return IgnitePointCommand{.apply_time_s = command.apply_time_s.value_or(default_apply_time_s), .center_m = command.center_m, .radius_m = command.radius_m, .label = defaultLabel(command.label, "protocol-ignite-point")};
        } else if constexpr (std::is_same_v<T, ProtocolIgniteLineCommand>) {
            return IgniteLineCommand{.apply_time_s = command.apply_time_s.value_or(default_apply_time_s), .line = command.line, .label = defaultLabel(command.label, "protocol-ignite-line")};
        } else if constexpr (std::is_same_v<T, ProtocolDozerLineCommand>) {
            return DozerLineCommand{.apply_time_s = command.apply_time_s.value_or(default_apply_time_s), .line = command.line, .barrier_strength = command.barrier_strength, .effectiveness_decay_s = command.effectiveness_decay_s, .label = defaultLabel(command.label, "protocol-dozer-line")};
        } else if constexpr (std::is_same_v<T, ProtocolRetardantDropCommand>) {
            return RetardantDropCommand{.apply_time_s = command.apply_time_s.value_or(default_apply_time_s), .track = command.track, .coverage_level = command.coverage_level, .decay_half_life_s = command.decay_half_life_s, .label = defaultLabel(command.label, "protocol-retardant-drop")};
        } else {
            return HoseLineCommand{.apply_time_s = command.apply_time_s.value_or(default_apply_time_s), .line = command.line, .water_load = command.water_load, .decay_half_life_s = command.decay_half_life_s, .label = defaultLabel(command.label, "protocol-hose-line")};
        }
    }, payload);
}

} // namespace wf
