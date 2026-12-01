#include <stdio.h>
#include <inttypes.h>

#include "misscope.h"

static void print_trace(const Trace *trace)
{
    printf("Memory Trace\n");
    printf("====================================\n");
    printf("%-8s %-18s\n", "Type", "Address");
    printf("------------------------------------\n");

    for (size_t i = 0; i < trace->count; i++)
    {
        printf("%-8c 0x%016" PRIx64 "\n", trace->accesses[i].type, trace->accesses[i].address);
    }

    printf("------------------------------------\n");
    printf("Entries: %zu\n", trace->count);
}

static void analyze_trace(const Trace *trace)
{
    Cache cache;
    cache_init(&cache);

    for (size_t i = 0; i < trace->count; i++)
    {
        cache_access( &cache, trace->accesses[i].address);
    }

    cache_print_stats(&cache);
}

int main(int argc, char *argv[])
{
    Trace trace;

    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <trace_file>\n", argv[0]);

        return 1;
    }

    if (load_trace(argv[1], &trace) != 0)
    {
        return 1;
    }

	print_trace(&trace);
	analyze_trace(&trace);
	classify_trace(&trace);
	analyze_working_set(&trace);
	analyze_reuse_distance(&trace);
	analyze_hotspots(&trace);
	generate_report(&trace);
	generate_recommendations(&trace);

	return 0;
}
