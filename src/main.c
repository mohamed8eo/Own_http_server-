#include "../include/main.h"
#include "../include/http.h"
#include "../include/tcp.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void) {
  tcp_server server = {0};

  server_status_e status = bind_tcp_port(&server, PORT);
  if (status != SERVER_OK) {
    debug_log("Server initialization failed");
    exit(EXIT_FAILURE);
  }

  debug_log("Server listening on port 8485");

  int client_fd = accept_client(server.socket_fd);
  if (client_fd == -1) {
    debug_log("Failed to accept client connection");
    close(server.socket_fd);
    exit(EXIT_FAILURE);
  }

  debug_log("Client connected");

  http_request req = {0};
  if (read_http_request(client_fd, &req) == -1) {
    debug_log("Failed to read http request");
    close(client_fd);
    close(server.socket_fd);
    exit(EXIT_FAILURE);
  }

  printf("[Debug] Request: %s %s %s\n", req.method, req.path, req.protocal);

  http_response res;
  init_http_response(&res);
  res.status_code = HTTP_STATUS_OK;

  const char *body = "Hello from my_httpd!\n";
  res.body = (char *)body;
  res.body_length = strlen(body);

  char content_length[32];
  snprintf(content_length, sizeof(content_length), "%zu", res.body_length);

  if (add_http_header(&res, "Content-Type", "text/plain; charset=utf-8") ==
          -1 ||
      add_http_header(&res, "Content-Length", content_length) == -1 ||
      add_http_header(&res, "Connection", "close") == -1) {
    debug_log("Failed to build response headers");
    free_http_response(&res);
    free_http_headers(&req);
    close(client_fd);
    close(server.socket_fd);
    exit(EXIT_FAILURE);
  }

  send_http_response(client_fd, &res);
  debug_log("Response sent");

  free_http_response(&res);
  free_http_headers(&req);
  close(client_fd);
  close(server.socket_fd);
  return 0;
}
