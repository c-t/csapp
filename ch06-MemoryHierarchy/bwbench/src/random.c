#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

#include "bwbench.h"

BenchmarkResult random_read_benchmark(size_t elements)
{
    BenchmarkResult result = {0};
    result.name = "Random Read";

    uint64_t *data = malloc(elements * sizeof(uint64_t));
    size_t *indices = malloc(elements * sizeof(size_t));

    if (!data || !indices)
    {
        free(data);
        free(indices);
        return result;
    }

    for (size_t i = 0; i < elements; i++)
    {
        data[i] = i;
        indices[i] = i;
    }

    /* Fisher-Yates shuffle */
    for (size_t i = elements - 1; i > 0; i--)
    {
        size_t j = (size_t)rand() % (i + 1);
        size_t temp = indices[i];
        indices[i] = indices[j];
        indices[j] = temp;
    }

    volatile uint64_t sum = 0;
    double start = bwbench_now();

    for (size_t i = 0; i < elements; i++)
    {
        sum += data[indices[i]];
    }

    double end = bwbench_now();

    result.bytes_processed = elements * sizeof(uint64_t);
    result.elapsed_seconds = end - start;
    result.bandwidth_gbps = calculate_bandwidth(result.bytes_processed, result.elapsed_seconds);

    free(data);
    free(indices);

    return result;
}

void run_random_benchmark(size_t elements)
{
    printf("\nRandom Access Benchmark\n");
    printf("====================================\n");
	
    BenchmarkResult result = random_read_benchmark(elements);

    print_result(&result);
}