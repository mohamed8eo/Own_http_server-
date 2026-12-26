#ifndef ROUTER_H
#define ROUTER_H

#include "../http/types.h"

/* Dispatches a parsed request to a handler and fills res.
   Add new methods/routes here as the server grows. */
void handle_request(const http_request *req, http_response *res);

#endif // !ROUTER_H
