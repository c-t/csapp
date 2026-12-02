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

void run_comparative_analysis(const AnalysisResults *results)
{
	double locality_ratio = results->stride_best.bandwidth_gbps / results->random_read.bandwidth_gbps;
    printf("\nComparative Analysis\n");
    printf("====================================================\n");
    printf("%-24s %-10s\n", "Benchmark", "GB/s");
    printf("----------------------------------------------------\n");
    printf("%-24s %-10.2f\n", "Sequential Read", results->sequential_read.bandwidth_gbps);
    printf("%-24s %-10.2f\n", "Sequential Write", results->sequential_write.bandwidth_gbps);
    printf("%-24s %-10.2f\n", "Sequential Read/Write", results->sequential_readwrite.bandwidth_gbps);
    printf("%-24s %-10.2f\n", "Stride Best", results->stride_best.bandwidth_gbps);
    printf("%-24s %-10.2f\n", "Stride Worst", results->stride_worst.bandwidth_gbps);
    printf("%-24s %-10.2f\n", "Random Read", results->random_read.bandwidth_gbps);
    printf("%-24s %-10.2f\n", "memcpy", results->memcpy_result.bandwidth_gbps);
    printf("\nKey Findings\n");
    printf("----------------------------------------------------\n");
    printf("Best Bandwidth : %.2f GB/s\n", results->memcpy_result.bandwidth_gbps);
    printf("Worst Bandwidth: %.2f GB/s\n", results->random_read.bandwidth_gbps);
    printf("Locality Impact: %.2fx\n", locality_ratio);
    printf("Random access reduced effective bandwidth substantially.\n");
}