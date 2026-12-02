#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <time.h>

#include "transpose.h"

static double current_time(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return ts.tv_sec + ts.tv_nsec / 1000000000.0;
}

BenchmarkResult benchmark_naive_transpose(size_t rows, size_t cols, int iterations)
{
    BenchmarkResult result = {0};

    Matrix *src = matrix_create(rows, cols);
    matrix_fill(src);

    double start = current_time();

    for (int i = 0; i < iterations; i++)
    {
        Matrix *dst = matrix_transpose_naive(src);
        matrix_destroy(dst);
    }

    double end = current_time();
    result.elapsed_seconds = end - start;
    result.rows = rows;
    result.cols = cols;
    result.total_elements = rows * cols * iterations;

    if (result.elapsed_seconds > 0.0)
    {
        result.elements_per_second = result.total_elements / result.elapsed_seconds;
    }

    matrix_destroy(src);

    return result;
}

void print_benchmark(const BenchmarkResult *result)
{
    printf("\n");
    printf("Benchmark Results\n");
    printf("====================================\n");
    printf("Matrix Size      : %zux%zu\n", result->rows, result->cols);
    printf("Elements         : %zu\n", result->total_elements);
    printf("Elapsed Time     : %.6f sec\n", result->elapsed_seconds);
    printf("Throughput       : %.0f elements/sec\n", result->elements_per_second);
}

BenchmarkResult benchmark_blocked_transpose(size_t rows, size_t cols, size_t block_size, int iterations)
{
    BenchmarkResult result = {0};

    Matrix *src = matrix_create(rows, cols);

    matrix_fill(src);

    double start = current_time();

    for (int i = 0; i < iterations; i++)
    {
        Matrix *dst = matrix_transpose_blocked(src, block_size);
        matrix_destroy(dst);
    }

    double end = current_time();
	
    result.elapsed_seconds = end - start;
    result.rows = rows;
    result.cols = cols;
    result.total_elements = rows * cols * iterations;

    if (result.elapsed_seconds > 0.0)
    {
        result.elements_per_second = result.total_elements / result.elapsed_seconds;
    }

    matrix_destroy(src);

    return result;
}

void print_benchmark_comparison(const BenchmarkResult *naive, const BenchmarkResult *blocked)
{
    double speedup = blocked->elapsed_seconds > 0.0 ? naive->elapsed_seconds / blocked->elapsed_seconds : 0.0;

    printf("\n");
    printf("Blocked Transpose Benchmark\n");
    printf("====================================\n");
    printf("Naive Time     : %.6f sec\n", naive->elapsed_seconds);
    printf("Blocked Time   : %.6f sec\n", blocked->elapsed_seconds);
    printf("Speedup        : %.2fx\n", speedup);
}