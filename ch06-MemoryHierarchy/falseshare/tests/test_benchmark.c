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

    assert(falseshare_benchmark(0, 1, &result, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_benchmark(1, 0, &result, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_benchmark(1, 1, NULL, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_benchmark(SIZE_MAX, 1, &result, &error) ==
           FALSESHARE_STATUS_OUT_OF_MEMORY);
}

int main(void)
{
    test_benchmark_records_both_timings();
    test_invalid_arguments();
    puts("test_benchmark: PASS");
    return EXIT_SUCCESS;
}
