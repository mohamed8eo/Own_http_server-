#include "../../include/http/http.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_escaped_char(char c) {
  switch (c) {
  case '\r':
    printf("\\r");
    break;
  case '\n':
    printf("\\n");
    break;
  case '\t':
    printf("\\t");
    break;
  default:
    putchar(c);
  }
}

static void print_escaped(const char *s) {
  for (const char *p = s; *p != '\0'; ++p)
    print_escaped_char(*p);
}

static void print_raw_request(const char *raw) {
  printf("Raw request (CRLF shown escaped):\n");
  printf("  \"");
  int in_line = 1;
  for (const char *p = raw; *p != '\0'; ++p) {
    if (*p == '\n') {
      printf("\\n\"\n");
      in_line = 0;
      if (p[1] != '\0') {
        printf("  \"");
        in_line = 1;
      }
    } else {
      print_escaped_char(*p);
    }
  }
  if (in_line)
    printf("\"\n");
}

static void print_parsed_headers(const http_request *request) {
  printf("Headers after parsing (header_count = %zu):\n", request->header_count);
  if (request->header_count == 0 || request->headers == NULL) {
    printf("  (none)\n");
    return;
  }
  for (size_t i = 0; i < request->header_count; ++i) {
    const http_header_t *h = &request->headers[i];
    printf("  [%zu] key=\"", i);
    print_escaped(h->key);
    printf("\" (%zu bytes), value=\"", strlen(h->key));
    print_escaped(h->value);
    printf("\" (%zu bytes)\n", strlen(h->value));
  }
}

static void check_case(const char *name, const char *raw, int expected_result,
                       const char *const *expected_keys,
                       const char *const *expected_values) {
  printf("\n=== %s ===\n", name);
  print_raw_request(raw);

  http_request request = {0};
  int result = parse_http_headers(raw, &request);
  printf("parse_http_headers() returned %d (expected %d)\n", result,
         expected_result);
  print_parsed_headers(&request);

  assert(result == expected_result);
  if (expected_result == 0 && expected_keys == NULL) {
    assert(request.header_count == 0);
    assert(request.headers == NULL);
  }
  if (expected_keys != NULL) {
    size_t count = 0;
    while (expected_keys[count] != NULL)
      count++;
    assert(request.header_count == count);
    for (size_t i = 0; i < count; ++i) {
      assert(strcmp(request.headers[i].key, expected_keys[i]) == 0);
      assert(strcmp(request.headers[i].value, expected_values[i]) == 0);
    }
  }

  free_http_headers(&request);
  printf("PASS: %s\n", name);
}

static void test_multiple_headers(void) {
  const char *raw =
      "GET /index.html HTTP/1.1\r\n"
      "Host: localhost:8080\r\n"
      "User-Agent: curl/7.68.0\r\n"
      "Accept: */*\r\n"
      "\r\n";
  const char *const keys[] = {"Host", "User-Agent", "Accept", NULL};
  const char *const values[] = {"localhost:8080", "curl/7.68.0", "*/*", NULL};

  check_case("multiple headers", raw, 0, keys, values);
}

static void test_whitespace_and_colons_in_value(void) {
  const char *raw =
      "GET / HTTP/1.1\r\n"
      "X-Spaces: \t  value : with colons \t\r\n"
      "X-Empty:\r\n"
      "\r\n";
  const char *const keys[] = {"X-Spaces", "X-Empty", NULL};
  const char *const values[] = {"value : with colons \t", "", NULL};

  check_case("whitespace and colons in value", raw, 0, keys, values);
}

static void test_no_headers(void) {
  const char *raw = "GET / HTTP/1.1\r\n\r\n";

  check_case("no headers", raw, 0, NULL, NULL);
}

static void test_missing_crlf_after_request_line(void) {
  const char *raw = "GET / HTTP/1.1";

  check_case("missing CRLF after request line", raw, -1, NULL, NULL);
}

static void test_missing_terminating_blank_line(void) {
  const char *raw = "GET / HTTP/1.1\r\nHost: localhost\r\n";
  const char *const keys[] = {"Host", NULL};
  const char *const values[] = {"localhost", NULL};

  check_case("missing terminating blank line", raw, -1, keys, values);
}

static void test_header_without_colon(void) {
  const char *raw = "GET / HTTP/1.1\r\nInvalidHeader\r\n\r\n";

  check_case("header without colon", raw, -1, NULL, NULL);
}

static void test_key_too_long(void) {
  const char *prefix = "GET / HTTP/1.1\r\n";
  size_t prefix_len = strlen(prefix);
  char raw[512];
  memcpy(raw, prefix, prefix_len);
  memset(raw + prefix_len, 'A', 256);
  memcpy(raw + prefix_len + 256, ": value\r\n\r\n", 12);

  check_case("key too long", raw, -1, NULL, NULL);
}

static void test_value_too_long(void) {
  const char *prefix = "GET / HTTP/1.1\r\nX-Long: ";
  size_t prefix_len = strlen(prefix);
  /* value length = HTTP_HEADER_VALUE_MAX (1024) should fail because
     the parser rejects >= HTTP_HEADER_VALUE_MAX to leave room for '\0'. */
  size_t value_len = HTTP_HEADER_VALUE_MAX;
  char raw[1600];
  memcpy(raw, prefix, prefix_len);
  memset(raw + prefix_len, 'v', value_len);
  memcpy(raw + prefix_len + value_len, "\r\n\r\n", 5);
  raw[prefix_len + value_len + 4] = '\0';

  check_case("value too long", raw, -1, NULL, NULL);
}

int main(void) {
  test_multiple_headers();
  test_whitespace_and_colons_in_value();
  test_no_headers();
  test_missing_crlf_after_request_line();
  test_missing_terminating_blank_line();
  test_header_without_colon();
  test_key_too_long();
  test_value_too_long();

  printf("\nAll parse_http_headers tests passed\n");
  return 0;
}
