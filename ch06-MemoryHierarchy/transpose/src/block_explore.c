#include <stdio.h>

#include "transpose.h"

size_t explore_block_sizes(size_t rows, size_t cols, int iterations)
{
    static const size_t block_sizes[] = {4, 8, 16, 32, 64};
    const size_t count = sizeof(block_sizes) / sizeof(block_sizes[0]);

    BenchmarkResult naive = benchmark_naive_transpose(rows, cols, iterations);

    double best_time = naive.elapsed_seconds;
    size_t best_block = 0;

    printf("\n");
    printf("Block Size Exploration\n");
    printf("============================================================\n");
    printf("%-10s %-12s %-15s %-10s\n", "Block", "Time(s)", "Throughput", "Speedup");
    printf("------------------------------------------------------------\n");

    for (size_t i = 0; i < count; i++)
    {
        size_t block = block_sizes[i];

        BenchmarkResult result = benchmark_blocked_transpose(rows, cols, block, iterations);

        double speedup = naive.elapsed_seconds / result.elapsed_seconds;

        printf("%-10zu %-12.6f %-15.0f %-10.2fx\n", block, result.elapsed_seconds, result.elements_per_second, speedup);

        if (result.elapsed_seconds < best_time)
        {
            best_time = result.elapsed_seconds;
            best_block = block;
        }
    }

    printf("------------------------------------------------------------\n");

    if (best_block != 0)
    {
        printf("Best Block Size : %zu\n", best_block);
        printf("Best Time       : %.6f sec\n", best_time);
    }
	
	return best_block;
}