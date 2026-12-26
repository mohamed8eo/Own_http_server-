CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -g

SRC_DIR = src
OBJ_DIR = obj
INCLUDE_DIR = include
BIN_DIR = bin
TEST_DIR = tests

TARGET = $(BIN_DIR)/myhttpd
TEST_PARSE_HEADERS = $(BIN_DIR)/test_parse_http_headers
TEST_HTTP_RESPONSE = $(BIN_DIR)/test_http_response

SRC_FILES = $(wildcard $(SRC_DIR)/*.c)
OBJ_FILES = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_FILES))

all: $(TARGET)

$(TARGET): $(OBJ_FILES) | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(TEST_PARSE_HEADERS): $(TEST_DIR)/test_parse_http_headers.c $(OBJ_DIR)/http.o | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^

$(TEST_HTTP_RESPONSE): $(TEST_DIR)/test_http_response.c $(OBJ_DIR)/http.o | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^

test: $(TEST_PARSE_HEADERS) $(TEST_HTTP_RESPONSE)
	./$(TEST_PARSE_HEADERS)
	./$(TEST_HTTP_RESPONSE)

.PHONY: all clean test

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)
