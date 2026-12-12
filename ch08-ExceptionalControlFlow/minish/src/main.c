#define _POSIX_C_SOURCE 200809L

#include "parser.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static int print_escaped_argument(const char *argument)
{
    const unsigned char *character;

    if (fputc('"', stdout) == EOF) {
        return -1;
    }
    for (character = (const unsigned char *)argument; *character != '\0';
         ++character) {
        switch (*character) {
        case '\\':
            if (fputs("\\\\", stdout) == EOF) {
                return -1;
            }
            break;
        case '"':
            if (fputs("\\\"", stdout) == EOF) {
                return -1;
            }
            break;
        case '\t':
            if (fputs("\\t", stdout) == EOF) {
                return -1;
            }
            break;
        case '\r':
            if (fputs("\\r", stdout) == EOF) {
                return -1;
            }
            break;
        default:
            if (*character < 0x20 || *character == 0x7f) {
                if (fprintf(stdout, "\\x%02x", *character) < 0) {
                    return -1;
                }
            } else if (fputc(*character, stdout) == EOF) {
                return -1;
            }
            break;
        }
    }
    return fputc('"', stdout) == EOF ? -1 : 0;
}

static int print_command(const minish_command *command)
{
    size_t index;

    if (printf("parsed %zu argument(s):\n", command->argc) < 0) {
        return -1;
    }
    for (index = 0; index < command->argc; ++index) {
        if (printf("  argv[%zu] = ", index) < 0 ||
            print_escaped_argument(command->argv[index]) != 0 ||
            fputc('\n', stdout) == EOF) {
            return -1;
        }
    }
    return fflush(stdout) == EOF ? -1 : 0;
}

int main(void)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int interactive = isatty(STDIN_FILENO);
    int exit_status = EXIT_SUCCESS;

    if (interactive) {
        puts("minish Phase 1 parser only; commands are not executed.");
    }

    for (;;) {
        minish_command command = {0, NULL};
        minish_parse_status parse_status;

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
            continue;
        }

        if (print_command(&command) != 0) {
            perror("minish: output");
            minish_command_free(&command);
            exit_status = EXIT_FAILURE;
            break;
        }
        minish_command_free(&command);
    }

    free(line);
    return exit_status;
}
