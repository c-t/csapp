#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "bwbench.h"

BenchmarkResult memcpy_benchmark(size_t elements)
{
    BenchmarkResult result = {0};
    result.name = "memcpy";
	
    size_t bytes = elements * sizeof(uint64_t);
    uint64_t *src = malloc(bytes);
    uint64_t *dst = malloc(bytes);

    if (!src || !dst)
    {
        free(src);
        free(dst);

        return result;
    }

    for (size_t i = 0; i < elements; i++)
    {
        src[i] = i;
        dst[i] = 0;
    }

    double start = bwbench_now();
    memcpy(dst, src, bytes);
    double end = bwbench_now();

    result.bytes_processed = bytes * 2;
    result.elapsed_seconds = end - start;
    result.bandwidth_gbps = calculate_bandwidth(result.bytes_processed, result.elapsed_seconds);

    free(src);
    free(dst);

    return result;
}

void run_memcpy_benchmark(size_t elements)
{
    printf("\nmemcpy Benchmark\n");
    printf("====================================\n");

    BenchmarkResult result = memcpy_benchmark(elements);

    print_result(&result);
}
