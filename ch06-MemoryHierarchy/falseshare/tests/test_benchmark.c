#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/falseshare.h"

static void test_benchmark_records_both_timings(void)
{
    falseshare_benchmark_result_t result = {UINT64_MAX, UINT64_MAX};
    falseshare_error_t error;

    assert(falseshare_benchmark(2, UINT64_C(1000), &result, &error) ==
           FALSESHARE_STATUS_OK);
    assert(result.packed_elapsed_ns != UINT64_MAX);
    assert(result.padded_elapsed_ns != UINT64_MAX);
}

static void test_invalid_arguments(void)
{
    falseshare_benchmark_result_t result = {0, 0};
    falseshare_error_t error;
    size_t worker_counts[] = {1};
    falseshare_scaling_result_t scaling_results[1];

    assert(falseshare_benchmark(0, 1, &result, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_benchmark(1, 0, &result, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_benchmark(1, 1, NULL, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_benchmark(SIZE_MAX, 1, &result, &error) ==
           FALSESHARE_STATUS_OUT_OF_MEMORY);
    assert(falseshare_benchmark_scaling(NULL, 1, 1, 1, scaling_results,
                                        &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_benchmark_scaling(worker_counts, 0, 1, 1,
                                        scaling_results, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_benchmark_scaling(worker_counts, 1, 0, 1,
                                        scaling_results, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_benchmark_scaling(worker_counts, 1, 1, 0,
                                        scaling_results, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_benchmark_scaling(worker_counts, 1, 1, 1, NULL,
                                        &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    worker_counts[0] = 0;
    assert(falseshare_benchmark_scaling(worker_counts, 1, 1, 1,
                                        scaling_results, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    worker_counts[0] = SIZE_MAX;
    assert(falseshare_benchmark_scaling(worker_counts, 1, 1, 1,
                                        scaling_results, &error) ==
           FALSESHARE_STATUS_OUT_OF_MEMORY);
    worker_counts[0] = 1;
    assert(falseshare_benchmark_scaling(worker_counts, 1, 1, SIZE_MAX,
                                        scaling_results, &error) ==
           FALSESHARE_STATUS_OUT_OF_MEMORY);
    assert(falseshare_benchmark_scaling(worker_counts, SIZE_MAX, 1, 1,
                                        scaling_results, &error) ==
           FALSESHARE_STATUS_OUT_OF_MEMORY);
}

static void test_scaling_uses_repeated_trials(void)
{
    const size_t worker_counts[] = {1, 2};
    const size_t even_worker_counts[] = {1};
    falseshare_scaling_result_t results[2] = {
        {SIZE_MAX, UINT64_MAX, UINT64_MAX},
        {SIZE_MAX, UINT64_MAX, UINT64_MAX}};
    falseshare_scaling_result_t even_results[1] = {
        {SIZE_MAX, UINT64_MAX, UINT64_MAX}};
    falseshare_error_t error;

    assert(falseshare_benchmark_scaling(worker_counts, 2, UINT64_C(1000), 3,
                                        results, &error) ==
           FALSESHARE_STATUS_OK);
    assert(results[0].worker_count == worker_counts[0]);
    assert(results[1].worker_count == worker_counts[1]);
    assert(results[0].packed_median_ns != UINT64_MAX);
    assert(results[0].padded_median_ns != UINT64_MAX);
    assert(results[1].packed_median_ns != UINT64_MAX);
    assert(results[1].padded_median_ns != UINT64_MAX);

    assert(falseshare_benchmark_scaling(even_worker_counts, 1, 1000, 2,
                                        even_results, &error) ==
           FALSESHARE_STATUS_OK);
    assert(even_results[0].worker_count == even_worker_counts[0]);
    assert(even_results[0].packed_median_ns != UINT64_MAX);
    assert(even_results[0].padded_median_ns != UINT64_MAX);
}

int main(void)
{
    test_benchmark_records_both_timings();
    test_invalid_arguments();
    test_scaling_uses_repeated_trials();
    puts("test_benchmark: PASS");
    return EXIT_SUCCESS;
}
