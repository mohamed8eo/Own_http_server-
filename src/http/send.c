#include "../../include/http/send.h"
#include "../../include/config/config.h"
#include "../../include/http/http_internal.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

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
  size_t buff_size = HTTP_RESPONSE_BUFFER_SIZE;
  char *buff = malloc(buff_size);
  if (buff == NULL) {
    perror("Failed to allocate memory for res buffer");
    return NULL;
  }

  int written =
      snprintf(buff, buff_size, "HTTP/1.1 %d %s\r\n", res->status_code,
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

    if (ensure_buffer_capacity(&buff, &buff_size,
                               offset + (size_t)header_len + 1) == -1) {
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
    if (ensure_buffer_capacity(&buff, &buff_size,
                               offset + res->body_length + 1) == -1) {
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
