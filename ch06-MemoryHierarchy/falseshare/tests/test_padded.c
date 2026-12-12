#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/falseshare.h"

enum { TEST_WORKER_COUNT = 4 };

static void test_each_counter_reaches_expected_value(void)
{
    const uint64_t iterations = UINT64_C(25000);
    uint64_t final_counts[TEST_WORKER_COUNT] = {0};
    falseshare_error_t error;
    size_t index;

    assert(falseshare_run_padded(TEST_WORKER_COUNT, iterations, final_counts,
                                 &error) == FALSESHARE_STATUS_OK);
    for (index = 0; index < TEST_WORKER_COUNT; ++index) {
        assert(final_counts[index] == iterations);
    }
}

static void test_zero_iterations(void)
{
    uint64_t final_counts[TEST_WORKER_COUNT] = {1, 1, 1, 1};
    falseshare_error_t error;
    size_t index;

    assert(falseshare_run_padded(TEST_WORKER_COUNT, 0, final_counts, &error) ==
           FALSESHARE_STATUS_OK);
    for (index = 0; index < TEST_WORKER_COUNT; ++index) {
        assert(final_counts[index] == 0);
    }
}

static void test_invalid_arguments(void)
{
    uint64_t final_counts[TEST_WORKER_COUNT] = {0};
    falseshare_error_t error;

    assert(falseshare_run_padded(0, 1, final_counts, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_run_padded(TEST_WORKER_COUNT, 1, NULL, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_run_padded(SIZE_MAX, 1, final_counts, &error) ==
           FALSESHARE_STATUS_OUT_OF_MEMORY);
}

int main(void)
{
    test_each_counter_reaches_expected_value();
    test_zero_iterations();
    test_invalid_arguments();
    puts("test_padded: PASS");
    return EXIT_SUCCESS;
}
