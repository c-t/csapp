#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/falseshare.h"

static void assert_near(long double actual, long double expected)
{
    const long double tolerance = expected * 1.0e-12L;

    assert(actual >= expected - tolerance);
    assert(actual <= expected + tolerance);
}

static void test_analysis_metrics(void)
{
    const falseshare_scaling_result_t measurements[] = {
        {1, 1000, 2000},
        {2, 1000, 1000}};
    falseshare_analysis_result_t results[2] = {{0}};
    falseshare_error_t error;

    assert(falseshare_analyze_scaling(measurements, 2, 100, results, &error) ==
           FALSESHARE_STATUS_OK);
    assert(results[0].worker_count == 1);
    assert_near(results[0].packed_updates_per_second, 100000000.0L);
    assert_near(results[0].padded_updates_per_second, 50000000.0L);
    assert_near(results[0].padded_speedup, 0.5L);
    assert_near(results[0].packed_scaling_efficiency, 1.0L);
    assert_near(results[0].padded_scaling_efficiency, 1.0L);

    assert(results[1].worker_count == 2);
    assert_near(results[1].packed_updates_per_second, 200000000.0L);
    assert_near(results[1].padded_updates_per_second, 200000000.0L);
    assert_near(results[1].padded_speedup, 1.0L);
    assert_near(results[1].packed_scaling_efficiency, 1.0L);
    assert_near(results[1].padded_scaling_efficiency, 2.0L);
}

static void test_invalid_and_unusable_measurements(void)
{
    const falseshare_scaling_result_t no_baseline[] = {{2, 100, 100}};
    const falseshare_scaling_result_t zero_time[] = {
        {1, 0, 100},
        {2, 100, 100}};
    falseshare_analysis_result_t results[2] = {{0}};
    falseshare_error_t error;

    assert(falseshare_analyze_scaling(NULL, 1, 1, results, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_analyze_scaling(no_baseline, 1, 1, results, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_analyze_scaling(zero_time, 2, 1, results, &error) ==
           FALSESHARE_STATUS_ANALYSIS_ERROR);
    assert(error.error_code != 0);
    assert(falseshare_analyze_scaling(no_baseline, 0, 1, results, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
}

int main(void)
{
    test_analysis_metrics();
    test_invalid_and_unusable_measurements();
    puts("test_analysis: PASS");
    return EXIT_SUCCESS;
}
