#ifndef TRANSPOSE_H
#define TRANSPOSE_H

#define TRANSPOSE_VERSION "0.1.0"

#define DEFAULT_BLOCK_SIZE 8

typedef struct
{
    size_t rows;
    size_t cols;
    int *data;
} Matrix;

typedef struct
{
    double elapsed_seconds;
    double elements_per_second;
    size_t rows;
    size_t cols;
    size_t total_elements;
} BenchmarkResult;

typedef struct
{
    size_t block_size;
    BenchmarkResult result;
} BlockResult;

Matrix *matrix_create(size_t rows, size_t cols);
void matrix_destroy(Matrix *matrix);
void matrix_fill(Matrix *matrix);
void matrix_print(const Matrix *matrix);
Matrix *matrix_transpose_naive(const Matrix *src);
int matrix_equals(const Matrix *a, const Matrix *b);
BenchmarkResult benchmark_naive_transpose(size_t rows, size_t cols, int iterations);
void print_benchmark(const BenchmarkResult *result);
Matrix *matrix_transpose_blocked(const Matrix *src, size_t block_size);
BenchmarkResult benchmark_blocked_transpose(size_t rows, size_t cols, size_t block_size, int iterations);
void print_benchmark_comparison(const BenchmarkResult *naive, const BenchmarkResult *blocked);
size_t explore_block_sizes(size_t rows, size_t cols, int iterations);
void visualize_naive_access(size_t rows, size_t cols);
void visualize_blocked_access(size_t rows, size_t cols, size_t block_size);
void generate_performance_report(const BenchmarkResult *naive, const BenchmarkResult *blocked, size_t best_block_size);	
void generate_recommendations(const BenchmarkResult *naive, const BenchmarkResult *blocked, size_t best_block_size);

#endif