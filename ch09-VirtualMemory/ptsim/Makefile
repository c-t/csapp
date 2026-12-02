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
	src/ptsim.c \
	src/translator.c \
	src/formatter.c \
	src/pagetable.c \
	src/pagewalk.c \
	src/physical.c \
	src/multitranslate.c \
	src/stats.c \
	src/summary.c

ADDRESS_TEST_SRC = tests/test_address.c src/translator.c

TARGET = build/ptsim
ADDRESS_TEST_TARGET = build/test_address

all: $(TARGET)

$(TARGET): $(SRC)
	@mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

$(ADDRESS_TEST_TARGET): $(ADDRESS_TEST_SRC)
	@mkdir -p build
	$(CC) $(CFLAGS) $(ADDRESS_TEST_SRC) -o $(ADDRESS_TEST_TARGET)

clean:
	rm -rf build

run: $(TARGET)
	./$(TARGET)

test: $(ADDRESS_TEST_TARGET)
	./$(ADDRESS_TEST_TARGET)

release: all test
	@./build/ptsim help >/dev/null 2>&1 || true

.PHONY: all clean run test release