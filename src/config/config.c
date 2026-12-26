#include "../../include/config/config.h"

server_config config_default(void) {
  server_config config = {0};
  config.port = SERVER_PORT;
  config.host = SERVER_HOST;
  config.www_root = HTTP_WEB_ROOT;
  config.max_connections = SERVER_MAX_CONNECTIONS;
  config.max_request_size = SERVER_MAX_REQUEST_SIZE;
  config.max_header_size = SERVER_MAX_HEADER_SIZE;
  return config;
}

void config_init(server_config *config) {
  if (!config)
    return;

  *config = config_default();
}
