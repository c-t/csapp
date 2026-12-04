#ifndef CACHEVEC_H
#define CACHEVEC_H

#include <stddef.h>

#define CACHEVEC_VERSION "0.1.0"

typedef struct
{
    size_t length;
    double *data;
} Vector;

typedef struct
{
    const char *name;
    size_t elements;
    double elapsed_seconds;
    double operations_per_second;
    double bandwidth_gbps;
} BenchmarkResult;

typedef struct
{
    BenchmarkResult vector_add;
    BenchmarkResult vector_scale;
    BenchmarkResult dot_product;
    BenchmarkResult stride_best;
    BenchmarkResult stride_worst;
    BenchmarkResult unroll2;
    BenchmarkResult unroll4;
    BenchmarkResult unroll8;
} AnalysisResults;

Vector *vector_create(size_t length);
void vector_destroy(Vector *vector);
void vector_fill(Vector *vector);
void vector_print(const Vector *vector);
Vector *vector_add(const Vector *a, const Vector *b);
void vector_scale(Vector *vector, double scalar);
double vector_dot(const Vector *a, const Vector *b);
double cachevec_now(void);
double calculate_bandwidth(size_t bytes, double seconds);
BenchmarkResult benchmark_vector_add(size_t length, int iterations);
BenchmarkResult benchmark_vector_scale(size_t length, int iterations);
BenchmarkResult benchmark_vector_dot(size_t length, int iterations);
void print_benchmark(const BenchmarkResult *result);
BenchmarkResult benchmark_stride_add(size_t length, size_t stride, int iterations);
void run_stride_experiments(size_t length, int iterations, BenchmarkResult *best, BenchmarkResult *worst);
BenchmarkResult benchmark_unroll2(size_t length, int iterations);
BenchmarkResult benchmark_unroll4(size_t length, int iterations);
BenchmarkResult benchmark_unroll8(size_t length, int iterations);
void run_unroll_experiments(size_t length, int iterations, BenchmarkResult *u2, BenchmarkResult *u4, BenchmarkResult *u8);
void run_comparative_analysis(const AnalysisResults *results);
void run_reporting(const AnalysisResults *results);
void run_optimization_recommendations(const AnalysisResults *results);
void print_performance_report(const AnalysisResults *results);
void print_optimization_recommendations(const AnalysisResults *results);

#endif