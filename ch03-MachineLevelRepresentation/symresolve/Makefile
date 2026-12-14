CC = gcc

CFLAGS = -Wall -Wextra -Werror -g -Iinclude

BUILD_DIR = build

TARGET = $(BUILD_DIR)/symresolve
TESTPROG = $(BUILD_DIR)/testprog

SRC = \
	src/main.c \
	src/elf_reader.c \
	src/symbols.c

OBJ = $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SRC))

.PHONY: all clean testprog run

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@

$(BUILD_DIR)/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

testprog: tests/testprog.c
	$(CC) -g $< -o $(TESTPROG)

run: all
	./$(TARGET) $(TESTPROG)

clean:
	rm -f $(BUILD_DIR)/*.o
	rm -f $(TARGET)
	rm -f $(TESTPROG)
