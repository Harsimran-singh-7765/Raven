#include "server.h"
#include "protocol_parser.h"
#include "raven/message.h"
#include <iostream>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
#else
  #include <arpa/inet.h>
#endif

namespace raven {

RavenServer::RavenServer(uint16_t tcp_port, uint16_t udp_port)
    : tcp_port_(tcp_port), udp_port_(udp_port) {}

RavenServer::~RavenServer() {
    stop();
}

void RavenServer::run() {
    listen_sock_ = create_tcp_server(tcp_port_);
    if (listen_sock_ == INVALID_SOCK) {
        std::cerr << "[server] FATAL: Cannot create listening socket\n";
        return;
    }

    udp_sock_ = create_udp_server(udp_port_);
    if (udp_sock_ == INVALID_SOCK) {
        std::cerr << "[server] WARNING: Cannot create UDP heartbeat socket on port " << udp_port_ << "\n";
    }

    running_ = true;
    std::cout << "\n"
              << "  ██████╗  █████╗ ██╗   ██╗███████╗███╗   ██╗\n"
              << "  ██╔══██╗██╔══██╗██║   ██║██╔════╝████╗  ██║\n"
              << "  ██████╔╝███████║██║   ██║█████╗  ██╔██╗ ██║\n"
              << "  ██╔══██╗██╔══██║╚██╗ ██╔╝██╔══╝  ██║╚██╗██║\n"
              << "  ██║  ██║██║  ██║ ╚████╔╝ ███████╗██║ ╚████║\n"
              << "  ╚═╝  ╚═╝╚═╝  ╚═╝  ╚═══╝  ╚══════╝╚═╝  ╚═══╝\n"
              << "  Secure Distributed Job Queue — TCP:" << tcp_port_
              << "  UDP:" << udp_port_ << "\n\n";

    if (udp_sock_ != INVALID_SOCK) {
        udp_thread_ = std::thread([this] { udp_listener(); });
    }
    watchdog_thread_ = std::thread([this] { watchdog_loop(); });

    while (running_) {
        sockaddr_in client_addr{};
        socklen_t   addr_len = sizeof(client_addr);

        socket_t client_sock = ::accept(
            listen_sock_,
            reinterpret_cast<sockaddr*>(&client_addr),
            &addr_len);

        if (client_sock == INVALID_SOCK) {
            if (!running_) break;
            std::cerr << "[server] accept() error — continuing\n";
            continue;
        }

        char ip_buf[INET_ADDRSTRLEN] = {};
        ::inet_ntop(AF_INET, &client_addr.sin_addr, ip_buf, sizeof(ip_buf));
        std::string peer_ip = ip_buf;

        std::cout << "[server] Connection from " << peer_ip << "\n";

        active_connections_.fetch_add(1, std::memory_order_relaxed);
        std::thread([this, client_sock, peer_ip = std::move(peer_ip)]() mutable {
            handle_connection(client_sock, std::move(peer_ip));
            active_connections_.fetch_sub(1, std::memory_order_relaxed);
        }).detach();
    }

    close_socket(listen_sock_);
    listen_sock_ = INVALID_SOCK;
    std::cout << "[server] Server stopped.\n";
}

void RavenServer::stop() {
    if (!running_.exchange(false)) return;

    queue_.shutdown();

    if (listen_sock_ != INVALID_SOCK) {
        close_socket(listen_sock_);
        listen_sock_ = INVALID_SOCK;
    }
    if (udp_sock_ != INVALID_SOCK) {
        close_socket(udp_sock_);
        udp_sock_ = INVALID_SOCK;
    }

    if (udp_thread_.joinable()) {
        udp_thread_.join();
    }
    if (watchdog_thread_.joinable()) {
        watchdog_thread_.join();
    }

    std::cout << "[server] Shutdown initiated.\n";
}

void RavenServer::udp_listener() {
    char buf[512];
    sockaddr_in sender_addr{};
    socklen_t addr_len = sizeof(sender_addr);

    std::cout << "[server] UDP Heartbeat listener active on port " << udp_port_ << "\n";

    while (running_) {
        int n = ::recvfrom(udp_sock_, buf, sizeof(buf) - 1, 0,
                           reinterpret_cast<sockaddr*>(&sender_addr), &addr_len);
        if (n <= 0) {
            if (!running_) break;
            continue;
        }
        buf[n] = '\0';
        std::string worker_id(buf);

        while (!worker_id.empty() && (worker_id.back() == '\r' || worker_id.back() == '\n' || worker_id.back() == ' ')) {
            worker_id.pop_back();
        }

        if (!worker_id.empty()) {
            worker_mgr_.heartbeat(worker_id);
        }
    }
    std::cout << "[server] UDP Heartbeat listener stopped.\n";
}

void RavenServer::handle_worker_disconnect(const std::string& worker_id, const std::string& reason) {
    std::cout << "[server] Worker '" << worker_id << "' disconnected (" << reason << ") — recovering in-flight jobs\n";
    queue_.requeue_worker_jobs(worker_id);
    worker_mgr_.remove_worker(worker_id);
}

void RavenServer::watchdog_loop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        if (!running_) break;

        auto dead_workers = worker_mgr_.stale_workers(
            std::chrono::seconds(constants::DEFAULT_HEARTBEAT_TIMEOUT_SEC));
        for (const auto& wid : dead_workers) {
            handle_worker_disconnect(wid, "heartbeat timeout > 4s");
        }
    }
}

void RavenServer::handle_connection(socket_t sock, std::string peer_ip) {
    ConnState state;

    while (running_) {
        Message msg;
        if (!recv_message(sock, msg)) break;

        bool keep_alive = ProtocolParser::handle(
            sock, msg, peer_ip, state, queue_, worker_mgr_);
        if (!keep_alive) break;
    }

    if (state.is_worker && !state.worker_id.empty()) {
        handle_worker_disconnect(state.worker_id, "TCP socket closed");
    } else {
        std::cout << "[server] Client " << peer_ip << " disconnected\n";
    }

    close_socket(sock);
}

} // namespace raven
