#include "../../include/http/request.h"
#include "../../include/config/config.h"
#include "../../include/http/http_internal.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int parse_http_headers(const char *rawrequest, http_request *req) {
  const char *line_end = strstr(rawrequest, "\r\n");
  if (line_end == NULL)
    return -1;

  const char *line_start = line_end + 2;

  while (strncmp(line_start, "\r\n", 2) != 0) { // not =
    line_end = strstr(line_start, "\r\n");
    if (line_end == NULL)
      return -1;

    const char *colon = memchr(line_start, ':', line_end - line_start);
    if (colon == NULL)
      return -1;

    const char *value = colon + 1;
    while (*value == ' ' || *value == '\t')
      value++;

    size_t key_len = colon - line_start;
    size_t value_len = line_end - value;

    if (key_len >= HTTP_HEADER_KEY_MAX || value_len >= HTTP_HEADER_VALUE_MAX)
      return -1;

    if (grow_headers(&req->headers, req->header_count, &req->header_capacity) ==
        -1)
      return -1;

    http_header_t *h = &req->headers[req->header_count];
    memcpy(h->key, line_start, key_len);
    h->key[key_len] = '\0';
    memcpy(h->value, value, value_len);
    h->value[value_len] = '\0';

    req->header_count++;
    line_start = line_end + 2;
  }
  return 0;
}

int read_http_request(int socket_fd, http_request *req) {
  char buff[HTTP_REQUEST_BUFFER_SIZE] = {0};

  ssize_t bytes_read = read(socket_fd, &buff, sizeof(buff) - 1);

  if (bytes_read <= 0)
    return -1;

  buff[bytes_read] = '\0';

  if (sscanf(buff, "%7s %2047s %15s", req->method, req->path, req->protocal) !=
      3)
    return -1;

  if (parse_http_headers(buff, req) == -1) {
    return -1;
  }

  return 0;
}

void free_http_headers(http_request *req) {
  free(req->headers);
  req->headers = NULL;
  req->header_count = 0;
  req->header_capacity = 0;
}
