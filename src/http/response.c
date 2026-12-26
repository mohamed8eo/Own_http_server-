#include "../../include/http/response.h"
#include "../../include/config/config.h"
#include "../../include/http/http_internal.h"

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *http_status_reason(http_status_e status) {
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

void init_http_response(http_response *res) {
  res->status_code = HTTP_STATUS_OK;
  res->headers = NULL;
  res->header_count = 0;
  res->header_capacity = 0;
  res->body = NULL;
  res->body_length = 0;
}

static void fatal_http_response(http_response *res, const char *msg) {
  perror(msg);
  free_http_response(res);
  exit(EXIT_FAILURE);
}

void set_http_body(http_response *res, const char *body) {
  if (!res || !body) {
    errno = EINVAL;
    fatal_http_response(res, "set_http_body");
  }

  size_t body_size = HTTP_RESPONSE_BODY_CHUNK_SIZE;
  size_t body_len = strlen(body);

  while (body_len > body_size) {
    body_size *= 2;
  }

  char *tmp = malloc(body_size + 1);
  if (!tmp) {
    errno = ENOMEM;
    fatal_http_response(res, "set_http_body");
  }

  free(res->body);
  memcpy(tmp, body, body_len + 1);
  res->body = tmp;
  res->body_length = body_len;
}

void add_http_header(http_response *res, const char *key, const char *value) {
  if (!res || !key || !value) {
    errno = EINVAL;
    fatal_http_response(res, "add_http_header");
  }

  size_t key_len = strlen(key);
  size_t value_len = strlen(value);

  if (key_len >= HTTP_HEADER_KEY_MAX || value_len >= HTTP_HEADER_VALUE_MAX) {
    errno = EINVAL;
    fatal_http_response(res, "add_http_header");
  }

  if (grow_headers(&res->headers, res->header_count, &res->header_capacity) ==
      -1) {
    errno = ENOMEM;
    fatal_http_response(res, "add_http_header");
  }

  memcpy(res->headers[res->header_count].key, key, key_len + 1);
  memcpy(res->headers[res->header_count].value, value, value_len + 1);

  res->header_count++;
}

void free_http_response(http_response *res) {
  if (!res)
    return;

  free(res->headers);
  free(res->body);
  res->headers = NULL;
  res->body = NULL;
  res->body_length = 0;
  res->header_count = 0;
  res->header_capacity = 0;
}
