CC  = gcc
CXX = g++

CFLAGS   = -Wall -Wextra -Werror -g -Iinclude
CXXFLAGS = -Wall -Wextra -Werror -g -Iinclude

BUILD_DIR = build

TARGET   = $(BUILD_DIR)/symresolve
TESTPROG = $(BUILD_DIR)/testprog
TESTCPP  = $(BUILD_DIR)/testcpp

C_SRC = \
	src/main.c \
	src/elf_reader.c \
	src/symbols.c \
	src/source_info.c \
	src/shared_libs.c

CPP_SRC = \
	src/demangle.cpp

C_OBJ = $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(C_SRC))
CPP_OBJ = $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(CPP_SRC))

OBJ = $(C_OBJ) $(CPP_OBJ)

.PHONY: all clean run testprog testcpp

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(OBJ) -o $@

$(BUILD_DIR)/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

testprog: tests/testprog.c
	$(CC) -g $< -o $(TESTPROG)

testcpp: tests/testcpp.cpp
	$(CXX) -g $< -o $(TESTCPP)

run: all
	./$(TARGET) $(TESTPROG)

clean:
	rm -f $(BUILD_DIR)/*.o
	rm -f $(TARGET)
	rm -f $(TESTPROG)
	rm -f $(TESTCPP)