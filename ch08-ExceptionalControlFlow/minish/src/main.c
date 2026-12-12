#define _POSIX_C_SOURCE 200809L

#include "builtins.h"
#include "executor.h"
#include "minish.h"
#include "parser.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int print_cli_help(FILE *stream, const char *program_name)
{
    if (fprintf(stream,
                "minish v%s\n"
                "Usage: %s [--help | --version]\n\n"
                "With no options, read commands from standard input.\n"
                "Use the built-in 'help' for command syntax and shell limits.\n"
                "Use 'exit' or Ctrl-D to leave the shell.\n",
                MINISH_VERSION, program_name) < 0 ||
        ferror(stream) || fflush(stream) != 0 || ferror(stream)) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

static int print_version(FILE *stream)
{
    if (fprintf(stream, "minish v%s\n", MINISH_VERSION) < 0 ||
        ferror(stream) || fflush(stream) != 0 || ferror(stream)) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

static int run_shell(void)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int interactive = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
    int exit_status = EXIT_SUCCESS;

    if (interactive &&
        puts("minish v1.0: type help for usage; use exit or Ctrl-D.")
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

int main(int argc, char **argv)
{
    if (argc == 1) {
        return run_shell();
    }
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        return print_cli_help(stdout, argv[0]);
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        return print_version(stdout);
    }

    if (argc == 2) {
        (void)fprintf(stderr, "%s: unknown option: %s\n", argv[0], argv[1]);
    } else {
        (void)fprintf(stderr, "%s: unexpected arguments\n", argv[0]);
    }
    (void)print_cli_help(stderr, argv[0]);
    return EXIT_FAILURE;
}
