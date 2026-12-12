#ifndef MINISH_BUILTINS_H
#define MINISH_BUILTINS_H

#include <stdbool.h>

#include "parser.h"

typedef struct {
    bool handled;
    bool exit_requested;
    int command_status;
    int exit_status;
} minish_builtin_result;

int minish_run_builtin(const minish_command *command, int last_status,
                       minish_builtin_result *result);

#endif
