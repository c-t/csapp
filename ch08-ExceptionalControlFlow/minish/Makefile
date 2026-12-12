CC ?= cc
CPPFLAGS ?= -D_POSIX_C_SOURCE=200809L -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2

BUILD_DIR := build
TARGET := $(BUILD_DIR)/minish
TEST_TARGET := $(BUILD_DIR)/test_parser

.PHONY: all run test release clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): src/main.c src/parser.c include/parser.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/main.c src/parser.c -o $@

$(TEST_TARGET): tests/test_parser.c src/parser.c include/parser.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_parser.c src/parser.c -o $@

run: $(TARGET)
	./$(TARGET)

test: $(TEST_TARGET) $(TARGET)
	./$(TEST_TARGET)
	printf 'echo "hello world"\n"unterminated\n\n' | ./$(TARGET) \
		> $(BUILD_DIR)/cli-test.out 2>&1
	grep -Fq 'parsed 2 argument(s):' $(BUILD_DIR)/cli-test.out
	grep -Fq 'argv[1] = "hello world"' $(BUILD_DIR)/cli-test.out
	grep -Fq 'minish: parse error: unmatched double quote' \
		$(BUILD_DIR)/cli-test.out

release: all test
	@echo "minish Phase 1 checks passed"

clean:
	rm -rf $(BUILD_DIR)
