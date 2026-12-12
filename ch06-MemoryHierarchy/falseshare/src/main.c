#include "../include/falseshare.h"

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

    status = falseshare_write_report(stdout, DEMO_ITERATIONS,
                                     DEMO_TRIAL_COUNT, analysis,
                                     DEMO_CONFIG_COUNT, &error);
    if (status != FALSESHARE_STATUS_OK) {
        fprintf(stderr, "Unable to write benchmark report: %s",
                falseshare_status_string(status));
        if (error.error_code != 0) {
            fprintf(stderr, " (code %d)", error.error_code);
        }
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
