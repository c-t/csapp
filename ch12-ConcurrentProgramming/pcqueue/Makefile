CC ?= cc
CPPFLAGS ?= -D_POSIX_C_SOURCE=200809L -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
THREAD_FLAGS ?= -pthread
BUILD_DIR := build
TARGET := $(BUILD_DIR)/libpcqueue.a
DEMO_TARGET := $(BUILD_DIR)/pcqueue
TEST_TARGET := $(BUILD_DIR)/test_queue

.PHONY: all run test release clean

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

test: $(TEST_TARGET) $(DEMO_TARGET)
	./$(TEST_TARGET)
	./$(DEMO_TARGET) help >/dev/null
	@version=`./$(DEMO_TARGET) version` && test "$$version" = "pcqueue v1.0"
	./$(DEMO_TARGET) >/dev/null
	./$(DEMO_TARGET) demo >/dev/null
	@if ./$(DEMO_TARGET) invalid >/dev/null 2>&1; then \
		echo "Invalid pcqueue command unexpectedly succeeded"; \
		exit 1; \
	fi
	@if ./$(DEMO_TARGET) demo extra >/dev/null 2>&1; then \
		echo "Extra pcqueue arguments unexpectedly succeeded"; \
		exit 1; \
	fi

release: all test
	./$(DEMO_TARGET) version
	./$(DEMO_TARGET) help
	./$(DEMO_TARGET) demo

clean:
	rm -rf $(BUILD_DIR)
