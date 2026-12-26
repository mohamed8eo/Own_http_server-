#include "../../include/server/tcp.h"
#include "../../include/utils/log.h"

#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

server_status_e bind_tcp_port(tcp_server *server, const char *host, int port) {
  memset(server, 0, sizeof(*server));

  server->socket_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server->socket_fd == -1) {
    debug_log("Socket creation failed");
    return SERVER_SOCKET_ERROR;
  }

  server->addr.sin_family = AF_INET;
  server->addr.sin_addr.s_addr = htonl(INADDR_ANY);
  if (host && *host &&
      inet_pton(AF_INET, host, &server->addr.sin_addr) != 1) {
    debug_log("Invalid bind host");
    close(server->socket_fd);
    return SERVER_BIND_ERROR;
  }
  server->addr.sin_port = htons(port);

  int reuse = 1;
  if (setsockopt(server->socket_fd, SOL_SOCKET, SO_REUSEADDR, &reuse,
                 sizeof(reuse)) < 0) {
    debug_log("Could not set SO_REUSEADDR");
  }

  if (bind(server->socket_fd, (const struct sockaddr *)&server->addr,
           sizeof(server->addr)) < 0) {
    debug_log("Bind failed");
    close(server->socket_fd);
    return SERVER_BIND_ERROR;
  }

  if (listen(server->socket_fd, 5) < 0) {
    debug_log("Listen failed");
    close(server->socket_fd);
    return SERVER_LISTEN_ERROR;
  }

  debug_log("Server bound and listening");
  return SERVER_OK;
}

int accept_client(int server_fd) {
  struct sockaddr_in client_addr = {0};
  socklen_t client_len = sizeof(client_addr);

  int client_fd =
      accept(server_fd, (struct sockaddr *)&client_addr, &client_len);

  if (client_fd == -1) {
    debug_log("Accept failed");
    return -1;
  }

  return client_fd;
}
