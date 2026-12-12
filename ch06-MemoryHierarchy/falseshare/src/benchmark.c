#define _POSIX_C_SOURCE 200809L

#include "../include/falseshare.h"

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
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
