CC ?= cc
CPPFLAGS ?= -D_POSIX_C_SOURCE=200809L -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
THREAD_FLAGS ?= -pthread
BUILD_DIR := build
TARGET := $(BUILD_DIR)/libpcqueue.a
TEST_TARGET := $(BUILD_DIR)/test_queue

.PHONY: all test clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/pcqueue.o: src/pcqueue.c include/pcqueue.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(THREAD_FLAGS) -c $< -o $@

$(TARGET): $(BUILD_DIR)/pcqueue.o
	$(AR) rcs $@ $^

$(TEST_TARGET): tests/test_queue.c src/pcqueue.c include/pcqueue.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(THREAD_FLAGS) tests/test_queue.c \
		src/pcqueue.c -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -rf $(BUILD_DIR)
