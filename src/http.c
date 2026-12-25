#include "../include/http.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// req
static int grow_headers(http_header_t **headers, size_t header_count,
                        size_t *header_capacity) {
  if (header_count < *header_capacity)
    return 0;

  size_t tmp_capacity = *header_capacity == 0 ? 8 : *header_capacity * 2;

  http_header_t *tmp = realloc(*headers, tmp_capacity * sizeof(**headers));
  if (tmp == NULL)
    return -1;

  *headers = tmp;
  *header_capacity = tmp_capacity;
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
  free(req->headers);
  req->headers = NULL;
  req->header_count = 0;
  req->header_capacity = 0;
}

// res
//
static const char *http_status_reason(http_status_e status) {
  switch (status) {
  // 2xx - Success
  case HTTP_STATUS_OK:
    return "OK";
  case HTTP_STATUS_CREATED:
    return "Created";
  case HTTP_STATUS_ACCEPTED:
    return "Accepted";
  case HTTP_STATUS_NO_CONTENT:
    return "No Content";

  // 3xx - Redirection
  case HTTP_STATUS_MOVED_PERMANENTLY:
    return "Moved Permanently";
  case HTTP_STATUS_FOUND:
    return "Found";
  case HTTP_STATUS_NOT_MODIFIED:
    return "Not Modified";

  // 4xx - Client Errors
  case HTTP_STATUS_BAD_REQUEST:
    return "Bad Request";
  case HTTP_STATUS_UNAUTHORIZED:
    return "Unauthorized";
  case HTTP_STATUS_FORBIDDEN:
    return "Forbidden";
  case HTTP_STATUS_NOT_FOUND:
    return "Not Found";
  case HTTP_STATUS_METHOD_NOT_ALLOWED:
    return "Method Not Allowed";
  case HTTP_STATUS_CONFLICT:
    return "Conflict";
  case HTTP_STATUS_PAYLOAD_TOO_LARGE:
    return "Content Too Large";
  case HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE:
    return "Unsupported Media Type";
  case HTTP_STATUS_TOO_MANY_REQUESTS:
    return "Too Many Requests";

  // 5xx - Server Errors
  case HTTP_STATUS_INTERNAL_SERVER_ERROR:
    return "Internal Server Error";
  case HTTP_STATUS_NOT_IMPLEMENTED:
    return "Not Implemented";
  case HTTP_STATUS_BAD_GATEWAY:
    return "Bad Gateway";
  case HTTP_STATUS_SERVICE_UNAVAILABLE:
    return "Service Unavailable";
  case HTTP_STATUS_GATEWAY_TIMEOUT:
    return "Gateway Timeout";

  default:
    return "Unknown Status";
  }
}

void init_http_response(http_response *response) {
  response->status_code = HTTP_STATUS_OK;
  response->headers = NULL;
  response->header_count = 0;
  response->header_capacity = 0;
  response->body = NULL;
  response->body_length = 0;
}

int add_http_header(http_response *response, const char *key,
                    const char *value) {
  if (key == NULL || value == NULL)
    return -1;

  size_t key_len = strlen(key);
  size_t value_len = strlen(value);

  if (key_len >= HTTP_HEADER_KEY_MAX || value_len >= HTTP_HEADER_VALUE_MAX)
    return -1;

  if (grow_headers(&response->headers, response->header_count,
                   &response->header_capacity) == -1)
    return -1;

  memcpy(response->headers[response->header_count].key, key, key_len + 1);
  memcpy(response->headers[response->header_count].value, value, value_len + 1);

  response->header_count++;
  return 0;
}

void free_http_response(http_response *response) {
  free(response->headers);
  response->headers = NULL;
  response->header_count = 0;
  response->header_capacity = 0;
}
