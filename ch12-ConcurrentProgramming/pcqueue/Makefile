CC ?= cc
CPPFLAGS ?= -D_POSIX_C_SOURCE=200809L -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
THREAD_FLAGS ?= -pthread
BUILD_DIR := build
TARGET := $(BUILD_DIR)/libpcqueue.a
DEMO_TARGET := $(BUILD_DIR)/pcqueue
TEST_TARGET := $(BUILD_DIR)/test_queue

.PHONY: all run test clean

all: $(TARGET) $(DEMO_TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/pcqueue.o: src/pcqueue.c include/pcqueue.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(THREAD_FLAGS) -c $< -o $@

$(TARGET): $(BUILD_DIR)/pcqueue.o
	$(AR) rcs $@ $^

$(DEMO_TARGET): src/main.c src/pcqueue.c include/pcqueue.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(THREAD_FLAGS) src/main.c \
		src/pcqueue.c -o $@

$(TEST_TARGET): tests/test_queue.c src/pcqueue.c include/pcqueue.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(THREAD_FLAGS) tests/test_queue.c \
		src/pcqueue.c -o $@

run: $(DEMO_TARGET)
	./$(DEMO_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -rf $(BUILD_DIR)
