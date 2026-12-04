#include <assert.h>
#include <stdio.h>

#include "cachevec.h"

int main(void)
{
    BenchmarkResult add = benchmark_vector_add(1024, 2);
    BenchmarkResult scale = benchmark_vector_scale(1024, 2);
    BenchmarkResult dot = benchmark_vector_dot(1024, 2);

    assert(add.operations_per_second > 0.0);
    assert(add.bandwidth_gbps > 0.0);
    assert(scale.operations_per_second > 0.0);
    assert(scale.bandwidth_gbps > 0.0);
    assert(dot.operations_per_second > 0.0);
    assert(dot.bandwidth_gbps > 0.0);

    BenchmarkResult stride_best;
    BenchmarkResult stride_worst;
    run_stride_experiments(1024, 2, &stride_best, &stride_worst);

    assert(stride_best.bandwidth_gbps >= stride_worst.bandwidth_gbps);

    BenchmarkResult unroll2;
    BenchmarkResult unroll4;
    BenchmarkResult unroll8;
    run_unroll_experiments(1024, 2, &unroll2, &unroll4, &unroll8);

    assert(unroll2.operations_per_second > 0.0);
    assert(unroll4.operations_per_second > 0.0);
    assert(unroll8.operations_per_second > 0.0);

    printf("test_benchmarks: PASS\n");
    return 0;
}
