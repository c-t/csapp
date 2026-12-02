#include <stdio.h>
#include <time.h>

#include "cachevec.h"

double cachevec_now(void)
{
    return (double)clock() / CLOCKS_PER_SEC;
}

double calculate_bandwidth(
    size_t bytes,
    double seconds)
{
    if (seconds <= 0.0)
    {
        return 0.0;
    }

    return ((double)bytes /
            (1024.0 * 1024.0 * 1024.0))
           / seconds;
}

BenchmarkResult benchmark_vector_add(
    size_t length,
    int iterations)
{
    BenchmarkResult result = {0};

    result.name =
        "Vector Add";

    Vector *a =
        vector_create(length);

    Vector *b =
        vector_create(length);

    vector_fill(a);
    vector_fill(b);

    double start =
        cachevec_now();

    for (int i = 0;
         i < iterations;
         i++)
    {
        Vector *c =
            vector_add(a, b);

        vector_destroy(c);
    }

    double end =
        cachevec_now();

    result.elements =
        length * iterations;

    result.elapsed_seconds =
        end - start;

    if (result.elapsed_seconds > 0.0)
    {
        result.operations_per_second =
            result.elements /
            result.elapsed_seconds;
    }

    size_t bytes =
        length *
        sizeof(double) *
        3 *
        iterations;

    result.bandwidth_gbps =
        calculate_bandwidth(
            bytes,
            result.elapsed_seconds);

    vector_destroy(a);
    vector_destroy(b);

    return result;
}

BenchmarkResult benchmark_vector_scale(
    size_t length,
    int iterations)
{
    BenchmarkResult result = {0};

    result.name =
        "Vector Scale";

    Vector *a =
        vector_create(length);

    vector_fill(a);

    double start =
        cachevec_now();

    for (int i = 0;
         i < iterations;
         i++)
    {
        vector_scale(a, 2.0);
    }

    double end =
        cachevec_now();

    result.elements =
        length * iterations;

    result.elapsed_seconds =
        end - start;

    result.operations_per_second =
        result.elements /
        result.elapsed_seconds;

    size_t bytes =
        length *
        sizeof(double) *
        iterations;

    result.bandwidth_gbps =
        calculate_bandwidth(
            bytes,
            result.elapsed_seconds);

    vector_destroy(a);

    return result;
}

BenchmarkResult benchmark_vector_dot(
    size_t length,
    int iterations)
{
    BenchmarkResult result = {0};

    result.name =
        "Dot Product";

    Vector *a =
        vector_create(length);

    Vector *b =
        vector_create(length);

    vector_fill(a);
    vector_fill(b);

    double sum = 0.0;

    double start =
        cachevec_now();

    for (int i = 0;
         i < iterations;
         i++)
    {
        sum +=
            vector_dot(a, b);
    }

    double end =
        cachevec_now();

    (void)sum;

    result.elements =
        length * iterations;

    result.elapsed_seconds =
        end - start;

    result.operations_per_second =
        result.elements /
        result.elapsed_seconds;

    size_t bytes =
        length *
        sizeof(double) *
        2 *
        iterations;

    result.bandwidth_gbps =
        calculate_bandwidth(
            bytes,
            result.elapsed_seconds);

    vector_destroy(a);
    vector_destroy(b);

    return result;
}

void print_benchmark(const BenchmarkResult *result)
{
    printf("\n");
    printf("Benchmark Result\n");
    printf("====================================\n");
    printf("Kernel          : %s\n", result->name);
    printf("Elements        : %zu\n", result->elements);
    printf("Elapsed Time    : %.6f sec\n", result->elapsed_seconds);
    printf("Ops/sec         : %.0f\n", result->operations_per_second);
    printf("Bandwidth       : %.2f GB/s\n", result->bandwidth_gbps);
}