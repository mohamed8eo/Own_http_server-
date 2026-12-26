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

int read_http_request(int socket_fd, http_request *req,
                      const server_config *config) {
  if (!req || !config || config->max_request_size == 0)
    return -1;

  char *buff = calloc(config->max_request_size, 1);
  if (!buff)
    return -1;

  ssize_t bytes_read = read(socket_fd, buff, config->max_request_size - 1);
  if (bytes_read <= 0) {
    free(buff);
    return -1;
  }

  buff[bytes_read] = '\0';

  int result = -1;
  if (sscanf(buff, "%7s %2047s %15s", req->method, req->path, req->protocal) !=
      3)
    goto done;

  const char *headers_end = strstr(buff, "\r\n\r\n");
  if (!headers_end ||
      (size_t)(headers_end - buff) + 4 > config->max_header_size)
    goto done;

  if (parse_http_headers(buff, req) == -1)
    goto done;

  result = 0;

done:
  free(buff);
  return result;
}

void free_http_headers(http_request *req) {
  free(req->headers);
  req->headers = NULL;
  req->header_count = 0;
  req->header_capacity = 0;
}
