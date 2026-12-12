CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
BUILD_DIR := build
TARGET := $(BUILD_DIR)/memprof
TEST_TARGET := $(BUILD_DIR)/test_tracker
SOURCES := src/main.c src/tracker.c src/report.c
TEST_SOURCES := tests/test_tracker.c src/tracker.c src/report.c

.PHONY: all test release clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(SOURCES) include/memprof.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SOURCES) -o $@

$(TEST_TARGET): $(TEST_SOURCES) include/memprof.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(TEST_SOURCES) -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

release: all test
	./$(TARGET) version
	./$(TARGET) help
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)
