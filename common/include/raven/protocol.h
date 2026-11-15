#pragma once
#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace raven {

namespace constants {
static constexpr uint16_t DEFAULT_TCP_PORT               = 7777;
static constexpr uint16_t DEFAULT_UDP_PORT               = 7778;
static constexpr int      DEFAULT_HEARTBEAT_TIMEOUT_SEC  = 4;
static constexpr int      DEFAULT_HEARTBEAT_INTERVAL_SEC = 1;
static constexpr int      DEFAULT_MAX_RETRIES            = 3;
} // namespace constants

namespace protocol {

inline std::vector<std::string> split(const std::string& s, char delim, size_t max_parts = SIZE_MAX) {
    std::vector<std::string> parts;
    std::istringstream stream(s);
    std::string token;

    while (std::getline(stream, token, delim)) {
        if (parts.size() + 1 == max_parts) {
            std::string rest;
            if (std::getline(stream, rest)) {
                token += delim + rest;
            }
            parts.push_back(token);
            break;
        }
        parts.push_back(token);
    }
    return parts;
}

inline std::string join(const std::vector<std::string>& parts, char delim = '|') {
    std::string out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) out += delim;
        out += parts[i];
    }
    return out;
}

struct SubmitPayload {
    std::string task_type;
    std::string data;

    std::string encode() const {
        return task_type + "|" + data;
    }

    static std::optional<SubmitPayload> decode(const std::string& wire) {
        auto parts = split(wire, '|', 2);
        if (parts.empty() || parts[0].empty()) return std::nullopt;
        return SubmitPayload{parts[0], parts.size() > 1 ? parts[1] : ""};
    }
};

struct JobDataPayload {
    std::string job_id;
    std::string task_type;
    std::string payload;

    std::string encode() const {
        return job_id + "|" + task_type + "|" + payload;
    }

    static std::optional<JobDataPayload> decode(const std::string& wire) {
        auto parts = split(wire, '|', 3);
        if (parts.size() < 2 || parts[0].empty() || parts[1].empty()) return std::nullopt;
        return JobDataPayload{parts[0], parts[1], parts.size() > 2 ? parts[2] : ""};
    }
};

struct JobStatusPayload {
    std::string status;
    std::string result;

    std::string encode() const {
        return status + "|" + result;
    }

    static std::optional<JobStatusPayload> decode(const std::string& wire) {
        auto sep = wire.find('|');
        if (sep == std::string::npos) {
            if (wire.empty()) return std::nullopt;
            return JobStatusPayload{wire, ""};
        }
        return JobStatusPayload{wire.substr(0, sep), wire.substr(sep + 1)};
    }
};

struct DonePayload {
    std::string job_id;
    std::string result;

    std::string encode() const {
        return job_id + "|" + result;
    }

    static std::optional<DonePayload> decode(const std::string& wire) {
        auto parts = split(wire, '|', 2);
        if (parts.empty() || parts[0].empty()) return std::nullopt;
        return DonePayload{parts[0], parts.size() > 1 ? parts[1] : ""};
    }
};

struct FailPayload {
    std::string job_id;
    std::string reason;

    std::string encode() const {
        return job_id + "|" + reason;
    }

    static std::optional<FailPayload> decode(const std::string& wire) {
        auto parts = split(wire, '|', 2);
        if (parts.empty() || parts[0].empty()) return std::nullopt;
        return FailPayload{parts[0], parts.size() > 1 ? parts[1] : "unknown"};
    }
};

} // namespace protocol
} // namespace raven
