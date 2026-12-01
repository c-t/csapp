#include <stdio.h>

#include "misscope.h"

void generate_report(const Trace *trace)
{
    printf("\n");
    printf("====================================\n");
    printf("      MISSCOPE PERFORMANCE REPORT\n");
    printf("====================================\n");
    printf("Trace Entries: %zu\n", trace->count);

    printf("\n");
    printf("Summary\n");
    printf("------------------------------------\n");

    if (trace->count < 100)
    {
        printf("Workload Size : Small\n");
    }
    else if (trace->count < 1000)
    {
        printf("Workload Size : Medium\n");
    }
    else
    {
        printf("Workload Size : Large\n");
    }

    printf("\n");
    printf("Completed Analysis:\n");
    printf("  * Cache Behavior\n");
    printf("  * Miss Classification\n");
    printf("  * Working Set Analysis\n");
    printf("  * Temporal Locality Analysis\n");
    printf("  * Hotspot Detection\n");
}