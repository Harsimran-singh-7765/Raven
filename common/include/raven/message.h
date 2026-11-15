#pragma once
#include "raven/commands.h"
#include "raven/socket_utils.h"
#include <cstdint>
#include <string>

namespace raven {

#pragma pack(push, 1)
struct MessageHeader {
    uint8_t  magic[2];
    uint8_t  version;
    uint8_t  command;
    uint32_t payload_len;
};
#pragma pack(pop)

static_assert(sizeof(MessageHeader) == 8, "MessageHeader must be exactly 8 bytes");

static constexpr uint8_t RAVEN_MAGIC_0      = 'R';
static constexpr uint8_t RAVEN_MAGIC_1      = 'A';
static constexpr uint8_t RAVEN_PROTO_VERSION = 0x01;
static constexpr uint32_t RAVEN_MAX_PAYLOAD  = 64u * 1024u * 1024u;

struct Message {
    CommandCode command;
    std::string payload;
};

bool send_message(socket_t sock, CommandCode cmd, const std::string& payload = "");

bool recv_message(socket_t sock, Message& out);

}
