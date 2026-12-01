CC=gcc
CFLAGS=-Wall -Wextra -std=c11 -Iinclude

SRC = \
    src/misscope.c \
    src/trace_parser.c \
    src/cache.c \
	src/classifier.c \
	src/workingset.c \
	src/reuse.c \
	src/hotspot.c \
	src/report.c
	
TARGET=build/misscope

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -rf build

run: all
	./build/misscope