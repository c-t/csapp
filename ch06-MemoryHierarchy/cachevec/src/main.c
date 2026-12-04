#include <stdio.h>

#include "cachevec.h"

int main(void)
{
    Vector *a = vector_create(4);
    Vector *b = vector_create(4);

    if (!a || !b)
    {
        fprintf(stderr, "Failed to create vectors\n");
        return 1;
    }

    vector_fill(a);
    vector_fill(b);

    printf("cachevec - Cache Aware Vector Toolkit\n");
    printf("Version: %s\n\n", CACHEVEC_VERSION);

    printf("Vector A\n");
    vector_print(a);
    printf("\n");
    printf("Vector B\n");
    vector_print(b);
    printf("\n");

    Vector *sum = vector_add(a, b);
    printf("A + B\n");
    vector_print(sum);
    printf("\n");
    vector_scale(a, 2.0);
    printf("Scale A by 2\n");
    vector_print(a);
    printf("\n");

    double dot = vector_dot(a, b);
    printf("Dot Product : %.2f\n", dot);
    printf("\n");

    BenchmarkResult add_result = benchmark_vector_add(1024 * 1024, 100);
    BenchmarkResult scale_result = benchmark_vector_scale(1024 * 1024, 100);
    BenchmarkResult dot_result = benchmark_vector_dot(1024 * 1024, 100);

    print_benchmark(&add_result);
    print_benchmark(&scale_result);
    print_benchmark(&dot_result);

    BenchmarkResult stride_best;
    BenchmarkResult stride_worst;

    run_stride_experiments(1024 * 1024, 100, &stride_best, &stride_worst);

    BenchmarkResult unroll2;
    BenchmarkResult unroll4;
    BenchmarkResult unroll8;

    run_unroll_experiments(1024 * 1024, 100, &unroll2, &unroll4, &unroll8);

    AnalysisResults analysis =
    {
        .vector_add   = add_result,
        .vector_scale = scale_result,
        .dot_product  = dot_result,

        .stride_best  = stride_best,
        .stride_worst = stride_worst,

        .unroll2      = unroll2,
        .unroll4      = unroll4,
        .unroll8      = unroll8
    };

    run_comparative_analysis(&analysis);
    run_reporting(&analysis);
    run_optimization_recommendations(&analysis);

    vector_destroy(a);
    vector_destroy(b);
    vector_destroy(sum);

    return 0;
}