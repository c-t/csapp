#include "../include/falseshare.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

enum { DEMO_WORKER_COUNT = 4 };
static const uint64_t DEMO_ITERATIONS = UINT64_C(100000);

int main(void)
{
    falseshare_benchmark_result_t result;
    falseshare_error_t error;
    falseshare_status_t status;

    status = falseshare_benchmark(DEMO_WORKER_COUNT, DEMO_ITERATIONS,
                                  &result, &error);
    if (status != FALSESHARE_STATUS_OK) {
        fprintf(stderr, "Unable to run benchmark: %s",
                falseshare_status_string(status));
        if (error.error_code != 0) {
            if (error.worker_index == SIZE_MAX) {
                fprintf(stderr, " (code %d)", error.error_code);
            } else {
                fprintf(stderr, " (worker %zu, code %d)", error.worker_index,
                        error.error_code);
            }
        }
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }

    printf("FalseShare benchmark (one warm-up, one measured run per layout)\n"
           "Workers: %d, increments per worker: %" PRIu64 "\n"
           "Packed elapsed: %" PRIu64 " ns\n"
           "Padded elapsed: %" PRIu64 " ns\n",
           DEMO_WORKER_COUNT, DEMO_ITERATIONS, result.packed_elapsed_ns,
           result.padded_elapsed_ns);

    return EXIT_SUCCESS;
}
