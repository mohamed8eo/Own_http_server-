#include "../include/http.h"
#include <stdio.h>
#include <unistd.h>

int read_http_request(int socket_fd, http_request *request) {
  char buf[8192] = {0};

  ssize_t bytes_read = read(socket_fd, &buf, sizeof(buf) - 1);

  if (bytes_read <= 0)
    return -1;

  buf[bytes_read] = '\0';

  if (sscanf(buf, "%7s %2047s %15s", request->method, request->path,
             request->protocal) != 3)
    return -1;

  return 0;
}
