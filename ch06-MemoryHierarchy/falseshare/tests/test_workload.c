#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/falseshare.h"

enum { TEST_WORKER_COUNT = 4, TEST_ITERATIONS = 10000 };

typedef struct {
    size_t counts[TEST_WORKER_COUNT];
} worker_test_context_t;

static int count_worker(size_t worker_index, void *opaque)
{
    worker_test_context_t *context = opaque;
    size_t iteration;

    if (worker_index >= TEST_WORKER_COUNT) {
        return 1;
    }
    for (iteration = 0; iteration < TEST_ITERATIONS; ++iteration) {
        ++context->counts[worker_index];
    }

    return 0;
}

static int fail_one_worker(size_t worker_index, void *context)
{
    (void)context;
    return worker_index == 2 ? 17 : 0;
}

static void test_workers_complete(void)
{
    worker_test_context_t context = {{0}};
    falseshare_error_t error;
    size_t index;

    assert(falseshare_run_workers(TEST_WORKER_COUNT, count_worker, &context,
                                  &error) == FALSESHARE_STATUS_OK);
    for (index = 0; index < TEST_WORKER_COUNT; ++index) {
        assert(context.counts[index] == TEST_ITERATIONS);
    }
}

static void test_worker_error_propagation(void)
{
    falseshare_error_t error;

    assert(falseshare_run_workers(TEST_WORKER_COUNT, fail_one_worker, NULL,
                                  &error) == FALSESHARE_STATUS_WORKER_ERROR);
    assert(error.worker_index == 2);
    assert(error.error_code == 17);
}

static void test_invalid_arguments(void)
{
    falseshare_error_t error;

    assert(falseshare_run_workers(0, count_worker, NULL, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(error.worker_index == SIZE_MAX);
    assert(falseshare_run_workers(TEST_WORKER_COUNT, NULL, NULL, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(strcmp(falseshare_status_string(FALSESHARE_STATUS_OK), "success") ==
           0);
}

int main(void)
{
    test_workers_complete();
    test_worker_error_propagation();
    test_invalid_arguments();
    puts("test_workload: PASS");
    return EXIT_SUCCESS;
}
