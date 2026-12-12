CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
BUILD_DIR := build
TARGET := $(BUILD_DIR)/numalab
TEST_TARGET := $(BUILD_DIR)/test_topology
CONTROLS_TEST_TARGET := $(BUILD_DIR)/test_controls
BUFFER_TEST_TARGET := $(BUILD_DIR)/test_buffer
WORKLOAD_TEST_TARGET := $(BUILD_DIR)/test_workload
BENCHMARK_TEST_TARGET := $(BUILD_DIR)/test_benchmark
ANALYSIS_TEST_TARGET := $(BUILD_DIR)/test_analysis
REPORT_TEST_TARGET := $(BUILD_DIR)/test_report
SOURCES := src/main.c src/numalab.c src/topology.c src/controls.c \
	src/buffer.c src/workload.c src/benchmark.c src/analysis.c src/report.c
TEST_SOURCES := tests/test_topology.c src/numalab.c src/topology.c
CONTROLS_TEST_SOURCES := tests/test_controls.c src/numalab.c src/topology.c \
	src/controls.c
BUFFER_TEST_SOURCES := tests/test_buffer.c src/numalab.c src/topology.c \
	src/controls.c src/buffer.c
WORKLOAD_TEST_SOURCES := tests/test_workload.c src/numalab.c src/workload.c
BENCHMARK_TEST_SOURCES := tests/test_benchmark.c src/numalab.c \
	src/workload.c src/benchmark.c
ANALYSIS_TEST_SOURCES := tests/test_analysis.c src/numalab.c src/analysis.c
REPORT_TEST_SOURCES := tests/test_report.c src/numalab.c src/analysis.c \
	src/report.c

.PHONY: all test run release clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(SOURCES) include/numalab.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SOURCES) -o $@

$(TEST_TARGET): $(TEST_SOURCES) include/numalab.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(TEST_SOURCES) -o $@

$(CONTROLS_TEST_TARGET): $(CONTROLS_TEST_SOURCES) include/numalab.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CONTROLS_TEST_SOURCES) -o $@

$(BUFFER_TEST_TARGET): $(BUFFER_TEST_SOURCES) include/numalab.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(BUFFER_TEST_SOURCES) -o $@

$(WORKLOAD_TEST_TARGET): $(WORKLOAD_TEST_SOURCES) include/numalab.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(WORKLOAD_TEST_SOURCES) -o $@

$(BENCHMARK_TEST_TARGET): $(BENCHMARK_TEST_SOURCES) include/numalab.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(BENCHMARK_TEST_SOURCES) -o $@

$(ANALYSIS_TEST_TARGET): $(ANALYSIS_TEST_SOURCES) include/numalab.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(ANALYSIS_TEST_SOURCES) -o $@

$(REPORT_TEST_TARGET): $(REPORT_TEST_SOURCES) include/numalab.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(REPORT_TEST_SOURCES) -o $@

test: $(TEST_TARGET) $(CONTROLS_TEST_TARGET) $(BUFFER_TEST_TARGET) \
	$(WORKLOAD_TEST_TARGET) $(BENCHMARK_TEST_TARGET) $(ANALYSIS_TEST_TARGET) \
	$(REPORT_TEST_TARGET)
	./$(TEST_TARGET)
	./$(CONTROLS_TEST_TARGET)
	./$(BUFFER_TEST_TARGET)
	./$(WORKLOAD_TEST_TARGET)
	./$(BENCHMARK_TEST_TARGET)
	./$(ANALYSIS_TEST_TARGET)
	./$(REPORT_TEST_TARGET)

run: all
	./$(TARGET)

release: all test
	./$(TARGET) version
	./$(TARGET) help
	./$(TARGET) topology >/dev/null
	./$(TARGET) benchmark --size 4096 --iterations 1 --warmups 0 --trials 1 >/dev/null
	./$(TARGET) --size 4096 --iterations 1 --warmups 0 --trials 1 >/dev/null
	./$(TARGET) >/dev/null
	@if ./$(TARGET) unknown >/dev/null 2>&1; then \
		echo "Invalid command unexpectedly succeeded"; \
		exit 1; \
	fi
	@if ./$(TARGET) benchmark --trials 0 >/dev/null 2>&1; then \
		echo "Invalid benchmark options unexpectedly succeeded"; \
		exit 1; \
	fi
	@if ./$(TARGET) benchmark --cpu 4294967295 >/dev/null 2>&1; then \
		echo "Disallowed CPU unexpectedly succeeded"; \
		exit 1; \
	fi
	@if ./$(TARGET) benchmark --size 268435456 --iterations 1000 \
		--warmups 10 --trials 100 >/dev/null 2>&1; then \
		echo "Unbounded total transfer unexpectedly succeeded"; \
		exit 1; \
	fi

clean:
	rm -rf $(BUILD_DIR)
