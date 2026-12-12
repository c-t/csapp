#include "builtins.h"

#include <stdio.h>
#include <stdlib.h>

static int failures;

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static minish_command parse(const char *line)
{
    minish_command command = {0, NULL};

    if (minish_parse_line(line, &command) != MINISH_PARSE_OK) {
        fprintf(stderr, "FAIL: could not parse test command: %s\n", line);
        ++failures;
    }
    return command;
}

static void test_dispatch_and_exit(void)
{
    minish_builtin_result result;
    minish_command command = parse("not-a-builtin");

    check(minish_run_builtin(&command, 0, &result) == 0,
          "unknown command dispatch succeeds");
    check(!result.handled, "unknown command is not handled as a built-in");
    minish_command_free(&command);

    command = parse("exit");
    check(minish_run_builtin(&command, 17, &result) == 0,
          "exit built-in succeeds");
    check(result.handled && result.exit_requested,
          "exit requests shell termination");
    check(result.exit_status == 17, "exit defaults to the last status");
    minish_command_free(&command);

    command = parse("exit 23");
    check(minish_run_builtin(&command, 17, &result) == 0,
          "exit with explicit status succeeds");
    check(result.exit_requested && result.exit_status == 23,
          "exit uses explicit status");
    minish_command_free(&command);
}

static void test_invalid_builtin_arguments(void)
{
    minish_builtin_result result;
    minish_command command = parse("exit 256");

    check(minish_run_builtin(&command, 0, &result) == 0,
          "out-of-range exit status is handled");
    check(result.handled && !result.exit_requested &&
              result.command_status == 2,
          "out-of-range exit status does not terminate the shell");
    minish_command_free(&command);

    command = parse("exit 0 extra");
    check(minish_run_builtin(&command, 0, &result) == 0,
          "extra exit argument is handled");
    check(!result.exit_requested && result.command_status == 2,
          "extra exit argument is rejected");
    minish_command_free(&command);

    command = parse("help extra");
    check(minish_run_builtin(&command, 0, &result) == 0,
          "extra help argument is handled");
    check(result.handled && result.command_status == 2,
          "extra help argument is rejected");
    minish_command_free(&command);
}

int main(void)
{
    test_dispatch_and_exit();
    test_invalid_builtin_arguments();

    if (failures != 0) {
        fprintf(stderr, "%d built-in test(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    puts("All built-in tests passed.");
    return EXIT_SUCCESS;
}
