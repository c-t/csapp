#include <stdio.h>

#include "bwbench.h"

int main(void)
{
	printf("bwbench - Memory Bandwidth Benchmark\n");
	printf("Version: %s\n", BWBENCH_VERSION);
	
	BenchmarkResult seq_read = sequential_read_benchmark(DEFAULT_ARRAY_SIZE);
	BenchmarkResult seq_write = sequential_write_benchmark(DEFAULT_ARRAY_SIZE);
	BenchmarkResult seq_rw = sequential_readwrite_benchmark(DEFAULT_ARRAY_SIZE);

	print_result(&seq_read);
	print_result(&seq_write);
	print_result(&seq_rw);

	BenchmarkResult stride_best;
	BenchmarkResult stride_worst;
	run_stride_suite(DEFAULT_ARRAY_SIZE, &stride_best, &stride_worst);

	BenchmarkResult random = random_read_benchmark(DEFAULT_ARRAY_SIZE);
	run_random_benchmark(DEFAULT_ARRAY_SIZE);

	BenchmarkResult memcpy_res = memcpy_benchmark(DEFAULT_ARRAY_SIZE);
	run_memcpy_benchmark(DEFAULT_ARRAY_SIZE);

	AnalysisResults analysis =
	{
		.sequential_read      = seq_read,
		.sequential_write     = seq_write,
		.sequential_readwrite = seq_rw,
		.stride_best          = stride_best,
		.stride_worst         = stride_worst,
		.random_read          = random,
		.memcpy_result        = memcpy_res
	};

	run_comparative_analysis(&analysis);
	generate_bandwidth_report(&analysis);
	generate_recommendations(&analysis);
    return 0;
}