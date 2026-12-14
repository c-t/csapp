CC  = gcc
CXX = g++

CFLAGS   = -Wall -Wextra -Werror -g -Iinclude
CXXFLAGS = -Wall -Wextra -Werror -g -Iinclude

BUILD_DIR = build

TARGET   = $(BUILD_DIR)/symresolve
TESTPROG = $(BUILD_DIR)/testprog
TESTCPP  = $(BUILD_DIR)/testcpp
TEST_TARGET = $(BUILD_DIR)/test_symresolve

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
TEST_OBJ = $(filter-out $(BUILD_DIR)/main.o,$(OBJ))

.PHONY: all clean run test testprog testcpp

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

$(TEST_TARGET): tests/test_symresolve.c $(C_OBJ) $(CPP_OBJ)
	$(CC) $(CFLAGS) tests/test_symresolve.c $(TEST_OBJ) -lstdc++ -o $@

test: all testprog testcpp $(TEST_TARGET)
	./$(TEST_TARGET)

run: all
	./$(TARGET) $(TESTPROG)

clean:
	rm -f $(BUILD_DIR)/*.o
	rm -f $(TARGET)
	rm -f $(TESTPROG)
	rm -f $(TESTCPP)
	rm -f $(TEST_TARGET)