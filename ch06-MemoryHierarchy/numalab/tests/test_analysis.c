#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/numalab.h"

static numalab_benchmark_result_t make_result(unsigned int node_id,
                                               double median_seconds,
                                               double throughput)
{
    numalab_benchmark_result_t result = {
        .warmup_count = 2,
        .trial_count = 5,
        .workload_iterations = 3,
        .working_set_size = 1024,
        .node_id = node_id,
        .placement_verified = true,
        .placement_matches = true,
        .bytes_read_per_trial = UINT64_C(3072),
        .bytes_written_per_trial = UINT64_C(3072),
        .median_seconds = median_seconds,
        .throughput_bytes_per_second = throughput};

    return result;
}

static void test_comparison_math(void)
{
    numalab_benchmark_result_t local = make_result(2, 0.125, 49152.0);
    numalab_benchmark_result_t remote = make_result(7, 0.25, 24576.0);
    numalab_comparison_t comparison;
    numalab_error_t error;
    numalab_status_t status;

    status =
        numalab_compare_local_remote(2, &local, &remote, &comparison, &error);
    assert(status == NUMALAB_STATUS_OK);
    assert(comparison.source_node_id == 2);
    assert(comparison.local_node_id == 2);
    assert(comparison.remote_node_id == 7);
    assert(comparison.remote_to_local_throughput_ratio == 0.5);
    assert(comparison.remote_throughput_change_percent == -50.0);
    assert(!comparison.remote_throughput_higher);

    remote = make_result(7, 0.0625, 98304.0);
    status =
        numalab_compare_local_remote(2, &local, &remote, &comparison, &error);
    assert(status == NUMALAB_STATUS_OK);
    assert(comparison.remote_to_local_throughput_ratio == 2.0);
    assert(comparison.remote_throughput_change_percent == 100.0);
    assert(comparison.remote_throughput_higher);
}

static void test_comparison_rejects_invalid_results(void)
{
    numalab_benchmark_result_t local = make_result(2, 0.125, 49152.0);
    numalab_benchmark_result_t remote = make_result(7, 0.25, 24576.0);
    numalab_comparison_t comparison = {.remote_to_local_throughput_ratio = 9};
    numalab_error_t error;
    numalab_status_t status;

    remote.working_set_size++;
    status =
        numalab_compare_local_remote(2, &local, &remote, &comparison, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    assert(comparison.remote_to_local_throughput_ratio == 0.0);

    remote = make_result(2, 0.25, 24576.0);
    status =
        numalab_compare_local_remote(2, &local, &remote, &comparison, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);

    remote = make_result(7, 0.25, 24576.0);
    remote.placement_matches = false;
    status =
        numalab_compare_local_remote(2, &local, &remote, &comparison, &error);
    assert(status == NUMALAB_STATUS_PLACEMENT_MISMATCH);
    assert(error.error_code == EXDEV);

    remote = make_result(7, 0.25, 24576.0);
    remote.placement_verified = false;
    status =
        numalab_compare_local_remote(2, &local, &remote, &comparison, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);

    remote = make_result(7, 0.25, 24576.0);
    remote.trial_count++;
    status =
        numalab_compare_local_remote(2, &local, &remote, &comparison, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);

    remote = make_result(7, 0.25, 0.0);
    status =
        numalab_compare_local_remote(2, &local, &remote, &comparison, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
}

int main(void)
{
    test_comparison_math();
    test_comparison_rejects_invalid_results();
    puts("test_analysis: PASS");
    return EXIT_SUCCESS;
}
