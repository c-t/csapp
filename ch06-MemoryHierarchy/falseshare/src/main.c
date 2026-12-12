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
    falseshare_analysis_result_t analysis[DEMO_CONFIG_COUNT];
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

    status = falseshare_analyze_scaling(results, DEMO_CONFIG_COUNT,
                                        DEMO_ITERATIONS, analysis, &error);
    if (status != FALSESHARE_STATUS_OK) {
        fprintf(stderr, "Unable to analyze benchmark: %s",
                falseshare_status_string(status));
        if (error.error_code != 0) {
            fprintf(stderr, " (code %d)", error.error_code);
        }
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }

    printf("FalseShare scaling analysis\n"
           "Increments per worker: %" PRIu64
           "; trials/layout/configuration: %d; medians in ns\n"
           "Throughput: M updates/s; speedup: padded vs packed; efficiency: "
           "vs single worker\n"
           "Workers | Packed ns | Padded ns | Packed M/s | Padded M/s | "
           "Padded speedup | Packed eff | Padded eff\n",
           DEMO_ITERATIONS, DEMO_TRIAL_COUNT);
    for (index = 0; index < DEMO_CONFIG_COUNT; ++index) {
        printf("%7zu | %9" PRIu64 " | %9" PRIu64 " | %11.3Lf | %10.3Lf | "
               "%14.3Lf | %10.1Lf%% | %10.1Lf%%\n",
               analysis[index].worker_count, analysis[index].packed_median_ns,
               analysis[index].padded_median_ns,
               analysis[index].packed_updates_per_second / 1000000.0L,
               analysis[index].padded_updates_per_second / 1000000.0L,
               analysis[index].padded_speedup,
               analysis[index].packed_scaling_efficiency * 100.0L,
               analysis[index].padded_scaling_efficiency * 100.0L);
    }

    return EXIT_SUCCESS;
}
