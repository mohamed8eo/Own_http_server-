#include "../include/http.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// ex on the req
//   "GET /index.html HTTP/1.1\r\n"
//  "Host: localhost:8080\r\n"
//  "User-Agent: curl/7.68.0\r\n"
//  "Accept: */*\r\n"
//  "\r\n";

static int grow_headers(http_request *req) {
  if (req->header_count < req->header_capacity)
    return 0;

  size_t tmp_capacity =
      req->header_capacity == 0 ? 8 : req->header_capacity * 2;

  http_header_t *tmp =
      realloc(req->header, tmp_capacity * sizeof(*req->header));
  if (tmp == NULL)
    return -1;

  req->header = tmp;
  req->header_capacity = tmp_capacity;
  return 0;
}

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

    if (key_len >= sizeof(req->header->key) ||
        value_len >= sizeof(req->header->value))
      return -1;

    if (grow_headers(req) == -1)
      return -1;

    http_header_t *h = &req->header[req->header_count];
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
  char buf[8192] = {0};

  ssize_t bytes_read = read(socket_fd, &buf, sizeof(buf) - 1);

  if (bytes_read <= 0)
    return -1;

  buf[bytes_read] = '\0';

  if (sscanf(buf, "%7s %2047s %15s", req->method, req->path, req->protocal) !=
      3)
    return -1;

  if (parse_http_headers(buf, req) == -1) {
    return -1;
  }

  return 0;
}

void free_http_headers(http_request *req) {
  free(req->header);
  req->header = NULL;
  req->header_count = 0;
  req->header_capacity = 0;
}
