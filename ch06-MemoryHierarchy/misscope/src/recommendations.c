#include <stdio.h>

#include "misscope.h"

void generate_recommendations(const Trace *trace)
{
    printf("\n");
    printf("Optimization Recommendations\n");
    printf("====================================\n");

    if (trace->count < 100)
    {
        printf("[INFO] Small workload detected.\n");
        printf("       Use larger traces for realistic analysis.\n");
        printf("\n");
    }

    printf("[TIP] Review cache hotspot regions.\n");
    printf("      Frequently accessed data benefits most from optimization.\n");
    printf("\n");

    printf("[TIP] Keep frequently reused data close together.\n");
    printf("      Improves spatial locality.\n");
    printf("\n");

    printf("[TIP] Minimize reuse distance when possible.\n");
    printf("      Improves temporal locality.\n");
    printf("\n");

    printf("[TIP] Monitor working-set growth.\n");
    printf("      Large working sets can lead to capacity misses.\n");
    printf("\n");

    printf("[TIP] Investigate conflict misses.\n");
    printf("      Consider:\n");
    printf("      - Padding structures\n");
    printf("      - Adjusting data layout\n");
    printf("      - Increasing associativity\n");
}
