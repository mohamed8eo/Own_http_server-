#include "../../include/config/config.h"
#include "../../include/http/http.h"
#include "../../include/router/router.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_file(const char *path, size_t *length) {
  FILE *file = fopen(path, "rb");
  assert(file != NULL);
  assert(fseek(file, 0, SEEK_END) == 0);
  long size = ftell(file);
  assert(size >= 0);
  rewind(file);

  char *data = malloc((size_t)size + 1);
  assert(data != NULL);
  assert(fread(data, 1, (size_t)size, file) == (size_t)size);
  data[size] = '\0';
  fclose(file);

  *length = (size_t)size;
  return data;
}

static const char *get_header(const http_response *res, const char *key) {
  for (size_t i = 0; i < res->header_count; i++) {
    if (strcmp(res->headers[i].key, key) == 0)
      return res->headers[i].value;
  }
  return NULL;
}

static void handle(const char *method, const char *path, http_response *res) {
  http_request req = {0};
  strncpy(req.method, method, HTTP_METHOD_MAX_LEN - 1);
  strncpy(req.path, path, HTTP_PATH_MAX_LEN - 1);
  init_http_response(res);
  handle_request(&req, res);
  free_http_headers(&req);
}

static void expect_file_response(const char *method, const char *path,
                                 http_status_e status, const char *file_path,
                                 const char *content_type) {
  size_t expected_len = 0;
  char *expected = read_file(file_path, &expected_len);

  http_response res;
  handle(method, path, &res);

  assert(res.status_code == status);
  assert(res.body != NULL);
  assert(res.body_length == expected_len);
  assert(memcmp(res.body, expected, expected_len) == 0);

  const char *type = get_header(&res, "Content-Type");
  assert(type != NULL && strcmp(type, content_type) == 0);

  char expected_length[32];
  snprintf(expected_length, sizeof(expected_length), "%zu", expected_len);
  const char *length = get_header(&res, "Content-Length");
  assert(length != NULL && strcmp(length, expected_length) == 0);

  free(expected);
  free_http_response(&res);
}

static void test_get_routes(void) {
  expect_file_response("GET", "/index.html", HTTP_STATUS_OK, HTTP_INDEX_PAGE,
                       "text/html");
  expect_file_response("GET", "/", HTTP_STATUS_OK, HTTP_INDEX_PAGE,
                       "text/html");
  expect_file_response("GET", "/missing.html", HTTP_STATUS_NOT_FOUND,
                       HTTP_404_PAGE, "text/html");
  expect_file_response("GET", "/../etc/passwd", HTTP_STATUS_NOT_FOUND,
                       HTTP_404_PAGE, "text/html");
  printf("PASS: router GET routes\n");
}

static void expect_method_not_allowed(const char *method) {
  http_response res;
  handle(method, "/index.html", &res);

  assert(res.status_code == HTTP_STATUS_METHOD_NOT_ALLOWED);
  assert(res.body != NULL);
  assert(strcmp(res.body, "Method Not Allowed\n") == 0);
  assert(res.body_length == strlen("Method Not Allowed\n"));

  const char *allow = get_header(&res, "Allow");
  assert(allow != NULL && strcmp(allow, "GET") == 0);
  const char *type = get_header(&res, "Content-Type");
  assert(type != NULL && strcmp(type, "text/plain") == 0);

  free_http_response(&res);
}

static void test_unsupported_methods(void) {
  expect_method_not_allowed("POST");
  expect_method_not_allowed("HEAD");
  expect_method_not_allowed("DELETE");
  printf("PASS: router rejects non-GET methods\n");
}

int main(void) {
  test_get_routes();
  test_unsupported_methods();
  printf("All router tests passed\n");
  return 0;
}
