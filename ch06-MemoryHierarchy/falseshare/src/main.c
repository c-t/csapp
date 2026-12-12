#include "../include/falseshare.h"

#include <stdio.h>
#include <stdlib.h>

enum { DEMO_WORKER_COUNT = 4 };

static int demo_worker(size_t worker_index, void *context)
{
    const size_t *worker_count = context;

    return worker_index < *worker_count ? 0 : 1;
}

int main(void)
{
    size_t worker_count = DEMO_WORKER_COUNT;
    falseshare_error_t error;
    falseshare_status_t status;

    status = falseshare_run_workers(worker_count, demo_worker,
                                    &worker_count, &error);
    if (status != FALSESHARE_STATUS_OK) {
        fprintf(stderr, "Unable to run workers: %s",
                falseshare_status_string(status));
        if (error.error_code != 0) {
            fprintf(stderr, " (worker %zu, code %d)", error.worker_index,
                    error.error_code);
        }
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }

    printf("FalseShare thread infrastructure\n"
           "Workers started, released together, and joined: %zu\n",
           worker_count);
    return EXIT_SUCCESS;
}
