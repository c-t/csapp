#ifndef FALSESHARE_H
#define FALSESHARE_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define FALSESHARE_VERSION "1.0"
#define FALSESHARE_CACHE_LINE_SIZE 64U

typedef enum {
    FALSESHARE_STATUS_OK = 0,
    FALSESHARE_STATUS_INVALID_ARGUMENT,
    FALSESHARE_STATUS_OUT_OF_MEMORY,
    FALSESHARE_STATUS_THREAD_ERROR,
    FALSESHARE_STATUS_WORKER_ERROR,
    FALSESHARE_STATUS_CLOCK_ERROR,
    FALSESHARE_STATUS_VALIDATION_ERROR,
    FALSESHARE_STATUS_ANALYSIS_ERROR,
    FALSESHARE_STATUS_REPORT_ERROR
} falseshare_status_t;

typedef struct {
    size_t worker_index;
    /* A system error code, worker status, or validation error code. */
    int error_code;
} falseshare_error_t;

typedef struct {
    /* Wall-clock duration of each complete workload invocation. */
    uint64_t packed_elapsed_ns;
    uint64_t padded_elapsed_ns;
} falseshare_benchmark_result_t;

typedef struct {
    size_t worker_count;
    uint64_t packed_median_ns;
    uint64_t padded_median_ns;
} falseshare_scaling_result_t;

typedef struct {
    size_t worker_count;
    uint64_t packed_median_ns;
    uint64_t padded_median_ns;
    long double packed_updates_per_second;
    long double padded_updates_per_second;
    long double padded_speedup;
    long double packed_scaling_efficiency;
    long double padded_scaling_efficiency;
} falseshare_analysis_result_t;

typedef int (*falseshare_worker_fn)(size_t worker_index, void *context);

falseshare_status_t falseshare_run_workers(size_t worker_count,
                                           falseshare_worker_fn worker,
                                           void *context,
                                           falseshare_error_t *error);
/* Both counter workloads require final_counts to hold worker_count values. */
falseshare_status_t falseshare_run_packed(size_t worker_count,
                                          uint64_t iterations,
                                          uint64_t *final_counts,
                                          falseshare_error_t *error);
falseshare_status_t falseshare_run_padded(size_t worker_count,
                                          uint64_t iterations,
                                          uint64_t *final_counts,
                                          falseshare_error_t *error);
/* Requires positive worker_count and iterations; result changes on success. */
falseshare_status_t falseshare_benchmark(size_t worker_count,
                                         uint64_t iterations,
                                         falseshare_benchmark_result_t *result,
                                         falseshare_error_t *error);
/* results must hold worker_count_count entries and are updated on success. */
falseshare_status_t falseshare_benchmark_scaling(
    const size_t *worker_counts, size_t worker_count_count,
    uint64_t iterations, size_t trial_count,
    falseshare_scaling_result_t *results, falseshare_error_t *error);
/* measurements and results must each hold result_count entries. */
falseshare_status_t falseshare_analyze_scaling(
    const falseshare_scaling_result_t *measurements, size_t result_count,
    uint64_t iterations, falseshare_analysis_result_t *results,
    falseshare_error_t *error);
/* Writes and flushes a human-readable report to output. */
falseshare_status_t falseshare_write_report(
    FILE *output, uint64_t iterations, size_t trial_count,
    const falseshare_analysis_result_t *results, size_t result_count,
    falseshare_error_t *error);
const char *falseshare_status_string(falseshare_status_t status);

#endif
