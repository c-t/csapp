#include <stdio.h>

#include "transpose.h"

int main(void)
{
    Matrix *src = matrix_create(4, 4);

    if (!src)
    {
        fprintf(stderr, "Failed to create matrix\n");

        return 1;
    }

    matrix_fill(src);

    Matrix *dst = matrix_transpose_naive(src);

    if (!dst)
    {
        matrix_destroy(src);

        fprintf(stderr, "Failed to transpose matrix\n");

        return 1;
    }

    printf("transpose - Matrix Transpose Optimizer\n");
    printf("Version: %s\n\n", TRANSPOSE_VERSION);

    printf("Source Matrix\n");
    printf("====================\n");
    matrix_print(src);

    printf("\n");

    printf("Transposed Matrix\n");
    printf("====================\n");
    matrix_print(dst);

    matrix_destroy(src);
    matrix_destroy(dst);
	
	BenchmarkResult naive = benchmark_naive_transpose(512, 512, 100);
	print_benchmark(&naive);
		
	BenchmarkResult blocked = benchmark_blocked_transpose(512, 512, DEFAULT_BLOCK_SIZE, 100);
	print_benchmark(&blocked);

	print_benchmark_comparison(&naive, &blocked);
	size_t best_block =	explore_block_sizes(512, 512, 100);

	visualize_naive_access(4, 4);
	visualize_blocked_access(4, 4, 2);
	
	generate_performance_report(&naive, &blocked, best_block);
	generate_recommendations(&naive, &blocked, best_block);

    return 0;
}