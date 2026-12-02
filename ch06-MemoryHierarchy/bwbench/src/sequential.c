#include <stdlib.h>
#include <stdint.h>

#include "bwbench.h"

BenchmarkResult sequential_read_benchmark(size_t elements)
{
    BenchmarkResult result = {0};
    result.name = "Sequential Read";

    uint64_t *data = malloc(elements * sizeof(uint64_t));
    volatile uint64_t sum = 0;
    double start = bwbench_now();

    for (size_t i = 0; i < elements; i++)
    {
        sum += data[i];
    }

    double end = bwbench_now();

    result.bytes_processed = elements * sizeof(uint64_t);
    result.elapsed_seconds = end - start;
    result.bandwidth_gbps = calculate_bandwidth(result.bytes_processed, result.elapsed_seconds);

    free(data);

    return result;
}

BenchmarkResult sequential_write_benchmark(size_t elements)
{
    BenchmarkResult result = {0};
    result.name = "Sequential Write";
    uint64_t *data = malloc(elements * sizeof(uint64_t));
    double start = bwbench_now();

    for (size_t i = 0; i < elements; i++)
    {
        data[i] = i;
    }

    double end = bwbench_now();
    result.bytes_processed = elements * sizeof(uint64_t);
    result.elapsed_seconds = end - start;
    result.bandwidth_gbps = calculate_bandwidth(result.bytes_processed, result.elapsed_seconds);

    free(data);

    return result;
}

BenchmarkResult sequential_readwrite_benchmark(size_t elements)
{
    BenchmarkResult result = {0};
    result.name = "Sequential Read/Write";
    uint64_t *src = malloc(elements * sizeof(uint64_t));
    uint64_t *dst = malloc(elements * sizeof(uint64_t));
    double start = bwbench_now();

    for (size_t i = 0; i < elements; i++)
    {
        dst[i] = src[i];
    }

    double end = bwbench_now();
    result.bytes_processed = elements * sizeof(uint64_t) * 2;
    result.elapsed_seconds = end - start;
    result.bandwidth_gbps = calculate_bandwidth( result.bytes_processed, result.elapsed_seconds);

    free(src);
    free(dst);

    return result;
}