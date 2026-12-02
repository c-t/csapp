CC = gcc

CFLAGS = -Wall -Wextra -Werror -std=c11 -Iinclude

SRC = \
	src/main.c \
	src/timer.c \
	src/report.c \
	src/sequential.c \
	src/stride.c \
	src/random.c \
	src/memcpy_bench.c

REPORT_TEST_SRC = tests/test_report.c src/report.c
BENCHMARK_TEST_SRC = tests/test_benchmarks.c src/timer.c src/report.c src/sequential.c src/stride.c src/random.c src/memcpy_bench.c

TARGET = build/bwbench
REPORT_TEST_TARGET = build/test_report
BENCHMARK_TEST_TARGET = build/test_benchmarks

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

$(REPORT_TEST_TARGET): $(REPORT_TEST_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(REPORT_TEST_SRC) -o $(REPORT_TEST_TARGET)

$(BENCHMARK_TEST_TARGET): $(BENCHMARK_TEST_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(BENCHMARK_TEST_SRC) -o $(BENCHMARK_TEST_TARGET)

clean:
	rm -rf build

run: all
	./build/bwbench

test: $(REPORT_TEST_TARGET) $(BENCHMARK_TEST_TARGET)
	./$(REPORT_TEST_TARGET)
	./$(BENCHMARK_TEST_TARGET)

release: all test
	@./build/bwbench >/dev/null

.PHONY: all clean run test release
