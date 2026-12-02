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
      src/addrtx.c \
      src/translator.c \
      src/formatter.c \
      src/classifier.c \
      src/page_sizes.c \
      src/multi_address.c \
      src/maps.c \
      src/stats.c \
      src/runtime.c \
      src/summary.c

TRANSLATION_TEST_SRC = tests/test_translation.c src/translator.c

TARGET = build/addrtx
TRANSLATION_TEST_TARGET = build/test_translation

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

$(TRANSLATION_TEST_TARGET): $(TRANSLATION_TEST_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(TRANSLATION_TEST_SRC) -o $(TRANSLATION_TEST_TARGET)

clean:
	rm -rf build

test: $(TRANSLATION_TEST_TARGET)
	./$(TRANSLATION_TEST_TARGET)

release: all test
	@./build/addrtx help >/dev/null 2>&1 || true

.PHONY: all clean test release
