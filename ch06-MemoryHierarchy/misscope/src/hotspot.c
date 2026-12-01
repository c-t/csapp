#include <stdio.h>
#include <stdint.h>

#include "misscope.h"

#define MAX_HOT_ITEMS 1024

static size_t find_entry(FrequencyEntry *entries, size_t count, uint64_t value)
{
    for (size_t i = 0; i < count; i++)
    {
        if (entries[i].value == value)
        {
            return i;
        }
    }

    return count;
}

void analyze_hotspots(const Trace *trace)
{
    FrequencyEntry addresses[MAX_HOT_ITEMS];
    FrequencyEntry blocks[MAX_HOT_ITEMS];

	size_t address_count = 0;
    size_t block_count = 0;

    for (size_t i = 0; i < trace->count; i++)
	{
        uint64_t address = trace->accesses[i].address;
        uint64_t block = address / CACHE_LINE_SIZE;
		size_t idx = find_entry(addresses, address_count, address);

        if (idx == address_count)
        {
           addresses[address_count].value = address;
           addresses[address_count].count = 1;
           address_count++;
        }
       else
        {
            addresses[idx].count++;
        }

        idx = find_entry(blocks, block_count, block);

        if (idx == block_count)
        {
            blocks[block_count].value = block;
            blocks[block_count].count = 1;
            block_count++;
        }
        else
        {
            blocks[idx].count++;
        }
    }

    FrequencyEntry hottest_address = {0};
    FrequencyEntry hottest_block = {0};

    for (size_t i = 0; i < address_count; i++)
    {
        if (addresses[i].count > hottest_address.count)
        {
            hottest_address = addresses[i];
        }
    }

    for (size_t i = 0; i < block_count; i++)
    {
        if (blocks[i].count > hottest_block.count)
        {
            hottest_block = blocks[i];
        }
    }

    printf("\n");
    printf("Hotspot Detection\n");
    printf("====================================\n");
    printf("Hottest Address : 0x%016llx\n", (unsigned long long) hottest_address.value);
    printf("Address Accesses: %zu\n", hottest_address.count);
    printf("Hottest Block   : %llu\n", (unsigned long long) hottest_block.value);
    printf("Block Accesses  : %zu\n", hottest_block.count);
}