#include "../include/falseshare.h"

#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static void set_error(falseshare_error_t *error, int error_code)
{
    if (error != NULL) {
        error->worker_index = SIZE_MAX;
        error->error_code = error_code;
    }
}

falseshare_status_t falseshare_write_report(
    FILE *output, uint64_t iterations, size_t trial_count,
    const falseshare_analysis_result_t *results, size_t result_count,
    falseshare_error_t *error)
{
    size_t index;
    bool has_single_worker_baseline = false;

    set_error(error, 0);
    if (output == NULL || iterations == 0 || trial_count == 0 ||
        results == NULL || result_count == 0 ||
        result_count > SIZE_MAX / sizeof(*results)) {
        return FALSESHARE_STATUS_INVALID_ARGUMENT;
    }
    for (index = 0; index < result_count; ++index) {
        if (results[index].worker_count == 0 ||
            results[index].packed_median_ns == 0 ||
            results[index].padded_median_ns == 0) {
            return FALSESHARE_STATUS_INVALID_ARGUMENT;
        }
        if (results[index].worker_count == 1) {
            has_single_worker_baseline = true;
        }
    }
    if (!has_single_worker_baseline) {
        return FALSESHARE_STATUS_INVALID_ARGUMENT;
    }

    errno = 0;
    if (fprintf(output,
                "FalseShare Comparative Benchmark Report\n"
                "========================================\n"
                "Workers tested:") < 0) {
        goto output_error;
    }
    for (index = 0; index < result_count; ++index) {
        if (fprintf(output, " %zu", results[index].worker_count) < 0) {
            goto output_error;
        }
    }
    if (fprintf(output,
                "\nIncrements per worker: %" PRIu64 "\n"
                "Measured trials per layout/configuration: %zu\n"
                "Warm-ups per layout/configuration: 1\n"
                "Counter layout assumption: %u-byte cache line\n\n"
                "Results (median elapsed time; throughput in M updates/s)\n"
                "Workers | Packed ns | Padded ns | Packed M/s | Padded M/s | "
                "Padded speedup | Packed efficiency | Padded efficiency\n",
                iterations, trial_count, FALSESHARE_CACHE_LINE_SIZE) < 0) {
        goto output_error;
    }

    for (index = 0; index < result_count; ++index) {
        const falseshare_analysis_result_t *result = &results[index];

        if (fprintf(output,
                    "%7zu | %9" PRIu64 " | %9" PRIu64 " | %11.3Lf | "
                    "%10.3Lf | %14.3Lf | %17.1Lf%% | %17.1Lf%%\n",
                    result->worker_count, result->packed_median_ns,
                    result->padded_median_ns,
                    result->packed_updates_per_second / 1000000.0L,
                    result->padded_updates_per_second / 1000000.0L,
                    result->padded_speedup,
                    result->packed_scaling_efficiency * 100.0L,
                    result->padded_scaling_efficiency * 100.0L) < 0) {
            goto output_error;
        }
    }

    if (fprintf(output,
                "\nInterpretation\n"
                "- Padded speedup = packed median / padded median; values "
                "above 1 favor padding.\n"
                "- Scaling efficiency is relative to the single-worker "
                "throughput for the same layout.\n"
                "- Efficiency may exceed 100%%; observed values are not "
                "capped or treated as guarantees.\n\n"
                "Measurement notes\n"
                "- Timing includes counter allocation, thread creation, "
                "work, joins, and cleanup.\n"
                "- The %u-byte cache-line size is an experiment assumption, "
                "not hardware detection.\n"
                "- Results vary with scheduling, cache topology, system load, "
                "and compiler settings.\n",
                FALSESHARE_CACHE_LINE_SIZE) < 0) {
        goto output_error;
    }
    if (fflush(output) != 0) {
        goto output_error;
    }

    return FALSESHARE_STATUS_OK;

output_error:
    set_error(error, errno != 0 ? errno : EIO);
    return FALSESHARE_STATUS_REPORT_ERROR;
}
