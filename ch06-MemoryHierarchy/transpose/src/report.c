#include <stdio.h>

#include "transpose.h"

void generate_performance_report(const BenchmarkResult *naive, const BenchmarkResult *blocked, size_t best_block_size)
{
    double speedup = 0.0;

    if (blocked->elapsed_seconds > 0.0)
    {
        speedup = naive->elapsed_seconds / blocked->elapsed_seconds;
    }

    printf("\n============================================================\n");
    printf("          TRANSPOSE PERFORMANCE REPORT\n");
    printf("============================================================\n");
    printf("Matrix Size        : %zux%zu\n", naive->rows, naive->cols);
    printf("Elements           : %zu\n", naive->total_elements);
    printf("\n");
    printf("Naive Runtime      : %.6f sec\n", naive->elapsed_seconds);
    printf("Blocked Runtime    : %.6f sec\n", blocked->elapsed_seconds);
    printf("Speedup            : %.2fx\n", speedup);
    printf("Best Block Size    : %zu\n", best_block_size);
    printf("\n");
    printf("Summary\n");
    printf("------------------------------------------------------------\n");

    if (speedup > 3.0)
    {
        printf("Cache blocking produced a substantial performance improvement.\n");
    }
    else if (speedup > 1.5)
    {
        printf("Cache blocking produced a moderate performance improvement.\n");
    }
    else
    {
        printf("Cache blocking provided limited benefit.\n");
    }

    printf("Blocking improved cache locality and memory-access efficiency.\n");
}