#include "worker.h"
#include "raven/protocol.h"
#include "raven/socket_utils.h"
#include <csignal>
#include <cstdlib>
#include <iostream>

static raven::Worker* g_worker = nullptr;

static void handle_signal(int sig) {
    std::cout << "\n[main] Signal " << sig << " — stopping worker\n";
    if (g_worker) g_worker->stop();
}

int main(int argc, char* argv[]) {
    std::string worker_id   = (argc >= 2) ? argv[1] : "worker-1";
    std::string server_host = (argc >= 3) ? argv[2] : "localhost";
    uint16_t    tcp_port    = (argc >= 4)
                              ? static_cast<uint16_t>(std::atoi(argv[3]))
                              : raven::constants::DEFAULT_TCP_PORT;

    std::cout << "[main] Initializing RAVEN Worker (" << worker_id
              << ") -> connecting to " << server_host << ":" << tcp_port << "...\n";

    if (!raven::init_sockets()) return 1;

    std::signal(SIGINT,  handle_signal);
    std::signal(SIGTERM, handle_signal);

    raven::Worker worker(worker_id, server_host, tcp_port);
    g_worker = &worker;
    worker.run();
    g_worker = nullptr;

    raven::cleanup_sockets();
    return 0;
}
