#include "../../include/router/router.h"
#include "../../include/http/response.h"
#include "../../include/static/static_files.h"

#include <stdio.h>
#include <string.h>

static void method_not_allowed(http_response *res) {
  char content_length[32];

  res->status_code = HTTP_STATUS_METHOD_NOT_ALLOWED;
  set_http_body(res, "Method Not Allowed\n");
  snprintf(content_length, sizeof(content_length), "%zu", res->body_length);

  add_http_header(res, "Allow", "GET");
  add_http_header(res, "Content-Type", "text/plain");
  add_http_header(res, "Content-Length", content_length);
}

void handle_request(const http_request *req, http_response *res) {
  if (!req || !res)
    return;

  if (strcmp(req->method, "GET") != 0) {
    method_not_allowed(res);
    return;
  }

  char path[HTTP_PATH_MAX_LEN];
  sanitize_path(req->path, path, sizeof(path));
  serve_file(path, res);
}
