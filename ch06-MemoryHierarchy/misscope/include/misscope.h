#ifndef MISSCOPE_H
#define MISSCOPE_H

#include <stdint.h>

#define MISSCOPE_VERSION "0.1.0"

#define MAX_ACCESSES 100000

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

int load_trace(const char *filename, Trace *trace);

#endif