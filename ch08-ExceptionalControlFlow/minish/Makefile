CC ?= cc
CPPFLAGS ?= -D_POSIX_C_SOURCE=200809L -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2

BUILD_DIR := build
TARGET := $(BUILD_DIR)/minish
VERSION_HEADER := include/minish.h
TEST_TARGET := $(BUILD_DIR)/test_parser
EXECUTOR_TEST_TARGET := $(BUILD_DIR)/test_executor
BUILTIN_TEST_TARGET := $(BUILD_DIR)/test_builtins
DEMO_INPUT := samples/demo.in

.PHONY: all run demo test release clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): src/main.c src/parser.c src/executor.c src/builtins.c \
		include/parser.h include/executor.h include/builtins.h \
		$(VERSION_HEADER) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/main.c src/parser.c src/executor.c \
		src/builtins.c -o $@

$(TEST_TARGET): tests/test_parser.c src/parser.c include/parser.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_parser.c src/parser.c -o $@

$(EXECUTOR_TEST_TARGET): tests/test_executor.c src/executor.c \
		include/executor.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_executor.c src/executor.c -o $@

$(BUILTIN_TEST_TARGET): tests/test_builtins.c src/builtins.c src/parser.c \
		include/builtins.h include/parser.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_builtins.c src/builtins.c \
		src/parser.c -o $@

run: $(TARGET)
	./$(TARGET)

demo: $(TARGET)
	@echo "Demo commands:"
	@sed 's/^/  /' $(DEMO_INPUT)
	@echo "Demo output:"
	./$(TARGET) < $(DEMO_INPUT)

test: $(TEST_TARGET) $(EXECUTOR_TEST_TARGET) $(BUILTIN_TEST_TARGET) $(TARGET)
	./$(TEST_TARGET)
	./$(EXECUTOR_TEST_TARGET)
	./$(BUILTIN_TEST_TARGET)
	printf '"/unterminated\n/bin/true\n/bin/false\nminish-phase2-no-such-command\n/bin/echo recovered\n' | ./$(TARGET) \
		> $(BUILD_DIR)/cli-test.out 2>&1
	grep -Fq 'minish: parse error: unmatched double quote' \
		$(BUILD_DIR)/cli-test.out
	grep -Fq 'exited with status 0' $(BUILD_DIR)/cli-test.out
	grep -Fq 'exited with status 1' $(BUILD_DIR)/cli-test.out
	grep -Fq 'minish: minish-phase2-no-such-command:' \
		$(BUILD_DIR)/cli-test.out
	grep -Fq 'exited with status 127' $(BUILD_DIR)/cli-test.out
	grep -Fq 'recovered' $(BUILD_DIR)/cli-test.out
	grep -Fq 'minish: child' $(BUILD_DIR)/cli-test.out
	@if grep -Fq 'minish> ' $(BUILD_DIR)/cli-test.out; then \
		echo "minish printed an interactive prompt for piped input"; exit 1; \
	fi
	printf '/bin/false\n' | ./$(TARGET) > /dev/null 2>&1; \
		test $$? -eq 1
	printf 'cd /\n/bin/pwd\nhelp\ncd /minish-phase3-no-such-directory\n/bin/echo recovered\nexit 7\n/bin/echo should-not-run\n' \
		| ./$(TARGET) > $(BUILD_DIR)/builtins-test.out 2>&1; \
		test $$? -eq 7
	grep -Fxq '/' $(BUILD_DIR)/builtins-test.out
	grep -Fq 'Usage:' $(BUILD_DIR)/builtins-test.out
	grep -Fq 'Built-ins:' $(BUILD_DIR)/builtins-test.out
	grep -Fq 'Single or double quotes group text' \
		$(BUILD_DIR)/builtins-test.out
	grep -Fq 'minish: cd:' $(BUILD_DIR)/builtins-test.out
	grep -Fq 'recovered' $(BUILD_DIR)/builtins-test.out
	@if grep -Fq 'should-not-run' $(BUILD_DIR)/builtins-test.out; then \
		echo "minish continued after exit"; exit 1; \
	fi
	printf 'cd\n/bin/pwd\nexit\n' | HOME=/ ./$(TARGET) \
		> $(BUILD_DIR)/home-test.out 2>&1
	grep -Fxq '/' $(BUILD_DIR)/home-test.out
	printf 'exit 300\n/bin/echo recovered-after-invalid-exit\n' | ./$(TARGET) \
		> $(BUILD_DIR)/exit-validation-test.out 2>&1
	grep -Fq 'status must be an integer from 0 to 255' \
		$(BUILD_DIR)/exit-validation-test.out
	grep -Fq 'recovered-after-invalid-exit' \
		$(BUILD_DIR)/exit-validation-test.out
	printf '/bin/false\nexit\n' | ./$(TARGET) > /dev/null 2>&1; \
		test $$? -eq 1
	./$(TARGET) < $(DEMO_INPUT) > $(BUILD_DIR)/demo-test.out 2>&1
	grep -Fxq '/' $(BUILD_DIR)/demo-test.out
	grep -Fq 'External commands run as child processes.' \
		$(BUILD_DIR)/demo-test.out
	grep -Fq 'exited with status 1' $(BUILD_DIR)/demo-test.out
	grep -Fq 'minish continues after a nonzero exit.' \
		$(BUILD_DIR)/demo-test.out
	./$(TARGET) --help > $(BUILD_DIR)/help-test.out
	grep -Fq 'minish v1.0' $(BUILD_DIR)/help-test.out
	grep -Fq 'Usage:' $(BUILD_DIR)/help-test.out
	grep -Fq "Use the built-in 'help'" $(BUILD_DIR)/help-test.out
	@version=`./$(TARGET) --version` && test "$$version" = "minish v1.0"
	@if ./$(TARGET) --invalid >/dev/null 2>&1; then \
		echo "Unknown minish option unexpectedly succeeded"; exit 1; \
	fi
	@if ./$(TARGET) unexpected extra >/dev/null 2>&1; then \
		echo "Extra minish arguments unexpectedly succeeded"; exit 1; \
	fi

release: all test
	@echo "minish v1.0 release checks passed"

clean:
	rm -rf $(BUILD_DIR)
