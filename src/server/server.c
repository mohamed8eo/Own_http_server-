#include "../../include/server/server.h"
#include "../../include/config/config.h"
#include "../../include/http/http.h"
#include "../../include/router/router.h"
#include "../../include/server/tcp.h"
#include "../../include/utils/log.h"

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/poll.h>
#include <unistd.h>
#define MAX_CLIENTS 100

void run_server(void) {
  tcp_server server = {0};

  server_status_e status = bind_tcp_port(&server, SERVER_PORT);
  if (status != SERVER_OK) {
    debug_log("Server initialization failed");
    exit(EXIT_FAILURE);
  }

  debug_log("Server listening on port 8485");

  struct pollfd fds[MAX_CLIENTS + 1] = {0};
  nfds_t nfds = 1;

  fds[0].fd = server.socket_fd;
  fds[0].events = POLLIN;

  while (1) {
    int ready = poll(fds, nfds, -1);
    if (ready == -1) {
      if (errno == EINTR)
        continue;

      perror("poll");
      break;
    }

    if (fds[0].events & POLLIN) {
      int client_fd = accept_client(server.socket_fd);

      if (nfds < MAX_CLIENTS + 1) {
        fds[nfds].fd = client_fd;
        fds[nfds].events = POLLIN;
        nfds++;
        debug_log("New client connected");
      } else {
        debug_log("Maximum clients reached");
        close(client_fd);
      }
    }

    for (nfds_t i = 1; i < nfds;) {
      short events = fds[i].events;

      if (events & (POLLIN | POLLHUP | POLLERR | POLLNVAL)) {
        int client_fd = fds[i].fd;

        if (events & POLLIN) {
          http_request req = {0};
          http_response res = {0};

          if (read_http_request(client_fd, &req) == 0) {
            printf("[Debug] Request: %s %s %s\n", req.method, req.path,
                   req.protocal);

            init_http_response(&res);
            handle_request(&req, &res);

            add_http_header(&res, "Connection", "close");
            send_http_response(client_fd, &res);

            free_http_response(&res);
            free_http_headers(&req);

            debug_log("Response sent");
          } else {
            debug_log("Failed to read HTTP request");
            free_http_headers(&req);
          }
        }
        close(client_fd);
        debug_log("Client disconnected");

        fds[i] = fds[nfds - 1];
        nfds--;

        continue;
      }
      i++;
    }
  }
  for (nfds_t i = 1; i < nfds; i++) {
    close(fds[i].fd);
  }

  close(server.socket_fd);
}
