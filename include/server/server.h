#ifndef SERVER_H
#define SERVER_H

#include "../config/config.h"

/* Starts the HTTP server and serves incoming connections. */
void run_server(const server_config *config);

#endif // !SERVER_H
