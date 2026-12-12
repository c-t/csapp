#include "executor.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

static int failures;

static void check_command_status(char *const argv[], int expected_status,
                                 const char *description)
{
    int command_status = -1;

    if (minish_run_command(argv, &command_status) != 0) {
        perror(description);
        ++failures;
    } else if (command_status != expected_status) {
        fprintf(stderr, "FAIL: %s returned %d, expected %d\n", description,
                command_status, expected_status);
        ++failures;
    }
}

static void test_repeated_commands(void)
{
    char *true_command[] = {"/bin/true", NULL};
    char *false_command[] = {"/bin/false", NULL};
    int iteration;

    for (iteration = 0; iteration < 8; ++iteration) {
        int command_status = -1;
        int expected_status = iteration % 2;
        char **command = expected_status == 0 ? true_command : false_command;

        if (minish_run_command(command, &command_status) != 0) {
            perror("repeated command");
            ++failures;
        } else if (command_status != expected_status) {
            fprintf(stderr, "FAIL: repeated command returned %d, expected %d\n",
                    command_status, expected_status);
            ++failures;
        }
    }
}

int main(void)
{
    char *true_command[] = {"/bin/true", NULL};
    char *false_command[] = {"/bin/false", NULL};
    char *signal_command[] = {"/bin/sh", "-c", "kill -TERM $$", NULL};

    check_command_status(true_command, 0, "successful command");
    check_command_status(false_command, 1, "failed command");
    check_command_status(signal_command, 128 + SIGTERM,
                         "signal-terminated command");
    test_repeated_commands();

    if (failures != 0) {
        fprintf(stderr, "%d executor test(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    puts("All executor tests passed.");
    return EXIT_SUCCESS;
}
