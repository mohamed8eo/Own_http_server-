#include "../include/config/config.h"
#include "../include/server/server.h"

int main(void) {
  server_config config;
  config_init(&config);
  run_server(&config);
  return 0;
}
