#ifndef BWBENCH_H
#define BWBENCH_H

#include <stddef.h>
#include <string.h>

#define BWBENCH_VERSION "0.1.0"
#define DEFAULT_ARRAY_SIZE (64 * 1024 * 1024)

typedef struct
{
    const char *name;
    size_t bytes_processed;
    double elapsed_seconds;
    double bandwidth_gbps;
} BenchmarkResult;

typedef struct
{
    BenchmarkResult sequential_read;
    BenchmarkResult sequential_write;
    BenchmarkResult sequential_readwrite;
    BenchmarkResult stride_best;
    BenchmarkResult stride_worst;
    BenchmarkResult random_read;
    BenchmarkResult memcpy_result;
} AnalysisResults;

double bwbench_now(void);
double calculate_bandwidth(size_t bytes, double seconds);
void print_result(const BenchmarkResult *result);
BenchmarkResult sequential_read_benchmark(size_t elements);
BenchmarkResult sequential_write_benchmark(size_t elements);
BenchmarkResult sequential_readwrite_benchmark(size_t elements);
BenchmarkResult stride_benchmark(size_t elements, size_t stride);
void run_stride_suite(size_t elements, BenchmarkResult *best, BenchmarkResult *worst);
BenchmarkResult random_read_benchmark(size_t elements);
void run_random_benchmark(size_t elements);
BenchmarkResult memcpy_benchmark(size_t elements);
void run_memcpy_benchmark(size_t elements);
void run_comparative_analysis(const AnalysisResults *results);
void generate_bandwidth_report(const AnalysisResults *results);
void generate_recommendations(const AnalysisResults *results);

#endif