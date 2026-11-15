#include "server.h"
#include "raven/protocol.h"
#include "raven/socket_utils.h"
#include <csignal>
#include <cstdlib>
#include <iostream>

static raven::RavenServer* g_server = nullptr;

static void handle_signal(int sig) {
    std::cout << "\n[main] Signal " << sig << " received — shutting down...\n";
    if (g_server) g_server->stop();
}

int main(int argc, char* argv[]) {
    uint16_t tcp_port = raven::constants::DEFAULT_TCP_PORT;
    uint16_t udp_port = raven::constants::DEFAULT_UDP_PORT;

    if (argc >= 2) tcp_port = static_cast<uint16_t>(std::atoi(argv[1]));
    if (argc >= 3) udp_port = static_cast<uint16_t>(std::atoi(argv[2]));

    if (!raven::init_sockets()) {
        std::cerr << "[main] Socket init failed\n";
        return 1;
    }

    std::signal(SIGINT,  handle_signal);
    std::signal(SIGTERM, handle_signal);

    raven::RavenServer server(tcp_port, udp_port);
    g_server = &server;
    server.run();
    g_server = nullptr;

    raven::cleanup_sockets();
    std::cout << "[main] Clean exit.\n";
    return 0;
}
