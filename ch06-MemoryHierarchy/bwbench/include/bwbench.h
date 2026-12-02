#ifndef BWBENCH_H
#define BWBENCH_H

#include <stddef.h>

#define BWBENCH_VERSION "0.1.0"

typedef struct
{
    const char *name;
    size_t bytes_processed;
    double elapsed_seconds;
    double bandwidth_gbps;
} BenchmarkResult;

double bwbench_now(void);
double calculate_bandwidth(size_t bytes, double seconds);
void print_result(const BenchmarkResult *result);

#endif