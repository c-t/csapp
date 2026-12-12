#include "../include/falseshare.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void set_error(falseshare_error_t *error, int error_code)
{
    if (error != NULL) {
        error->worker_index = SIZE_MAX;
        error->error_code = error_code;
    }
}

falseshare_status_t falseshare_analyze_scaling(
    const falseshare_scaling_result_t *measurements, size_t result_count,
    uint64_t iterations, falseshare_analysis_result_t *results,
    falseshare_error_t *error)
{
    falseshare_analysis_result_t *analysis;
    size_t baseline_index = SIZE_MAX;
    size_t index;

    set_error(error, 0);
    if (measurements == NULL || result_count == 0 || iterations == 0 ||
        results == NULL) {
        return FALSESHARE_STATUS_INVALID_ARGUMENT;
    }
    if (result_count > SIZE_MAX / sizeof(*analysis)) {
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }

    for (index = 0; index < result_count; ++index) {
        if (measurements[index].worker_count == 0) {
            return FALSESHARE_STATUS_INVALID_ARGUMENT;
        }
        if (measurements[index].worker_count == 1 &&
            baseline_index == SIZE_MAX) {
            baseline_index = index;
        }
        if (measurements[index].packed_median_ns == 0 ||
            measurements[index].padded_median_ns == 0) {
            set_error(error, ERANGE);
            return FALSESHARE_STATUS_ANALYSIS_ERROR;
        }
    }
    if (baseline_index == SIZE_MAX) {
        return FALSESHARE_STATUS_INVALID_ARGUMENT;
    }

    analysis = malloc(result_count * sizeof(*analysis));
    if (analysis == NULL) {
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }

    for (index = 0; index < result_count; ++index) {
        const falseshare_scaling_result_t *measurement = &measurements[index];
        long double total_updates =
            (long double)measurement->worker_count * (long double)iterations;
        long double packed_time = (long double)measurement->packed_median_ns;
        long double padded_time = (long double)measurement->padded_median_ns;
        long double baseline_packed_time =
            (long double)measurements[baseline_index].packed_median_ns;
        long double baseline_padded_time =
            (long double)measurements[baseline_index].padded_median_ns;

        analysis[index].worker_count = measurement->worker_count;
        analysis[index].packed_median_ns = measurement->packed_median_ns;
        analysis[index].padded_median_ns = measurement->padded_median_ns;
        analysis[index].packed_updates_per_second =
            total_updates * 1000000000.0L / packed_time;
        analysis[index].padded_updates_per_second =
            total_updates * 1000000000.0L / padded_time;
        analysis[index].padded_speedup = packed_time / padded_time;
        analysis[index].packed_scaling_efficiency =
            baseline_packed_time / packed_time;
        analysis[index].padded_scaling_efficiency =
            baseline_padded_time / padded_time;
    }

    memcpy(results, analysis, result_count * sizeof(*analysis));
    free(analysis);
    return FALSESHARE_STATUS_OK;
}
