CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
BUILD_DIR := build
TARGET := $(BUILD_DIR)/numalab
TEST_TARGET := $(BUILD_DIR)/test_topology
SOURCES := src/main.c src/numalab.c src/topology.c
TEST_SOURCES := tests/test_topology.c src/numalab.c src/topology.c

.PHONY: all test run release clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(SOURCES) include/numalab.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SOURCES) -o $@

$(TEST_TARGET): $(TEST_SOURCES) include/numalab.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(TEST_SOURCES) -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

run: all
	./$(TARGET)

release: all test
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)
