#include <stdio.h>

#include "cachevec.h"

int main(void)
{
    Vector *a = vector_create(4);
    Vector *b = vector_create(4);

    if (!a || !b)
    {
        fprintf(stderr, "Failed to create vectors\n");

        return 1;
    }

    vector_fill(a);
    vector_fill(b);

    printf("cachevec - Cache Aware Vector Toolkit\n");
    printf("Version: %s\n\n", CACHEVEC_VERSION);

    printf("Vector A\n");
    vector_print(a);

    printf("\n");

    printf("Vector B\n");
    vector_print(b);

    printf("\n");

    Vector *sum = vector_add(a, b);

    printf("A + B\n");
    vector_print(sum);

    printf("\n");

    vector_scale(a, 2.0);

    printf("Scale A by 2\n");
    vector_print(a);

    printf("\n");

    double dot = vector_dot(a, b);

    printf("Dot Product : %.2f\n", dot);

    vector_destroy(a);
    vector_destroy(b);
    vector_destroy(sum);
	
	BenchmarkResult add_result = benchmark_vector_add(1024 * 1024, 100);
	BenchmarkResult scale_result =benchmark_vector_scale(1024 * 1024, 100);
	BenchmarkResult dot_result = benchmark_vector_dot(1024 * 1024, 100);

	print_benchmark(&add_result);
	print_benchmark(&scale_result);
	print_benchmark(&dot_result);

	run_stride_experiments(1024 * 1024, 100);
	run_unroll_experiments(1024 * 1024, 100);

    return 0;
}