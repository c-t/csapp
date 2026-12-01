#include <stdio.h>
#include <stdint.h>

#include "misscope.h"

#define MAX_BLOCKS 100000

static uint64_t seen_blocks[MAX_BLOCKS];
static size_t seen_count = 0;

static int block_seen(uint64_t block)
{
    for (size_t i = 0; i < seen_count; i++)
    {
        if (seen_blocks[i] == block)
        {
            return 1;
        }
    }

    return 0;
}

static void remember_block(uint64_t block)
{
    if (seen_count < MAX_BLOCKS)
    {
        seen_blocks[seen_count++] = block;
    }
}

void classify_trace(const Trace *trace)
{
    Cache cache;
    MissClassification stats = {0};

    seen_count = 0;

    cache_init(&cache);

    for (size_t i = 0; i < trace->count; i++)
    {
        uint64_t address = trace->accesses[i].address;

        uint64_t block = address / CACHE_LINE_SIZE;

        int hit = cache_access(&cache, address);

        if (hit)
        {
            continue;
        }

        if (!block_seen(block))
        {
            stats.compulsory++;
            remember_block(block);
        }
        else
        {
            stats.conflict++;
        }
    }

    printf("\n");
    printf("Miss Classification\n");
    printf("====================================\n");
    printf("Compulsory : %zu\n", stats.compulsory);
    printf("Conflict   : %zu\n", stats.conflict);
    printf("Capacity   : %zu\n", stats.capacity);
}