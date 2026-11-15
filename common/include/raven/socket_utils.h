#pragma once
#include <cstdint>
#include <string>

/*
 * Cross-platform socket utilities.
 * On Windows: wraps Winsock2.
 * On POSIX  : wraps BSD sockets.
 */

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  using socket_t = SOCKET;
  #define INVALID_SOCK INVALID_SOCKET
  #define SOCK_ERR     SOCKET_ERROR
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <netdb.h>
  #include <unistd.h>
  using socket_t = int;
  #define INVALID_SOCK (-1)
  #define SOCK_ERR     (-1)
#endif

namespace raven {

/// Must be called once before any socket operation (Winsock startup on Windows).
bool init_sockets();

/// Must be called once at program exit.
void cleanup_sockets();

/// Close a socket; ignores errors.
void close_socket(socket_t sock);

/// Create a TCP server socket bound to `port` and listening.
/// Returns INVALID_SOCK on failure.
socket_t create_tcp_server(uint16_t port, int backlog = 10);

/// Create a TCP client socket connected to `host`:`port`.
/// `host` may be an IP address or a hostname (DNS resolved).
/// Returns INVALID_SOCK on failure.
socket_t create_tcp_client(const std::string& host, uint16_t port);

/// Create a UDP socket bound to `port` (for receiving heartbeats on the server).
socket_t create_udp_server(uint16_t port);

/// Create an unbound UDP socket (for sending heartbeats from workers).
socket_t create_udp_client();

/// Return the peer IP as "a.b.c.d", or "unknown" on error.
std::string get_peer_ip(socket_t sock);

/// Send exactly `len` bytes, handling partial sends.  Returns false on error.
bool send_all(socket_t sock, const void* buf, size_t len);

/// Receive exactly `len` bytes, handling partial recvs. Returns false on close/error.
bool recv_all(socket_t sock, void* buf, size_t len);

} // namespace raven

