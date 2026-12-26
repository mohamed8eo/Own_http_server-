#include "../../include/static/static_files.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static void content_type(http_response *res, const char *path) {
  const char *base = strrchr(path, '/');
  base = base ? base + 1 : path;
  const char *ext = strrchr(base, '.');

  if (!ext) {
    add_http_header(res, "Content-Type", "application/octet-stream");
    return;
  }

  if (strcmp(ext, ".html") == 0) {
    add_http_header(res, "Content-Type", "text/html");
  } else if (strcmp(ext, ".css") == 0) {
    add_http_header(res, "Content-Type", "text/css");
  } else if (strcmp(ext, ".js") == 0) {
    add_http_header(res, "Content-Type", "application/javascript");
  } else if (strcmp(ext, ".png") == 0) {
    add_http_header(res, "Content-Type", "image/png");
  } else {
    add_http_header(res, "Content-Type", "application/octet-stream");
  }
}

static int contains_traversal(const char *path, size_t len) {
  for (size_t i = 0; i + 1 < len; i++) {
    if (path[i] == '.' && path[i + 1] == '.')
      return 1;
  }
  return 0;
}

void sanitize_path(const char *requested_path, char *sanitized_path,
                   size_t buffer_size) {
  if (buffer_size == 0)
    return;

  if (!requested_path) {
    snprintf(sanitized_path, buffer_size, "%s", HTTP_404_PAGE);
    return;
  }

  const char *path = requested_path;
  while (*path == '/')
    path++;

  const char *end = strpbrk(path, "?#");
  size_t len = end ? (size_t)(end - path) : strlen(path);

  if (len == 0) {
    snprintf(sanitized_path, buffer_size, "%s", HTTP_INDEX_PAGE);
    return;
  }

  if (contains_traversal(path, len)) {
    snprintf(sanitized_path, buffer_size, "%s", HTTP_404_PAGE);
    return;
  }

  int prefix_len = snprintf(sanitized_path, buffer_size, "%s/", HTTP_WEB_ROOT);
  if (prefix_len < 0 || (size_t)prefix_len >= buffer_size)
    return;

  size_t offset = (size_t)prefix_len;
  if (len >= buffer_size - offset) {
    /* Do not serve a truncated path. */
    snprintf(sanitized_path, buffer_size, "%s", HTTP_404_PAGE);
    return;
  }

  memcpy(sanitized_path + offset, path, len);
  sanitized_path[offset + len] = '\0';
}

static void set_error_response(http_response *res, http_status_e status,
                               const char *message) {
  char content_length[32];

  res->status_code = status;
  set_http_body(res, message);
  add_http_header(res, "Content-Type", "text/plain");
  snprintf(content_length, sizeof(content_length), "%zu", res->body_length);
  add_http_header(res, "Content-Length", content_length);
}

static void set_file_response(http_response *res, const char *path,
                              char *body, size_t body_length) {
  char content_length[32];

  free(res->body);
  res->body = body;
  res->body_length = body_length;

  snprintf(content_length, sizeof(content_length), "%zu", body_length);
  add_http_header(res, "Content-Length", content_length);
  content_type(res, path);
}

static int is_regular_file(const char *path) {
  struct stat st;
  return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

void serve_file(const char *path, http_response *res) {
  if (!path || !res)
    return;

  const char *served_path = path;
  FILE *file = is_regular_file(path) ? fopen(path, "rb") : NULL;
  if (!file) {
    res->status_code = HTTP_STATUS_NOT_FOUND;
    served_path = HTTP_404_PAGE;
    file = is_regular_file(served_path) ? fopen(served_path, "rb") : NULL;
    if (!file) {
      set_error_response(res, HTTP_STATUS_NOT_FOUND, "404 Not Found\n");
      return;
    }
  } else if (strcmp(path, HTTP_404_PAGE) == 0) {
    /* sanitize_path maps rejected requests to the 404 page. */
    res->status_code = HTTP_STATUS_NOT_FOUND;
  } else {
    res->status_code = HTTP_STATUS_OK;
  }

  if (fseek(file, 0, SEEK_END) != 0) {
    perror("Failed to seek file");
    fclose(file);
    set_error_response(res, HTTP_STATUS_INTERNAL_SERVER_ERROR,
                       "Internal Server Error\n");
    return;
  }

  long file_size = ftell(file);
  if (file_size < 0) {
    perror("Failed to get file size");
    fclose(file);
    set_error_response(res, HTTP_STATUS_INTERNAL_SERVER_ERROR,
                       "Internal Server Error\n");
    return;
  }
  rewind(file);

  char *file_content = malloc((size_t)file_size + 1);
  if (!file_content) {
    perror("Failed to allocate memory for file content");
    fclose(file);
    exit(EXIT_FAILURE);
  }

  size_t bytes_read = fread(file_content, 1, (size_t)file_size, file);
  fclose(file);
  file_content[bytes_read] = '\0';

  set_file_response(res, served_path, file_content, bytes_read);
}
