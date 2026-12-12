#include "../include/falseshare.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

enum { DEMO_CONFIG_COUNT = 3, DEMO_TRIAL_COUNT = 5 };
static const size_t DEMO_WORKER_COUNTS[DEMO_CONFIG_COUNT] = {1, 2, 4};
static const uint64_t DEMO_ITERATIONS = UINT64_C(100000);

int main(void)
{
    falseshare_scaling_result_t results[DEMO_CONFIG_COUNT];
    falseshare_error_t error;
    falseshare_status_t status;
    size_t index;

    status = falseshare_benchmark_scaling(
        DEMO_WORKER_COUNTS, DEMO_CONFIG_COUNT, DEMO_ITERATIONS,
        DEMO_TRIAL_COUNT, results, &error);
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

    printf("FalseShare scaling benchmark\n"
           "Increments per worker: %" PRIu64
           "; trials per layout/configuration: %d; statistic: median ns\n"
           "Worker count | Packed median | Padded median\n",
           DEMO_ITERATIONS, DEMO_TRIAL_COUNT);
    for (index = 0; index < DEMO_CONFIG_COUNT; ++index) {
        printf("%12zu | %13" PRIu64 " | %13" PRIu64 "\n",
               results[index].worker_count, results[index].packed_median_ns,
               results[index].padded_median_ns);
    }

    return EXIT_SUCCESS;
}
