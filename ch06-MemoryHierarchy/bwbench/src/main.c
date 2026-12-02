#include <stdio.h>

#include "bwbench.h"

int main(void)
{
	printf("bwbench - Memory Bandwidth Benchmark\n");
	printf("Version: %s\n", BWBENCH_VERSION);

	size_t elements = DEFAULT_ARRAY_SIZE;

	BenchmarkResult read = sequential_read_benchmark(elements);
	BenchmarkResult write = sequential_write_benchmark(elements);
	BenchmarkResult readwrite = sequential_readwrite_benchmark(elements);

	print_result(&read);
	print_result(&write);
	print_result(&readwrite);

    return 0;
}