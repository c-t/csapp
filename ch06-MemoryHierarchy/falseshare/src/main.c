#include "../include/falseshare.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

enum { DEMO_WORKER_COUNT = 4 };
static const uint64_t DEMO_ITERATIONS = UINT64_C(100000);

int main(void)
{
    uint64_t final_counts[DEMO_WORKER_COUNT];
    falseshare_error_t error;
    falseshare_status_t status;
    size_t index;

    status = falseshare_run_packed(DEMO_WORKER_COUNT, DEMO_ITERATIONS,
                                   final_counts, &error);
    if (status != FALSESHARE_STATUS_OK) {
        fprintf(stderr, "Unable to run packed workload: %s",
                falseshare_status_string(status));
        if (error.error_code != 0) {
            fprintf(stderr, " (worker %zu, code %d)", error.worker_index,
                    error.error_code);
        }
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }

    printf("FalseShare packed counter workload\n"
           "Workers: %d, increments per worker: %" PRIu64 "\n",
           DEMO_WORKER_COUNT, DEMO_ITERATIONS);
    for (index = 0; index < DEMO_WORKER_COUNT; ++index) {
        printf("Worker %zu final count: %" PRIu64 "\n", index,
               final_counts[index]);
    }

    return EXIT_SUCCESS;
}
