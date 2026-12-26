#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>
#define HTTP_METHOD_MAX_LEN 8
#define HTTP_PATH_MAX_LEN 2048
#define HTTP_PROTOCOL_MAX_LEN 16
#define HTTP_HEADER_KEY_MAX 256
#define HTTP_HEADER_VALUE_MAX 1024

typedef enum {
  // 2xx - Success
  HTTP_STATUS_OK = 200,
  HTTP_STATUS_CREATED = 201,
  HTTP_STATUS_ACCEPTED = 202,
  HTTP_STATUS_NO_CONTENT = 204,

  // 3xx - Redirection
  HTTP_STATUS_MOVED_PERMANENTLY = 301,
  HTTP_STATUS_FOUND = 302,
  HTTP_STATUS_NOT_MODIFIED = 304,

  // 4xx - Client Errors
  HTTP_STATUS_BAD_REQUEST = 400,
  HTTP_STATUS_UNAUTHORIZED = 401,
  HTTP_STATUS_FORBIDDEN = 403,
  HTTP_STATUS_NOT_FOUND = 404,
  HTTP_STATUS_METHOD_NOT_ALLOWED = 405,
  HTTP_STATUS_CONFLICT = 409,
  HTTP_STATUS_PAYLOAD_TOO_LARGE = 413,
  HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE = 415,
  HTTP_STATUS_TOO_MANY_REQUESTS = 429,

  // 5xx - Server Errors
  HTTP_STATUS_INTERNAL_SERVER_ERROR = 500,
  HTTP_STATUS_NOT_IMPLEMENTED = 501,
  HTTP_STATUS_BAD_GATEWAY = 502,
  HTTP_STATUS_SERVICE_UNAVAILABLE = 503,
  HTTP_STATUS_GATEWAY_TIMEOUT = 504

} http_status_e;

typedef struct {
  char key[HTTP_HEADER_KEY_MAX];     // Header key (e.g., "Host")
  char value[HTTP_HEADER_VALUE_MAX]; // Header value (e.g., "localhost:8080")
} http_header_t;

typedef struct {
  char method[HTTP_METHOD_MAX_LEN];
  char path[HTTP_PATH_MAX_LEN];
  char protocal[HTTP_PROTOCOL_MAX_LEN];
  http_header_t *headers;
  size_t header_count;
  size_t header_capacity;
} http_request;

typedef struct {
  http_status_e status_code;
  http_header_t *headers;
  size_t header_count;
  size_t header_capacity;
  char *body;
  size_t body_length;
} http_response;

// req
int parse_http_headers(const char *rawrequest, http_request *request);
int read_http_request(int socket_fd, http_request *request);
void free_http_headers(http_request *req);

// res
void init_http_response(http_response *response);
int add_http_header(http_response *response, const char *key, const char *value);
void free_http_response(http_response *response);
char *construct_http_response(const http_response *response, size_t *response_len);
void send_http_response(int client_fd, const http_response *response);

#endif // !HTTP_H
