CC = gcc

CFLAGS = -Wall -Wextra -Werror -g \
          -fno-omit-frame-pointer \
          -Iinclude

BUILD_DIR = build

TARGET   = $(BUILD_DIR)/traceback
TESTPROG = $(BUILD_DIR)/testprog

C_SRC = \
	src/main.c \
	src/frame.c \
	src/traceback.c

OBJ = $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(C_SRC))

.PHONY: all clean run testprog

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@

$(BUILD_DIR)/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

testprog: tests/testprog.c src/traceback.c src/frame.c
	$(CC) $(CFLAGS) \
		tests/testprog.c \
		src/traceback.c \
		src/frame.c \
		-o $(TESTPROG)

run: all
	./$(TARGET)

clean:
	rm -f $(BUILD_DIR)/*.o
	rm -f $(TARGET)
	rm -f $(TESTPROG)