#include "raven/socket_utils.h"
#include <cstring>
#include <iostream>

#ifdef _WIN32
  #pragma comment(lib, "ws2_32.lib")
#endif

namespace raven {

bool init_sockets() {
#ifdef _WIN32
    WSADATA wsa{};
    int r = WSAStartup(MAKEWORD(2, 2), &wsa);
    if (r != 0) {
        std::cerr << "[net] WSAStartup failed with code " << r << "\n";
        return false;
    }
#endif
    return true;
}

void cleanup_sockets() {
#ifdef _WIN32
    WSACleanup();
#endif
}

void close_socket(socket_t sock) {
    if (sock == INVALID_SOCK) return;
#ifdef _WIN32
    closesocket(sock);
#else
    close(sock);
#endif
}

socket_t create_tcp_server(uint16_t port, int backlog) {
    socket_t sock = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCK) {
        std::cerr << "[net] socket() failed\n";
        return INVALID_SOCK;
    }

    int opt = 1;
    ::setsockopt(sock, SOL_SOCKET, SO_REUSEADDR,
                 reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCK_ERR) {
        std::cerr << "[net] bind() failed on port " << port << "\n";
        close_socket(sock);
        return INVALID_SOCK;
    }
    if (::listen(sock, backlog) == SOCK_ERR) {
        std::cerr << "[net] listen() failed\n";
        close_socket(sock);
        return INVALID_SOCK;
    }

    std::cout << "[net] TCP server listening on port " << port << "\n";
    return sock;
}

socket_t create_tcp_client(const std::string& host, uint16_t port) {
    addrinfo hints{};
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    addrinfo* res = nullptr;
    std::string port_str = std::to_string(port);
    int r = ::getaddrinfo(host.c_str(), port_str.c_str(), &hints, &res);
    if (r != 0) {
        std::cerr << "[net] getaddrinfo(" << host << ":" << port << ") failed: "
                  << gai_strerror(r) << "\n";
        return INVALID_SOCK;
    }

    socket_t sock = ::socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sock == INVALID_SOCK) {
        freeaddrinfo(res);
        return INVALID_SOCK;
    }
    if (::connect(sock, res->ai_addr, static_cast<int>(res->ai_addrlen)) == SOCK_ERR) {
        std::cerr << "[net] connect() to " << host << ":" << port << " failed\n";
        close_socket(sock);
        freeaddrinfo(res);
        return INVALID_SOCK;
    }

    freeaddrinfo(res);
    return sock;
}

socket_t create_udp_server(uint16_t port) {
    socket_t sock = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCK) return INVALID_SOCK;

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCK_ERR) {
        std::cerr << "[net] UDP bind() failed on port " << port << "\n";
        close_socket(sock);
        return INVALID_SOCK;
    }
    return sock;
}

socket_t create_udp_client() {
    return ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
}

std::string get_peer_ip(socket_t sock) {
    sockaddr_in addr{};
    socklen_t len = sizeof(addr);
    if (::getpeername(sock, reinterpret_cast<sockaddr*>(&addr), &len) == SOCK_ERR)
        return "unknown";
    char buf[INET_ADDRSTRLEN] = {};
    ::inet_ntop(AF_INET, &addr.sin_addr, buf, sizeof(buf));
    return buf;
}

bool send_all(socket_t sock, const void* buf, size_t len) {
    const char* p = static_cast<const char*>(buf);
    size_t sent = 0;
    while (sent < len) {
        int n = ::send(sock, p + sent, static_cast<int>(len - sent), 0);
        if (n <= 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

bool recv_all(socket_t sock, void* buf, size_t len) {
    char* p = static_cast<char*>(buf);
    size_t got = 0;
    while (got < len) {
        int n = ::recv(sock, p + got, static_cast<int>(len - got), 0);
        if (n <= 0) return false;
        got += static_cast<size_t>(n);
    }
    return true;
}

} // namespace raven
