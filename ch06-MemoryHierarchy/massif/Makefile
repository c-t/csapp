CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
BUILD_DIR := build
TARGET := $(BUILD_DIR)/libmassif.a
OBJECT := $(BUILD_DIR)/tracker.o
TEST_TARGET := $(BUILD_DIR)/test_tracker
TEST_SOURCES := tests/test_tracker.c src/tracker.c

.PHONY: all test clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(OBJECT): src/tracker.c include/massif.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c src/tracker.c -o $@

$(TARGET): $(OBJECT)
	$(AR) rcs $@ $^

$(TEST_TARGET): $(TEST_SOURCES) include/massif.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(TEST_SOURCES) -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -rf $(BUILD_DIR)
