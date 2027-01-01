# myhttpd

A small, from-scratch HTTP/1.1 static file server written in C (POSIX sockets + `poll()`). It serves files from a local `www/` directory and is intended as a clear, modular learning project rather than a production web server.

## What it does

- Binds a TCP socket on `0.0.0.0:8485` (defaults in `include/config/config.h`) and accepts multiple concurrent clients using a single-threaded `poll()` event loop.
- Parses the HTTP request line and headers (CRLF-delimited), with size limits on method, path, protocol, and each header key/value.
- Routes only `GET` requests; other methods get `405 Method Not Allowed` with an `Allow: GET` header.
- Sanitizes paths: leading slashes and query/fragment suffixes are stripped, `/` maps to `www/index.html`, and any `..` traversal or overly long path maps to `www/404.html` with a `404` status.
- Serves regular files as binary bodies with `Content-Type` (`.html`, `.css`, `.js`, `.png`, otherwise `application/octet-stream`) and `Content-Length`.
- Falls back to `www/404.html` (status `404`) for missing files, and returns `Connection: close` on every response.

## Project structure

```
.
├── Makefile                       # build, build all tests, test, run, clean
├── include/
│   ├── config/config.h            # ports, limits, web root, server_config
│   ├── http/                      # types, request parsing, response building, sending
│   ├── router/router.h            # request dispatch (handle_request)
│   ├── server/                    # TCP socket wrapper + poll() event loop
│   ├── static/static_files.h      # path sanitization + file serving
│   └── utils/log.h                # debug_log macro
├── src/                           # matching .c implementations
├── tests/
│   ├── unit/                      # config, headers, response, router
│   └── integration/               # static files + real socket GET request
└── www/                           # web root: index.html, 404.html
```

Request flow: `run_server()` (`src/server/server.c`) → `read_http_request()` (`src/http/request.c`) → `handle_request()` (`src/router/router.c`) → `sanitize_path()` / `serve_file()` (`src/static/static_files.c`) → `send_http_response()` (`src/http/send.c`).

## Requirements

- `gcc` (C compiler with POSIX/Linux headers)
- `make`
- `curl` (optional, for manual testing)

No external libraries are needed.

## Build

```bash
make             # builds bin/myhttpd
make build       # builds bin/myhttpd and all test binaries in build/test/
make clean       # removes bin/ and build/
```

## Run

Run from the repository root, since the configured web root is the relative path `./www`:

```bash
make run
# or, after building:
./bin/myhttpd
```

You should see:

```
[Debug] Server bound and listening
[Debug] Server listening on 0.0.0.0:8485 (web root: ./www)
```

The server runs until interrupted — press `Ctrl+C` to stop it. To change the port, host, web root, or buffer limits, edit `include/config/config.h` and rebuild with `make clean && make`.

## Connect

In another terminal, while the server is running:

```bash
# Home page (www/index.html)
curl -i http://localhost:8485/

# Specific file
curl -i http://localhost:8485/index.html

# Missing file -> 404 with www/404.html as body
curl -i http://localhost:8485/missing.html

# Unsupported method -> 405 Method Not Allowed
curl -i -X POST http://localhost:8485/
```

Or open `http://localhost:8485/` in a browser.

To send a raw HTTP request manually (CRLF line endings are required), use `nc` / `netcat`:

```bash
printf 'GET / HTTP/1.1\r\nHost: localhost\r\n\r\n' | nc localhost 8485
```

Raw TCP connection with Python:

```bash
python3 -c '
import socket
s = socket.create_connection(("127.0.0.1", 8485))
s.sendall(b"GET / HTTP/1.1\r\nHost: localhost\r\n\r\n")
print(s.recv(4096).decode(errors="replace"))
s.close()
'
```

Add your own files to `www/` (or subdirectories of `www/`) and request them by path, e.g. `http://localhost:8485/style.css`.

## Test

```bash
make test
```

This builds and runs every `tests/**/test_*.c` file through the Makefile. New test files placed under `tests/` with the `test_*.c` name pattern are picked up automatically. Individual tests can also be run directly:

```bash
./build/test/unit/test_config
./build/test/unit/test_headers
./build/test/unit/test_response
./build/test/unit/test_router
./build/test/integration/test_static_files
```

What the suites cover:

| Test | Coverage |
| --- | --- |
| `test_config` | default `server_config` values and `config_init(NULL)` |
| `test_headers` | `parse_http_headers()` — normal, empty, malformed, and oversized headers |
| `test_response` | `construct_http_response()` formatting and header validation |
| `test_router` | `GET` routes, 404/traversal handling, non-`GET` → 405 |
| `test_static_files` | path sanitization, content types, binary bodies, 404 fallback, and an end-to-end `GET /index.html` over a real TCP socket |

Note: `test_static_files` starts its own instance of the server on port `8485`, so stop any running `./bin/myhttpd` before running `make test` (and vice versa). It creates temporary `www/test_unit.*` fixtures and removes them afterwards.

## Limitations

- Single-threaded `poll()` loop; one HTTP request per connection, then the connection is closed (`Connection: close`, no keep-alive).
- Only `GET` is implemented; request bodies, chunked encoding, HTTPS, CGI, and dynamic routing are not supported.
- Configuration is compile-time only (`include/config/config.h`), not command-line flags.
- The whole request is read in one `read()` call into an 8192-byte buffer; headers are limited by `HTTP_HEADER_KEY_MAX` (256) and `HTTP_HEADER_VALUE_MAX` (1024).
