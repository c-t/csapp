#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/numalab.h"

static void assert_successful_trials(const numalab_benchmark_result_t *result,
                                     size_t expected_trial_count)
{
    double sorted[NUMALAB_MAX_MEASURED_TRIALS];
    double minimum = result->trial_seconds[0];
    double maximum = result->trial_seconds[0];
    double expected_median;
    double expected_throughput;
    double throughput_error;
    size_t index;

    assert(result->trial_count == expected_trial_count);
    assert(result->median_seconds > 0.0);
    assert(result->throughput_bytes_per_second > 0.0);
    for (index = 0; index < result->trial_count; ++index) {
        double duration = result->trial_seconds[index];

        sorted[index] = duration;
        assert(duration > 0.0);
        if (duration < minimum) {
            minimum = duration;
        }
        if (duration > maximum) {
            maximum = duration;
        }
    }
    for (index = 1; index < result->trial_count; ++index) {
        double value = sorted[index];
        size_t position = index;

        while (position > 0 && sorted[position - 1] > value) {
            sorted[position] = sorted[position - 1];
            --position;
        }
        sorted[position] = value;
    }

    if (expected_trial_count % 2 == 0) {
        size_t middle = expected_trial_count / 2;

        expected_median =
            sorted[middle - 1] +
            (sorted[middle] - sorted[middle - 1]) / 2.0;
    } else {
        expected_median = sorted[expected_trial_count / 2];
    }
    assert(result->median_seconds >= minimum);
    assert(result->median_seconds <= maximum);
    assert(result->median_seconds == expected_median);
    expected_throughput =
        ((double)result->bytes_read_per_trial +
         (double)result->bytes_written_per_trial) /
        result->median_seconds;
    throughput_error = result->throughput_bytes_per_second -
                       expected_throughput;
    assert(throughput_error > -1.0 && throughput_error < 1.0);
}

static void test_repeated_benchmark(void)
{
    const size_t buffer_size = 64U * 1024U;
    unsigned char *memory = calloc(buffer_size, sizeof(*memory));
    numalab_buffer_t buffer = {
        .address = memory,
        .size = buffer_size,
        .mapped_size = buffer_size,
        .policy_applied = true,
        .touched = true};
    numalab_benchmark_result_t result = {.median_seconds = 42.0};
    numalab_error_t error;
    numalab_status_t status;

    assert(memory != NULL);

    status = numalab_buffer_benchmark(&buffer, 0, 3, 2, &result, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    assert(result.median_seconds == 0.0);

    buffer.placement_verified = true;
    buffer.placement_matches = false;
    status = numalab_buffer_benchmark(&buffer, 0, 3, 2, &result, &error);
    assert(status == NUMALAB_STATUS_PLACEMENT_MISMATCH);
    assert(error.error_code == EXDEV);

    buffer.placement_matches = true;
    status = numalab_buffer_benchmark(
        &buffer, (size_t)NUMALAB_MAX_WARMUP_TRIALS + 1, 3, 2, &result,
        &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    status = numalab_buffer_benchmark(&buffer, 0, 0, 2, &result, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    status = numalab_buffer_benchmark(
        &buffer, 0, (size_t)NUMALAB_MAX_MEASURED_TRIALS + 1, 2, &result,
        &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    status = numalab_buffer_benchmark(
        &buffer, 0, 3, (size_t)NUMALAB_MAX_WORKLOAD_ITERATIONS + 1, &result,
        &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);

    status = numalab_buffer_benchmark(&buffer, 1, 3, 2, &result, &error);
    assert(status == NUMALAB_STATUS_OK);
    assert(result.warmup_count == 1);
    assert(result.workload_iterations == 2);
    assert(result.working_set_size == buffer.size);
    assert(result.node_id == buffer.node_id);
    assert(result.placement_verified);
    assert(result.placement_matches);
    assert(result.bytes_read_per_trial == buffer_size * 2);
    assert(result.bytes_written_per_trial == buffer_size * 2);
    assert_successful_trials(&result, 3);

    status = numalab_buffer_benchmark(&buffer, 0, 2, 1, &result, &error);
    assert(status == NUMALAB_STATUS_OK);
    assert_successful_trials(&result, 2);
    free(memory);
}

int main(void)
{
    test_repeated_benchmark();
    puts("test_benchmark: PASS");
    return EXIT_SUCCESS;
}
