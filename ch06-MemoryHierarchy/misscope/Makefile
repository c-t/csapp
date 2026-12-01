CC=gcc
CFLAGS=-Wall -Wextra -Werror -std=c11 -Iinclude

SRC = \
    src/misscope.c \
    src/trace_parser.c \
    src/cache.c \
    src/classifier.c \
    src/workingset.c \
    src/reuse.c \
    src/hotspot.c \
    src/report.c \
	src/recommendations.c

TEST_SRC = \
    tests/test_parser.c \
    src/trace_parser.c

CACHE_TEST_SRC = \
    tests/test_cache.c \
    src/cache.c

TARGET=build/misscope
TEST_TARGET=build/test_parser
CACHE_TEST_TARGET=build/test_cache

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

$(TEST_TARGET): $(TEST_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(TEST_SRC) -o $(TEST_TARGET)

$(CACHE_TEST_TARGET): $(CACHE_TEST_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(CACHE_TEST_SRC) -o $(CACHE_TEST_TARGET)

clean:
	rm -rf build

run: all
	./build/misscope

test: $(TEST_TARGET) $(CACHE_TEST_TARGET)
	./$(TEST_TARGET)
	./$(CACHE_TEST_TARGET)

release: all test
	@./build/misscope samples/sample_trace.txt >/dev/null

.PHONY: all clean run test release