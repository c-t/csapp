#include <stdio.h>
#include <stdint.h>

#include "misscope.h"

#define MAX_UNIQUE_ITEMS 100000

static int contains_u64(uint64_t *array, size_t count, uint64_t value)
{
    for (size_t i = 0; i < count; i++)
    {
        if (array[i] == value)
        {
            return 1;
        }
    }

    return 0;
}

void analyze_working_set(const Trace *trace)
{
    uint64_t unique_addresses[MAX_UNIQUE_ITEMS];
    uint64_t unique_blocks[MAX_UNIQUE_ITEMS];

    size_t address_count = 0;
    size_t block_count = 0;

    for (size_t i = 0; i < trace->count; i++)
    {
        uint64_t address = trace->accesses[i].address;
        uint64_t block = address / CACHE_LINE_SIZE;

        if (!contains_u64(unique_addresses, address_count, address))
        {
            unique_addresses[address_count++] = address;
        }

        if (!contains_u64(unique_blocks, block_count, block))
        {
            unique_blocks[block_count++] = block;
        }
    }

    WorkingSetStats stats;
    stats.unique_addresses = address_count;
    stats.unique_blocks = block_count;
    stats.working_set_bytes = block_count * CACHE_LINE_SIZE;
    stats.cache_size_bytes = CACHE_SETS * CACHE_LINE_SIZE;
    stats.pressure_ratio = (double)stats.working_set_bytes / stats.cache_size_bytes;

    printf("\n");
    printf("Working Set Analysis\n");
    printf("====================================\n");
    printf("Unique Addresses : %zu\n", stats.unique_addresses);
    printf("Unique Blocks    : %zu\n", stats.unique_blocks);
    printf("Working Set      : %zu bytes\n", stats.working_set_bytes);
    printf("Cache Capacity   : %zu bytes\n", stats.cache_size_bytes);
    printf("Pressure Ratio   : %.2f\n", stats.pressure_ratio);

    if (stats.pressure_ratio > 1.0)
    {
        printf("Risk             : HIGH\n");
    }
    else
    {
        printf("Risk             : LOW\n");
    }
}