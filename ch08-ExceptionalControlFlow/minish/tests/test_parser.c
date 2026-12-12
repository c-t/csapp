#include "parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static void expect_arguments(const char *line, size_t expected_argc,
                             const char *const expected_argv[])
{
    minish_command command = {0, NULL};
    minish_parse_status status = minish_parse_line(line, &command);
    size_t index;

    check(status == MINISH_PARSE_OK, "expected command to parse");
    if (status != MINISH_PARSE_OK) {
        minish_command_free(&command);
        return;
    }

    check(command.argc == expected_argc, "argument count matches");
    if (command.argc == expected_argc) {
        for (index = 0; index < expected_argc; ++index) {
            check(strcmp(command.argv[index], expected_argv[index]) == 0,
                  "argument value matches");
        }
        check(command.argv[command.argc] == NULL,
              "argument vector is null terminated");
    }
    minish_command_free(&command);
}

static void test_whitespace_and_quotes(void)
{
    static const char *const expected[] = {"echo", "hello world", "then"};
    static const char *const mixed[] = {"ab cd", "", "ef"};

    expect_arguments(" \t echo  \"hello world\" then \t", 3, expected);
    expect_arguments("ab' 'cd \"\" ef", 3, mixed);
}

static void test_escapes(void)
{
    static const char *const outside[] = {"a b", "c\"d", "e\\f"};
    static const char *const single_quote[] = {"a\\b"};

    expect_arguments("a\\ b \"c\\\"d\" e\\\\f", 3, outside);
    expect_arguments("'a\\b'", 1, single_quote);
}

static void test_empty_and_malformed_input(void)
{
    minish_command command = {0, NULL};

    check(minish_parse_line(" \t ", &command) == MINISH_PARSE_EMPTY,
          "whitespace-only input is empty");
    check(command.argc == 0 && command.argv == NULL,
          "empty input has no allocated arguments");

    check(minish_parse_line("'unterminated", &command) ==
              MINISH_PARSE_UNMATCHED_SINGLE_QUOTE,
          "unmatched single quote is rejected");
    check(command.argc == 0 && command.argv == NULL,
          "failed parse releases partial tokens");

    check(minish_parse_line("\"unterminated", &command) ==
              MINISH_PARSE_UNMATCHED_DOUBLE_QUOTE,
          "unmatched double quote is rejected");
    check(minish_parse_line("trailing\\", &command) ==
              MINISH_PARSE_TRAILING_ESCAPE,
          "trailing escape is rejected");
    check(minish_parse_line(NULL, &command) == MINISH_PARSE_INVALID_ARGUMENT,
          "null line is rejected");
    check(minish_parse_line("valid", NULL) == MINISH_PARSE_INVALID_ARGUMENT,
          "null output is rejected");

    minish_command_free(&command);
}

static void test_repeated_parse_and_cleanup(void)
{
    size_t iteration;

    for (iteration = 0; iteration < 128; ++iteration) {
        minish_command command = {0, NULL};
        minish_parse_status status;

        status = minish_parse_line("tool 'two words' \"\"", &command);
        check(status == MINISH_PARSE_OK && command.argc == 3,
              "repeated parse preserves token count");
        if (status == MINISH_PARSE_OK && command.argc == 3) {
            check(strcmp(command.argv[1], "two words") == 0,
                  "repeated parse preserves quoted argument");
            check(strcmp(command.argv[2], "") == 0,
                  "repeated parse preserves empty argument");
        }
        minish_command_free(&command);

        status = minish_parse_line("partial 'unfinished", &command);
        check(status == MINISH_PARSE_UNMATCHED_SINGLE_QUOTE,
              "repeated malformed parse is rejected");
        check(command.argc == 0 && command.argv == NULL,
              "repeated malformed parse frees partial state");
        minish_command_free(&command);
    }
}

int main(void)
{
    test_whitespace_and_quotes();
    test_escapes();
    test_empty_and_malformed_input();
    test_repeated_parse_and_cleanup();

    if (failures != 0) {
        fprintf(stderr, "%d parser test(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    puts("All parser tests passed.");
    return EXIT_SUCCESS;
}
