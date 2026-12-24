#include "../include/main.h"
#include "../include/http.h"
#include "../include/tcp.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
int main(void) {
  tcp_server server = {0};

  server_status_e status = bind_tcp_port(&server, PORT);
  if (status != SERVER_OK) {
    debug_log("Server initialization failed");
    exit(EXIT_FAILURE);
  }

  int client_fd = accept_client(server.socket_fd);
  if (client_fd == -1) {
    debug_log("Failed to accept client connection");
    close(server.socket_fd);
    exit(EXIT_FAILURE);
  }

  debug_log("Client connected");

  http_request req = {0};
  if (read_http_request(client_fd, &req) == -1) {
    debug_log("Failed to read http requset");
    close(client_fd);
    close(server.socket_fd);
    exit(EXIT_FAILURE);
  }

  printf("METHOD: %s\n", req.method);
  printf("PATH: %s\n", req.path);
  printf("PROTOCAL: %s\n", req.protocal);

  close(client_fd);
  close(server.socket_fd);
  return 0;
}
