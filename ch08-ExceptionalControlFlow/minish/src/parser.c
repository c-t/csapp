#include "parser.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    QUOTE_NONE,
    QUOTE_SINGLE,
    QUOTE_DOUBLE
} quote_state;

static int append_character(char **word, size_t *length, size_t *capacity,
                            char character)
{
    size_t next_capacity;
    char *grown;

    if (*length == *capacity) {
        if (*capacity == 0) {
            next_capacity = 16;
        } else {
            if (*capacity > SIZE_MAX / 2) {
                return -1;
            }
            next_capacity = *capacity * 2;
        }

        grown = realloc(*word, next_capacity);
        if (grown == NULL) {
            return -1;
        }
        *word = grown;
        *capacity = next_capacity;
    }

    (*word)[(*length)++] = character;
    return 0;
}

static int append_argument(minish_command *command, size_t *argv_capacity,
                           const char *word, size_t word_length)
{
    size_t next_capacity;
    char **grown_argv;
    char *argument;

    if (command->argc > SIZE_MAX / sizeof(*command->argv) - 2) {
        return -1;
    }

    if (command->argc + 2 > *argv_capacity) {
        if (*argv_capacity == 0) {
            next_capacity = 8;
        } else {
            if (*argv_capacity > SIZE_MAX / 2) {
                return -1;
            }
            next_capacity = *argv_capacity * 2;
        }
        if (next_capacity < command->argc + 2) {
            next_capacity = command->argc + 2;
        }
        if (next_capacity > SIZE_MAX / sizeof(*command->argv)) {
            return -1;
        }

        grown_argv = realloc(command->argv,
                             next_capacity * sizeof(*command->argv));
        if (grown_argv == NULL) {
            return -1;
        }
        command->argv = grown_argv;
        *argv_capacity = next_capacity;
    }

    if (word_length == SIZE_MAX) {
        return -1;
    }
    argument = malloc(word_length + 1);
    if (argument == NULL) {
        return -1;
    }
    if (word_length > 0) {
        memcpy(argument, word, word_length);
    }
    argument[word_length] = '\0';

    command->argv[command->argc++] = argument;
    command->argv[command->argc] = NULL;
    return 0;
}

minish_parse_status minish_parse_line(const char *line,
                                      minish_command *command)
{
    quote_state quote = QUOTE_NONE;
    char *word = NULL;
    size_t word_length = 0;
    size_t word_capacity = 0;
    size_t argv_capacity = 0;
    size_t index;
    int word_started = 0;
    minish_parse_status status = MINISH_PARSE_OK;

    if (line == NULL || command == NULL) {
        return MINISH_PARSE_INVALID_ARGUMENT;
    }

    command->argc = 0;
    command->argv = NULL;

    for (index = 0; line[index] != '\0'; ++index) {
        char character = line[index];

        if (quote != QUOTE_SINGLE && character == '\\') {
            if (line[index + 1] == '\0') {
                status = MINISH_PARSE_TRAILING_ESCAPE;
                goto fail;
            }
            word_started = 1;
            if (append_character(&word, &word_length, &word_capacity,
                                line[++index]) != 0) {
                status = MINISH_PARSE_OUT_OF_MEMORY;
                goto fail;
            }
            continue;
        }

        if (quote == QUOTE_NONE) {
            if (character == '\'') {
                quote = QUOTE_SINGLE;
                word_started = 1;
            } else if (character == '"') {
                quote = QUOTE_DOUBLE;
                word_started = 1;
            } else if (character == ' ' || character == '\t') {
                if (word_started) {
                    if (append_argument(command, &argv_capacity, word,
                                        word_length) != 0) {
                        status = MINISH_PARSE_OUT_OF_MEMORY;
                        goto fail;
                    }
                    word_length = 0;
                    word_started = 0;
                }
            } else {
                word_started = 1;
                if (append_character(&word, &word_length, &word_capacity,
                                     character) != 0) {
                    status = MINISH_PARSE_OUT_OF_MEMORY;
                    goto fail;
                }
            }
        } else if (quote == QUOTE_SINGLE && character == '\'') {
            quote = QUOTE_NONE;
        } else if (quote == QUOTE_DOUBLE && character == '"') {
            quote = QUOTE_NONE;
        } else {
            if (append_character(&word, &word_length, &word_capacity,
                                 character) != 0) {
                status = MINISH_PARSE_OUT_OF_MEMORY;
                goto fail;
            }
        }
    }

    if (quote == QUOTE_SINGLE) {
        status = MINISH_PARSE_UNMATCHED_SINGLE_QUOTE;
        goto fail;
    }
    if (quote == QUOTE_DOUBLE) {
        status = MINISH_PARSE_UNMATCHED_DOUBLE_QUOTE;
        goto fail;
    }
    if (word_started &&
        append_argument(command, &argv_capacity, word, word_length) != 0) {
        status = MINISH_PARSE_OUT_OF_MEMORY;
        goto fail;
    }

    free(word);
    return command->argc == 0 ? MINISH_PARSE_EMPTY : MINISH_PARSE_OK;

fail:
    free(word);
    minish_command_free(command);
    return status;
}

const char *minish_parse_status_message(minish_parse_status status)
{
    switch (status) {
    case MINISH_PARSE_OK:
        return "success";
    case MINISH_PARSE_EMPTY:
        return "empty command";
    case MINISH_PARSE_UNMATCHED_SINGLE_QUOTE:
        return "unmatched single quote";
    case MINISH_PARSE_UNMATCHED_DOUBLE_QUOTE:
        return "unmatched double quote";
    case MINISH_PARSE_TRAILING_ESCAPE:
        return "trailing escape";
    case MINISH_PARSE_OUT_OF_MEMORY:
        return "out of memory";
    case MINISH_PARSE_INVALID_ARGUMENT:
        return "invalid argument";
    }
    return "unknown parser status";
}

void minish_command_free(minish_command *command)
{
    size_t index;

    if (command == NULL) {
        return;
    }
    for (index = 0; index < command->argc; ++index) {
        free(command->argv[index]);
    }
    free(command->argv);
    command->argc = 0;
    command->argv = NULL;
}
