#include <stdio.h>
#include <stdint.h>

#include "misscope.h"

void analyze_reuse_distance(const Trace *trace)
{
    ReuseStats stats = {0};

    for (size_t i = 0; i < trace->count; i++)
    {
        uint64_t current_block = trace->accesses[i].address / CACHE_LINE_SIZE;

        for (size_t j = i; j > 0; j--)
        {
            uint64_t previous_block = trace->accesses[j - 1].address / CACHE_LINE_SIZE;

            if (current_block == previous_block)
            {
                size_t distance = i - (j - 1) - 1;

                stats.reuse_count++;
                stats.total_distance += distance;

                if (distance > stats.max_distance)
                {
                    stats.max_distance = distance;
                }

                break;
            }
        }
    }

    if (stats.reuse_count > 0)
    {
        stats.average_distance = (double) stats.total_distance / stats.reuse_count;
    }

    printf("\n");
    printf("Reuse Distance Analysis\n");
    printf("====================================\n");
    printf("Reuse Count      : %zu\n", stats.reuse_count);
    printf("Average Distance : %.2f\n", stats.average_distance);
    printf("Maximum Distance : %zu\n", stats.max_distance);

    if (stats.average_distance <= 2.0)
    {
        printf("Locality Score   : EXCELLENT\n");
    }
    else if (stats.average_distance <= 5.0)
    {
        printf("Locality Score   : GOOD\n");
    }
    else if (stats.average_distance <= 10.0)
    {
        printf("Locality Score   : FAIR\n");
    }
    else
    {
        printf("Locality Score   : POOR\n");
    }
}