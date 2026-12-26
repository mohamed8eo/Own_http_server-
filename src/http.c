#include "../include/http.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUFFER_SIZE 1024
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
  char buff[8192] = {0};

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

void init_http_response(http_response *res) {
  res->status_code = HTTP_STATUS_OK;
  res->headers = NULL;
  res->header_count = 0;
  res->header_capacity = 0;
  res->body = NULL;
  res->body_length = 0;
}

int add_http_header(http_response *res, const char *key, const char *value) {
  if (key == NULL || value == NULL)
    return -1;

  size_t key_len = strlen(key);
  size_t value_len = strlen(value);

  if (key_len >= HTTP_HEADER_KEY_MAX || value_len >= HTTP_HEADER_VALUE_MAX)
    return -1;

  if (grow_headers(&res->headers, res->header_count, &res->header_capacity) ==
      -1)
    return -1;

  memcpy(res->headers[res->header_count].key, key, key_len + 1);
  memcpy(res->headers[res->header_count].value, value, value_len + 1);

  res->header_count++;
  return 0;
}

void free_http_response(http_response *res) {
  free(res->headers);
  res->headers = NULL;
  res->header_count = 0;
  res->header_capacity = 0;
}

static int ensure_buffer_capacity(char **buff, size_t *buff_size,
                                  size_t needed) {
  if (needed <= *buff_size)
    return 0;

  size_t new_size = *buff_size;
  while (new_size < needed)
    new_size *= 2;

  char *tmp = realloc(*buff, new_size);
  if (tmp == NULL)
    return -1;

  *buff = tmp;
  *buff_size = new_size;
  return 0;
}

char *construct_http_response(const http_response *res, size_t *res_len) {
  size_t buff_size = BUFFER_SIZE;
  char *buff = malloc(buff_size);
  if (buff == NULL) {
    perror("Failed to allocate memory for res buffer");
    return NULL;
  }

  int written = snprintf(buff, buff_size, "HTTP/1.1 %d %s\r\n", res->status_code,
                         http_status_reason(res->status_code));
  if (written < 0) {
    free(buff);
    return NULL;
  }

  size_t offset = (size_t)written;
  if (offset >= buff_size) {
    if (ensure_buffer_capacity(&buff, &buff_size, offset + 1) == -1) {
      free(buff);
      return NULL;
    }
    written = snprintf(buff, buff_size, "HTTP/1.1 %d %s\r\n", res->status_code,
                       http_status_reason(res->status_code));
    if (written < 0) {
      free(buff);
      return NULL;
    }
    offset = (size_t)written;
  }

  for (size_t i = 0; i < res->header_count; i++) {
    int header_len = snprintf(NULL, 0, "%s: %s\r\n", res->headers[i].key,
                              res->headers[i].value);
    if (header_len < 0) {
      free(buff);
      return NULL;
    }

    if (ensure_buffer_capacity(&buff, &buff_size, offset + (size_t)header_len + 1) == -1) {
      free(buff);
      return NULL;
    }

    written = snprintf(buff + offset, buff_size - offset, "%s: %s\r\n",
                       res->headers[i].key, res->headers[i].value);
    if (written < 0) {
      free(buff);
      return NULL;
    }
    offset += (size_t)written;
  }

  if (ensure_buffer_capacity(&buff, &buff_size, offset + 3) == -1) {
    free(buff);
    return NULL;
  }
  written = snprintf(buff + offset, buff_size - offset, "\r\n");
  if (written < 0) {
    free(buff);
    return NULL;
  }
  offset += (size_t)written;

  if (res->body != NULL && res->body_length > 0) {
    if (ensure_buffer_capacity(&buff, &buff_size, offset + res->body_length + 1) == -1) {
      free(buff);
      return NULL;
    }
    memcpy(buff + offset, res->body, res->body_length);
    offset += res->body_length;
  }

  *res_len = offset;
  return buff;
}

void send_http_response(int client_fd, const http_response *res) {
  size_t res_len = 0;
  char *res_data = construct_http_response(res, &res_len);
  if (res_data == NULL) {
    perror("Failed to construct response");
    return;
  }

  size_t total_sent = 0;
  while (total_sent < res_len) {
    ssize_t bytes_sent =
        send(client_fd, res_data + total_sent, res_len - total_sent, 0);
    if (bytes_sent <= 0) {
      perror("Failed to send response");
      break;
    }
    total_sent += (size_t)bytes_sent;
  }

  free(res_data);
}
