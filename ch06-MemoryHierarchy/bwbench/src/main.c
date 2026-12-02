#include <stdio.h>

#include "bwbench.h"

int main(void)
{
    BenchmarkResult result;

    result.name = "Phase 1 Validation";
    result.bytes_processed = 1024ULL * 1024ULL * 1024ULL;
    result.elapsed_seconds = 0.50;
    result.bandwidth_gbps = calculate_bandwidth(result.bytes_processed, result.elapsed_seconds);

    printf("bwbench - Memory Bandwidth Benchmark\n");
    printf("Version: %s\n", BWBENCH_VERSION);

    print_result(&result);

    return 0;
}