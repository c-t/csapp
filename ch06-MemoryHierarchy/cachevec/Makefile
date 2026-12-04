CC = gcc

CFLAGS = -Wall -Wextra -std=c11 -Iinclude

SRC = \
    src/main.c \
    src/vector.c \
	src/benchmark.c \
	src/stride.c \
	src/unroll.c \
	src/report.c

TARGET = build/cachevec

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -rf build

run: all
	./build/cachevec