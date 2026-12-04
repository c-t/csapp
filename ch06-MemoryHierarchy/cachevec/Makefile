CC = gcc

CFLAGS = -Wall -Wextra -Werror -std=c11 -Iinclude

SRC = \
    src/main.c \
    src/vector.c \
	src/benchmark.c \
	src/stride.c \
	src/unroll.c \
	src/report.c

VECTOR_TEST_SRC = tests/test_vector.c src/vector.c src/benchmark.c
BENCHMARK_TEST_SRC = tests/test_benchmarks.c src/vector.c src/benchmark.c src/stride.c src/unroll.c

TARGET = build/cachevec
VECTOR_TEST_TARGET = build/test_vector
BENCHMARK_TEST_TARGET = build/test_benchmarks

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

$(VECTOR_TEST_TARGET): $(VECTOR_TEST_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(VECTOR_TEST_SRC) -o $(VECTOR_TEST_TARGET)

$(BENCHMARK_TEST_TARGET): $(BENCHMARK_TEST_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(BENCHMARK_TEST_SRC) -o $(BENCHMARK_TEST_TARGET)

clean:
	rm -rf build

run: all
	./build/cachevec

test: $(VECTOR_TEST_TARGET) $(BENCHMARK_TEST_TARGET)
	./$(VECTOR_TEST_TARGET)
	./$(BENCHMARK_TEST_TARGET)

release: all test
	@./build/cachevec >/dev/null

.PHONY: all clean run test release