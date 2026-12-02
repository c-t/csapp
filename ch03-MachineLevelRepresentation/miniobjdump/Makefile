CC = gcc

CFLAGS = \
	 -Wall\
	 -Wextra\
	 -Werror\
	 -std=c17\
	 -O0\
	 -g\
	 -fno-omit-frame-pointer\
	 -Iinclude

SRC = \
      src/main.c\
      src/elf_reader.c\
      src/section_viewer.c \
      src/hex_dump.c\
      src/symbol_viewer.c\
      src/function_viewer.c\
      src/disassembler.c\
      src/section_stats.c\
      src/summary.c

TARGET = miniobjdump
FIXTURE_TARGET = build/hello

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

$(FIXTURE_TARGET): tests/hello.c
	mkdir -p build
	$(CC) $(CFLAGS) tests/hello.c -o $(FIXTURE_TARGET)

test: $(TARGET) $(FIXTURE_TARGET)
	./$(FIXTURE_TARGET)
	./$(TARGET) $(FIXTURE_TARGET)

clean:
	rm -rf build $(TARGET)

.PHONY: all clean test
