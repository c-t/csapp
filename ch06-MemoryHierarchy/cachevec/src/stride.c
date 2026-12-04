#include <stdio.h>
#include <stdlib.h>

#include "cachevec.h"

BenchmarkResult benchmark_stride_add(size_t length, size_t stride, int iterations)
{
    BenchmarkResult result = {0};
    static char name[64];
    snprintf(name, sizeof(name), "Stride %zu", stride);

    result.name = name;

    Vector *a = vector_create(length);
    Vector *b = vector_create(length);
    Vector *c = vector_create(length);

    if (!a || !b || !c)
    {
        vector_destroy(a);
        vector_destroy(b);
        vector_destroy(c);
        return result;
    }

    vector_fill(a);
    vector_fill(b);

    double start = cachevec_now();

    for (int iter = 0; iter < iterations; iter++)
    {
        for (size_t i = 0; i < length; i += stride)
        {
            c->data[i] = a->data[i] + b->data[i];
        }
    }

    double end = cachevec_now();

    size_t accesses = (length / stride) * iterations;

    result.elements = accesses;
    result.elapsed_seconds = end - start;

    if (result.elapsed_seconds > 0.0)
    {
        result.operations_per_second = accesses / result.elapsed_seconds;
    }

    size_t bytes = accesses * sizeof(double) * 3;

    result.bandwidth_gbps = calculate_bandwidth( bytes, result.elapsed_seconds);

    vector_destroy(a);
    vector_destroy(b);
    vector_destroy(c);

    return result;
}

void run_stride_experiments(size_t length, int iterations, BenchmarkResult* best, BenchmarkResult* worst)
{
    const size_t strides[] =
    {
        1,
        2,
        4,
        8,
        16,
        32,
        64
    };

    const size_t count = sizeof(strides) / sizeof(strides[0]);

    printf("\nStride Experiments\n");
    printf("====================================================\n");
    printf("%-10s %-15s %-12s\n", "Stride", "Ops/sec", "GB/s");
    printf("----------------------------------------------------\n");

	*best = (BenchmarkResult){0};
	*worst = (BenchmarkResult){0};

    for (size_t i = 0; i < count; i++)
    {
		BenchmarkResult result = benchmark_stride_add( length, strides[i], iterations);
		printf("%-10zu %-15.0f %-12.2f\n", strides[i], result.operations_per_second, result.bandwidth_gbps);
		if (i == 0)
		{
			*best = result;
			*worst = result;
		}
		else
		{
			if (result.bandwidth_gbps > best->bandwidth_gbps)
			{
				*best = result;
			}
			if (result.bandwidth_gbps < worst->bandwidth_gbps)
			{
				*worst = result;
			}
		} 
    }
}