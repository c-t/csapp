#ifndef MINISH_PARSER_H
#define MINISH_PARSER_H

#include <stddef.h>

typedef struct {
    size_t argc;
    char **argv;
} minish_command;

typedef enum {
    MINISH_PARSE_OK,
    MINISH_PARSE_EMPTY,
    MINISH_PARSE_UNMATCHED_SINGLE_QUOTE,
    MINISH_PARSE_UNMATCHED_DOUBLE_QUOTE,
    MINISH_PARSE_TRAILING_ESCAPE,
    MINISH_PARSE_OUT_OF_MEMORY,
    MINISH_PARSE_INVALID_ARGUMENT
} minish_parse_status;

/* Initialize command to {0} before parsing and free it before reusing it. */
minish_parse_status minish_parse_line(const char *line,
                                      minish_command *command);
const char *minish_parse_status_message(minish_parse_status status);
void minish_command_free(minish_command *command);

#endif
