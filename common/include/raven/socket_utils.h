#pragma once
#include <cstdint>
#include <string>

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

bool init_sockets();

void cleanup_sockets();

void close_socket(socket_t sock);

socket_t create_tcp_server(uint16_t port, int backlog = 10);

socket_t create_tcp_client(const std::string& host, uint16_t port);

socket_t create_udp_server(uint16_t port);

socket_t create_udp_client();

std::string get_peer_ip(socket_t sock);

bool send_all(socket_t sock, const void* buf, size_t len);

bool recv_all(socket_t sock, void* buf, size_t len);

}
