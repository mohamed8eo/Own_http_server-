#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>
#define HTTP_METHOD_MAX_LEN 8
#define HTTP_PATH_MAX_LEN 2048
#define HTTP_PROTOCOL_MAX_LEN 16

typedef struct {
  char key[256];   // Header key (e.g., "Host")
  char value[512]; // Header value (e.g., "localhost:8080")
} http_header_t;

typedef struct {
  char method[HTTP_METHOD_MAX_LEN];
  char path[HTTP_PATH_MAX_LEN];
  char protocal[HTTP_PROTOCOL_MAX_LEN];
  http_header_t *header;
  size_t header_count;
  size_t header_capacity;
} http_request;

int parse_http_headers(const char *rawrequest, http_request *request);
int read_http_request(int socket_fd, http_request *request);
void free_http_headers(http_request *req);

#endif // !HTTP_H
