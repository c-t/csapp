#include <stdio.h>

#include "bwbench.h"

double calculate_bandwidth(size_t bytes, double seconds)
{
    if (seconds <= 0.0)
    {
        return 0.0;
    }

    return ((double)bytes / (1024.0 * 1024.0 * 1024.0)) / seconds;
}

void print_result(const BenchmarkResult *result)
{
    printf("\nBenchmark Result\n");
    printf("====================================\n");
    printf("Name            : %s\n", result->name);
    printf("Bytes Processed : %zu\n", result->bytes_processed);
    printf("Elapsed Time    : %.6f sec\n", result->elapsed_seconds);
    printf("Bandwidth       : %.2f GB/s\n", result->bandwidth_gbps);
}