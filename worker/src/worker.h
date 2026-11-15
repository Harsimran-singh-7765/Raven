#pragma once
#include "raven/protocol.h"
#include "raven/socket_utils.h"
#include "executor.h"
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

namespace raven {

class Worker {
public:
    Worker(std::string worker_id,
           std::string server_host,
           uint16_t    tcp_port = constants::DEFAULT_TCP_PORT,
           uint16_t    udp_port = constants::DEFAULT_UDP_PORT);
    ~Worker();

    void run();
    void stop();

private:
    bool connect_and_register();
    void fetch_loop();
    void heartbeat_loop();

    std::string worker_id_;
    std::string server_host_;
    uint16_t    tcp_port_;
    uint16_t    udp_port_;

    socket_t                sock_{INVALID_SOCK};
    std::atomic<bool>       running_{false};
    std::atomic<bool>       connected_{false};
    std::thread             heartbeat_thread_;
    Executor                executor_;

    std::mutex              stop_mu_;
    std::condition_variable stop_cv_;
};

} // namespace raven
