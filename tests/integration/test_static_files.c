#include "../../include/config/config.h"
#include "../../include/http/http.h"
#include "../../include/server/server.h"
#include "../../include/static/static_files.h"
#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

static void write_fixture(const char *name, const void *data, size_t len) {
  char path[512];
  int written = snprintf(path, sizeof(path), "%s/%s", HTTP_WEB_ROOT, name);
  assert(written > 0 && (size_t)written < sizeof(path));

  FILE *file = fopen(path, "wb");
  assert(file != NULL);
  assert(fwrite(data, 1, len, file) == len);
  assert(fclose(file) == 0);
}

static void remove_fixture(const char *name) {
  char path[512];
  int written = snprintf(path, sizeof(path), "%s/%s", HTTP_WEB_ROOT, name);
  assert(written > 0 && (size_t)written < sizeof(path));
  remove(path);
}

static void setup_fixtures(void) {
  write_fixture("test_unit.html", "<h1>unit</h1>\n", 14);
  write_fixture("test_unit.css", "body { color: red; }\n", 21);
  write_fixture("test_unit.js", "console.log(1);\n", 16);
  write_fixture("test_unit.png", "PNG\0DATA", 8);
  write_fixture("test_unit_noext", "plain", 5);
  write_fixture("test_unit.bin", "\0\1\2\3", 4);
}

static void teardown_fixtures(void) {
  remove_fixture("test_unit.html");
  remove_fixture("test_unit.css");
  remove_fixture("test_unit.js");
  remove_fixture("test_unit.png");
  remove_fixture("test_unit_noext");
  remove_fixture("test_unit.bin");
}

static const char *get_header(const http_response *res, const char *key) {
  for (size_t i = 0; i < res->header_count; i++) {
    if (strcmp(res->headers[i].key, key) == 0)
      return res->headers[i].value;
  }
  return NULL;
}

static void expect_sanitized(const char *requested, const char *expected) {
  char out[256] = {0};
  sanitize_path(requested, out, sizeof(out));
  assert(strcmp(out, expected) == 0);
}

static void test_sanitize_path(void) {
  expect_sanitized("index.html", "./www/index.html");
  expect_sanitized("/index.html", "./www/index.html");
  expect_sanitized("/", "./www/index.html");
  expect_sanitized("", "./www/index.html");
  expect_sanitized("/style.css?v=2", "./www/style.css");
  expect_sanitized("/dir/page.html#top", "./www/dir/page.html");

  expect_sanitized("../etc/passwd", "./www/404.html");
  expect_sanitized("/a/../../etc/passwd", "./www/404.html");
  expect_sanitized("/foo..bar.html", "./www/404.html");

  /* Small buffers must stay NUL-terminated and never serve a truncated path. */
  char small[8];
  memset(small, 'X', sizeof(small));
  sanitize_path("../etc/passwd", small, sizeof(small));
  assert(strlen(small) < sizeof(small));
  assert(strcmp(small, "./www/4") == 0);

  memset(small, 'X', sizeof(small));
  sanitize_path("/very_long_file_name.html", small, sizeof(small));
  assert(strlen(small) < sizeof(small));
  assert(strcmp(small, "./www/4") == 0);

  sanitize_path("/index.html", small, 0); /* no crash */
  printf("PASS: sanitize_path\n");
}

static void expect_served(const char *path, http_status_e status,
                          const char *expected_body, size_t expected_len,
                          const char *expected_type) {
  http_response res;
  init_http_response(&res);
  serve_file(path, &res);

  assert(res.status_code == status);
  assert(res.body != NULL);
  assert(res.body_length == expected_len);
  assert(memcmp(res.body, expected_body, expected_len) == 0);

  const char *type = get_header(&res, "Content-Type");
  assert(type != NULL && strcmp(type, expected_type) == 0);

  char expected_length[32];
  snprintf(expected_length, sizeof(expected_length), "%zu", expected_len);
  const char *length = get_header(&res, "Content-Length");
  assert(length != NULL && strcmp(length, expected_length) == 0);

  free_http_response(&res);
}

static void test_serve_file_content_types(void) {
  expect_served("./www/test_unit.html", HTTP_STATUS_OK, "<h1>unit</h1>\n", 14,
                "text/html");
  expect_served("./www/test_unit.css", HTTP_STATUS_OK, "body { color: red; }\n",
                21, "text/css");
  expect_served("./www/test_unit.js", HTTP_STATUS_OK, "console.log(1);\n", 16,
                "application/javascript");
  expect_served("./www/test_unit.png", HTTP_STATUS_OK, "PNG\0DATA", 8,
                "image/png");
  expect_served("./www/test_unit_noext", HTTP_STATUS_OK, "plain", 5,
                "application/octet-stream");
  expect_served("./www/test_unit.bin", HTTP_STATUS_OK, "\0\1\2\3", 4,
                "application/octet-stream");

  printf("PASS: serve_file content types and binary bodies\n");
}

static void test_serve_file_not_found(void) {
  FILE *file = fopen(HTTP_404_PAGE, "rb");
  assert(file != NULL);
  assert(fseek(file, 0, SEEK_END) == 0);
  long size = ftell(file);
  assert(size >= 0);
  rewind(file);
  char *page = malloc((size_t)size + 1);
  assert(page != NULL);
  assert(fread(page, 1, (size_t)size, file) == (size_t)size);
  page[size] = '\0';
  fclose(file);

  expect_served("./www/does_not_exist.html", HTTP_STATUS_NOT_FOUND, page,
                (size_t)size, "text/html");
  /* Rejected paths resolve to the 404 page and must report 404 status. */
  expect_served(HTTP_404_PAGE, HTTP_STATUS_NOT_FOUND, page, (size_t)size,
                "text/html");
  expect_served(HTTP_WEB_ROOT, HTTP_STATUS_NOT_FOUND, page, (size_t)size,
                "text/html");

  free(page);
  printf("PASS: serve_file 404 fallback\n");
}

static void test_get_request_serves_file(void) {
  fflush(stdout);
  pid_t pid = fork();
  assert(pid >= 0);

  if (pid == 0) {
    freopen("/dev/null", "w", stdout);
    server_config config;
    config_init(&config);
    run_server(&config);
    _exit(EXIT_SUCCESS);
  }

  int fd = -1;
  for (int attempt = 0; attempt < 50; attempt++) {
    fd = socket(AF_INET, SOCK_STREAM, 0);
    assert(fd >= 0);

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(SERVER_PORT);
    assert(inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) == 1);

    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) == 0)
      break;
    close(fd);
    fd = -1;
    usleep(20000);
  }
  assert(fd >= 0);

  const char *request = "GET /index.html HTTP/1.1\r\nHost: localhost\r\n\r\n";
  assert(send(fd, request, strlen(request), 0) == (ssize_t)strlen(request));

  char raw[8192] = {0};
  size_t total = 0;
  ssize_t n;
  while (total < sizeof(raw) - 1 &&
         (n = read(fd, raw + total, sizeof(raw) - 1 - total)) > 0) {
    total += (size_t)n;
  }
  assert(n == 0);
  close(fd);

  /* run_server() serves indefinitely; stop the child once the response is read. */
  kill(pid, SIGTERM);
  int status = 0;
  assert(waitpid(pid, &status, 0) == pid);

  const char *headers_end = strstr(raw, "\r\n\r\n");
  assert(headers_end != NULL);
  assert(strncmp(raw, "HTTP/1.1 200 OK\r\n", 17) == 0);
  assert(strstr(raw, "Content-Type: text/html\r\n") != NULL);

  const char *body = headers_end + 4;
  size_t body_len = total - (size_t)(body - raw);

  FILE *file = fopen(HTTP_INDEX_PAGE, "rb");
  assert(file != NULL);
  assert(fseek(file, 0, SEEK_END) == 0);
  long expected_len = ftell(file);
  assert(expected_len >= 0);
  rewind(file);
  char *expected_body = malloc((size_t)expected_len);
  assert(expected_body != NULL);
  assert(fread(expected_body, 1, (size_t)expected_len, file) ==
         (size_t)expected_len);
  fclose(file);

  assert(body_len == (size_t)expected_len);
  assert(memcmp(body, expected_body, body_len) == 0);

  free(expected_body);
  printf("PASS: GET /index.html serves file over HTTP\n");
}

int main(void) {
  setup_fixtures();
  test_sanitize_path();
  test_serve_file_content_types();
  test_serve_file_not_found();
  test_get_request_serves_file();
  teardown_fixtures();

  printf("All http_serve_file tests passed\n");
  return 0;
}
