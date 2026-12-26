#ifndef HTTP_RESPONSE_H
#define HTTP_RESPONSE_H

#include "types.h"

void init_http_response(http_response *response);
void set_http_body(http_response *res, const char *body);
void add_http_header(http_response *response, const char *key,
                     const char *value);
void free_http_response(http_response *response);

#endif // !HTTP_RESPONSE_H
