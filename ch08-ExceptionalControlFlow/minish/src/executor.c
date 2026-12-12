#define _POSIX_C_SOURCE 200809L

#include "executor.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static int report_child_status(pid_t child, int wait_status,
                               int *command_status)
{
    if (WIFEXITED(wait_status)) {
        *command_status = WEXITSTATUS(wait_status);
        if (fprintf(stderr, "minish: child %ld exited with status %d\n",
                    (long)child, *command_status) < 0) {
            if (errno == 0) {
                errno = EIO;
            }
            return -1;
        }
    } else if (WIFSIGNALED(wait_status)) {
        int signal_number = WTERMSIG(wait_status);

        *command_status = 128 + signal_number;
        if (fprintf(stderr, "minish: child %ld terminated by signal %d\n",
                    (long)child, signal_number) < 0) {
            if (errno == 0) {
                errno = EIO;
            }
            return -1;
        }
    } else {
        errno = ECHILD;
        return -1;
    }

    if (fflush(stderr) == EOF) {
        if (errno == 0) {
            errno = EIO;
        }
        return -1;
    }
    return 0;
}

int minish_run_command(char *const argv[], int *command_status)
{
    pid_t child;
    pid_t waited_child;
    int wait_status;

    if (argv == NULL || argv[0] == NULL || command_status == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (fflush(NULL) == EOF) {
        if (errno == 0) {
            errno = EIO;
        }
        return -1;
    }

    child = fork();
    if (child < 0) {
        return -1;
    }
    if (child == 0) {
        int exec_error;

        execvp(argv[0], argv);
        exec_error = errno;
        fprintf(stderr, "minish: %s: %s\n", argv[0], strerror(exec_error));
        fflush(stderr);
        _exit(exec_error == ENOENT ? 127 : 126);
    }

    do {
        waited_child = waitpid(child, &wait_status, 0);
    } while (waited_child < 0 && errno == EINTR);
    if (waited_child < 0) {
        return -1;
    }

    return report_child_status(child, wait_status, command_status);
}
