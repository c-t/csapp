#define _POSIX_C_SOURCE 200809L

#include "../include/numalab.h"

#include <errno.h>
#include <stdlib.h>
#include <time.h>

static numalab_status_t fail(numalab_status_t status, numalab_error_t *error,
                             int error_code)
{
    if (error != NULL) {
        error->error_code = error_code;
    }
    return status;
}

static int compare_double(const void *left, const void *right)
{
    double left_value = *(const double *)left;
    double right_value = *(const double *)right;

    return left_value < right_value ? -1 : left_value > right_value ? 1 : 0;
}

static numalab_status_t elapsed_seconds(const struct timespec *start,
                                        const struct timespec *end,
                                        double *elapsed,
                                        numalab_error_t *error)
{
    long double nanoseconds =
        ((long double)end->tv_sec - (long double)start->tv_sec) * 1000000000.0L
        + (long double)end->tv_nsec - (long double)start->tv_nsec;

    if (nanoseconds <= 0.0L) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, ERANGE);
    }
    *elapsed = (double)(nanoseconds / 1000000000.0L);
    if (*elapsed <= 0.0) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, ERANGE);
    }
    return NUMALAB_STATUS_OK;
}

numalab_status_t numalab_buffer_benchmark(
    numalab_buffer_t *buffer, size_t warmup_count, size_t trial_count,
    size_t workload_iterations, numalab_benchmark_result_t *result,
    numalab_error_t *error)
{
    numalab_benchmark_result_t measured = {0};
    numalab_workload_result_t workload_result;
    double sorted_trials[NUMALAB_MAX_MEASURED_TRIALS];
    size_t index;
    numalab_status_t status;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (result != NULL) {
        *result = (numalab_benchmark_result_t){0};
    }
    if (buffer == NULL || result == NULL ||
        warmup_count > NUMALAB_MAX_WARMUP_TRIALS || trial_count == 0 ||
        trial_count > NUMALAB_MAX_MEASURED_TRIALS ||
        workload_iterations == 0 ||
        workload_iterations > NUMALAB_MAX_WORKLOAD_ITERATIONS) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }
    if (!buffer->placement_verified) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }
    if (!buffer->placement_matches) {
        return fail(NUMALAB_STATUS_PLACEMENT_MISMATCH, error, EXDEV);
    }

    for (index = 0; index < warmup_count; ++index) {
        status = numalab_buffer_run_streaming_workload(
            buffer, workload_iterations, &workload_result, error);
        if (status != NUMALAB_STATUS_OK) {
            return status;
        }
    }

    measured.warmup_count = warmup_count;
    measured.trial_count = trial_count;
    measured.workload_iterations = workload_iterations;
    measured.working_set_size = buffer->size;
    measured.node_id = buffer->node_id;
    measured.placement_verified = buffer->placement_verified;
    measured.placement_matches = buffer->placement_matches;
    for (index = 0; index < trial_count; ++index) {
        struct timespec start;
        struct timespec end;
        double duration;

        errno = 0;
        if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
            return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, errno);
        }
        status = numalab_buffer_run_streaming_workload(
            buffer, workload_iterations, &workload_result, error);
        if (status != NUMALAB_STATUS_OK) {
            return status;
        }
        errno = 0;
        if (clock_gettime(CLOCK_MONOTONIC, &end) != 0) {
            return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, errno);
        }
        status = elapsed_seconds(&start, &end, &duration, error);
        if (status != NUMALAB_STATUS_OK) {
            return status;
        }

        measured.trial_seconds[index] = duration;
        measured.bytes_read_per_trial = workload_result.bytes_read;
        measured.bytes_written_per_trial = workload_result.bytes_written;
        measured.checksum = workload_result.checksum;
    }

    for (index = 0; index < trial_count; ++index) {
        sorted_trials[index] = measured.trial_seconds[index];
    }
    qsort(sorted_trials, trial_count, sizeof(*sorted_trials), compare_double);
    if (trial_count % 2 == 0) {
        size_t middle = trial_count / 2;

        measured.median_seconds =
            sorted_trials[middle - 1] +
            (sorted_trials[middle] - sorted_trials[middle - 1]) / 2.0;
    } else {
        measured.median_seconds = sorted_trials[trial_count / 2];
    }

    measured.throughput_bytes_per_second =
        ((double)measured.bytes_read_per_trial +
         (double)measured.bytes_written_per_trial) /
        measured.median_seconds;
    *result = measured;
    return NUMALAB_STATUS_OK;
}
