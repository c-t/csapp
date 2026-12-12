#define _POSIX_C_SOURCE 200809L

#include "builtins.h"
#include "executor.h"
#include "parser.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int interactive = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
    int exit_status = EXIT_SUCCESS;

    if (interactive &&
        puts("minish Phase 4: type help for usage; use exit or Ctrl-D.")
            == EOF) {
        perror("minish: startup message");
        free(line);
        return EXIT_FAILURE;
    }

    for (;;) {
        minish_command command = {0, NULL};
        minish_parse_status parse_status;
        minish_builtin_result builtin_result;
        int command_status;

        if (interactive) {
            if (fputs("minish> ", stdout) == EOF ||
                fflush(stdout) == EOF) {
                perror("minish: prompt");
                exit_status = EXIT_FAILURE;
                break;
            }
        }

        errno = 0;
        length = getline(&line, &capacity, stdin);
        if (length < 0) {
            if (interactive &&
                (fputc('\n', stdout) == EOF || fflush(stdout) == EOF)) {
                perror("minish: end-of-input display");
                exit_status = EXIT_FAILURE;
            }
            if (ferror(stdin)) {
                perror("minish: input");
                exit_status = EXIT_FAILURE;
            }
            break;
        }
        if (length > 0 && line[length - 1] == '\n') {
            line[length - 1] = '\0';
        }

        parse_status = minish_parse_line(line, &command);
        if (parse_status == MINISH_PARSE_EMPTY) {
            continue;
        }
        if (parse_status != MINISH_PARSE_OK) {
            fprintf(stderr, "minish: parse error: %s\n",
                    minish_parse_status_message(parse_status));
            if (parse_status == MINISH_PARSE_OUT_OF_MEMORY) {
                exit_status = EXIT_FAILURE;
                break;
            }
            exit_status = 2;
            continue;
        }

        if (minish_run_builtin(&command, exit_status, &builtin_result) != 0) {
            perror("minish: built-in");
            minish_command_free(&command);
            exit_status = EXIT_FAILURE;
            break;
        }
        if (builtin_result.handled) {
            exit_status = builtin_result.command_status;
            minish_command_free(&command);
            if (builtin_result.exit_requested) {
                exit_status = builtin_result.exit_status;
                break;
            }
            continue;
        }

        if (minish_run_command(command.argv, &command_status) != 0) {
            perror("minish: command execution");
            minish_command_free(&command);
            exit_status = EXIT_FAILURE;
            break;
        }
        exit_status = command_status;
        minish_command_free(&command);
    }

    free(line);
    return exit_status;
}
