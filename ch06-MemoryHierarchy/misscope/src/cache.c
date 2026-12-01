#include <stdio.h>

#include "misscope.h"

void cache_init(Cache *cache)
{
    cache->accesses = 0;
    cache->hits = 0;
    cache->misses = 0;

    for (size_t i = 0; i < CACHE_SETS; i++)
    {
        cache->sets[i].valid = 0;
        cache->sets[i].tag = 0;
    }
}

int cache_access(Cache *cache, uint64_t address)
{
    uint64_t block = address / CACHE_LINE_SIZE;

    uint64_t set = block % CACHE_SETS;
    uint64_t tag = block / CACHE_SETS;

    cache->accesses++;

    CacheLine *line = &cache->sets[set];

    if (line->valid && line->tag == tag)
    {
        cache->hits++;
        return 1;
    }

    cache->misses++;

    line->valid = 1;
    line->tag = tag;

    return 0;
}

void cache_print_stats(const Cache *cache)
{
    double hit_rate = 0.0;
    double miss_rate = 0.0;

    if (cache->accesses > 0)
    {
        hit_rate = 100.0 * cache->hits / cache->accesses;
        miss_rate = 100.0 * cache->misses / cache->accesses;
    }

    printf("\n");
    printf("Cache Statistics\n");
    printf("====================================\n");
    printf("Accesses : %zu\n", cache->accesses);
    printf("Hits     : %zu\n", cache->hits);
    printf("Misses   : %zu\n", cache->misses);
    printf("Hit Rate : %.2f%%\n", hit_rate);
    printf("Miss Rate: %.2f%%\n", miss_rate);
}