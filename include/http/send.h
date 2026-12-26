#ifndef HTTP_SEND_H
#define HTTP_SEND_H

#include "types.h"

char *construct_http_response(const http_response *response,
                              size_t *response_len);
void send_http_response(int client_fd, const http_response *response);

#endif // !HTTP_SEND_H
