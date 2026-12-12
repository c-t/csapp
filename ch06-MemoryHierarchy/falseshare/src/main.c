#include "../include/falseshare.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

enum { DEMO_WORKER_COUNT = 4 };
static const uint64_t DEMO_ITERATIONS = UINT64_C(100000);

int main(void)
{
    uint64_t packed_counts[DEMO_WORKER_COUNT];
    uint64_t padded_counts[DEMO_WORKER_COUNT];
    falseshare_error_t error;
    falseshare_status_t status;
    size_t index;

    status = falseshare_run_packed(DEMO_WORKER_COUNT, DEMO_ITERATIONS,
                                   packed_counts, &error);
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
    status = falseshare_run_padded(DEMO_WORKER_COUNT, DEMO_ITERATIONS,
                                   padded_counts, &error);
    if (status != FALSESHARE_STATUS_OK) {
        fprintf(stderr, "Unable to run padded workload: %s",
                falseshare_status_string(status));
        if (error.error_code != 0) {
            fprintf(stderr, " (worker %zu, code %d)", error.worker_index,
                    error.error_code);
        }
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }

    printf("FalseShare counter workloads\n"
           "Workers: %d, increments per worker: %" PRIu64 "\n",
           DEMO_WORKER_COUNT, DEMO_ITERATIONS);
    for (index = 0; index < DEMO_WORKER_COUNT; ++index) {
        printf("Worker %zu packed: %" PRIu64 ", padded: %" PRIu64 "\n",
               index, packed_counts[index], padded_counts[index]);
    }

    return EXIT_SUCCESS;
}
