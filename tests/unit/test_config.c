#include "../../include/config/config.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect_defaults(const server_config *config) {
  assert(config->port == SERVER_PORT);
  assert(strcmp(config->host, SERVER_HOST) == 0);
  assert(strcmp(config->www_root, HTTP_WEB_ROOT) == 0);
  assert(config->max_connections == SERVER_MAX_CONNECTIONS);
  assert(config->max_request_size == SERVER_MAX_REQUEST_SIZE);
  assert(config->max_header_size == SERVER_MAX_HEADER_SIZE);
}

int main(void) {
  server_config from_default = config_default();
  expect_defaults(&from_default);

  server_config config = {0};
  config.port = 1234;
  config.max_connections = 7;
  config_init(&config);
  expect_defaults(&config);

  config_init(NULL); /* must not crash */

  printf("All config tests passed\n");
  return 0;
}
