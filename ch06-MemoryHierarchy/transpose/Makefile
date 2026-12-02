CC=gcc

CFLAGS=-Wall -Wextra -Werror -std=c11 -Iinclude

SRC=src/transpose.c \
	src/matrix.c \
	src/benchmark.c \
	src/block_explore.c \
	src/visualizer.c \
	src/report.c \
	src/recommendations.c

MATRIX_TEST_SRC=tests/test_matrix.c src/matrix.c
BLOCKED_TEST_SRC=tests/test_blocked.c src/matrix.c

LDFLAGS=-lrt

TARGET=build/transpose
MATRIX_TEST_TARGET=build/test_matrix
BLOCKED_TEST_TARGET=build/test_blocked

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

$(MATRIX_TEST_TARGET): $(MATRIX_TEST_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(MATRIX_TEST_SRC) -o $(MATRIX_TEST_TARGET)

$(BLOCKED_TEST_TARGET): $(BLOCKED_TEST_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(BLOCKED_TEST_SRC) -o $(BLOCKED_TEST_TARGET)

clean:
	rm -rf build

run: all
	./build/transpose

test: $(MATRIX_TEST_TARGET) $(BLOCKED_TEST_TARGET)
	./$(MATRIX_TEST_TARGET)
	./$(BLOCKED_TEST_TARGET)

release: all test
	@./build/transpose >/dev/null

.PHONY: all clean run test release