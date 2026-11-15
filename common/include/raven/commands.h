#pragma once
#include <cstdint>

namespace raven {

enum class CommandCode : uint8_t {
    // Client -> Server
    SUBMIT          = 0x01,
    STATUS          = 0x02,

    // Worker -> Server
    REGISTER        = 0x03,
    FETCH           = 0x04,
    DONE            = 0x05,
    FAIL            = 0x06,
    HEARTBEAT       = 0x07,

    // Server -> Client / Worker
    JOB_ID          = 0x10,
    JOB_DATA        = 0x11,
    JOB_STATUS_RESP = 0x12,
    OK              = 0x13,
    ERR             = 0x14,
    NO_JOB          = 0x15,
};

inline const char* command_name(CommandCode c) {
    switch (c) {
        case CommandCode::SUBMIT:          return "SUBMIT";
        case CommandCode::STATUS:          return "STATUS";
        case CommandCode::REGISTER:        return "REGISTER";
        case CommandCode::FETCH:           return "FETCH";
        case CommandCode::DONE:            return "DONE";
        case CommandCode::FAIL:            return "FAIL";
        case CommandCode::HEARTBEAT:       return "HEARTBEAT";
        case CommandCode::JOB_ID:          return "JOB_ID";
        case CommandCode::JOB_DATA:        return "JOB_DATA";
        case CommandCode::JOB_STATUS_RESP: return "JOB_STATUS_RESP";
        case CommandCode::OK:              return "OK";
        case CommandCode::ERR:             return "ERR";
        case CommandCode::NO_JOB:          return "NO_JOB";
        default:                           return "UNKNOWN";
    }
}

} // namespace raven
