#include "../include/numalab.h"

#include <errno.h>
#include <float.h>

static numalab_status_t fail(numalab_status_t status, numalab_error_t *error,
                             int error_code)
{
    if (error != NULL) {
        error->error_code = error_code;
    }
    return status;
}

static bool positive_finite(double value)
{
    return value > 0.0 && value <= DBL_MAX;
}

static bool result_metrics_are_valid(
    const numalab_benchmark_result_t *result)
{
    uint64_t expected_bytes;
    double expected_throughput;

    if (result->working_set_size == 0 ||
        result->working_set_size > NUMALAB_MAX_BUFFER_SIZE ||
        result->workload_iterations == 0 ||
        result->workload_iterations > NUMALAB_MAX_WORKLOAD_ITERATIONS ||
        result->warmup_count > NUMALAB_MAX_WARMUP_TRIALS ||
        result->trial_count == 0 ||
        result->trial_count > NUMALAB_MAX_MEASURED_TRIALS ||
        !positive_finite(result->median_seconds) ||
        !positive_finite(result->throughput_bytes_per_second)) {
        return false;
    }

    expected_bytes = (uint64_t)result->working_set_size *
                     (uint64_t)result->workload_iterations;
    if (result->bytes_read_per_trial != expected_bytes ||
        result->bytes_written_per_trial != expected_bytes) {
        return false;
    }
    expected_throughput =
        ((double)result->bytes_read_per_trial +
         (double)result->bytes_written_per_trial) /
        result->median_seconds;
    return result->throughput_bytes_per_second == expected_throughput;
}

static bool results_have_same_workload(
    const numalab_benchmark_result_t *local,
    const numalab_benchmark_result_t *remote)
{
    return local->warmup_count == remote->warmup_count &&
           local->trial_count == remote->trial_count &&
           local->workload_iterations == remote->workload_iterations &&
           local->working_set_size == remote->working_set_size &&
           local->bytes_read_per_trial == remote->bytes_read_per_trial &&
           local->bytes_written_per_trial == remote->bytes_written_per_trial;
}

numalab_status_t numalab_compare_local_remote(
    unsigned int source_node_id, const numalab_benchmark_result_t *local,
    const numalab_benchmark_result_t *remote,
    numalab_comparison_t *comparison, numalab_error_t *error)
{
    numalab_comparison_t measured = {0};
    long double throughput_ratio;
    long double throughput_change_percent;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (comparison != NULL) {
        *comparison = (numalab_comparison_t){0};
    }
    if (local == NULL || remote == NULL || comparison == NULL ||
        local == remote) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }
    if (!local->placement_verified || !remote->placement_verified) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }
    if (!local->placement_matches || !remote->placement_matches) {
        return fail(NUMALAB_STATUS_PLACEMENT_MISMATCH, error, EXDEV);
    }
    if (local->node_id != source_node_id ||
        remote->node_id == source_node_id ||
        remote->node_id == local->node_id ||
        !result_metrics_are_valid(local) ||
        !result_metrics_are_valid(remote) ||
        !results_have_same_workload(local, remote)) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }

    throughput_ratio =
        (long double)remote->throughput_bytes_per_second /
        (long double)local->throughput_bytes_per_second;
    throughput_change_percent = (throughput_ratio - 1.0L) * 100.0L;
    if (throughput_ratio < (long double)DBL_MIN ||
        throughput_ratio > (long double)DBL_MAX ||
        throughput_change_percent < -(long double)DBL_MAX ||
        throughput_change_percent > (long double)DBL_MAX) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, ERANGE);
    }

    measured.source_node_id = source_node_id;
    measured.local_node_id = local->node_id;
    measured.remote_node_id = remote->node_id;
    measured.local_median_seconds = local->median_seconds;
    measured.remote_median_seconds = remote->median_seconds;
    measured.local_throughput_bytes_per_second =
        local->throughput_bytes_per_second;
    measured.remote_throughput_bytes_per_second =
        remote->throughput_bytes_per_second;
    measured.remote_to_local_throughput_ratio = (double)throughput_ratio;
    measured.remote_throughput_change_percent =
        (double)throughput_change_percent;
    measured.remote_throughput_higher = throughput_ratio > 1.0L;
    *comparison = measured;
    return NUMALAB_STATUS_OK;
}
