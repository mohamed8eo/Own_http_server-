#ifndef HTTP_SERVE_FILE_H
#define HTTP_SERVE_FILE_H

#include "../config/config.h"
#include "../http/response.h"

/* Maps a request path to a file under HTTP_WEB_ROOT. Rejects traversal
   attempts ("..", including truncated paths) by returning HTTP_404_PAGE. */
void sanitize_path(const char *requested_path, char *sanitized_path,
                   size_t buffer_size);

/* Reads path into res->body, sets status_code, content type and
   Content-Length. Missing files fall back to HTTP_404_PAGE with status 404. */
void serve_file(const char *path, http_response *response);

#endif // !HTTP_SERVE_FILE_H
