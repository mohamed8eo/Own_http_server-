#ifndef HTTP_INTERNAL_H
#define HTTP_INTERNAL_H

#include "types.h"
#include <stdlib.h>

/* Shared by request and response code. */
static inline int grow_headers(http_header_t **headers, size_t header_count,
                               size_t *header_capacity) {
  if (header_count < *header_capacity)
    return 0;

  size_t tmp_capacity = *header_capacity == 0 ? 8 : *header_capacity * 2;

  http_header_t *tmp =
      (http_header_t *)realloc(*headers, tmp_capacity * sizeof(**headers));
  if (tmp == NULL)
    return -1;

  *headers = tmp;
  *header_capacity = tmp_capacity;
  return 0;
}

const char *http_status_reason(http_status_e status);

#endif // !HTTP_INTERNAL_H
