CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
BUILD_DIR := build
TARGET := $(BUILD_DIR)/libmassif.a
CLI_TARGET := $(BUILD_DIR)/massif
SOURCES := src/tracker.c src/report.c src/workload.c
OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SOURCES))
TEST_TRACKER := $(BUILD_DIR)/test_tracker
TEST_WORKLOAD := $(BUILD_DIR)/test_workload
TEST_TARGETS := $(TEST_TRACKER) $(TEST_WORKLOAD)

.PHONY: all test release clean

all: $(TARGET) $(CLI_TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c include/massif.h include/massif_workload.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJECTS)
	$(AR) rcs $@ $^

$(CLI_TARGET): src/main.c $(TARGET) include/massif.h \
		include/massif_workload.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) src/main.c $(TARGET) -o $@

$(TEST_TRACKER): tests/test_tracker.c src/tracker.c src/report.c \
		include/massif.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) tests/test_tracker.c src/tracker.c src/report.c -o $@

$(TEST_WORKLOAD): tests/test_workload.c src/workload.c src/tracker.c \
		include/massif.h include/massif_workload.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) tests/test_workload.c src/workload.c src/tracker.c -o $@

test: $(TEST_TARGETS) $(CLI_TARGET)
	./$(TEST_TRACKER)
	./$(TEST_WORKLOAD)
	./$(CLI_TARGET) help >/dev/null
	./$(CLI_TARGET) version >/dev/null
	./$(CLI_TARGET) demo >/dev/null
	@if ./$(CLI_TARGET) invalid >/dev/null 2>&1; then \
		echo "Invalid Massif command unexpectedly succeeded"; \
		exit 1; \
	fi

release: all test
	./$(CLI_TARGET) version
	./$(CLI_TARGET) help
	./$(CLI_TARGET) demo

clean:
	rm -rf $(BUILD_DIR)
