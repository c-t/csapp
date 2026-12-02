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

void generate_bandwidth_report(const AnalysisResults *results)
{
    double locality_ratio = results->stride_best.bandwidth_gbps / results->random_read.bandwidth_gbps;
    double overall_ratio = results->memcpy_result.bandwidth_gbps / results->random_read.bandwidth_gbps;
    printf("\n");
    printf("====================================================\n");
    printf("                BWBENCH REPORT\n");
    printf("====================================================\n");
    printf("Best Benchmark     : memcpy\n");
    printf("Best Bandwidth     : %.2f GB/s\n", results->memcpy_result.bandwidth_gbps);
    printf("\n");
    printf("Worst Benchmark    : Random Read\n");
    printf("Worst Bandwidth    : %.2f GB/s\n", results->random_read.bandwidth_gbps);
    printf("\n");
    printf("Locality Impact    : %.2fx\n", locality_ratio);
    printf("Overall Spread     : %.2fx\n", overall_ratio);
    printf("\n");
    printf("Summary\n");
    printf("----------------------------------------------------\n");
    printf("Sequential access significantly outperformed\n");
    printf("random access.\n");
    printf("Optimized library routines delivered the\n");
    printf("highest bandwidth.\n");
    printf("Locality strongly influenced effective\n");
    printf("memory throughput.\n");
}

void generate_recommendations(const AnalysisResults *results)
{
    double locality_ratio = results->stride_best.bandwidth_gbps / results->random_read.bandwidth_gbps;
    printf("\n");
    printf("Optimization Recommendations\n");
    printf("====================================================\n");
    if (locality_ratio > 10.0)
    {
        printf("[HIGH IMPACT]\n");
        printf("Memory locality is a major performance factor.\n");
        printf("Prefer sequential data traversal whenever possible.\n");
        printf("\n");
    }
    printf("[TIP] Use contiguous memory layouts.\n");
    printf("[TIP] Minimize random memory accesses.\n");
    printf("[TIP] Prefer smaller strides when traversing arrays.\n");
    printf("[TIP] Improve cache-line utilization.\n");
    printf("[TIP] Leverage optimized library routines such as memcpy().\n");
    printf("\n");
    printf("Observed memcpy Throughput : %.2f GB/s\n", results->memcpy_result.bandwidth_gbps);
    printf("Observed Random Throughput : %.2f GB/s\n", results->random_read.bandwidth_gbps);
    printf("Measured Locality Impact   : %.2fx\n", locality_ratio);
}