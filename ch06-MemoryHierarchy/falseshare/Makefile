CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
THREAD_FLAGS := -pthread
BUILD_DIR := build
TARGET := $(BUILD_DIR)/falseshare
TEST_TARGET := $(BUILD_DIR)/test_workload
SOURCES := src/main.c src/workload.c
TEST_SOURCES := tests/test_workload.c src/workload.c

.PHONY: all test release clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(SOURCES) include/falseshare.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(THREAD_FLAGS) $(SOURCES) -o $@

$(TEST_TARGET): $(TEST_SOURCES) include/falseshare.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(THREAD_FLAGS) $(TEST_SOURCES) -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

release: all test
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)
