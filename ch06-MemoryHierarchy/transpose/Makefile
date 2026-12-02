CC=gcc

CFLAGS=-Wall -Wextra -std=c11 -Iinclude

SRC=src/transpose.c \
	src/matrix.c \
	src/benchmark.c \
	src/block_explore.c \
	src/visualizer.c \
	src/report.c

LDFLAGS=-lrt

TARGET=build/transpose

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -rf build

run: all
	./build/transpose