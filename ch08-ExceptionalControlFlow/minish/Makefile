CC ?= cc
CPPFLAGS ?= -D_POSIX_C_SOURCE=200809L -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2

BUILD_DIR := build
TARGET := $(BUILD_DIR)/minish
TEST_TARGET := $(BUILD_DIR)/test_parser
EXECUTOR_TEST_TARGET := $(BUILD_DIR)/test_executor

.PHONY: all run test release clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): src/main.c src/parser.c src/executor.c include/parser.h \
		include/executor.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/main.c src/parser.c src/executor.c -o $@

$(TEST_TARGET): tests/test_parser.c src/parser.c include/parser.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_parser.c src/parser.c -o $@

$(EXECUTOR_TEST_TARGET): tests/test_executor.c src/executor.c \
		include/executor.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_executor.c src/executor.c -o $@

run: $(TARGET)
	./$(TARGET)

test: $(TEST_TARGET) $(EXECUTOR_TEST_TARGET) $(TARGET)
	./$(TEST_TARGET)
	./$(EXECUTOR_TEST_TARGET)
	printf '/bin/true\n/bin/false\nminish-phase2-no-such-command\n/bin/echo recovered\n' | ./$(TARGET) \
		> $(BUILD_DIR)/cli-test.out 2>&1
	grep -Fq 'exited with status 0' $(BUILD_DIR)/cli-test.out
	grep -Fq 'exited with status 1' $(BUILD_DIR)/cli-test.out
	grep -Fq 'minish: minish-phase2-no-such-command:' \
		$(BUILD_DIR)/cli-test.out
	grep -Fq 'exited with status 127' $(BUILD_DIR)/cli-test.out
	grep -Fq 'recovered' $(BUILD_DIR)/cli-test.out
	grep -Fq 'minish: child' $(BUILD_DIR)/cli-test.out
	printf '/bin/false\n' | ./$(TARGET) > /dev/null 2>&1; \
		test $$? -eq 1

release: all test
	@echo "minish Phase 2 checks passed"

clean:
	rm -rf $(BUILD_DIR)
