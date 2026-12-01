#ifndef MISSCOPE_H
#define MISSCOPE_H

#include <stdint.h>

#define MISSCOPE_VERSION "0.1.0"

#define MAX_ACCESSES 100000
#define CACHE_SETS 64
#define CACHE_LINE_SIZE 64

typedef struct
{
    char type;          /* R or W */
    uint64_t address;
} MemoryAccess;

typedef struct
{
    MemoryAccess accesses[MAX_ACCESSES];
    size_t count;
} Trace;

typedef struct
{
    int valid;
    uint64_t tag;
} CacheLine;

typedef struct
{
    CacheLine sets[CACHE_SETS];
    size_t accesses;
    size_t hits;
    size_t misses;
} Cache;

typedef enum
{
    MISS_NONE = 0,
    MISS_COMPULSORY,
    MISS_CONFLICT,
    MISS_CAPACITY
} MissType;

typedef struct
{
    size_t compulsory;
    size_t conflict;
    size_t capacity;
} MissClassification;

typedef struct
{
    size_t unique_addresses;
    size_t unique_blocks;
    size_t working_set_bytes;
    size_t cache_size_bytes;
    double pressure_ratio;
} WorkingSetStats;

typedef struct
{
    size_t reuse_count;
    size_t total_distance;
    size_t max_distance;
    double average_distance;
} ReuseStats;

typedef struct
{
    uint64_t value;
    size_t count;
} FrequencyEntry;

int load_trace(const char *filename, Trace *trace);
void cache_init(Cache *cache);
int cache_access(Cache *cache, uint64_t address);
void cache_print_stats(const Cache *cache);
void classify_trace(const Trace *trace);
void analyze_working_set(const Trace *trace);
void analyze_reuse_distance(const Trace *trace);
void analyze_hotspots(const Trace *trace);
void generate_report(const Trace *trace);
void generate_recommendations(const Trace *trace);

#endif