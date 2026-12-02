#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "bwbench.h"

BenchmarkResult stride_benchmark(size_t elements, size_t stride)
{
    BenchmarkResult result = {0};
    static char name[64];
    snprintf(name, sizeof(name), "Stride %zu", stride);
    result.name = name;

    uint64_t *data = malloc(elements * sizeof(uint64_t));

    if (!data)
    {
        return result;
    }

    for (size_t i = 0; i < elements; i++)
    {
        data[i] = i;
    }

    volatile uint64_t sum = 0;
    double start = bwbench_now();

    for (size_t i = 0; i < elements; i += stride)
    {
        sum += data[i];
    }

    double end = bwbench_now();
    size_t accesses = elements / stride;
    result.bytes_processed = accesses * sizeof(uint64_t);
    result.elapsed_seconds = end - start;
    result.bandwidth_gbps = calculate_bandwidth( result.bytes_processed, result.elapsed_seconds);
    free(data);

    return result;
}

void run_stride_suite(size_t elements, BenchmarkResult *best, BenchmarkResult *worst)
{
    const size_t strides[] = { 1, 2, 4, 8, 16, 32, 64};
    const size_t count = sizeof(strides) / sizeof(strides[0]);

    printf("\nStride Benchmark\n");
    printf("====================================================\n");
    printf("%-10s %-12s %-12s\n", "Stride", "Time(s)", "GB/s");
    printf("----------------------------------------------------\n");

    for (size_t i = 0; i < count; i++)
    {
        BenchmarkResult result = stride_benchmark(elements, strides[i]);
		if(i == 0)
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
        printf("%-10zu %-12.6f %-12.2f\n", strides[i], result.elapsed_seconds, result.bandwidth_gbps);
    }
}