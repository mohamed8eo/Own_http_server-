CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -g -MMD -MP

SRC_DIR = src
OBJ_DIR = build/obj
INCLUDE_DIR = include
BIN_DIR = bin
TEST_DIR = tests
TEST_BIN_DIR = build/test

TARGET = $(BIN_DIR)/myhttpd

SRC_FILES = $(shell find $(SRC_DIR) -name '*.c' | sort)
OBJ_FILES = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_FILES))
DEPS = $(OBJ_FILES:.o=.d)

# Any tests/*/test_*.c added in the future is built and run automatically.
TEST_SRCS = $(shell find $(TEST_DIR) -name 'test_*.c' | sort)
TEST_BINS = $(patsubst $(TEST_DIR)/%.c, $(TEST_BIN_DIR)/%, $(TEST_SRCS))
TEST_LIB_OBJS = $(filter-out $(OBJ_DIR)/main.o,$(OBJ_FILES))

all: $(TARGET)

build: all $(TEST_BINS)

$(TARGET): $(OBJ_FILES) | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_BINS): $(TEST_BIN_DIR)/%: $(TEST_DIR)/%.c $(TEST_LIB_OBJS) | $(TEST_BIN_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $^

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(TEST_BIN_DIR):
	mkdir -p $(TEST_BIN_DIR)

test: $(TEST_BINS)
	@set -e; for t in $(TEST_BINS); do ./$$t; done

run: $(TARGET)
	./$(TARGET)

-include $(DEPS)

.PHONY: all build clean test run

clean:
	rm -rf $(OBJ_DIR) $(TEST_BIN_DIR) $(BIN_DIR)
