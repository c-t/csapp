CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
THREAD_FLAGS := -pthread
BUILD_DIR := build
TARGET := $(BUILD_DIR)/falseshare
TEST_TARGET := $(BUILD_DIR)/test_workload
SOURCES := src/main.c src/workload.c src/packed.c src/padded.c \
	src/benchmark.c src/analysis.c src/report.c
TEST_SOURCES := tests/test_workload.c src/workload.c
PACKED_TEST_TARGET := $(BUILD_DIR)/test_packed
PACKED_TEST_SOURCES := tests/test_packed.c src/workload.c src/packed.c
PADDED_TEST_TARGET := $(BUILD_DIR)/test_padded
PADDED_TEST_SOURCES := tests/test_padded.c src/workload.c src/padded.c
BENCHMARK_TEST_TARGET := $(BUILD_DIR)/test_benchmark
BENCHMARK_TEST_SOURCES := tests/test_benchmark.c src/workload.c src/packed.c \
	src/padded.c src/benchmark.c
ANALYSIS_TEST_TARGET := $(BUILD_DIR)/test_analysis
ANALYSIS_TEST_SOURCES := tests/test_analysis.c src/workload.c src/analysis.c
REPORT_TEST_TARGET := $(BUILD_DIR)/test_report
REPORT_TEST_SOURCES := tests/test_report.c src/report.c

.PHONY: all test release clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(SOURCES) include/falseshare.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(THREAD_FLAGS) $(SOURCES) -o $@

$(TEST_TARGET): $(TEST_SOURCES) include/falseshare.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(THREAD_FLAGS) $(TEST_SOURCES) -o $@

$(PACKED_TEST_TARGET): $(PACKED_TEST_SOURCES) include/falseshare.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(THREAD_FLAGS) $(PACKED_TEST_SOURCES) -o $@

$(PADDED_TEST_TARGET): $(PADDED_TEST_SOURCES) include/falseshare.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(THREAD_FLAGS) $(PADDED_TEST_SOURCES) -o $@

$(BENCHMARK_TEST_TARGET): $(BENCHMARK_TEST_SOURCES) include/falseshare.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(THREAD_FLAGS) $(BENCHMARK_TEST_SOURCES) -o $@

$(ANALYSIS_TEST_TARGET): $(ANALYSIS_TEST_SOURCES) include/falseshare.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(THREAD_FLAGS) $(ANALYSIS_TEST_SOURCES) -o $@

$(REPORT_TEST_TARGET): $(REPORT_TEST_SOURCES) include/falseshare.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(THREAD_FLAGS) $(REPORT_TEST_SOURCES) -o $@

test: $(TEST_TARGET) $(PACKED_TEST_TARGET) $(PADDED_TEST_TARGET) $(BENCHMARK_TEST_TARGET) $(ANALYSIS_TEST_TARGET) $(REPORT_TEST_TARGET)
	./$(TEST_TARGET)
	./$(PACKED_TEST_TARGET)
	./$(PADDED_TEST_TARGET)
	./$(BENCHMARK_TEST_TARGET)
	./$(ANALYSIS_TEST_TARGET)
	./$(REPORT_TEST_TARGET)

release: all test
	./$(TARGET) version
	./$(TARGET) help
	./$(TARGET) demo >/dev/null
	./$(TARGET)
	@if ./$(TARGET) unknown >/dev/null 2>&1; then \
		echo "Invalid command unexpectedly succeeded"; \
		exit 1; \
	fi

clean:
	rm -rf $(BUILD_DIR)
