#ifndef HTTP_REQUEST_H
#define HTTP_REQUEST_H

#include "../config/config.h"
#include "types.h"

int parse_http_headers(const char *rawrequest, http_request *request);
int read_http_request(int socket_fd, http_request *request,
                      const server_config *config);
void free_http_headers(http_request *req);

#endif // !HTTP_REQUEST_H
