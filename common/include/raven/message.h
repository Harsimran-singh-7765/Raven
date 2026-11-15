#pragma once
#include "raven/commands.h"
#include "raven/socket_utils.h"
#include <cstdint>
#include <string>

namespace raven {

/*
 * RAVEN wire header — exactly 8 bytes (packed, no padding).
 *
 *  Offset  Size  Field
 *  ------  ----  -----
 *       0     1  magic[0]    = 'R' (0x52)
 *       1     1  magic[1]    = 'A' (0x41)
 *       2     1  version     = 0x01
 *       3     1  command     = CommandCode value
 *       4     4  payload_len = number of payload bytes that follow (big-endian)
 */
#pragma pack(push, 1)
struct MessageHeader {
    uint8_t  magic[2];    ///< 'R', 'A'
    uint8_t  version;     ///< Must be RAVEN_PROTO_VERSION
    uint8_t  command;     ///< CommandCode cast to uint8_t
    uint32_t payload_len; ///< Big-endian payload byte count
};
#pragma pack(pop)

static_assert(sizeof(MessageHeader) == 8, "MessageHeader must be exactly 8 bytes");

static constexpr uint8_t RAVEN_MAGIC_0      = 'R';
static constexpr uint8_t RAVEN_MAGIC_1      = 'A';
static constexpr uint8_t RAVEN_PROTO_VERSION = 0x01;
static constexpr uint32_t RAVEN_MAX_PAYLOAD  = 64u * 1024u * 1024u; // 64 MB guard

/// An application-layer RAVEN message (decoded).
struct Message {
    CommandCode command;
    std::string payload;
};

/// Send `cmd` with `payload` over `sock`.
/// Returns false on network error.
bool send_message(socket_t sock, CommandCode cmd, const std::string& payload = "");

/// Receive one complete message from `sock` into `out`.
/// Returns false on connection close, protocol error, or oversized payload.
bool recv_message(socket_t sock, Message& out);

} // namespace raven

