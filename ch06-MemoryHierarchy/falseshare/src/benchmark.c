#define _POSIX_C_SOURCE 200809L

#include "../include/falseshare.h"

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef falseshare_status_t (*counter_runner_fn)(
    size_t worker_count, uint64_t iterations, uint64_t *final_counts,
    falseshare_error_t *error);

static void set_error(falseshare_error_t *error, size_t worker_index,
                      int error_code)
{
    if (error != NULL) {
        error->worker_index = worker_index;
        error->error_code = error_code;
    }
}

static falseshare_status_t monotonic_now(struct timespec *timestamp,
                                         falseshare_error_t *error)
{
    if (clock_gettime(CLOCK_MONOTONIC, timestamp) != 0) {
        set_error(error, SIZE_MAX, errno);
        return FALSESHARE_STATUS_CLOCK_ERROR;
    }

    return FALSESHARE_STATUS_OK;
}

static bool elapsed_nanoseconds(const struct timespec *start,
                                const struct timespec *end,
                                uint64_t *elapsed)
{
    uint64_t seconds;
    int64_t nanoseconds;

    if (end->tv_sec < start->tv_sec) {
        return false;
    }
    seconds = (uint64_t)(end->tv_sec - start->tv_sec);
    nanoseconds = (int64_t)end->tv_nsec - (int64_t)start->tv_nsec;
    if (nanoseconds < 0) {
        if (seconds == 0) {
            return false;
        }
        --seconds;
        nanoseconds += INT64_C(1000000000);
    }
    if (seconds > (UINT64_MAX - (uint64_t)nanoseconds) /
                      UINT64_C(1000000000)) {
        return false;
    }

    *elapsed = seconds * UINT64_C(1000000000) + (uint64_t)nanoseconds;
    return true;
}

static falseshare_status_t time_workload(
    counter_runner_fn runner, size_t worker_count, uint64_t iterations,
    uint64_t *final_counts, uint64_t *elapsed_ns, falseshare_error_t *error)
{
    struct timespec start;
    struct timespec end;
    falseshare_status_t status;
    size_t index;

    status = monotonic_now(&start, error);
    if (status != FALSESHARE_STATUS_OK) {
        return status;
    }

    status = runner(worker_count, iterations, final_counts, error);
    if (status != FALSESHARE_STATUS_OK) {
        return status;
    }

    status = monotonic_now(&end, error);
    if (status != FALSESHARE_STATUS_OK) {
        return status;
    }
    if (!elapsed_nanoseconds(&start, &end, elapsed_ns)) {
        set_error(error, SIZE_MAX, EOVERFLOW);
        return FALSESHARE_STATUS_CLOCK_ERROR;
    }

    for (index = 0; index < worker_count; ++index) {
        if (final_counts[index] != iterations) {
            set_error(error, index, ERANGE);
            return FALSESHARE_STATUS_VALIDATION_ERROR;
        }
    }

    return FALSESHARE_STATUS_OK;
}

static int compare_uint64(const void *left, const void *right)
{
    const uint64_t left_value = *(const uint64_t *)left;
    const uint64_t right_value = *(const uint64_t *)right;

    return left_value < right_value ? -1 : left_value > right_value ? 1 : 0;
}

static uint64_t median(uint64_t *samples, size_t sample_count)
{
    qsort(samples, sample_count, sizeof(*samples), compare_uint64);
    if (sample_count % 2 != 0) {
        return samples[sample_count / 2];
    }

    return samples[sample_count / 2 - 1] +
           (samples[sample_count / 2] - samples[sample_count / 2 - 1]) / 2;
}

static falseshare_status_t warmup_workload(
    counter_runner_fn runner, size_t worker_count, uint64_t iterations,
    uint64_t *final_counts, falseshare_error_t *error)
{
    return runner(worker_count, iterations, final_counts, error);
}

falseshare_status_t falseshare_benchmark(
    size_t worker_count, uint64_t iterations,
    falseshare_benchmark_result_t *result, falseshare_error_t *error)
{
    uint64_t *final_counts;
    falseshare_benchmark_result_t measured;
    falseshare_status_t status;

    set_error(error, SIZE_MAX, 0);
    if (worker_count == 0 || iterations == 0 || result == NULL) {
        return FALSESHARE_STATUS_INVALID_ARGUMENT;
    }
    if (worker_count > SIZE_MAX / sizeof(*final_counts)) {
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }

    final_counts = malloc(worker_count * sizeof(*final_counts));
    if (final_counts == NULL) {
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }

    status = falseshare_run_packed(worker_count, iterations, final_counts,
                                   error);
    if (status != FALSESHARE_STATUS_OK) {
        goto cleanup;
    }
    status = falseshare_run_padded(worker_count, iterations, final_counts,
                                   error);
    if (status != FALSESHARE_STATUS_OK) {
        goto cleanup;
    }

    status = time_workload(falseshare_run_packed, worker_count, iterations,
                           final_counts, &measured.packed_elapsed_ns, error);
    if (status != FALSESHARE_STATUS_OK) {
        goto cleanup;
    }
    status = time_workload(falseshare_run_padded, worker_count, iterations,
                           final_counts, &measured.padded_elapsed_ns, error);
    if (status != FALSESHARE_STATUS_OK) {
        goto cleanup;
    }

    *result = measured;

cleanup:
    free(final_counts);
    return status;
}

falseshare_status_t falseshare_benchmark_scaling(
    const size_t *worker_counts, size_t worker_count_count,
    uint64_t iterations, size_t trial_count,
    falseshare_scaling_result_t *results, falseshare_error_t *error)
{
    falseshare_scaling_result_t *measured_results;
    uint64_t *final_counts;
    uint64_t *packed_samples;
    uint64_t *padded_samples;
    falseshare_status_t status = FALSESHARE_STATUS_OK;
    size_t config_index;
    size_t trial_index;
    size_t max_worker_count = 0;

    set_error(error, SIZE_MAX, 0);
    if (worker_counts == NULL || worker_count_count == 0 || iterations == 0 ||
        trial_count == 0 || results == NULL) {
        return FALSESHARE_STATUS_INVALID_ARGUMENT;
    }
    if (worker_count_count > SIZE_MAX / sizeof(*measured_results) ||
        trial_count > SIZE_MAX / sizeof(*packed_samples) ||
        trial_count > SIZE_MAX / sizeof(*padded_samples)) {
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }
    for (config_index = 0; config_index < worker_count_count; ++config_index) {
        if (worker_counts[config_index] == 0) {
            return FALSESHARE_STATUS_INVALID_ARGUMENT;
        }
        if (worker_counts[config_index] > max_worker_count) {
            max_worker_count = worker_counts[config_index];
        }
    }
    if (max_worker_count > SIZE_MAX / sizeof(*final_counts)) {
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }

    measured_results =
        malloc(worker_count_count * sizeof(*measured_results));
    packed_samples = malloc(trial_count * sizeof(*packed_samples));
    padded_samples = malloc(trial_count * sizeof(*padded_samples));
    final_counts = malloc(max_worker_count * sizeof(*final_counts));
    if (measured_results == NULL || packed_samples == NULL ||
        padded_samples == NULL || final_counts == NULL) {
        status = FALSESHARE_STATUS_OUT_OF_MEMORY;
        goto cleanup;
    }

    for (config_index = 0; config_index < worker_count_count; ++config_index) {
        size_t worker_count = worker_counts[config_index];

        measured_results[config_index].worker_count = worker_count;
        status = warmup_workload(falseshare_run_packed, worker_count,
                                 iterations, final_counts, error);
        if (status != FALSESHARE_STATUS_OK) {
            goto cleanup;
        }
        status = warmup_workload(falseshare_run_padded, worker_count,
                                 iterations, final_counts, error);
        if (status != FALSESHARE_STATUS_OK) {
            goto cleanup;
        }

        for (trial_index = 0; trial_index < trial_count; ++trial_index) {
            if (trial_index % 2 == 0) {
                status = time_workload(
                    falseshare_run_packed, worker_count, iterations,
                    final_counts, &packed_samples[trial_index], error);
                if (status == FALSESHARE_STATUS_OK) {
                    status = time_workload(
                        falseshare_run_padded, worker_count, iterations,
                        final_counts, &padded_samples[trial_index], error);
                }
            } else {
                status = time_workload(
                    falseshare_run_padded, worker_count, iterations,
                    final_counts, &padded_samples[trial_index], error);
                if (status == FALSESHARE_STATUS_OK) {
                    status = time_workload(
                        falseshare_run_packed, worker_count, iterations,
                        final_counts, &packed_samples[trial_index], error);
                }
            }
            if (status != FALSESHARE_STATUS_OK) {
                goto cleanup;
            }
        }

        measured_results[config_index].packed_median_ns =
            median(packed_samples, trial_count);
        measured_results[config_index].padded_median_ns =
            median(padded_samples, trial_count);
    }

    memcpy(results, measured_results,
           worker_count_count * sizeof(*measured_results));

cleanup:
    free(final_counts);
    free(padded_samples);
    free(packed_samples);
    free(measured_results);
    return status;
}
