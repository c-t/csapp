CC = gcc

CFLAGS = \
	-Wall \
	-Wextra \
	-Werror \
	-std=c17 \
	-O0 \
	-g \
	-Iinclude

SRC = \
	src/tlbsim.c \
	src/tlb.c \
	src/access_pattern.c \
	src/fifo.c \
	src/lru.c \
	src/stats.c \
	src/locality.c \
	src/summary.c

LOOKUP_TEST_SRC = tests/test_lookup.c src/tlb.c
FIFO_TEST_SRC = tests/test_accesses.c src/tlb.c src/fifo.c

TARGET = build/tlbsim
LOOKUP_TEST_TARGET = build/test_lookup
FIFO_TEST_TARGET = build/test_accesses

all: $(TARGET)

$(TARGET): $(SRC)
	@mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

$(LOOKUP_TEST_TARGET): $(LOOKUP_TEST_SRC)
	@mkdir -p build
	$(CC) $(CFLAGS) $(LOOKUP_TEST_SRC) -o $(LOOKUP_TEST_TARGET)

$(FIFO_TEST_TARGET): $(FIFO_TEST_SRC)
	@mkdir -p build
	$(CC) $(CFLAGS) $(FIFO_TEST_SRC) -o $(FIFO_TEST_TARGET)

clean:
	rm -rf build

run: $(TARGET)
	./$(TARGET)

test: $(LOOKUP_TEST_TARGET) $(FIFO_TEST_TARGET)
	./$(LOOKUP_TEST_TARGET)
	./$(FIFO_TEST_TARGET)

release: all test
	@./build/tlbsim help >/dev/null 2>&1 || true

.PHONY: all clean run test release