CC = gcc

CFLAGS = -Wall -Wextra -std=c11 -Iinclude

SRC = \
	src/main.c \
	src/timer.c \
	src/report.c \
	src/sequential.c \
	src/stride.c \
	src/random.c \
	src/memcpy_bench.c \

TARGET = build/bwbench

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -rf build

run: all
	./build/bwbench
