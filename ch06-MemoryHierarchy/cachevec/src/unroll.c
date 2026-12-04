#include <stdio.h>
#include "cachevec.h"

static void fill_vectors(Vector *a, Vector *b)
{
    vector_fill(a);
    vector_fill(b);
}

BenchmarkResult benchmark_unroll2(size_t length, int iterations)
{
    BenchmarkResult result = {0};
    result.name = "Unroll x2";

    Vector *a = vector_create(length);
    Vector *b = vector_create(length);
    Vector *c = vector_create(length);

    fill_vectors(a, b);

    double start = cachevec_now();

    for (int iter = 0; iter < iterations; iter++)
    {
        size_t i;

        for (i = 0; i + 1 < length; i += 2)
        {
            c->data[i] = a->data[i] + b->data[i];
            c->data[i + 1] = a->data[i + 1] + b->data[i + 1];
        }

        for (; i < length; i++)
        {
            c->data[i] = a->data[i] + b->data[i];
        }
    }

    double end = cachevec_now();

    result.elements = length * iterations;
    result.elapsed_seconds = end - start;
    result.operations_per_second = result.elements / result.elapsed_seconds;
    result.bandwidth_gbps = calculate_bandwidth(length * sizeof(double) * 3 * iterations, result.elapsed_seconds);

    vector_destroy(a);
    vector_destroy(b);
    vector_destroy(c);

    return result;
}


BenchmarkResult benchmark_unroll4(size_t length, int iterations)
{
    BenchmarkResult result = {0};
    result.name = "Unroll x4";

    Vector *a = vector_create(length);
    Vector *b = vector_create(length);
    Vector *c = vector_create(length);

    fill_vectors(a, b);

    double start = cachevec_now();

    for (int iter = 0; iter < iterations; iter++)
    {
        size_t i;

		for (i = 0; i + 3 < length; i += 4)
		{
			c->data[i]     = a->data[i]     + b->data[i];
			c->data[i + 1] = a->data[i + 1] + b->data[i + 1];
			c->data[i + 2] = a->data[i + 2] + b->data[i + 2];
			c->data[i + 3] = a->data[i + 3] + b->data[i + 3];
		}

        for (; i < length; i++)
        {
            c->data[i] = a->data[i] + b->data[i];
        }
    }

    double end = cachevec_now();

    result.elements = length * iterations;
    result.elapsed_seconds = end - start;
    result.operations_per_second = result.elements / result.elapsed_seconds;
    result.bandwidth_gbps = calculate_bandwidth(length * sizeof(double) * 3 * iterations, result.elapsed_seconds);

    vector_destroy(a);
    vector_destroy(b);
    vector_destroy(c);

    return result;
}


BenchmarkResult benchmark_unroll8(size_t length, int iterations)
{
    BenchmarkResult result = {0};
    result.name = "Unroll x8";

    Vector *a = vector_create(length);
    Vector *b = vector_create(length);
    Vector *c = vector_create(length);

    fill_vectors(a, b);

    double start = cachevec_now();

    for (int iter = 0; iter < iterations; iter++)
    {
        size_t i;

		for (i = 0; i + 7 < length; i += 8)
		{
			c->data[i]     = a->data[i]     + b->data[i];
			c->data[i + 1] = a->data[i + 1] + b->data[i + 1];
			c->data[i + 2] = a->data[i + 2] + b->data[i + 2];
			c->data[i + 3] = a->data[i + 3] + b->data[i + 3];
			c->data[i + 4] = a->data[i + 4] + b->data[i + 4];
			c->data[i + 5] = a->data[i + 5] + b->data[i + 5];
			c->data[i + 6] = a->data[i + 6] + b->data[i + 6];
			c->data[i + 7] = a->data[i + 7] + b->data[i + 7];
		}

        for (; i < length; i++)
        {
            c->data[i] = a->data[i] + b->data[i];
        }
    }

    double end = cachevec_now();

    result.elements = length * iterations;
    result.elapsed_seconds = end - start;
    result.operations_per_second = result.elements / result.elapsed_seconds;
    result.bandwidth_gbps = calculate_bandwidth(length * sizeof(double) * 3 * iterations, result.elapsed_seconds);

    vector_destroy(a);
    vector_destroy(b);
    vector_destroy(c);

    return result;
}

void run_unroll_experiments(size_t length, int iterations, BenchmarkResult *u2, BenchmarkResult *u4, BenchmarkResult *u8)
{
    *u2 = benchmark_unroll2(length, iterations);
    *u4 = benchmark_unroll4(length, iterations);
    *u8 = benchmark_unroll8(length, iterations);
	
    printf("\nLoop Unrolling Experiments\n");
    printf("====================================================\n");
    printf("%-12s %-15s %-10s\n", "Kernel", "Ops/sec", "GB/s");
    printf("----------------------------------------------------\n");
    printf("%-12s %-15.0f %-10.2f\n", "Unroll x2", u2->operations_per_second, u2->bandwidth_gbps);
    printf("%-12s %-15.0f %-10.2f\n", "Unroll x4", u4->operations_per_second, u4->bandwidth_gbps);
    printf("%-12s %-15.0f %-10.2f\n", "Unroll x8", u8->operations_per_second, u8->bandwidth_gbps);
}