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
SOURCES := src/main.c src/numalab.c src/topology.c src/controls.c \
	src/buffer.c src/workload.c src/benchmark.c src/analysis.c
TEST_SOURCES := tests/test_topology.c src/numalab.c src/topology.c
CONTROLS_TEST_SOURCES := tests/test_controls.c src/numalab.c src/topology.c \
	src/controls.c
BUFFER_TEST_SOURCES := tests/test_buffer.c src/numalab.c src/topology.c \
	src/controls.c src/buffer.c
WORKLOAD_TEST_SOURCES := tests/test_workload.c src/numalab.c src/workload.c
BENCHMARK_TEST_SOURCES := tests/test_benchmark.c src/numalab.c \
	src/workload.c src/benchmark.c
ANALYSIS_TEST_SOURCES := tests/test_analysis.c src/numalab.c src/analysis.c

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

test: $(TEST_TARGET) $(CONTROLS_TEST_TARGET) $(BUFFER_TEST_TARGET) \
	$(WORKLOAD_TEST_TARGET) $(BENCHMARK_TEST_TARGET) $(ANALYSIS_TEST_TARGET)
	./$(TEST_TARGET)
	./$(CONTROLS_TEST_TARGET)
	./$(BUFFER_TEST_TARGET)
	./$(WORKLOAD_TEST_TARGET)
	./$(BENCHMARK_TEST_TARGET)
	./$(ANALYSIS_TEST_TARGET)

run: all
	./$(TARGET)

release: all test
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)
