#ifndef MINISH_EXECUTOR_H
#define MINISH_EXECUTOR_H

/* Returns 0 when waited; command_status is the exit code or 128 + signal. */
int minish_run_command(char *const argv[], int *command_status);

#endif
