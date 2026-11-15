#pragma once
#include "raven/protocol.h"
#include "raven/socket_utils.h"
#include "job_queue.h"
#include "worker_manager.h"
#include <atomic>
#include <cstdint>
#include <thread>

namespace raven {

class RavenServer {
public:
    explicit RavenServer(uint16_t tcp_port = constants::DEFAULT_TCP_PORT,
                         uint16_t udp_port = constants::DEFAULT_UDP_PORT);
    ~RavenServer();

    void run();
    void stop();

    size_t active_connections() const {
        return active_connections_.load(std::memory_order_relaxed);
    }

private:
    void handle_connection(socket_t client_sock, std::string peer_ip);
    void udp_listener();
    void watchdog_loop();
    void handle_worker_disconnect(const std::string& worker_id, const std::string& reason);

    uint16_t tcp_port_;
    uint16_t udp_port_;

    socket_t          listen_sock_{INVALID_SOCK};
    socket_t          udp_sock_{INVALID_SOCK};
    std::atomic<bool> running_{false};

    std::thread       udp_thread_;
    std::thread       watchdog_thread_;

    JobQueue          queue_;
    WorkerManager     worker_mgr_;

    std::atomic<size_t> active_connections_{0};
};

} // namespace raven
