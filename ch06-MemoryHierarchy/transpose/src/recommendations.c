#include <stdio.h>

#include "transpose.h"

void generate_recommendations(const BenchmarkResult *naive, const BenchmarkResult *blocked, size_t best_block_size)
{
    double speedup = 0.0;

    if (blocked->elapsed_seconds > 0.0)
    {
        speedup = naive->elapsed_seconds / blocked->elapsed_seconds;
    }

    printf("\nOptimization Recommendations\n");
    printf("============================================================\n");
    printf("Recommended Block Size : %zu\n\n", best_block_size);

    if (speedup >= 3.0)
    {
        printf("[HIGH IMPACT]\n");
        printf("Cache blocking provides substantial benefit.\n");
        printf("Use blocked traversal for production workloads.\n\n");
    }
    else if (speedup >= 1.5)
    {
        printf("[MODERATE IMPACT]\n");
        printf("Blocking improves cache efficiency.\n\n");
    }
    else
    {
        printf("[LOW IMPACT]\n");
        printf("Blocking provides limited improvement.\n\n");
    }

    printf("[TIP] Keep working sets cache resident.\n");
    printf("[TIP] Process matrices in cache-sized tiles.\n");
    printf("[TIP] Avoid large block sizes that exceed cache capacity.\n");
    printf("[TIP] Prefer 8x8 or 16x16 tiles for similar workloads.\n");
    printf("[TIP] Benchmark on target hardware before tuning.\n");
}
