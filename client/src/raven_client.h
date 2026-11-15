#pragma once
#include "raven/message.h"
#include "raven/protocol.h"
#include "raven/socket_utils.h"
#include <optional>
#include <string>

namespace raven {

struct JobResult {
    std::string status;
    std::string result;
};

class RavenClient {
public:
    RavenClient(std::string host, uint16_t port = constants::DEFAULT_TCP_PORT);
    ~RavenClient();

    bool connect();
    void disconnect();

    std::string submit(const std::string& task_type,
                       const std::string& payload = "");

    std::optional<JobResult> status(const std::string& job_id);

    bool is_connected() const { return sock_ != INVALID_SOCK; }

private:
    std::string host_;
    uint16_t    port_;
    socket_t    sock_{INVALID_SOCK};
};

} // namespace raven
