#ifndef CONFIG_H
#define CONFIG_H

/* Server settings */
#define SERVER_PORT 8485

/* HTTP protocol limits */
#define HTTP_METHOD_MAX_LEN 8
#define HTTP_PATH_MAX_LEN 2048
#define HTTP_PROTOCOL_MAX_LEN 16
#define HTTP_HEADER_KEY_MAX 256
#define HTTP_HEADER_VALUE_MAX 1024

/* Static file locations */
#define HTTP_WEB_ROOT "./www"
#define HTTP_INDEX_PAGE HTTP_WEB_ROOT "/index.html"
#define HTTP_404_PAGE HTTP_WEB_ROOT "/404.html"

/* I/O buffer sizes */
#define HTTP_REQUEST_BUFFER_SIZE 8192
#define HTTP_RESPONSE_BUFFER_SIZE 1024
#define HTTP_RESPONSE_BODY_CHUNK_SIZE 4096

#endif // !CONFIG_H
