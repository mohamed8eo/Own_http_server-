#include "../../include/http/http.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void test_construct_simple_response(void) {
  http_response res;
  init_http_response(&res);
  res.status_code = HTTP_STATUS_OK;

  set_http_body(&res, "Hello, world!");

  add_http_header(&res, "Content-Type", "text/plain");
  add_http_header(&res, "Content-Length", "13");

  size_t len = 0;
  char *raw = construct_http_response(&res, &len);
  assert(raw != NULL);

  const char *expected =
      "HTTP/1.1 200 OK\r\n"
      "Content-Type: text/plain\r\n"
      "Content-Length: 13\r\n"
      "\r\n"
      "Hello, world!";

  assert(len == strlen(expected));
  assert(memcmp(raw, expected, len) == 0);

  free(raw);
  free_http_response(&res);
  printf("PASS: construct simple response\n");
}

static void test_construct_no_body(void) {
  http_response res;
  init_http_response(&res);
  res.status_code = HTTP_STATUS_NO_CONTENT;

  size_t len = 0;
  char *raw = construct_http_response(&res, &len);
  assert(raw != NULL);

  const char *expected = "HTTP/1.1 204 No Content\r\n\r\n";
  assert(len == strlen(expected));
  assert(memcmp(raw, expected, len) == 0);

  free(raw);
  free_http_response(&res);
  printf("PASS: construct no-body response\n");
}

static void expect_add_header_failure(const char *key, const char *value) {
  fflush(stdout);
  pid_t pid = fork();
  assert(pid >= 0);

  if (pid == 0) {
    freopen("/dev/null", "w", stderr);
    http_response res;
    init_http_response(&res);
    add_http_header(&res, key, value);
    _exit(EXIT_SUCCESS);
  }

  int status = 0;
  assert(waitpid(pid, &status, 0) == pid);
  assert(WIFEXITED(status));
  assert(WEXITSTATUS(status) == EXIT_FAILURE);
}

static void test_add_header_validation(void) {
  expect_add_header_failure(NULL, "x");
  expect_add_header_failure("X", NULL);

  char long_key[HTTP_HEADER_KEY_MAX + 1];
  memset(long_key, 'k', sizeof(long_key) - 1);
  long_key[sizeof(long_key) - 1] = '\0';
  expect_add_header_failure(long_key, "v");

  printf("PASS: add_http_header validation\n");
}

int main(void) {
  test_construct_simple_response();
  test_construct_no_body();
  test_add_header_validation();
  printf("All http_response tests passed\n");
  return 0;
}
