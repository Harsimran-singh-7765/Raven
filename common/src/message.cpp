#include "raven/message.h"
#include "raven/socket_utils.h"
#include <cstring>
#include <iomanip>
#include <iostream>
#include <vector>

#ifdef _WIN32
  #include <winsock2.h>
#else
  #include <arpa/inet.h>
#endif

namespace raven {

bool send_message(socket_t sock, CommandCode cmd, const std::string& payload) {
    MessageHeader hdr{};
    hdr.magic[0]    = RAVEN_MAGIC_0;
    hdr.magic[1]    = RAVEN_MAGIC_1;
    hdr.version     = RAVEN_PROTO_VERSION;
    hdr.command     = static_cast<uint8_t>(cmd);
    hdr.payload_len = htonl(static_cast<uint32_t>(payload.size()));

    // Consolidate header and payload into a single network packet to avoid TCP Nagle latency
    std::vector<char> buf(sizeof(hdr) + payload.size());
    std::memcpy(buf.data(), &hdr, sizeof(hdr));
    if (!payload.empty()) {
        std::memcpy(buf.data() + sizeof(hdr), payload.data(), payload.size());
    }

    return send_all(sock, buf.data(), buf.size());
}

bool recv_message(socket_t sock, Message& out) {
    MessageHeader hdr{};
    if (!recv_all(sock, &hdr, sizeof(hdr))) return false;

    if (hdr.magic[0] != RAVEN_MAGIC_0 || hdr.magic[1] != RAVEN_MAGIC_1) {
        std::cerr << "[msg] Bad magic 0x"
                  << std::hex << std::setw(2) << std::setfill('0')
                  << static_cast<int>(hdr.magic[0]) << static_cast<int>(hdr.magic[1])
                  << std::dec << " — dropping connection\n";
        return false;
    }

    if (hdr.version != RAVEN_PROTO_VERSION) {
        std::cerr << "[msg] Unsupported protocol version: " << static_cast<int>(hdr.version) << "\n";
        return false;
    }

    uint32_t payload_len = ntohl(hdr.payload_len);
    if (payload_len > RAVEN_MAX_PAYLOAD) {
        std::cerr << "[msg] Payload too large: " << payload_len << " bytes — rejecting\n";
        return false;
    }

    out.command = static_cast<CommandCode>(hdr.command);
    out.payload.resize(payload_len);
    if (payload_len > 0) {
        if (!recv_all(sock, out.payload.data(), payload_len)) return false;
    }
    return true;
}

} // namespace raven
