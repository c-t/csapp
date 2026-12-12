#include "builtins.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int report_stderr(const char *format, ...)
{
    va_list arguments;
    int result;

    errno = 0;
    va_start(arguments, format);
    result = vfprintf(stderr, format, arguments);
    va_end(arguments);
    if (result < 0 || fflush(stderr) == EOF) {
        if (errno == 0) {
            errno = EIO;
        }
        return -1;
    }
    return 0;
}

static int print_help(void)
{
    static const char help_text[] =
        "Usage:\n"
        "  Enter one command per line; arguments split on spaces and tabs.\n"
        "  Single or double quotes group text; backslash escapes the next\n"
        "  character except inside single quotes.\n"
        "Built-ins:\n"
        "  cd [directory]  change directory (defaults to HOME)\n"
        "  exit [status]   exit with status 0-255 (defaults to last status)\n"
        "  help            display this help\n"
        "Other commands run in the foreground. Use exit or Ctrl-D to quit.\n"
        "Pipelines, redirection, expansions, background jobs, and job control\n"
        "are not supported.\n";

    errno = 0;
    if (fputs(help_text, stdout) == EOF || fflush(stdout) == EOF) {
        if (errno == 0) {
            errno = EIO;
        }
        return -1;
    }
    return 0;
}

static int run_cd(const minish_command *command, int *command_status)
{
    const char *directory;
    int error_number;

    if (command->argc > 2) {
        *command_status = 2;
        return report_stderr("minish: cd: usage: cd [directory]\n");
    }
    if (command->argc == 1) {
        directory = getenv("HOME");
        if (directory == NULL || directory[0] == '\0') {
            *command_status = 1;
            return report_stderr("minish: cd: HOME is not set\n");
        }
    } else {
        directory = command->argv[1];
    }

    if (chdir(directory) != 0) {
        error_number = errno;
        *command_status = 1;
        return report_stderr("minish: cd: %s: %s\n", directory,
                             strerror(error_number));
    }

    *command_status = 0;
    return 0;
}

static int parse_exit_status(const char *text, int *status)
{
    unsigned int value = 0;

    if (*text == '\0') {
        return -1;
    }
    for (; *text != '\0'; ++text) {
        unsigned int digit;

        if (*text < '0' || *text > '9') {
            return -1;
        }
        digit = (unsigned int)(*text - '0');
        if (value > (255U - digit) / 10U) {
            return -1;
        }
        value = value * 10U + digit;
    }

    *status = (int)value;
    return 0;
}

static int run_exit(const minish_command *command, int last_status,
                    minish_builtin_result *result)
{
    int requested_status;

    if (command->argc > 2) {
        result->command_status = 2;
        return report_stderr("minish: exit: usage: exit [status]\n");
    }
    if (command->argc == 2 &&
        parse_exit_status(command->argv[1], &requested_status) != 0) {
        result->command_status = 2;
        return report_stderr(
            "minish: exit: status must be an integer from 0 to 255\n");
    }

    result->command_status = 0;
    result->exit_requested = true;
    result->exit_status =
        command->argc == 1 ? last_status : requested_status;
    return 0;
}

int minish_run_builtin(const minish_command *command, int last_status,
                       minish_builtin_result *result)
{
    if (command == NULL || result == NULL || command->argc == 0 ||
        command->argv == NULL || command->argv[0] == NULL) {
        errno = EINVAL;
        return -1;
    }

    *result = (minish_builtin_result){false, false, 0, 0};
    if (strcmp(command->argv[0], "cd") == 0) {
        result->handled = true;
        return run_cd(command, &result->command_status);
    }
    if (strcmp(command->argv[0], "exit") == 0) {
        result->handled = true;
        return run_exit(command, last_status, result);
    }
    if (strcmp(command->argv[0], "help") == 0) {
        result->handled = true;
        if (command->argc != 1) {
            result->command_status = 2;
            return report_stderr("minish: help: usage: help\n");
        }
        return print_help();
    }
    return 0;
}
